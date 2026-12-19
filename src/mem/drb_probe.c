/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          DRAM row decoding while the BIOS sizes the rows.
 *
 *          The DRAM row boundary registers (DRBs) of the Intel chipsets
 *          always read back the installed memory layout in 86Box, and the
 *          RAM stays decoded the same whatever the BIOS writes to them.
 *          Some BIOSes (the Compaq one of the Professional Workstation 5000
 *          for one) size the memory the way the hardware allows it: they
 *          open one row at a time with a large DRB window, write markers at
 *          8/16/32/64/128 MB into it and see which ones land on the start
 *          of the row, because a row only decodes its own address lines.
 *          An empty row reads back nothing.
 *
 *          This module follows the DRB values the BIOS writes. While they
 *          differ from the installed layout, memory is decoded from them:
 *          each row answers in its window, modulo its real size, and a row
 *          without memory answers with FFh. Once the BIOS has written the
 *          installed layout back, the normal RAM mappings take over again.
 *
 *          The chipset calls drb_probe_write() for every DRB write.
 *
 * Authors: Michael Pratte, <mpratte@makefox.group>
 *
 *          Copyright 2026 Michael Pratte.
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define HAVE_STDARG_H
#include <86box/86box.h>
#include "cpu.h"
#include <86box/device.h>
#include <86box/mem.h>
#include <86box/spd.h>
#include <86box/drb_probe.h>
#include <86box/plat_unused.h>

#define DRB_ROWS 8

typedef struct drb_probe_t {
    uint8_t  unit_mb;             /* DRB granularity in MB */
    int      have_layout;
    uint8_t  installed[DRB_ROWS]; /* DRB values of the installed memory */
    uint8_t  written[DRB_ROWS];   /* DRB values written by the BIOS */
    uint32_t row_base[DRB_ROWS];  /* where each row's memory starts in RAM */
    uint32_t row_size[DRB_ROWS];  /* real size of each row */
    int      active;

    mem_mapping_t low_mapping;  /* 00000000-0009FFFF */
    mem_mapping_t high_mapping; /* 00100000-top of the DRB windows */
} drb_probe_t;

static drb_probe_t *drb_probe;

/* Where an address lands in the RAM under the written DRBs, -1 for none. */
static int64_t
drb_probe_phys(const drb_probe_t *dev, uint32_t addr)
{
    uint32_t unit  = ((uint32_t) dev->unit_mb) << 20;
    uint32_t start = 0;
    uint32_t end;

    for (int r = 0; r < DRB_ROWS; r++) {
        end = dev->written[r] * unit;
        if (end > start) {
            if ((addr >= start) && (addr < end)) {
                if (!dev->row_size[r])
                    return -1;
                return (int64_t) dev->row_base[r] + ((addr - start) % dev->row_size[r]);
            }
            start = end;
        }
    }

    return -1;
}

static uint8_t
drb_probe_readb(uint32_t addr, void *priv)
{
    const drb_probe_t *dev  = (drb_probe_t *) priv;
    int64_t            phys = drb_probe_phys(dev, addr);

    return (phys >= 0) ? ram[phys] : 0xff;
}

static uint16_t
drb_probe_readw(uint32_t addr, void *priv)
{
    return drb_probe_readb(addr, priv) | (drb_probe_readb(addr + 1, priv) << 8);
}

static uint32_t
drb_probe_readl(uint32_t addr, void *priv)
{
    return drb_probe_readw(addr, priv) | (drb_probe_readw(addr + 2, priv) << 16);
}

static void
drb_probe_writeb(uint32_t addr, uint8_t val, void *priv)
{
    const drb_probe_t *dev  = (drb_probe_t *) priv;
    int64_t            phys = drb_probe_phys(dev, addr);

    if (phys < 0)
        return;

    if (cpu_use_exec)
        mem_write_ramb_page((uint32_t) phys, val, &pages[phys >> 12]);
    else
        ram[phys] = val;
}

static void
drb_probe_writew(uint32_t addr, uint16_t val, void *priv)
{
    drb_probe_writeb(addr, val & 0xff, priv);
    drb_probe_writeb(addr + 1, val >> 8, priv);
}

static void
drb_probe_writel(uint32_t addr, uint32_t val, void *priv)
{
    drb_probe_writew(addr, val & 0xffff, priv);
    drb_probe_writew(addr + 2, val >> 16, priv);
}

static void
drb_probe_get_layout(drb_probe_t *dev)
{
    uint8_t  regs[0x70];
    uint32_t unit = ((uint32_t) dev->unit_mb) << 20;
    uint8_t  prev = 0;

    memset(regs, 0x00, sizeof(regs));
    spd_write_drbs(regs, 0x60, 0x60 + DRB_ROWS - 1, dev->unit_mb);

    for (int r = 0; r < DRB_ROWS; r++) {
        dev->installed[r] = regs[0x60 + r];
        dev->written[r]   = regs[0x60 + r];
        dev->row_base[r]  = prev * unit;
        dev->row_size[r]  = (regs[0x60 + r] > prev) ? ((regs[0x60 + r] - prev) * unit) : 0;
        if (regs[0x60 + r] > prev)
            prev = regs[0x60 + r];
    }

    dev->have_layout = 1;
}

static void
drb_probe_update(drb_probe_t *dev)
{
    uint32_t unit   = ((uint32_t) dev->unit_mb) << 20;
    uint32_t top    = 0;
    int      active = memcmp(dev->written, dev->installed, DRB_ROWS) != 0;

    for (int r = 0; r < DRB_ROWS; r++) {
        if ((dev->written[r] * unit) > top)
            top = dev->written[r] * unit;
    }

    if (active) {
        mem_mapping_disable(&ram_low_mapping);
        if (mem_size > 1024)
            mem_mapping_disable(&ram_high_mapping);
        mem_mapping_enable(&dev->low_mapping);
        if (top > 0x00100000)
            mem_mapping_set_addr(&dev->high_mapping, 0x00100000, top - 0x00100000);
        else
            mem_mapping_disable(&dev->high_mapping);
    } else if (dev->active) {
        mem_mapping_disable(&dev->low_mapping);
        mem_mapping_disable(&dev->high_mapping);
        mem_mapping_enable(&ram_low_mapping);
        if (mem_size > 1024)
            mem_mapping_enable(&ram_high_mapping);
    }

    dev->active = active;

    flushmmucache();
}

void
drb_probe_write(uint8_t row, uint8_t val)
{
    drb_probe_t *dev = drb_probe;

    if ((dev == NULL) || (row >= DRB_ROWS))
        return;

    if (!dev->have_layout)
        drb_probe_get_layout(dev);

    if (dev->written[row] == val)
        return;

    dev->written[row] = val;
    drb_probe_update(dev);
}

static void
drb_probe_reset(void *priv)
{
    drb_probe_t *dev = (drb_probe_t *) priv;

    if (!dev->have_layout)
        return;

    memcpy(dev->written, dev->installed, DRB_ROWS);
    drb_probe_update(dev);
}

static void
drb_probe_close(void *priv)
{
    drb_probe_t *dev = (drb_probe_t *) priv;

    if (dev->active) {
        mem_mapping_enable(&ram_low_mapping);
        if (mem_size > 1024)
            mem_mapping_enable(&ram_high_mapping);
    }

    drb_probe = NULL;
    free(dev);
}

static void *
drb_probe_init(const device_t *info)
{
    drb_probe_t *dev = (drb_probe_t *) calloc(1, sizeof(drb_probe_t));

    dev->unit_mb = info->local & 0xff;
    if (!dev->unit_mb)
        dev->unit_mb = 8;

    mem_mapping_add(&dev->low_mapping, 0x00000000, 0x000a0000,
                    drb_probe_readb, drb_probe_readw, drb_probe_readl,
                    drb_probe_writeb, drb_probe_writew, drb_probe_writel,
                    NULL, 0, dev);
    mem_mapping_add(&dev->high_mapping, 0x00100000, 0x00100000,
                    drb_probe_readb, drb_probe_readw, drb_probe_readl,
                    drb_probe_writeb, drb_probe_writew, drb_probe_writel,
                    NULL, 0, dev);
    mem_mapping_disable(&dev->low_mapping);
    mem_mapping_disable(&dev->high_mapping);

    drb_probe = dev;

    return dev;
}

/* Use with device_add_params(&drb_probe_device, (void *) <DRB unit in MB>). */
const device_t drb_probe_device = {
    .name          = "DRAM row sizing",
    .internal_name = "drb_probe",
    .flags         = 0,
    .local         = 0,
    .init          = drb_probe_init,
    .close         = drb_probe_close,
    .reset         = drb_probe_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

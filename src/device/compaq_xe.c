/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Emulation of the system control ASIC of the Compaq Deskpro
 *          XE 560 (Pentium 60, ISA only). The BIOS reaches it through
 *          ports C40h-C7Fh (memory configuration, parity/check bits,
 *          board configuration). The register meanings are derived
 *          from the behaviour of the system BIOS only.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/io.h>
#include <86box/device.h>
#include <86box/mem.h>
#include <86box/rom.h>
#include <86box/nvr.h>
#include <86box/chipset.h>
#include "cpu.h"
#include <86box/plat_unused.h>

#define CPQ_XE_CFG_FILE "dpxe560.cfg"

typedef struct cpq_xe_t {
    mem_mapping_t shadow_mapping;
    uint8_t      *shadow;     /* system ROM copy in RAM at F0000h-FFFFFh */
    mem_mapping_t alias_mapping; /* extended memory folded onto its first megabyte (BIOS test mode) */
    mem_mapping_t e0_mapping;    /* RAM shadow at E0000h-EFFFFh (system ROM copy of the video BIOS runs from here) */
    mem_mapping_t top_mapping;   /* the 256 KB behind C0000h-FFFFFh, remapped above the end of RAM */
    uint8_t      *top_ram;
    mem_mapping_t flush_mapping; /* 1 MB window that returns the data present at the last cache flush */
    uint8_t      *flush_data;
    int           flush_valid;
    int           shadow_on;  /* port 087Ah bit 6: 1 = RAM copy visible, 0 = ROM */
    uint8_t ctl[4];       /* ports 0878h-087Bh */
    uint8_t regs[0x40];
    uint8_t cfg_idx;      /* group select, port 0820h */
    uint8_t cfg[128];     /* battery-backed configuration memory, ports 0800h-0803h */
} cpq_xe_t;

static void
cpq_xe_cfg_save(const cpq_xe_t *dev)
{
    FILE *fp = nvr_fopen(CPQ_XE_CFG_FILE, "wb");

    if (fp != NULL) {
        (void) !fwrite(dev->cfg, 1, sizeof(dev->cfg), fp);
        fclose(fp);
    }
}

static uint8_t
cpq_xe_cfg_read(uint16_t port, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    if (port == 0x0820)
        return dev->cfg_idx;

    return dev->cfg[((dev->cfg_idx << 2) | (port & 3)) & 0x7f];
}

static void
cpq_xe_cfg_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    if (port == 0x0820) {
        dev->cfg_idx = val & 0x1f;
        return;
    }

    dev->cfg[((dev->cfg_idx << 2) | (port & 3)) & 0x7f] = val;
    cpq_xe_cfg_save(dev);
}

#define CPQ_XE_FLUSH_SIZE 0x40000
#define CPQ_XE_TOP_SIZE   0x40000

static uint8_t
cpq_xe_top_read(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return dev->top_ram[(addr - ((uint32_t) mem_size << 10)) & (CPQ_XE_TOP_SIZE - 1)];
}

static uint16_t
cpq_xe_top_readw(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return *(uint16_t *) &dev->top_ram[(addr - ((uint32_t) mem_size << 10)) & (CPQ_XE_TOP_SIZE - 1)];
}

static uint32_t
cpq_xe_top_readl(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return *(uint32_t *) &dev->top_ram[(addr - ((uint32_t) mem_size << 10)) & (CPQ_XE_TOP_SIZE - 1)];
}

static void
cpq_xe_top_write(uint32_t addr, uint8_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    dev->top_ram[(addr - ((uint32_t) mem_size << 10)) & (CPQ_XE_TOP_SIZE - 1)] = val;
}

static void
cpq_xe_top_writew(uint32_t addr, uint16_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    *(uint16_t *) &dev->top_ram[(addr - ((uint32_t) mem_size << 10)) & (CPQ_XE_TOP_SIZE - 1)] = val;
}

static void
cpq_xe_top_writel(uint32_t addr, uint32_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    *(uint32_t *) &dev->top_ram[(addr - ((uint32_t) mem_size << 10)) & (CPQ_XE_TOP_SIZE - 1)] = val;
}

/* The BIOS cache test writes a pattern at 2 MB, flushes the processor cache (bit 4 of port 0C6Ah
   goes low), reads the same data back from 1 MB, overwrites 2 MB and reads 1 MB
   again; it expects the cached (old) data. Behaviour reproduced from the BIOS, not from
   documentation. */
static void
cpq_xe_flush_update(cpq_xe_t *dev)
{
    int test_mode = (dev->ctl[2] & 0x40) && ((dev->ctl[0] & 0x03) == 0x02);
    int active    = dev->flush_valid && test_mode;

    if (test_mode)
        mem_mapping_enable(&dev->alias_mapping);
    else
        mem_mapping_disable(&dev->alias_mapping);

    if (active)
        mem_mapping_enable(&dev->flush_mapping);
    else
        mem_mapping_disable(&dev->flush_mapping);
}

#define CPQ_XE_FOLD(a) (0x100000 + (((a) - 0x100000) & 0xfffff))

static uint8_t
cpq_xe_alias_read(uint32_t addr, UNUSED(void *priv))
{
    return ram[CPQ_XE_FOLD(addr)];
}

static uint16_t
cpq_xe_alias_readw(uint32_t addr, UNUSED(void *priv))
{
    return *(uint16_t *) &ram[CPQ_XE_FOLD(addr)];
}

static uint32_t
cpq_xe_alias_readl(uint32_t addr, UNUSED(void *priv))
{
    return *(uint32_t *) &ram[CPQ_XE_FOLD(addr)];
}

static void
cpq_xe_alias_write(uint32_t addr, uint8_t val, UNUSED(void *priv))
{
    ram[CPQ_XE_FOLD(addr)] = val;
}

static void
cpq_xe_alias_writew(uint32_t addr, uint16_t val, UNUSED(void *priv))
{
    *(uint16_t *) &ram[CPQ_XE_FOLD(addr)] = val;
}

static void
cpq_xe_alias_writel(uint32_t addr, uint32_t val, UNUSED(void *priv))
{
    *(uint32_t *) &ram[CPQ_XE_FOLD(addr)] = val;
}

static uint8_t
cpq_xe_flush_read(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return dev->flush_data[addr & (CPQ_XE_FLUSH_SIZE - 1)];
}

static uint16_t
cpq_xe_flush_readw(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return *(uint16_t *) &dev->flush_data[addr & (CPQ_XE_FLUSH_SIZE - 1)];
}

static uint32_t
cpq_xe_flush_readl(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return *(uint32_t *) &dev->flush_data[addr & (CPQ_XE_FLUSH_SIZE - 1)];
}

static void
cpq_xe_flush_write(UNUSED(uint32_t addr), UNUSED(uint8_t val), UNUSED(void *priv))
{
    /* nothing */
}

/* Port 84h is a real ISA bus cycle on this board; the BIOS uses 6 reads of it as its
   microsecond delay (floppy time-outs etc.). */
static uint8_t
cpq_xe_delay_read(UNUSED(uint16_t port), UNUSED(void *priv))
{
    cycles -= ISA_CYCLES(8);

    return 0xff;
}

static uint8_t
cpq_xe_read(uint16_t port, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return dev->regs[port & 0x3f];
}

static void
cpq_xe_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    if ((port == 0x0c6a) && (dev->regs[0x2a] & 0x10) && !(val & 0x10)) {
        if (mem_size >= 2048 + 256) {
            memcpy(dev->flush_data, &ram[0x100000], CPQ_XE_FLUSH_SIZE);
            dev->flush_valid = 1;
            cpq_xe_flush_update(dev);
        }
    }

    dev->regs[port & 0x3f] = val;
}

static uint8_t
cpq_xe_e0_read(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return dev->top_ram[0x20000 + (addr & 0xffff)];
}

static uint16_t
cpq_xe_e0_readw(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return *(uint16_t *) &dev->top_ram[0x20000 + (addr & 0xffff)];
}

static uint32_t
cpq_xe_e0_readl(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return *(uint32_t *) &dev->top_ram[0x20000 + (addr & 0xffff)];
}

static void
cpq_xe_e0_write(uint32_t addr, uint8_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    dev->top_ram[0x20000 + (addr & 0xffff)] = val;
}

static void
cpq_xe_e0_writew(uint32_t addr, uint16_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    *(uint16_t *) &dev->top_ram[0x20000 + (addr & 0xffff)] = val;
}

static void
cpq_xe_e0_writel(uint32_t addr, uint32_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    *(uint32_t *) &dev->top_ram[0x20000 + (addr & 0xffff)] = val;
}

static uint8_t
cpq_xe_shadow_read(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return dev->shadow_on ? dev->shadow[addr & 0xffff] : rom[0x10000 + (addr & 0xffff)];
}

static uint16_t
cpq_xe_shadow_readw(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return dev->shadow_on ? *(uint16_t *) &dev->shadow[addr & 0xffff]
                          : *(uint16_t *) &rom[0x10000 + (addr & 0xffff)];
}

static uint32_t
cpq_xe_shadow_readl(uint32_t addr, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return dev->shadow_on ? *(uint32_t *) &dev->shadow[addr & 0xffff]
                          : *(uint32_t *) &rom[0x10000 + (addr & 0xffff)];
}

static void
cpq_xe_shadow_write(uint32_t addr, uint8_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    if (dev->shadow_on)
        dev->shadow[addr & 0xffff] = val;
}

static void
cpq_xe_shadow_writew(uint32_t addr, uint16_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    if (dev->shadow_on)
        *(uint16_t *) &dev->shadow[addr & 0xffff] = val;
}

static void
cpq_xe_shadow_writel(uint32_t addr, uint32_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    if (dev->shadow_on)
        *(uint32_t *) &dev->shadow[addr & 0xffff] = val;
}

static uint8_t
cpq_xe_ctl_read(uint16_t port, void *priv)
{
    const cpq_xe_t *dev = (cpq_xe_t *) priv;

    return dev->ctl[port & 3];
}

static void
cpq_xe_ctl_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    dev->ctl[port & 3] = val;
    if ((port & 3) == 2) {
        dev->shadow_on = !!(val & 0x40);
        if (!(val & 0x40))
            dev->flush_valid = 0;
    }
    cpq_xe_flush_update(dev);
}

static void
cpq_xe_close(void *priv)
{
    cpq_xe_t *dev = (cpq_xe_t *) priv;

    free(dev->shadow);
    free(dev->flush_data);
    free(dev->top_ram);
    free(dev);
}

static void *
cpq_xe_init(UNUSED(const device_t *info))
{
    cpq_xe_t *dev = (cpq_xe_t *) calloc(1, sizeof(cpq_xe_t));

    memset(dev->regs, 0xff, sizeof(dev->regs));
    dev->regs[0x3c] = 0x22;

    FILE *fp;

    /* The upper 64 KB of the system ROM are copied into RAM at F0000h-FFFFFh; the BIOS keeps
       variables there. The lower half of the ROM is only reachable through the top of the
       4 GB address space. */
    dev->shadow = (uint8_t *) malloc(0x10000);
    memcpy(dev->shadow, rom + 0x10000, 0x10000);
    mem_mapping_disable(&bios_mapping);
    mem_mapping_add(&dev->shadow_mapping, 0x000f0000, 0x10000,
                    cpq_xe_shadow_read, cpq_xe_shadow_readw, cpq_xe_shadow_readl,
                    cpq_xe_shadow_write, cpq_xe_shadow_writew, cpq_xe_shadow_writel,
                    NULL, MEM_MAPPING_EXTERNAL, dev);
    dev->shadow_on = 1;

    if (mem_size > 1024 + 1024) {
        uint32_t top = ((uint32_t) mem_size > 16384) ? 16384 : (uint32_t) mem_size;

        mem_mapping_add(&dev->alias_mapping, 0x00100000, (top - 1024) << 10,
                        cpq_xe_alias_read, cpq_xe_alias_readw, cpq_xe_alias_readl,
                        cpq_xe_alias_write, cpq_xe_alias_writew, cpq_xe_alias_writel,
                        NULL, MEM_MAPPING_INTERNAL, dev);
        mem_mapping_disable(&dev->alias_mapping);
    }

    /* The RAM below C0000h-FFFFFh is hidden by the ROM/option areas; the board makes it reappear
       directly above the last megabyte (the BIOS counts it and expects it to be there). */
    dev->top_ram = (uint8_t *) calloc(1, CPQ_XE_TOP_SIZE);
    mem_mapping_add(&dev->e0_mapping, 0x000e0000, 0x10000,
                    cpq_xe_e0_read, cpq_xe_e0_readw, cpq_xe_e0_readl,
                    cpq_xe_e0_write, cpq_xe_e0_writew, cpq_xe_e0_writel,
                    NULL, MEM_MAPPING_EXTERNAL, dev);
    mem_mapping_add(&dev->top_mapping, (uint32_t) mem_size << 10, CPQ_XE_TOP_SIZE,
                    cpq_xe_top_read, cpq_xe_top_readw, cpq_xe_top_readl,
                    cpq_xe_top_write, cpq_xe_top_writew, cpq_xe_top_writel,
                    NULL, MEM_MAPPING_EXTERNAL, dev);

    dev->flush_data = (uint8_t *) calloc(1, CPQ_XE_FLUSH_SIZE);
    mem_mapping_add(&dev->flush_mapping, 0x00100000, CPQ_XE_FLUSH_SIZE,
                    cpq_xe_flush_read, cpq_xe_flush_readw, cpq_xe_flush_readl,
                    cpq_xe_flush_write, NULL, NULL,
                    NULL, MEM_MAPPING_INTERNAL, dev);
    mem_mapping_disable(&dev->flush_mapping);

    fp = nvr_fopen(CPQ_XE_CFG_FILE, "rb");
    if (fp != NULL) {
        (void) !fread(dev->cfg, 1, sizeof(dev->cfg), fp);
        fclose(fp);
    }

    io_sethandler(0x0084, 0x0001, cpq_xe_delay_read, NULL, NULL, NULL, NULL, NULL, dev);
    io_sethandler(0x0c40, 0x0040, cpq_xe_read, NULL, NULL, cpq_xe_write, NULL, NULL, dev);
    io_sethandler(0x0800, 0x0004, cpq_xe_cfg_read, NULL, NULL, cpq_xe_cfg_write, NULL, NULL, dev);
    memset(dev->ctl, 0xff, sizeof(dev->ctl));
    io_sethandler(0x0878, 0x0004, cpq_xe_ctl_read, NULL, NULL, cpq_xe_ctl_write, NULL, NULL, dev);
    io_sethandler(0x0820, 0x0001, cpq_xe_cfg_read, NULL, NULL, cpq_xe_cfg_write, NULL, NULL, dev);

    return dev;
}

const device_t compaq_xe_device = {
    .name          = "Compaq Deskpro XE System ASIC",
    .internal_name = "compaq_xe",
    .flags         = 0,
    .local         = 0,
    .init          = cpq_xe_init,
    .close         = cpq_xe_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

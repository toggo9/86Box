/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          RAM wrap-around ("alias") emulation.
 *
 *          Some BIOSes (e.g. the Compaq Deskpro/Garry one) size the DRAM by writing
 *          marker bytes to 8/16/32/64 MB and reading them back, expecting that
 *          addresses above the installed memory wrap around to the start of the
 *          memory (a real DIMM only decodes its own address lines). Without it,
 *          the markers disappear into nothing and the BIOS halts with POST code 4F.
 *
 *          This device maps the address range from the end of the installed RAM
 *          up to a limit (given as parameter, in MB) onto the installed RAM,
 *          modulo its size.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define HAVE_STDARG_H
#include <86box/86box.h>
#include <86box/device.h>
#include <86box/mem.h>
#include <86box/ram_wrap.h>

typedef struct ram_wrap_t {
    mem_mapping_t mapping;
    uint32_t      size; /* installed RAM in bytes */
} ram_wrap_t;

static uint32_t
ram_wrap_offset(const ram_wrap_t *dev, uint32_t addr)
{
    return (addr - (dev->size)) % dev->size;
}

static uint8_t
ram_wrap_read(uint32_t addr, void *priv)
{
    const ram_wrap_t *dev = (ram_wrap_t *) priv;

    return ram[ram_wrap_offset(dev, addr)];
}

static uint16_t
ram_wrap_readw(uint32_t addr, void *priv)
{
    return ram_wrap_read(addr, priv) | (ram_wrap_read(addr + 1, priv) << 8);
}

static uint32_t
ram_wrap_readl(uint32_t addr, void *priv)
{
    return ram_wrap_readw(addr, priv) | (ram_wrap_readw(addr + 2, priv) << 16);
}

static void
ram_wrap_write(uint32_t addr, uint8_t val, void *priv)
{
    const ram_wrap_t *dev = (ram_wrap_t *) priv;

    ram[ram_wrap_offset(dev, addr)] = val;
}

static void
ram_wrap_writew(uint32_t addr, uint16_t val, void *priv)
{
    ram_wrap_write(addr, val & 0xff, priv);
    ram_wrap_write(addr + 1, val >> 8, priv);
}

static void
ram_wrap_writel(uint32_t addr, uint32_t val, void *priv)
{
    ram_wrap_writew(addr, val & 0xffff, priv);
    ram_wrap_writew(addr + 2, val >> 16, priv);
}

static void *
ram_wrap_init(const device_t *info)
{
    ram_wrap_t *dev   = (ram_wrap_t *) calloc(1, sizeof(ram_wrap_t));
    uint32_t    limit = ((uint32_t) (uintptr_t) info->local) << 20;

    dev->size = mem_size << 10;

    /* Only if there is something to wrap, and the address range is sane. */
    if ((dev->size != 0) && (dev->size < limit) && !(dev->size & 0xfff))
        mem_mapping_add(&dev->mapping, dev->size, limit - dev->size,
                        ram_wrap_read, ram_wrap_readw, ram_wrap_readl,
                        ram_wrap_write, ram_wrap_writew, ram_wrap_writel,
                        NULL, MEM_MAPPING_EXTERNAL, dev);

    return dev;
}

static void
ram_wrap_close(void *priv)
{
    ram_wrap_t *dev = (ram_wrap_t *) priv;

    free(dev);
}

const device_t ram_wrap_device = {
    .name          = "RAM wrap-around",
    .internal_name = "ram_wrap",
    .flags         = 0,
    .local         = 0,
    .init          = ram_wrap_init,
    .close         = ram_wrap_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

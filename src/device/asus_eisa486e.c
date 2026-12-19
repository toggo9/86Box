/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          ASUS EISA-486E board logic.
 *
 *          The board pairs Intel's 82350 EISA chips with memory and cache
 *          logic of its own. Software reaches that logic through three
 *          registers in the system board's EISA I/O range; there is no
 *          data book, so their meaning is what the board's Award BIOS
 *          (4.00, 04/30/90) does with them:
 *
 *          0C01h   external cache: 00h off, FFh on. The BIOS turns it on
 *                  only after it has read 256 KB to fill it, and off again,
 *                  together with shadowing, before it touches either.
 *
 *          0C08h   DRAM arrangement. The BIOS writes FFh, sizes the SIMMs
 *                  by looking for address wrap at 2 KB and 4 KB and for
 *                  banks at 16, 32 and 48 MB, and writes the code from a
 *                  table. Memory here does not wrap, so the code only has
 *                  to be kept.
 *
 *          0C09h   shadow RAM:
 *                    bit 0  C0000h-C7FFFh
 *                    bit 1  C8000h-CFFFFh
 *                    bit 2  D0000h-D7FFFh
 *                    bit 3  D8000h-DFFFFh
 *                    bit 4  E0000h-FFFFFh
 *                    bit 5  copy mode: reads from the ROMs, writes to RAM
 *                    bit 6  shadowed BIOS and video cacheable
 *                  The BIOS sets 31h, copies C0000h and F0000h onto
 *                  themselves and clears E0000h, then sets 11h to run from
 *                  RAM. Without bit 5 shadowed RAM is read only.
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
#include <86box/io.h>
#include <86box/device.h>
#include <86box/mem.h>
#include <86box/chipset.h>
#include <86box/plat_unused.h>

#ifdef ENABLE_ASUS_EISA486E_LOG
int asus_eisa486e_do_log = ENABLE_ASUS_EISA486E_LOG;

static void
asus_eisa486e_log(const char *fmt, ...)
{
    va_list ap;

    if (asus_eisa486e_do_log) {
        va_start(ap, fmt);
        pclog_ex(fmt, ap);
        va_end(ap);
    }
}
#else
#    define asus_eisa486e_log(fmt, ...)
#endif

typedef struct asus_eisa486e_t {
    uint8_t cache;
    uint8_t dram;
    uint8_t shadow;
} asus_eisa486e_t;

static void
asus_eisa486e_recalc(asus_eisa486e_t *dev)
{
    static const struct {
        uint32_t base;
        uint32_t size;
        uint8_t  bit;
    } regions[] = {
        { 0xc0000, 0x08000, 0x01 },
        { 0xc8000, 0x08000, 0x02 },
        { 0xd0000, 0x08000, 0x04 },
        { 0xd8000, 0x08000, 0x08 },
        { 0xe0000, 0x20000, 0x10 }
    };
    uint8_t  copy = dev->shadow & 0x20;
    uint32_t flags;

    shadowbios       = 0;
    shadowbios_write = 0;

    for (uint8_t i = 0; i < (sizeof(regions) / sizeof(regions[0])); i++) {
        if (dev->shadow & regions[i].bit) {
            if (copy)
                flags = MEM_READ_EXTANY | MEM_WRITE_INTERNAL;
            else
                flags = MEM_READ_INTERNAL | MEM_WRITE_EXTANY;

            if (regions[i].base == 0xe0000) {
                shadowbios       = !copy;
                shadowbios_write = !!copy;
            }
        } else
            flags = MEM_READ_EXTANY | MEM_WRITE_EXTANY;

        mem_set_mem_state_both(regions[i].base, regions[i].size, flags);
    }

    flushmmucache_nopc();
}

static void
asus_eisa486e_write(uint16_t port, uint8_t val, void *priv)
{
    asus_eisa486e_t *dev = (asus_eisa486e_t *) priv;

    asus_eisa486e_log("ASUS EISA-486E: [%04X:%08X] %04X = %02X\n", CS, cpu_state.pc, port, val);

    switch (port) {
        case 0x0c01:
            dev->cache            = val;
            cpu_cache_ext_enabled = !!val;
            cpu_update_waitstates();
            break;

        case 0x0c08:
            dev->dram = val;
            break;

        case 0x0c09:
            if (dev->shadow != val) {
                dev->shadow = val;
                asus_eisa486e_recalc(dev);
            }
            break;

        default:
            break;
    }
}

static uint8_t
asus_eisa486e_read(uint16_t port, void *priv)
{
    const asus_eisa486e_t *dev = (asus_eisa486e_t *) priv;
    uint8_t                ret = 0xff;

    switch (port) {
        case 0x0c01:
            ret = dev->cache;
            break;

        case 0x0c08:
            ret = dev->dram;
            break;

        case 0x0c09:
            ret = dev->shadow;
            break;

        default:
            break;
    }

    return ret;
}

static void
asus_eisa486e_reset(void *priv)
{
    asus_eisa486e_t *dev = (asus_eisa486e_t *) priv;

    dev->cache  = 0x00;
    dev->dram   = 0xff;
    dev->shadow = 0x00;

    cpu_cache_ext_enabled = 0;
    cpu_update_waitstates();

    asus_eisa486e_recalc(dev);
}

static void
asus_eisa486e_close(void *priv)
{
    free(priv);
}

static void *
asus_eisa486e_init(UNUSED(const device_t *info))
{
    asus_eisa486e_t *dev = (asus_eisa486e_t *) calloc(1, sizeof(asus_eisa486e_t));

    io_sethandler(0x0c01, 0x0001, asus_eisa486e_read, NULL, NULL, asus_eisa486e_write, NULL, NULL, dev);
    io_sethandler(0x0c08, 0x0002, asus_eisa486e_read, NULL, NULL, asus_eisa486e_write, NULL, NULL, dev);

    asus_eisa486e_reset(dev);

    return dev;
}

const device_t asus_eisa486e_device = {
    .name          = "ASUS EISA-486E board logic",
    .internal_name = "asus_eisa486e",
    .flags         = 0,
    .local         = 0,
    .init          = asus_eisa486e_init,
    .close         = asus_eisa486e_close,
    .reset         = asus_eisa486e_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Emulation of the AMD Am29F002T 2-Mbit (256 KB) boot-block flash
 *          used as system BIOS. Besides the BIOS the chip holds a small
 *          configuration sector (e.g. the Compaq ownership tag) that the
 *          BIOS rewrites from SMM with the usual JEDEC command sequences.
 *          The content is kept in the NVR folder as "<machine>.bin".
 *
 *          Sector layout (top boot block):
 *              00000-2FFFF  3 x 64 KB
 *              30000-37FFF  32 KB
 *              38000-39FFF  8 KB
 *              3A000-3BFFF  8 KB
 *              3C000-3FFFF  16 KB
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <86box/86box.h>
#include <86box/device.h>
#include <86box/mem.h>
#include <86box/machine.h>
#include "cpu.h"
#include <86box/nvr.h>
#include <86box/plat.h>
#include <86box/rom.h>
#include <86box/flash.h>

#define F002_SIZE 0x00040000

enum {
    F002_READ = 0,
    F002_AUTOSELECT,
    F002_PROGRAM
};

typedef struct am29f002t_t {
    uint8_t       array[F002_SIZE];
    uint8_t       cycle;
    uint8_t       state;
    uint8_t       dirty;
    char          flash_path[1024];
    mem_mapping_t low_mapping;
    mem_mapping_t high_mapping;
} am29f002t_t;

/* Offset in the chip; the low mapping only shows the upper 128 KB. */
static uint32_t
am29f002t_calc(uint32_t addr)
{
    if (addr < 0x00100000)
        return 0x00020000 | (addr & 0x0001ffff);

    return addr & (F002_SIZE - 1);
}

static void
am29f002t_erase_sector(am29f002t_t *dev, uint32_t calc)
{
    uint32_t start;
    uint32_t size;

    if (calc < 0x00030000) {
        start = calc & 0x00030000;
        size  = 0x00010000;
    } else if (calc < 0x00038000) {
        start = 0x00030000;
        size  = 0x00008000;
    } else if (calc < 0x0003a000) {
        start = 0x00038000;
        size  = 0x00002000;
    } else if (calc < 0x0003c000) {
        start = 0x0003a000;
        size  = 0x00002000;
    } else {
        start = 0x0003c000;
        size  = 0x00004000;
    }

    memset(&dev->array[start], 0xff, size);
    dev->dirty = 1;
}

static uint8_t
am29f002t_read(uint32_t addr, void *priv)
{
    const am29f002t_t *dev  = (const am29f002t_t *) priv;
    const uint32_t     calc = am29f002t_calc(addr);

    if (dev->state == F002_AUTOSELECT) {
        switch (calc & 0x03) {
            case 0x00:
                return 0x01; /* AMD */
            case 0x01:
                return 0xb0; /* Am29F002T */
            case 0x02:
                return 0x00; /* Sektor nicht geschuetzt */
            default:
                return 0xff;
        }
    }

    return dev->array[calc];
}

static uint16_t
am29f002t_readw(uint32_t addr, void *priv)
{
    return am29f002t_read(addr, priv) | (am29f002t_read(addr + 1, priv) << 8);
}

static uint32_t
am29f002t_readl(uint32_t addr, void *priv)
{
    return am29f002t_readw(addr, priv) | (am29f002t_readw(addr + 2, priv) << 16);
}

static void
am29f002t_write(uint32_t addr, uint8_t val, void *priv)
{
    am29f002t_t   *dev  = (am29f002t_t *) priv;
    const uint32_t calc = am29f002t_calc(addr);
    const uint32_t cmd  = calc & 0x000007ff;

    if (!flash_bios_write_selected(addr))
        return;

    /* Ein Bytebefehl "Programmieren" wartet auf das Datenbyte. */
    if (dev->state == F002_PROGRAM) {
        if ((dev->array[calc] & val) != dev->array[calc])
            dev->dirty = 1;
        dev->array[calc] &= val; /* Flash kann nur Bits loeschen */
        dev->state = F002_READ;
        dev->cycle = 0;
        return;
    }

    switch (dev->cycle) {
        case 0:
            if (val == 0xf0)
                dev->state = F002_READ;
            else if ((val == 0xaa) && (cmd == 0x555))
                dev->cycle = 1;
            break;
        case 1:
            dev->cycle = ((val == 0x55) && (cmd == 0x2aa)) ? 2 : 0;
            break;
        case 2:
            dev->cycle = 0;
            if (cmd == 0x555) {
                switch (val) {
                    case 0x90:
                        dev->state = F002_AUTOSELECT;
                        break;
                    case 0xa0:
                        dev->state = F002_PROGRAM;
                        break;
                    case 0x80:
                        dev->cycle = 3;
                        break;
                    case 0xf0:
                        dev->state = F002_READ;
                        break;
                    default:
                        break;
                }
            }
            break;
        case 3:
            dev->cycle = ((val == 0xaa) && (cmd == 0x555)) ? 4 : 0;
            break;
        case 4:
            dev->cycle = ((val == 0x55) && (cmd == 0x2aa)) ? 5 : 0;
            break;
        case 5:
            if (val == 0x30)
                am29f002t_erase_sector(dev, calc);
            else if ((val == 0x10) && (cmd == 0x555)) {
                memset(dev->array, 0xff, F002_SIZE);
                dev->dirty = 1;
            }
            dev->cycle = 0;
            break;
        default:
            dev->cycle = 0;
            break;
    }
}

static void
am29f002t_writew(uint32_t addr, uint16_t val, void *priv)
{
    am29f002t_write(addr, val & 0xff, priv);
    am29f002t_write(addr + 1, val >> 8, priv);
}

static void
am29f002t_writel(uint32_t addr, uint32_t val, void *priv)
{
    am29f002t_writew(addr, val & 0xffff, priv);
    am29f002t_writew(addr + 2, val >> 16, priv);
}

static void
am29f002t_reset(void *priv)
{
    am29f002t_t *dev = (am29f002t_t *) priv;

    dev->state = F002_READ;
    dev->cycle = 0;
}

static void *
am29f002t_init(UNUSED(const device_t *info))
{
    am29f002t_t *dev = (am29f002t_t *) calloc(1, sizeof(am29f002t_t));
    FILE        *fp;

    sprintf(dev->flash_path, "%s.bin", machine_get_nvr_name_ex(machine));

    /* Ausgangsinhalt: das geladene BIOS-Abbild, danach ggf. der gespeicherte Stand. */
    memset(dev->array, 0xff, F002_SIZE);
    memcpy(dev->array, rom, (biosmask + 1 < F002_SIZE) ? (biosmask + 1) : F002_SIZE);

    fp = nvr_fopen(dev->flash_path, "rb");
    if (fp != NULL) {
        uint8_t *tmp = (uint8_t *) malloc(F002_SIZE);

        if ((tmp != NULL) && (fread(tmp, 1, F002_SIZE, fp) == F002_SIZE))
            memcpy(dev->array, tmp, F002_SIZE);
        free(tmp);
        fclose(fp);
    }

    mem_mapping_disable(&bios_mapping);
    mem_mapping_disable(&bios_high_mapping);

    mem_mapping_add(&dev->low_mapping, 0x000e0000, 0x00020000,
                    am29f002t_read, am29f002t_readw, am29f002t_readl,
                    am29f002t_write, am29f002t_writew, am29f002t_writel,
                    &dev->array[0x00020000],
                    MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS,
                    dev);
    mem_mapping_add(&dev->high_mapping, 0xfffc0000, F002_SIZE,
                    am29f002t_read, am29f002t_readw, am29f002t_readl,
                    am29f002t_write, am29f002t_writew, am29f002t_writel,
                    dev->array,
                    MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS,
                    dev);

    return dev;
}

static void
am29f002t_close(void *priv)
{
    am29f002t_t *dev = (am29f002t_t *) priv;

    if (dev->dirty) {
        FILE *fp = nvr_fopen(dev->flash_path, "wb");

        if (fp != NULL) {
            fwrite(dev->array, 1, F002_SIZE, fp);
            fclose(fp);
        }
    }

    free(dev);
}

const device_t amd_flash_am29f002t_device = {
    .name          = "AMD Am29F002T Flash BIOS",
    .internal_name = "amd_flash_29f002t",
    .flags         = DEVICE_SOFTRESET,
    .local         = 0,
    .init          = am29f002t_init,
    .close         = am29f002t_close,
    .reset         = am29f002t_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

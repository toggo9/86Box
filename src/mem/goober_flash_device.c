#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/mem.h>
#include <86box/io.h>
#include <86box/rom.h>
#include <86box/device.h>
#include <86box/pci.h>
#include <86box/chipset.h>
#include <86box/hdc.h>
#include <86box/hdc_ide.h>
#include <86box/keyboard.h>
#include <86box/flash.h>
#include <86box/sio.h>
#include <86box/video.h>
#include <86box/nvr.h>
#include <86box/plat.h>
#include <86box/plat_unused.h>
#include "cpu.h"
#include <86box/machine.h>


/*
 * Board registers at ports EAh (index) / EBh (data). The BIOS selects register 2
 * and reads bits 1:0 as the bus clock strap (0 = 66 MHz, 2 = 60 MHz, 3 = 50 MHz,
 * table in the BIOS at F000:5BE0) and compares it with the bus clock belonging to the
 * measured CPU speed. If it does not match, Setup shows 0 MHz and POST reports 127.
 * The other registers are unknown and read as FFh.
 */
static uint8_t goober_idx = 0xff;


static void
goober_ea_out(UNUSED(uint16_t port), uint8_t val, UNUSED(void *priv))
{
    goober_idx = val;
}

static uint8_t
goober_eb_in(UNUSED(uint16_t port), UNUSED(void *priv))
{
    uint8_t code;

    if (goober_idx != 0x02)
        return 0xff;

    if (cpu_busspeed <= 50000000)
        code = 0x03;
    else if (cpu_busspeed <= 60000000)
        code = 0x02;
    else
        code = 0x00;

    return 0xfc | code;
}

/*
 * Flash chip: Macronix MX28F1000P (128 KB, 5 V, 28F010-compatible command set:
 * 90h read ID, 40h program / C0h verify, 20h 20h erase / A0h verify, FFh reset).
 * The IBM update program (PLNRFLSH.EXE) accepts any chip whose manufacturer ID is C2h
 * as a 128 KB part; the device ID (1Ah) is taken from the data sheet family and is
 * not checked by the program. The chip contents are saved on exit to nvr\goober.bin;
 * on the first start they come from the ROM file. Delete that file to go back to the
 * original BIOS.
 */
enum {
    GB_READ   = 0,
    GB_ID     = 1,
    GB_PGMSET = 2,
    GB_VERIFY = 3,
    GB_ERSET  = 4
};

typedef struct goober_flash_t {
    uint8_t      *array;
    uint8_t       cmd;
    int           dirty;
    mem_mapping_t map[2];
} goober_flash_t;

static char goober_flash_path[1024];

static uint8_t
goober_flash_read(uint32_t addr, void *priv)
{
    const goober_flash_t *dev = (goober_flash_t *) priv;

    if (dev->cmd == GB_ID)
        return (addr & 1) ? 0x1a : 0xc2;
    return dev->array[addr & 0x1ffff];
}

static uint16_t
goober_flash_readw(uint32_t addr, void *priv)
{
    return goober_flash_read(addr, priv) | (goober_flash_read(addr + 1, priv) << 8);
}

static uint32_t
goober_flash_readl(uint32_t addr, void *priv)
{
    return goober_flash_readw(addr, priv) | (goober_flash_readw(addr + 2, priv) << 16);
}

static void
goober_flash_write(uint32_t addr, uint8_t val, void *priv)
{
    goober_flash_t *dev = (goober_flash_t *) priv;
    uint32_t        a   = addr & 0x1ffff;

    switch (dev->cmd) {
        case GB_PGMSET:
            dev->array[a] &= val;
            dev->dirty = 1;
            dev->cmd   = GB_VERIFY;
            return;
        case GB_ERSET:
            if (val == 0x20) {
                memset(dev->array, 0xff, 0x20000);
                dev->dirty = 1;
            }
            dev->cmd = GB_VERIFY;
            return;
        default:
            break;
    }

    switch (val) {
        case 0x00:
        case 0xff:
            dev->cmd = GB_READ;
            break;
        case 0x90:
            dev->cmd = GB_ID;
            break;
        case 0x40:
            dev->cmd = GB_PGMSET;
            break;
        case 0x20:
            dev->cmd = GB_ERSET;
            break;
        case 0xa0:
        case 0xc0:
            dev->cmd = GB_VERIFY;
            break;
        default:
            break;
    }
}

static void
goober_flash_writew(uint32_t addr, uint16_t val, void *priv)
{
    goober_flash_write(addr, val & 0xff, priv);
    goober_flash_write(addr + 1, val >> 8, priv);
}

static void
goober_flash_writel(uint32_t addr, uint32_t val, void *priv)
{
    goober_flash_writew(addr, val & 0xffff, priv);
    goober_flash_writew(addr + 2, val >> 16, priv);
}

static void *
goober_flash_init(UNUSED(const device_t *info))
{
    goober_flash_t *dev = (goober_flash_t *) calloc(1, sizeof(goober_flash_t));
    FILE           *fp;

    dev->array = (uint8_t *) malloc(0x20000);
    memcpy(dev->array, rom, 0x20000);
    dev->cmd = GB_READ;

    sprintf(goober_flash_path, "%s.bin", machine_get_nvr_name_ex(machine));
    fp = nvr_fopen(goober_flash_path, "rb");
    if (fp != NULL) {
        uint8_t *tmp = (uint8_t *) malloc(0x20000);
        if (fread(tmp, 0x20000, 1, fp) == 1)
            memcpy(dev->array, tmp, 0x20000);
        free(tmp);
        fclose(fp);
    }

    mem_mapping_disable(&bios_mapping);
    mem_mapping_disable(&bios_high_mapping);

    mem_mapping_add(&dev->map[0], 0x000e0000, 0x20000,
                    goober_flash_read, goober_flash_readw, goober_flash_readl,
                    goober_flash_write, goober_flash_writew, goober_flash_writel,
                    dev->array, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);
    mem_mapping_add(&dev->map[1], 0xfffe0000, 0x20000,
                    goober_flash_read, goober_flash_readw, goober_flash_readl,
                    goober_flash_write, goober_flash_writew, goober_flash_writel,
                    dev->array, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);

    return dev;
}

static void
goober_flash_reset(void *priv)
{
    goober_flash_t *dev = (goober_flash_t *) priv;

    dev->cmd = GB_READ;
}

static void
goober_flash_close(void *priv)
{
    goober_flash_t *dev = (goober_flash_t *) priv;
    FILE           *fp;

    if (dev->dirty) {
        fp = nvr_fopen(goober_flash_path, "wb");
        if (fp != NULL) {
            fwrite(dev->array, 0x20000, 1, fp);
            fclose(fp);
        }
    }
    free(dev->array);
    free(dev);
}

static const device_t goober_flash_device = {
    .name          = "IBM Aptiva 2144 Flash BIOS (Macronix MX28F1000P)",
    .internal_name = "goober_flash",
    .flags         = DEVICE_SOFTRESET,
    .local         = 0,
    .init          = goober_flash_init,
    .close         = goober_flash_close,
    .reset         = goober_flash_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
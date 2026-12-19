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
#include <86box/plat_unused.h>
#include <86box/nvr.h>
#include <86box/plat.h>
#include <86box/i2c.h>
#include <86box/machine.h>

enum {
    DP_READ   = 0,
    DP_ID     = 1,
    DP_PGMSET = 2,
    DP_VERIFY = 3,
    DP_ERSET  = 4
};

typedef struct dp_flash_t {
    uint8_t      *array;
    uint8_t       cmd;
    int           dirty;
    mem_mapping_t map[2];
} dp_flash_t;

static char dp_flash_path[1024];

static uint8_t
dp_read(uint32_t addr, void *priv)
{
    const dp_flash_t *dev = (dp_flash_t *) priv;

    if (dev->cmd == DP_ID)
        return (addr & 1) ? 0xb4 : 0x89;
    return dev->array[addr & 0x1ffff];
}

static uint16_t
dp_readw(uint32_t addr, void *priv)
{
    return dp_read(addr, priv) | (dp_read(addr + 1, priv) << 8);
}

static uint32_t
dp_readl(uint32_t addr, void *priv)
{
    return dp_readw(addr, priv) | (dp_readw(addr + 2, priv) << 16);
}

static void
dp_write(uint32_t addr, uint8_t val, void *priv)
{
    dp_flash_t *dev = (dp_flash_t *) priv;
    uint32_t    a   = addr & 0x1ffff;

    if (!flash_bios_write_selected(addr))
        return;

    switch (dev->cmd) {
        case DP_PGMSET:
            dev->array[a] &= val;
            dev->dirty = 1;
            dev->cmd   = DP_VERIFY;
            return;
        case DP_ERSET:
            if (val == 0x20) {
                memset(dev->array, 0xff, 0x20000);
                dev->dirty = 1;
            }
            dev->cmd = DP_VERIFY;
            return;
        default:
            break;
    }

    switch (val) {
        case 0x00:
        case 0xff:
            dev->cmd = DP_READ;
            break;
        case 0x90:
            dev->cmd = DP_ID;
            break;
        case 0x40:
            dev->cmd = DP_PGMSET;
            break;
        case 0x20:
            dev->cmd = DP_ERSET;
            break;
        case 0xa0:
        case 0xc0:
            dev->cmd = DP_VERIFY;
            break;
        default:
            break;
    }
}

static void
dp_writew(uint32_t addr, uint16_t val, void *priv)
{
    dp_write(addr, val & 0xff, priv);
    dp_write(addr + 1, val >> 8, priv);
}

static void
dp_writel(uint32_t addr, uint32_t val, void *priv)
{
    dp_writew(addr, val & 0xffff, priv);
    dp_writew(addr + 2, val >> 16, priv);
}

/* Schreibschutz: PIIX3 (PCI-Geraet 8) XBCS Bit 2 = BIOSCS# freigegeben (vereinfacht, fuer den ganzen Chip). */
static int
dp_write_gate(UNUSED(uint32_t addr), UNUSED(void *priv))
{
    uint32_t old = inl(0x0cf8);
    uint32_t xbcs;

    outl(0x0cf8, 0x8000404c);
    xbcs = inl(0x0cfc) >> 16;
    outl(0x0cf8, old);

    return !!(xbcs & 0x0004);
}

static void *
dp_flash_init(UNUSED(const device_t *info))
{
    dp_flash_t *dev = (dp_flash_t *) calloc(1, sizeof(dp_flash_t));
    FILE       *fp;

    dev->array = (uint8_t *) malloc(0x20000);
    memcpy(dev->array, rom, 0x20000);
    dev->cmd = DP_READ;

    sprintf(dp_flash_path, "%s.bin", machine_get_nvr_name_ex(machine));
    fp = nvr_fopen(dp_flash_path, "rb");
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
                    dp_read, dp_readw, dp_readl,
                    dp_write, dp_writew, dp_writel,
                    dev->array, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);
    mem_mapping_add(&dev->map[1], 0xfffe0000, 0x20000,
                    dp_read, dp_readw, dp_readl,
                    dp_write, dp_writew, dp_writel,
                    dev->array, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);
    flash_bios_write_gate      = dp_write_gate;
    flash_bios_write_gate_priv = NULL;

    return dev;
}

static void
dp_flash_reset(void *priv)
{
    dp_flash_t *dev = (dp_flash_t *) priv;

    dev->cmd = DP_READ;
}

static void
dp_flash_close(void *priv)
{
    dp_flash_t *dev = (dp_flash_t *) priv;
    FILE       *fp;

    if (flash_bios_write_gate == dp_write_gate)
        flash_bios_write_gate = NULL;

    if (dev->dirty) {
        fp = nvr_fopen(dp_flash_path, "wb");
        if (fp != NULL) {
            fwrite(dev->array, 0x20000, 1, fp);
            fclose(fp);
        }
    }
    free(dev->array);
    free(dev);
}

const device_t dp_flash_device = {
    .name          = "Compaq Deskpro 2000 Flash BIOS (Intel N28F010)",
    .internal_name = "deskpro2000_flash",
    .flags         = DEVICE_SOFTRESET,
    .local         = 0,
    .init          = dp_flash_init,
    .close         = dp_flash_close,
    .reset         = dp_flash_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
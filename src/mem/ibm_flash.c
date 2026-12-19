/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          256-KB-Flash (wahlweise Intel 28F002BC-T, Kennung 89h/7Ch, oder AMD
 *          Am29F002T, Kennung 01h/B0h) mit umschaltbarer
 *          128-KB-Haelfte im ISA-Fenster E0000h-FFFFFh, wie es IBM-SurePath-Boards
 *          (Apricot/Mitsubishi Trent, IBM PC 300GL ...) verwenden. Welche Haelfte
 *          sichtbar ist (1 = obere, Zustand nach Reset), schaltet das BIOS ueber ein
 *          GPIO-Bit; die Maschine ruft dazu ibm_flash_select_upper() auf. Am oberen
 *          Ende des Adressraums (FFFC0000h) ist immer der ganze Chip lesbar. Der Inhalt
 *          wird bei Aenderung beim Beenden in nvr\<maschine>.bin gespeichert.
 *          Rueckentwickelt, nicht an echter Hardware geprueft.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/device.h>
#include <86box/mem.h>
#include <86box/machine.h>
#include <86box/timer.h>
#include <86box/nvr.h>
#include <86box/plat.h>
#include <86box/plat_unused.h>
#include <86box/rom.h>
#include <86box/flash.h>

enum {
    IBM_FLASH_READ   = 0,
    IBM_FLASH_ID     = 1,
    IBM_FLASH_STATUS = 2,
    IBM_FLASH_PGM    = 3,
    IBM_FLASH_ERASE  = 4
};

/* Chiptyp (device->local) */
#define IBM_FLASH_INTEL_28F002BC 0 /* Kennung 89h/7Ch, Intel-Befehlssatz */
#define IBM_FLASH_AMD_29F002T    1 /* Kennung 01h/B0h, JEDEC-Befehlsfolgen (AAh/55h) */

typedef struct ibm_flash_t {
    uint8_t      *array;
    uint8_t       cmd;
    uint8_t       status;
    uint8_t       upper;
    uint8_t       type;
    uint8_t       seq;      /* AMD: Stand der Befehlsfolge */
    uint8_t       erase;    /* AMD: Loeschfolge (80h) begonnen */
    int           dirty;
    mem_mapping_t map[3];
} ibm_flash_t;

static ibm_flash_t *ibm_flash = NULL;
static char           ibm_flash_path[1024];

static uint8_t
ibm_flash_chip_read(ibm_flash_t *dev, uint32_t a)
{
    switch (dev->cmd) {
        case IBM_FLASH_ID:
            if (dev->type == IBM_FLASH_AMD_29F002T)
                return ((a & 3) == 0) ? 0x01 : (((a & 3) == 1) ? 0xb0 : 0x00);
            return (a & 1) ? 0x7c : 0x89;
        case IBM_FLASH_STATUS:
        case IBM_FLASH_PGM:
        case IBM_FLASH_ERASE:
            return dev->status;
        default:
            return dev->array[a & 0x3ffff];
    }
}


/* AMD Am29F002T: Sektoren 64/64/64/32/8/8/16 KB (Boot-Sektor oben). */
static void
ibm_flash_amd_sector(uint32_t a, uint32_t *start, uint32_t *end)
{
    if (a < 0x30000) {
        *start = a & 0x30000;
        *end   = *start + 0x10000;
    } else if (a < 0x38000) {
        *start = 0x30000;
        *end   = 0x38000;
    } else if (a < 0x3a000) {
        *start = 0x38000;
        *end   = 0x3a000;
    } else if (a < 0x3c000) {
        *start = 0x3a000;
        *end   = 0x3c000;
    } else {
        *start = 0x3c000;
        *end   = 0x40000;
    }
}

static void
ibm_flash_amd_write(ibm_flash_t *dev, uint32_t a, uint8_t val)
{
    if (dev->cmd == IBM_FLASH_PGM) {
        dev->array[a] &= val;
        dev->dirty = 1;
        dev->cmd   = IBM_FLASH_READ;
        dev->seq   = 0;
        return;
    }

    if (val == 0xf0) {
        dev->cmd   = IBM_FLASH_READ;
        dev->seq   = 0;
        dev->erase = 0;
        return;
    }

    switch (dev->seq) {
        case 0:
            if (((a & 0x7ff) == 0x555) && (val == 0xaa))
                dev->seq = 1;
            break;
        case 1:
            dev->seq = (((a & 0x7ff) == 0x2aa) && (val == 0x55)) ? 2 : 0;
            break;
        case 2:
            dev->seq = 0;
            if ((a & 0x7ff) != 0x555) {
                if (dev->erase && (val == 0x30)) {
                    uint32_t start;
                    uint32_t end;

                    ibm_flash_amd_sector(a, &start, &end);
                    memset(&dev->array[start], 0xff, end - start);
                    dev->dirty = 1;
                }
                dev->erase = 0;
                break;
            }
            if (dev->erase) {
                if (val == 0x10) {
                    memset(dev->array, 0xff, 0x40000);
                    dev->dirty = 1;
                }
                dev->erase = 0;
                break;
            }
            switch (val) {
                case 0x90:
                    dev->cmd = IBM_FLASH_ID;
                    break;
                case 0xa0:
                    dev->cmd = IBM_FLASH_PGM;
                    break;
                case 0x80:
                    dev->erase = 1;
                    dev->seq   = 0;
                    break;
                default:
                    break;
            }
            break;
        default:
            dev->seq = 0;
            break;
    }
}

static void
ibm_flash_chip_write(ibm_flash_t *dev, uint32_t a, uint8_t val)
{
    a &= 0x3ffff;

    if (dev->type == IBM_FLASH_AMD_29F002T) {
        ibm_flash_amd_write(dev, a, val);
        return;
    }

    if (dev->cmd == IBM_FLASH_PGM) {
        dev->array[a] &= val;
        dev->dirty  = 1;
        dev->status = 0x80;
        dev->cmd    = IBM_FLASH_STATUS;
        return;
    }

    if (dev->cmd == IBM_FLASH_ERASE) {
        if (val == 0xd0) {
            uint32_t start;
            uint32_t end;

            if (a < 0x20000) {
                start = 0x00000;
                end   = 0x20000;
            } else if (a < 0x38000) {
                start = 0x20000;
                end   = 0x38000;
            } else if (a < 0x3a000) {
                start = 0x38000;
                end   = 0x3a000;
            } else if (a < 0x3c000) {
                start = 0x3a000;
                end   = 0x3c000;
            } else {
                start = 0x3c000;
                end   = 0x40000;
            }
            memset(&dev->array[start], 0xff, end - start);
            dev->dirty  = 1;
            dev->status = 0x80;
        } else
            dev->status = 0xb0; /* Befehlsfolge-Fehler */
        dev->cmd = IBM_FLASH_STATUS;
        return;
    }

    switch (val) {
        case 0xff:
            dev->cmd = IBM_FLASH_READ;
            break;
        case 0x90:
            dev->cmd = IBM_FLASH_ID;
            break;
        case 0x70:
            dev->cmd = IBM_FLASH_STATUS;
            break;
        case 0x50:
            dev->status = 0x80;
            break;
        case 0x40:
        case 0x10:
            dev->cmd = IBM_FLASH_PGM;
            break;
        case 0x20:
            dev->cmd = IBM_FLASH_ERASE;
            break;
        default:
            break;
    }
}

/* ISA-Fenster E0000h-FFFFFh: obere oder untere Haelfte, je nach GPIO-Bit. */
static uint8_t
ibm_flash_win_read(uint32_t addr, void *priv)
{
    ibm_flash_t *dev = (ibm_flash_t *) priv;

    return ibm_flash_chip_read(dev, (dev->upper ? 0x20000 : 0x00000) + (addr & 0x1ffff));
}

static uint16_t
ibm_flash_win_readw(uint32_t addr, void *priv)
{
    return ibm_flash_win_read(addr, priv) | (ibm_flash_win_read(addr + 1, priv) << 8);
}

static uint32_t
ibm_flash_win_readl(uint32_t addr, void *priv)
{
    return ibm_flash_win_readw(addr, priv) | (ibm_flash_win_readw(addr + 2, priv) << 16);
}

static void
ibm_flash_win_write(uint32_t addr, uint8_t val, void *priv)
{
    ibm_flash_t *dev = (ibm_flash_t *) priv;

    if (!flash_bios_write_selected(addr))
        return;
    ibm_flash_chip_write(dev, (dev->upper ? 0x20000 : 0x00000) + (addr & 0x1ffff), val);
}

static void
ibm_flash_win_writew(uint32_t addr, uint16_t val, void *priv)
{
    ibm_flash_win_write(addr, val & 0xff, priv);
    ibm_flash_win_write(addr + 1, val >> 8, priv);
}

static void
ibm_flash_win_writel(uint32_t addr, uint32_t val, void *priv)
{
    ibm_flash_win_writew(addr, val & 0xffff, priv);
    ibm_flash_win_writew(addr + 2, val >> 16, priv);
}

/* Oberes Ende des Adressraums (FFFC0000h-FFFFFFFFh): der ganze Chip, nur lesbar. */
static uint8_t
ibm_flash_high_read(uint32_t addr, void *priv)
{
    ibm_flash_t *dev = (ibm_flash_t *) priv;

    return ibm_flash_chip_read(dev, addr & 0x3ffff);
}

static uint16_t
ibm_flash_high_readw(uint32_t addr, void *priv)
{
    return ibm_flash_high_read(addr, priv) | (ibm_flash_high_read(addr + 1, priv) << 8);
}

static uint32_t
ibm_flash_high_readl(uint32_t addr, void *priv)
{
    return ibm_flash_high_readw(addr, priv) | (ibm_flash_high_readw(addr + 2, priv) << 16);
}

static void *
ibm_flash_init(const device_t *info)
{
    ibm_flash_t *dev = (ibm_flash_t *) calloc(1, sizeof(ibm_flash_t));
    FILE          *fp;

    dev->type  = (uint8_t) info->local;
    dev->array = (uint8_t *) malloc(0x40000);
    memcpy(dev->array, rom, 0x40000);
    dev->upper  = 1;
    dev->cmd    = IBM_FLASH_READ;
    dev->status = 0x80;

    sprintf(ibm_flash_path, "%s.bin", machine_get_nvr_name_ex(machine));
    fp = nvr_fopen(ibm_flash_path, "rb");
    if (fp != NULL) {
        uint8_t *tmp = (uint8_t *) malloc(0x40000);
        if (fread(tmp, 0x40000, 1, fp) == 1)
            memcpy(dev->array, tmp, 0x40000);
        free(tmp);
        fclose(fp);
    }

    mem_mapping_disable(&bios_mapping);
    mem_mapping_disable(&bios_high_mapping);

    mem_mapping_add(&dev->map[0], 0x000e0000, 0x20000,
                    ibm_flash_win_read, ibm_flash_win_readw, ibm_flash_win_readl,
                    ibm_flash_win_write, ibm_flash_win_writew, ibm_flash_win_writel,
                    NULL, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);
    mem_mapping_add(&dev->map[1], 0xfffc0000, 0x40000,
                    ibm_flash_high_read, ibm_flash_high_readw, ibm_flash_high_readl,
                    NULL, NULL, NULL,
                    NULL, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);

    ibm_flash = dev;
    return dev;
}

static void
ibm_flash_reset(void *priv)
{
    ibm_flash_t *dev = (ibm_flash_t *) priv;

    dev->cmd    = IBM_FLASH_READ;
    dev->status = 0x80;
    dev->upper  = 1;
    dev->seq    = 0;
    dev->erase  = 0;
}

static void
ibm_flash_close(void *priv)
{
    ibm_flash_t *dev = (ibm_flash_t *) priv;
    FILE          *fp;

    if (dev->dirty) {
        fp = nvr_fopen(ibm_flash_path, "wb");
        if (fp != NULL) {
            fwrite(dev->array, 0x40000, 1, fp);
            fclose(fp);
        }
    }
    ibm_flash = NULL;
    free(dev->array);
    free(dev);
}

const device_t ibm_flash_device = {
    .name          = "IBM-SurePath Flash BIOS (Intel 28F002BC-T, Halbwahl)",
    .internal_name = "ibm_flash",
    .flags         = DEVICE_SOFTRESET,
    .local         = 0,
    .init          = ibm_flash_init,
    .close         = ibm_flash_close,
    .reset         = ibm_flash_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

const device_t ibm_flash_amd_device = {
    .name          = "IBM-SurePath Flash BIOS (AMD Am29F002T, Halbwahl)",
    .internal_name = "ibm_flash_amd",
    .flags         = DEVICE_SOFTRESET,
    .local         = IBM_FLASH_AMD_29F002T,
    .init          = ibm_flash_init,
    .close         = ibm_flash_close,
    .reset         = ibm_flash_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

void
ibm_flash_select_upper(int upper)
{
    if (ibm_flash != NULL)
        ibm_flash->upper = !!upper;
}

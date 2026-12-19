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
#include <86box/spd.h>
#include <86box/video.h>
#include <86box/plat_unused.h>
#include <86box/nvr.h>
#include <86box/plat.h>
#include "cpu.h"
#include <86box/machine.h>

/*
 * Flash-Chip (Intel 28F020, 256 KB). Vier 64-KB-Bloecke:
 *   0 = Video-BIOS (ATI, 55AAh-Kopf), 1 = komprimierte Module (Setup usw.),
 *   2 = E000-Code, 3 = F000-Code mit Reset-Vektor (Boot-Block).
 * Im Fenster E0000h-FFFFFh ist immer nur eine 128-KB-Haelfte sichtbar. Umgeschaltet wird ueber
 * den GPIO des SMC-Super-I/O (Index-Port EAh, Daten-Port EBh), Register 2, Bit 4
 * (rueckentwickelt aus der Routine E000:33FC): 1 = Bloecke 0/1, 0 = Bloecke 2/3 (Zustand nach
 * Reset). Das BIOS schaltet kurz um, um seine komprimierten Module aus Block 1 zu entpacken.
 * Der Chip-Inhalt wird beim Beenden in nvr\valiant.bin gespeichert, falls er beschrieben wurde;
 * sonst kommt er immer aus IMAGEVA.USF. Das Beschreiben (BIOS-Update) ist UNGETESTET.
 */
enum {
    VALIANT_READ   = 0,
    VALIANT_ID     = 1,
    VALIANT_PGMSET = 2,
    VALIANT_VERIFY = 3,
    VALIANT_ERSET  = 4
};

typedef struct valiant_flash_t {
    uint8_t        *array;
    uint8_t        *win;
    uint8_t         cmd;
    uint8_t         bank;   /* GP2 Bit 4: 1 = Bloecke 0/1 sichtbar, 0 = Bloecke 2/3 */
    uint8_t         idx;    /* Indexregister Port EAh */
    int             dirty;
    mem_mapping_t   map[4];
} valiant_flash_t;

static char valiant_flash_path[1024];


static uint32_t
valiant_half(const valiant_flash_t *dev)
{
    return dev->bank ? 0x00000 : 0x20000;
}

/* Sichtbare Haelfte in den festen Fenster-Puffer kopieren (die CPU behaelt so gueltige Zeiger). */
static void
valiant_update_win(valiant_flash_t *dev)
{
    memcpy(dev->win, &dev->array[valiant_half(dev)], 0x20000);
}

/* Fenster E0000h/FFFE0000h (Chipzugriff) */
static uint8_t
valiant_win_read(uint32_t addr, void *priv)
{
    const valiant_flash_t *dev = (valiant_flash_t *) priv;

    if (dev->cmd == VALIANT_ID)
        return (addr & 1) ? 0xbd : 0x89;
    return dev->win[addr & 0x1ffff];
}

static uint16_t
valiant_win_readw(uint32_t addr, void *priv)
{
    return valiant_win_read(addr, priv) | (valiant_win_read(addr + 1, priv) << 8);
}

static uint32_t
valiant_win_readl(uint32_t addr, void *priv)
{
    return valiant_win_readw(addr, priv) | (valiant_win_readw(addr + 2, priv) << 16);
}

static void
valiant_win_write(uint32_t addr, uint8_t val, void *priv)
{
    valiant_flash_t *dev = (valiant_flash_t *) priv;
    uint32_t       a   = valiant_half(dev) + (addr & 0x1ffff);

    /* Schreibschutz wie beim echten Board: nur wenn der PIIX3 (XBCS Bit 2) BIOSCS# freigibt. */
    if (!flash_bios_write_selected(addr))
        return;

    switch (dev->cmd) {
        case VALIANT_PGMSET:
            dev->array[a] &= val;
            if ((a ^ valiant_half(dev)) < 0x20000)
                dev->win[a & 0x1ffff] = dev->array[a];
            dev->dirty = 1;
            dev->cmd   = VALIANT_VERIFY;
            return;
        case VALIANT_ERSET:
            if (val == 0x20) {
                memset(dev->array, 0xff, 0x40000);
                valiant_update_win(dev);
                dev->dirty = 1;
            }
            dev->cmd = VALIANT_VERIFY;
            return;
        default:
            break;
    }

    switch (val) {
        case 0x00:
        case 0xff:
            dev->cmd = VALIANT_READ;
            break;
        case 0x90:
            dev->cmd = VALIANT_ID;
            break;
        case 0x40:
            dev->cmd = VALIANT_PGMSET;
            break;
        case 0x20:
            dev->cmd = VALIANT_ERSET;
            break;
        case 0xa0:
        case 0xc0:
            dev->cmd = VALIANT_VERIFY;
            break;
        default:
            break;
    }
}

static void
valiant_win_writew(uint32_t addr, uint16_t val, void *priv)
{
    valiant_win_write(addr, val & 0xff, priv);
    valiant_win_write(addr + 1, val >> 8, priv);
}

static void
valiant_win_writel(uint32_t addr, uint32_t val, void *priv)
{
    valiant_win_writew(addr, val & 0xffff, priv);
    valiant_win_writew(addr + 2, val >> 16, priv);
}

/* Feste untere Haelfte (FFFC0000h), nur lesbar */
static uint8_t
valiant_low_read(uint32_t addr, void *priv)
{
    const valiant_flash_t *dev = (valiant_flash_t *) priv;

    return dev->array[addr & 0x1ffff];
}

static uint16_t
valiant_low_readw(uint32_t addr, void *priv)
{
    return valiant_low_read(addr, priv) | (valiant_low_read(addr + 1, priv) << 8);
}

static uint32_t
valiant_low_readl(uint32_t addr, void *priv)
{
    return valiant_low_readw(addr, priv) | (valiant_low_readw(addr + 2, priv) << 16);
}

/*
 * Board-Register ueber den GPIO-Port des SMC FDC37C93x (Index EAh, Daten EBh). Register 2,
 * Bit 4 (rueckentwickelt aus E000:33FC) schaltet die Flash-Haelfte im Fenster E0000h-FFFFFh:
 * 1 = Bloecke 0/1, 0 = Bloecke 2/3 (Zustand nach Reset). Der Super-I/O selbst haelt die
 * Registerwerte; hier wird nur mitgelesen.
 */
static void
valiant_ea_out(UNUSED(uint16_t port), uint8_t val, void *priv)
{
    valiant_flash_t *dev = (valiant_flash_t *) priv;

    dev->idx = val;
}

static void
valiant_eb_out(UNUSED(uint16_t port), uint8_t val, void *priv)
{
    valiant_flash_t *dev = (valiant_flash_t *) priv;

    if (dev->idx == 0x02) {
        uint8_t bank = (val >> 4) & 1;
        if (bank != dev->bank) {
            dev->bank = bank;
            valiant_update_win(dev);
        }
    }
}

/*
 * BIOSCS#-Schreibschutz des PIIX3 (PCI-Geraet 8, Register 4Eh = XBCS): nur bei Bit 2 reichen
 * Schreibzugriffe den Chip; die oberen 64 KB immer, die unteren 64 KB (E0000h) mit Bit 6.
 * Der Wert wird ueber die normalen PCI-Ports gelesen (Konfigadresse wird danach zurueckgesetzt).
 */
static int
valiant_write_gate(uint32_t addr, UNUSED(void *priv))
{
    uint32_t old  = inl(0x0cf8);
    uint32_t xbcs;

    outl(0x0cf8, 0x8000404c);
    xbcs = inl(0x0cfc) >> 16;
    outl(0x0cf8, old);

    if (!(xbcs & 0x0004))
        return 0;
    if (((addr >= 0x000f0000) && (addr <= 0x000fffff)) || (addr >= 0xffff0000))
        return 1;
    if ((xbcs & 0x0040) && (((addr >= 0x000e0000) && (addr <= 0x000effff)) || ((addr >= 0xfffe0000) && (addr <= 0xfffeffff))))
        return 1;
    return 0;
}

static void *
valiant_flash_init(UNUSED(const device_t *info))
{
    valiant_flash_t *dev = (valiant_flash_t *) calloc(1, sizeof(valiant_flash_t));
    FILE          *fp;

    dev->array = (uint8_t *) malloc(0x40000);
    memcpy(dev->array, rom, 0x40000);
    dev->bank = 0;
    dev->cmd = VALIANT_READ;
    dev->win = (uint8_t *) malloc(0x20000);

    sprintf(valiant_flash_path, "%s.bin", machine_get_nvr_name_ex(machine));
    fp = nvr_fopen(valiant_flash_path, "rb");
    if (fp != NULL) {
        uint8_t *tmp = (uint8_t *) malloc(0x40000);
        if (fread(tmp, 0x40000, 1, fp) == 1)
            memcpy(dev->array, tmp, 0x40000);
        free(tmp);
        fclose(fp);
    }

    valiant_update_win(dev);

    mem_mapping_disable(&bios_mapping);
    mem_mapping_disable(&bios_high_mapping);

    mem_mapping_add(&dev->map[1], 0x000e0000, 0x20000,
                    valiant_win_read, valiant_win_readw, valiant_win_readl,
                    valiant_win_write, valiant_win_writew, valiant_win_writel,
                    dev->win, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);
    mem_mapping_add(&dev->map[2], 0xfffc0000, 0x20000,
                    valiant_low_read, valiant_low_readw, valiant_low_readl,
                    NULL, NULL, NULL,
                    dev->array, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);
    mem_mapping_add(&dev->map[3], 0xfffe0000, 0x20000,
                    valiant_win_read, valiant_win_readw, valiant_win_readl,
                    valiant_win_write, valiant_win_writew, valiant_win_writel,
                    dev->win, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);
    flash_bios_write_gate      = valiant_write_gate;
    flash_bios_write_gate_priv = NULL;

    io_sethandler(0x00ea, 0x0001, NULL, NULL, NULL, valiant_ea_out, NULL, NULL, dev);
    io_sethandler(0x00eb, 0x0001, NULL, NULL, NULL, valiant_eb_out, NULL, NULL, dev);

    return dev;
}

/* Reset (auch Soft-Reset): der Chip startet wieder im Boot-Block (Port 78h = FFh). */
static void
valiant_flash_reset(void *priv)
{
    valiant_flash_t *dev = (valiant_flash_t *) priv;

    uint32_t old = inl(0x0cf8);

    dev->bank = 0;
    dev->cmd = VALIANT_READ;
    valiant_update_win(dev);

    /*
     * Workaround (geraten): Nach einem Soft-Reset (z. B. "Exit Setup") laeuft das BIOS sonst
     * aus dem alten Shadow-RAM weiter und stuerzt ab. Wie bei einem frischen Start sollen
     * F0000h-FFFFFh wieder aus dem Flash kommen: die PAM-Register des Northbridge (59h-5Fh)
     * werden auf 0 zurueckgesetzt, das BIOS programmiert sie danach selbst neu.
     */
    outl(0x0cf8, 0x80000058);
    outb(0x0cfd, 0x00);
    outb(0x0cfe, 0x00);
    outb(0x0cff, 0x00);
    outl(0x0cf8, 0x8000005c);
    outl(0x0cfc, 0x00000000);
    outl(0x0cf8, old);
}

static void
valiant_flash_close(void *priv)
{
    valiant_flash_t *dev = (valiant_flash_t *) priv;
    FILE          *fp;

    if (flash_bios_write_gate == valiant_write_gate)
        flash_bios_write_gate = NULL;

    if (dev->dirty) {
        fp = nvr_fopen(valiant_flash_path, "wb");
        if (fp != NULL) {
            fwrite(dev->array, 0x40000, 1, fp);
            fclose(fp);
        }
    }
    free(dev->array);
    free(dev->win);
    free(dev);
}

const device_t valiant_flash_device = {
    .name          = "IBM Aptiva 2161/2162 Flash BIOS (Intel 28F020)",
    .internal_name = "valiant_flash",
    .flags         = DEVICE_SOFTRESET,
    .local         = 0,
    .init          = valiant_flash_init,
    .close         = valiant_flash_close,
    .reset         = valiant_flash_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
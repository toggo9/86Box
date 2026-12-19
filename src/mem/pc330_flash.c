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
#include <86box/chipset.h>
#include <86box/hdc.h>
#include <86box/hdc_ide.h>
#include <86box/keyboard.h>
#include <86box/flash.h>
#include <86box/sio.h>
#include <86box/sound.h>
#include <86box/hwm.h>
#include <86box/video.h>
#include <86box/spd.h>
#include "cpu.h"
#include <86box/plat_unused.h>
#include <86box/machine.h>
#include <86box/timer.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/fdc_ext.h>
#include <86box/nvr.h>
#include <86box/scsi_ncr53c8xx.h>
#include <86box/thread.h>
#include <86box/network.h>
#include <86box/pci.h>

/*
 * Flash-Chip (Intel 28F020, 256 KB, Kennung 89h/BDh - diesen Typ kennt das IBM-Update-Programm
 * FLASH2.EXE). Vier 64-KB-Bloecke (0: E000-Code, 1: Haupt-BIOS F000, 2: Zusatzdaten,
 * 3: Boot-Block F000). Port 78h Bit 4 (rueckentwickelt) waehlt, welche 128-KB-Haelfte im Fenster
 * E0000h-FFFFFh sichtbar ist: 1 = obere Haelfte (Bloecke 2/3, Zustand nach Reset),
 * 0 = untere Haelfte (Bloecke 0/1). Der Boot-Block schaltet nach seinen Startschritten auf das
 * Haupt-BIOS um. Der Chip-Inhalt wird beim Beenden in nvr\pc330_6577.bin gespeichert; beim ersten
 * Start kommt er aus IMAGELV.USF. Zum Zuruecksetzen auf das Original diese Datei loeschen.
 */
enum {
    PC330_READ   = 0,
    PC330_ID     = 1,
    PC330_PGMSET = 2,
    PC330_VERIFY = 3,
    PC330_ERSET  = 4
};

typedef struct pc330_flash_t {
    uint8_t        *array;
    uint8_t        *win;
    uint8_t         cmd;
    uint8_t         p78;
    uint8_t         p7d;
    int             dirty;
    mem_mapping_t   map[4];
} pc330_flash_t;

static char pc330_flash_path[1024];

static uint32_t
pc330_half(const pc330_flash_t *dev)
{
    return (dev->p78 & 0x10) ? 0x20000 : 0x00000;
}

/* Sichtbare Haelfte in den festen Fenster-Puffer kopieren (die CPU behaelt so gueltige Zeiger). */
static void
pc330_update_win(pc330_flash_t *dev)
{
    memcpy(dev->win, &dev->array[pc330_half(dev)], 0x20000);
}

/* Fenster E0000h/FFFE0000h (Chipzugriff) */
static uint8_t
pc330_win_read(uint32_t addr, void *priv)
{
    const pc330_flash_t *dev = (pc330_flash_t *) priv;

    if (dev->cmd == PC330_ID)
        return (addr & 1) ? 0xbd : 0x89;
    return dev->win[addr & 0x1ffff];
}

static uint16_t
pc330_win_readw(uint32_t addr, void *priv)
{
    return pc330_win_read(addr, priv) | (pc330_win_read(addr + 1, priv) << 8);
}

static uint32_t
pc330_win_readl(uint32_t addr, void *priv)
{
    return pc330_win_readw(addr, priv) | (pc330_win_readw(addr + 2, priv) << 16);
}

static void
pc330_win_write(uint32_t addr, uint8_t val, void *priv)
{
    pc330_flash_t *dev = (pc330_flash_t *) priv;
    uint32_t       a   = pc330_half(dev) + (addr & 0x1ffff);

    /* Schreibschutz wie beim echten Board: nur wenn der PIIX3 (XBCS Bit 2) BIOSCS# freigibt. */
    if (!flash_bios_write_selected(addr))
        return;

    switch (dev->cmd) {
        case PC330_PGMSET:
            dev->array[a] &= val;
            if ((a ^ pc330_half(dev)) < 0x20000)
                dev->win[a & 0x1ffff] = dev->array[a];
            dev->dirty = 1;
            dev->cmd   = PC330_VERIFY;
            return;
        case PC330_ERSET:
            if (val == 0x20) {
                memset(dev->array, 0xff, 0x40000);
                pc330_update_win(dev);
                dev->dirty = 1;
            }
            dev->cmd = PC330_VERIFY;
            return;
        default:
            break;
    }

    switch (val) {
        case 0x00:
        case 0xff:
            dev->cmd = PC330_READ;
            break;
        case 0x90:
            dev->cmd = PC330_ID;
            break;
        case 0x40:
            dev->cmd = PC330_PGMSET;
            break;
        case 0x20:
            dev->cmd = PC330_ERSET;
            break;
        case 0xa0:
        case 0xc0:
            dev->cmd = PC330_VERIFY;
            break;
        default:
            break;
    }
}

static void
pc330_win_writew(uint32_t addr, uint16_t val, void *priv)
{
    pc330_win_write(addr, val & 0xff, priv);
    pc330_win_write(addr + 1, val >> 8, priv);
}

static void
pc330_win_writel(uint32_t addr, uint32_t val, void *priv)
{
    pc330_win_writew(addr, val & 0xffff, priv);
    pc330_win_writew(addr + 2, val >> 16, priv);
}

/* Feste untere Haelfte (FFFC0000h), nur lesbar */
static uint8_t
pc330_low_read(uint32_t addr, void *priv)
{
    const pc330_flash_t *dev = (pc330_flash_t *) priv;

    return dev->array[addr & 0x1ffff];
}

static uint16_t
pc330_low_readw(uint32_t addr, void *priv)
{
    return pc330_low_read(addr, priv) | (pc330_low_read(addr + 1, priv) << 8);
}

static uint32_t
pc330_low_readl(uint32_t addr, void *priv)
{
    return pc330_low_readw(addr, priv) | (pc330_low_readw(addr + 2, priv) << 16);
}

static void
pc330_io_out(uint16_t port, uint8_t val, void *priv)
{
    pc330_flash_t *dev = (pc330_flash_t *) priv;

    if (port == 0x78) {
        uint8_t old = dev->p78;
        dev->p78    = val;
        if ((old ^ val) & 0x10)
            pc330_update_win(dev);
    } else
        dev->p7d = val;
}

static uint8_t
pc330_io_in(uint16_t port, void *priv)
{
    const pc330_flash_t *dev = (pc330_flash_t *) priv;

    if (port != 0x78)
        return dev->p7d;

    /* Bits 3:0 sind die Takt-/Multiplikator-Straps (Tabelle im BIOS: Bus 50/66/60 MHz,
       Faktor 2,5 / 3 / 2 / 1,5) - gleiche Kodierung wie beim IBM PC 700. */
    uint8_t straps;
    if (cpu_busspeed <= 50000000)
        straps = 0x00;
    else if (cpu_busspeed <= 60000000)
        straps = 0x02;
    else
        straps = 0x01;
    if (cpu_dmulti <= 1.5)
        straps |= 0x0c;
    else if (cpu_dmulti <= 2.0)
        straps |= 0x08;
    else if (cpu_dmulti > 2.5)
        straps |= 0x04;

    return (dev->p78 & 0xf0) | straps;
}

/*
 * BIOSCS#-Schreibschutz des PIIX3 (PCI-Geraet 1, Register 4Eh = XBCS): nur bei Bit 2 reichen
 * Schreibzugriffe den Chip; die oberen 64 KB immer, die unteren 64 KB (E0000h) mit Bit 6.
 * Der Wert wird ueber die normalen PCI-Ports gelesen (Konfigadresse wird danach zurueckgesetzt).
 */
static int
pc330_write_gate(uint32_t addr, UNUSED(void *priv))
{
    uint32_t old  = inl(0x0cf8);
    uint32_t xbcs;

    outl(0x0cf8, 0x8000084c);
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
pc330_flash_init(UNUSED(const device_t *info))
{
    pc330_flash_t *dev = (pc330_flash_t *) calloc(1, sizeof(pc330_flash_t));
    FILE          *fp;

    dev->array = (uint8_t *) malloc(0x40000);
    memcpy(dev->array, rom, 0x40000);
    dev->p78 = 0xff;
    dev->p7d = 0xff;
    dev->cmd = PC330_READ;
    dev->win = (uint8_t *) malloc(0x20000);

    sprintf(pc330_flash_path, "%s.bin", machine_get_nvr_name_ex(machine));
    fp = nvr_fopen(pc330_flash_path, "rb");
    if (fp != NULL) {
        uint8_t *tmp = (uint8_t *) malloc(0x40000);
        if (fread(tmp, 0x40000, 1, fp) == 1)
            memcpy(dev->array, tmp, 0x40000);
        free(tmp);
        fclose(fp);
    }

    pc330_update_win(dev);

    mem_mapping_disable(&bios_mapping);
    mem_mapping_disable(&bios_high_mapping);

    mem_mapping_add(&dev->map[1], 0x000e0000, 0x20000,
                    pc330_win_read, pc330_win_readw, pc330_win_readl,
                    pc330_win_write, pc330_win_writew, pc330_win_writel,
                    dev->win, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);
    mem_mapping_add(&dev->map[2], 0xfffc0000, 0x20000,
                    pc330_low_read, pc330_low_readw, pc330_low_readl,
                    NULL, NULL, NULL,
                    dev->array, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);
    mem_mapping_add(&dev->map[3], 0xfffe0000, 0x20000,
                    pc330_win_read, pc330_win_readw, pc330_win_readl,
                    pc330_win_write, pc330_win_writew, pc330_win_writel,
                    dev->win, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);
    flash_bios_write_gate      = pc330_write_gate;
    flash_bios_write_gate_priv = NULL;

    io_sethandler(0x0078, 0x0001, pc330_io_in, NULL, NULL, pc330_io_out, NULL, NULL, dev);
    io_sethandler(0x007d, 0x0001, pc330_io_in, NULL, NULL, pc330_io_out, NULL, NULL, dev);

    return dev;
}

/* Reset (auch Soft-Reset): der Chip startet wieder im Boot-Block (Port 78h = FFh). */
static void
pc330_flash_reset(void *priv)
{
    pc330_flash_t *dev = (pc330_flash_t *) priv;

    uint32_t old = inl(0x0cf8);

    dev->p78 = 0xff;
    dev->cmd = PC330_READ;
    pc330_update_win(dev);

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
pc330_flash_close(void *priv)
{
    pc330_flash_t *dev = (pc330_flash_t *) priv;
    FILE          *fp;

    if (flash_bios_write_gate == pc330_write_gate)
        flash_bios_write_gate = NULL;

    if (dev->dirty) {
        fp = nvr_fopen(pc330_flash_path, "wb");
        if (fp != NULL) {
            fwrite(dev->array, 0x40000, 1, fp);
            fclose(fp);
        }
    }
    free(dev->array);
    free(dev->win);
    free(dev);
}

const device_t pc330_flash_device = {
    .name          = "IBM PC 330 Flash BIOS (Intel 28F020)",
    .internal_name = "pc330_6577_flash",
    .flags         = DEVICE_SOFTRESET,
    .local         = 0,
    .init          = pc330_flash_init,
    .close         = pc330_flash_close,
    .reset         = pc330_flash_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
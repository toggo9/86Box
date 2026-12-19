/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Boardregister der HP Vectra VE 5 Series 3 (D4051).
 *
 *          1) ROM-Fenster: Das 256-KB-BIOS
 *          besteht aus zwei 128-KB-Haelften. Normalerweise zeigt der 4-GB-Alias
 *          FFFE0000h-FFFFFFFFh die obere Haelfte (E0000h-FFFFFh). Ueber ein
 *          Boardregister (Index-Port 496h, Daten-Port 497h, Register 12h,
 *          Bit 6 bzw. Bit 7) schaltet das BIOS beim Modul-Scan zeitweise die
 *          untere Haelfte (C0000h-DFFFFh) in dieses Fenster. Die Funktion der
 *          Bits ist aus dem BIOS-Ablauf erschlossen, nicht aus Unterlagen.
 *
 *          2) Serielles EEPROM (93C66, 256 x 16 Bit): Das BIOS sichert dort
 *          die CMOS-Einstellungen. Chip-Select ist Register 02h, Bit 1 der
 *          Boardregister; Takt (SK), Dateneingang (DI) und Datenausgang (DO)
 *          laufen ueber die GPIO-Pins des PC87307 (Port 104h Bit 0 = SK,
 *          Port 100h Bit 7 = DI, Port 104h Bit 1 = DO). Auch das ist aus dem
 *          BIOS-Code erschlossen.
 */
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/device.h>
#include <86box/io.h>
#include <86box/mem.h>
#include <86box/rom.h>
#include <86box/plat_unused.h>
#include <86box/hp_vecboard.h>
#include <86box/nmc93cxx.h>

/* Ausgangsinhalt des EEPROMs (nur beim ersten Start, solange noch keine
   Datei vectrave5s3_93c66.nvr existiert): gueltige Produktkennung (Wort C8h =
   "Series 3"), gueltige Seriennummer samt Pruefsumme (Woerter 80h..85h) und
   ein stimmiges Abbild der BIOS-Standardeinstellungen (CMOS 10h..7Fh). */
static const uint16_t hp_vecboard_eeprom_default[256] = {
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x4440, 0x0000, 0x8003, 0x0002, 0x000c, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x4444, 0x00b8, 0x5502,
    0x0c00, 0xc819, 0x0082, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0a20, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0484,
    0xc022, 0x4000, 0x0444, 0x0c48, 0x1d95, 0x0000, 0x3200, 0x0000,
    0x0000, 0xc062, 0x00b8, 0x89e0, 0x0050, 0x3f82, 0xec3c, 0x0907,
    0x0100, 0x8900, 0x000b, 0x0010, 0x1570, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x3638, 0x4f42, 0x3058, 0x3030, 0x3130, 0x0048, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0003,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x4141, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
};

#define HP_VECBOARD_REG   0x12
#define HP_VECBOARD_BITS  0xc0

typedef struct hp_vecboard_t {
    mem_mapping_t mapping;
    uint8_t       index;
    uint8_t       regs[256];
    uint8_t       di;
    uint8_t       sk;
    nmc93cxx_eeprom_t *eeprom;
} hp_vecboard_t;

static hp_vecboard_t *hp_vecboard;

static void
hp_vecboard_eeprom(hp_vecboard_t *dev)
{
    nmc93cxx_eeprom_write(dev->eeprom, !!(dev->regs[0x02] & 0x02), !!dev->sk, !!dev->di);
}

/* GPIO-Bruecke des PC87307: Schreiben = (Daten1 & Richtung1) << 8 | (Daten0 & Richtung0). */
uint32_t
hp_vecboard_gpio(uint8_t write, uint32_t val)
{
    hp_vecboard_t *dev = hp_vecboard;

    if (dev == NULL)
        return 0xffffffff;

    if (write) {
        dev->di = !!(val & 0x0080);
        dev->sk = !!(val & 0x0100);
        hp_vecboard_eeprom(dev);
    }

    return 0xfd7f | (nmc93cxx_eeprom_read(dev->eeprom) ? 0x0200 : 0x0000);
}

static uint8_t
hp_vecboard_read(uint32_t addr, UNUSED(void *priv))
{
    return rom[addr & 0x1ffff];
}

static uint16_t
hp_vecboard_readw(uint32_t addr, void *priv)
{
    return hp_vecboard_read(addr, priv) | (hp_vecboard_read(addr + 1, priv) << 8);
}

static uint32_t
hp_vecboard_readl(uint32_t addr, void *priv)
{
    return hp_vecboard_readw(addr, priv) | ((uint32_t) hp_vecboard_readw(addr + 2, priv) << 16);
}

static void
hp_vecboard_update(hp_vecboard_t *dev)
{
    if (dev->regs[HP_VECBOARD_REG] & HP_VECBOARD_BITS)
        mem_mapping_enable(&dev->mapping);
    else
        mem_mapping_disable(&dev->mapping);
}

static void
hp_vecboard_out(uint16_t port, uint8_t val, void *priv)
{
    hp_vecboard_t *dev = (hp_vecboard_t *) priv;

    if (port == 0x496)
        dev->index = val;
    else {
        dev->regs[dev->index] = val;
        if (dev->index == HP_VECBOARD_REG)
            hp_vecboard_update(dev);
        if (dev->index == 0x02)
            hp_vecboard_eeprom(dev);
    }
}

static uint8_t
hp_vecboard_in(uint16_t port, void *priv)
{
    hp_vecboard_t *dev = (hp_vecboard_t *) priv;

    if (port == 0x496)
        return dev->index;

    /* Register 10h ist das SMI-Quellregister: Bit 2 = SMI vom Chipsatz. Der
       SMI-Handler des BIOS wertet es aus, bevor er das Kommando bearbeitet. */
    if (dev->index == 0x10)
        return dev->regs[0x10] | ((sis_5511_smi_status() & 0x01) ? 0x04 : 0x00);

    /* Register 14h liest das BIOS als Statuswert (Bits 2:0 muessen 1..4 sein). */
    if (dev->index == 0x14)
        return 0x02;

    return dev->regs[dev->index];
}

static void *
hp_vecboard_init(UNUSED(const device_t *info))
{
    hp_vecboard_t *dev = (hp_vecboard_t *) calloc(1, sizeof(hp_vecboard_t));

    mem_mapping_add(&dev->mapping, 0xfffe0000, 0x20000,
                    hp_vecboard_read, hp_vecboard_readw, hp_vecboard_readl,
                    NULL, NULL, NULL, NULL,
                    MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS, dev);
    mem_set_mem_state_both(0xfffe0000, 0x20000, MEM_READ_ROMCS | MEM_WRITE_ROMCS);

    nmc93cxx_eeprom_params_t params = {
        .type            = NMC_93C66_x16_256,
        .filename        = "vectrave5s3_93c66.nvr",
        .default_content = hp_vecboard_eeprom_default
    };

    mem_mapping_disable(&dev->mapping);

    dev->eeprom = device_add_params(&nmc93cxx_device, &params);
    hp_vecboard  = dev;

    io_sethandler(0x0496, 0x0002, hp_vecboard_in, NULL, NULL, hp_vecboard_out, NULL, NULL, dev);

    return dev;
}

static void
hp_vecboard_close(void *priv)
{
    hp_vecboard = NULL;
    free(priv);
}

const device_t hp_vecboard_device = {
    .name          = "HP Vectra BIOS-ROM-Fenster",
    .internal_name = "hp_vecboard",
    .flags         = 0,
    .local         = 0,
    .init          = hp_vecboard_init,
    .close         = hp_vecboard_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

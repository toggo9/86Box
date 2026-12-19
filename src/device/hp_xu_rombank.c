/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          ROM-Bankumschaltung des HP Vectra XU 5/xxx (BIOS GS.05.03).
 *
 *          Der BIOS-Baustein ist in 64-KB-Seiten aufgeteilt (die Datei SG0503US.BIN
 *          enthaelt nach 16 Byte Kopf die Seiten 0 bis 5). Seite 3 ist die
 *          "normale" Seite mit dem Reset-Vektor (F000h-Segment und FFFF0000h).
 *          Die uebrigen Seiten (Video-BIOS, Module, Setup-Programme) blendet das
 *          BIOS ueber Port 898h/899h in das oberste 64-KB-Fenster
 *          (FFFF0000h-FFFFFFFFh) ein und kopiert sie per INT 15h/87h ins RAM:
 *
 *            Port 899h Bit 1 = 1 : Bankumschaltung aktiv (BIOS schreibt 22h)
 *            Port 899h Bit 1 = 0 : normale Seite 3 (BIOS schreibt 20h)
 *            Port 898h Bits 0-2  : gewaehlte Bank; Seite = Bank xor 3
 *                                  (3,2,1 -> Seite 0,1,2; 4,5,6,7 -> Seite 7,6,5,4)
 *
 *          Der Bereich F0000h-FFFFFh bleibt unveraendert (Seite 3), weil das BIOS
 *          waehrenddessen aus ihm heraus laeuft.
 *
 *          Dasselbe Registerfeld (wie beim VE 5, dort ab Port 98h) enthaelt die
 *          Hilfen fuer den Tastaturcontroller und eine Verzoegerung:
 *            Port 898h Bit 6 : Tastaturcontroller nimmt sein Programm (2 KB) ueber Port 60h
 *                              entgegen und gibt es beim Lesen wieder heraus (Pruefung)
 *            Port 898h Bit 7 : Controller starten (Voreinstellung 1 = laeuft)
 *            Port 89Ah Bit 2 : "Controller gestartet" (BIOS loescht es per Schreibzugriff)
 *            Port 89Ch-89Fh  : Zaehlerbaustein 8254; Zaehler 0 dient dem BIOS als Verzoegerung,
 *                              Port 89Ah Bit 1 zeigt seinen Ausgang. Der Takt ist GERATEN
 *                              (14,318 MHz = 12 x der PC-Zaehlertakt): Mit 1,19 MHz dauern die
 *                              Verzoegerungen (z. B. Disketten-Motoranlauf) 12x zu lang.
 *            Port 89Bh       : serielles EEPROM 93C66 (Bit 7 = CS, Bit 2 = SK, Bit 4 = DI/DO),
 *                              Bit 0 liefert bei CS = 0 einen Strap (Busfrequenz), siehe unten
 *
 *          Die Taktangabe der Anzeige (60/75/80/90/100/120/133 MHz) bildet das BIOS aus
 *          drei Straps: Port 898h Bits 4:3 und Port 89Bh Bit 0 (Tabelle bei F000:AE00h).
 *          Das Gerät liefert diese Straps passend zum eingestellten Prozessortakt.
 *
 *          Optionsrom-Bereich E8000h-EBFFFh (AMD-SCSI-BIOS im Abbild): Das ROM sichert bei seinem
 *          Start Stack und Groesse in sich selbst und braucht dafuer beschreibbaren Speicher.
 *          Das BIOS schuetzt den Shadow-Bereich aber vorher (PAM = nur lesen); schreibt das ROM,
 *          wuerde sein Stack-Zeiger verloren gehen und der Start abstuerzen. Schreibzugriffe
 *          dieses Bereichs werden daher in den Arbeitsspeicher durchgereicht (GERATEN).
 *
 *          Rueckentwickelt aus dem BIOS (Tabelle bei F000:2580h und die
 *          Umschaltroutinen bei F000:25ECh-26A8h), nicht an echter Hardware geprueft.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include "cpu.h"
#include <86box/device.h>
#include <86box/io.h>
#include <86box/mem.h>
#include <86box/rom.h>
#include <86box/plat_unused.h>
#include <86box/chipset.h>
#include <86box/timer.h>
#include <86box/pit.h>
#include <86box/keyboard.h>
#include <86box/nmc93cxx.h>
#include <86box/flash.h>

#define XU_ROM_FILE   "roms/machines/vectraxu5/SG0503US.BIN"
#define XU_ROM_OFFSET 0x10
#define XU_PAGES      8

typedef struct hp_xu_rombank_t {
    uint8_t       reg898;
    uint8_t       reg899;
    uint8_t       reg89a;
    uint8_t       reg89b;
    pit_t        *pit;
    nmc93cxx_eeprom_t *eeprom;
    uint8_t       kbc_started;
    uint8_t       kbc_load_buf[2048];
    uint16_t      kbc_load_wr;
    uint16_t      kbc_load_rd;
    uint8_t       pages[XU_PAGES][0x10000];
    mem_mapping_t mapping;
    mem_mapping_t opt_mapping;
} hp_xu_rombank_t;

/* Strap-Kombinationen (Bit 0 von 89Bh, Bits 4:3 von 898h) je Taktangabe, aus der Tabelle des BIOS. */
static void
hp_xu_rombank_straps(uint8_t *f, uint8_t *b43)
{
    static const struct {
        int     mhz;
        uint8_t f;
        uint8_t b43;
    } tab[] = {
        {  60, 0, 3 },
        {  75, 0, 0 },
        {  80, 1, 3 },
        {  90, 0, 2 },
        { 100, 1, 0 },
        { 120, 1, 2 },
        { 133, 1, 1 }
    };
    int      mhz  = (int) ((cpu_busspeed * cpu_dmulti) / 1000000.0 + 0.5);
    int      best = 0;
    int      diff = 100000;

    for (int i = 0; i < 7; i++) {
        int d = abs(tab[i].mhz - mhz);
        if (d < diff) {
            diff = d;
            best = i;
        }
    }
    *f   = tab[best].f;
    *b43 = tab[best].b43;
}

static int
hp_xu_rombank_page(const hp_xu_rombank_t *dev)
{
    if (!(dev->reg899 & 0x02))
        return 3;

    return (dev->reg898 & 7) ^ 3;
}

/* Optionsrom-Bereich E8000h-EBFFFh (AMD-SCSI-BIOS): Das ROM sichert beim Start Stack und Groesse in
   sich selbst. Lesen kommt aus dem Flash-Abbild, Schreibzugriffe auf den schreibgeschuetzten
   Shadow-Speicher werden in den Arbeitsspeicher durchgereicht. */
static uint8_t
hp_xu_rombank_opt_read(uint32_t addr, void *priv)
{
    const hp_xu_rombank_t *dev = (const hp_xu_rombank_t *) priv;

    return dev->pages[2][addr & 0xffff];
}

static uint16_t
hp_xu_rombank_opt_readw(uint32_t addr, void *priv)
{
    return hp_xu_rombank_opt_read(addr, priv) | (hp_xu_rombank_opt_read(addr + 1, priv) << 8);
}

static uint32_t
hp_xu_rombank_opt_readl(uint32_t addr, void *priv)
{
    return hp_xu_rombank_opt_readw(addr, priv) | ((uint32_t) hp_xu_rombank_opt_readw(addr + 2, priv) << 16);
}

static void
hp_xu_rombank_opt_write(uint32_t addr, uint8_t val, UNUSED(void *priv))
{
    if (addr < ((uint32_t) mem_size << 10))
        ram[addr] = val;
}

static void
hp_xu_rombank_opt_writew(uint32_t addr, uint16_t val, void *priv)
{
    hp_xu_rombank_opt_write(addr, val & 0xff, priv);
    hp_xu_rombank_opt_write(addr + 1, val >> 8, priv);
}

static void
hp_xu_rombank_opt_writel(uint32_t addr, uint32_t val, void *priv)
{
    hp_xu_rombank_opt_writew(addr, val & 0xffff, priv);
    hp_xu_rombank_opt_writew(addr + 2, val >> 16, priv);
}

static uint8_t
hp_xu_rombank_read(uint32_t addr, void *priv)
{
    const hp_xu_rombank_t *dev = (hp_xu_rombank_t *) priv;

    return dev->pages[hp_xu_rombank_page(dev)][addr & 0xffff];
}

static uint16_t
hp_xu_rombank_readw(uint32_t addr, void *priv)
{
    return hp_xu_rombank_read(addr, priv) | (hp_xu_rombank_read(addr + 1, priv) << 8);
}

static uint32_t
hp_xu_rombank_readl(uint32_t addr, void *priv)
{
    return hp_xu_rombank_readw(addr, priv) | ((uint32_t) hp_xu_rombank_readw(addr + 2, priv) << 16);
}

static void
hp_xu_rombank_out(uint16_t port, uint8_t val, void *priv)
{
    hp_xu_rombank_t *dev = (hp_xu_rombank_t *) priv;

    switch (port) {
        case 0x898:
            /* Bit 6 0->1: Tastaturcontroller-Programm wird neu uebertragen. */
            if ((val & 0x40) && !(dev->reg898 & 0x40)) {
                dev->kbc_load_wr = 0;
                dev->kbc_load_rd = 0;
            }
            /* Bit 7 0->1: Controller gestartet. */
            if ((val & 0x80) && !(dev->reg898 & 0x80))
                dev->kbc_started = 1;
            dev->reg898 = val;
            break;
        case 0x899:
            dev->reg899 = val;
            break;
        case 0x89a:
            dev->reg89a = val;
            if (!(val & 0x04))
                dev->kbc_started = 0;
            break;
        case 0x89b:
            dev->reg89b = val;
            /* Bit 7 = CS, Bit 2 = SK, Bit 4 = DI des seriellen EEPROMs. */
            nmc93cxx_eeprom_write(dev->eeprom, !!(val & 0x80), !!(val & 0x04), !!(val & 0x10));
            break;
        default:
            break;
    }
}

static uint8_t
hp_xu_rombank_in(uint16_t port, void *priv)
{
    const hp_xu_rombank_t *dev = (hp_xu_rombank_t *) priv;

    switch (port) {
        case 0x898: {
            uint8_t f, b43;
            hp_xu_rombank_straps(&f, &b43);
            return (dev->reg898 & ~0x18) | (uint8_t) (b43 << 3);
        }
        case 0x899:
            return dev->reg899;
        case 0x89a:
            return (dev->reg89a & ~0x06) | (pit_classic_intf.get_outlevel(dev->pit, 0) ? 0x02 : 0x00) | (dev->kbc_started ? 0x04 : 0x00);
        case 0x89b: {
            uint8_t f, b43;
            hp_xu_rombank_straps(&f, &b43);
            /* Bit 4 = DO des EEPROMs; Bit 2 liest 1 (Schalter "Konfiguration loeschen" nicht gesetzt);
               Bit 0 ist bei gesperrtem EEPROM (CS = 0) der Busfrequenz-Strap. */
            return (uint8_t) ((dev->reg89b & ~0x15) | 0x04 | (nmc93cxx_eeprom_read(dev->eeprom) ? 0x10 : 0x00)
                              | ((dev->reg89b & 0x80) ? (dev->reg89b & 0x01) : f));
        }
        default:
            return 0xff;
    }
}

/* Waehrend des Ladens (Port 898h Bit 6) landen Schreibzugriffe auf Port 60h im Controller-Programm
   statt als Befehle bei der Tastatur; beim Zuruecklesen kommen dieselben Bytes zurueck. */
static int
hp_xu_rombank_kbc_hook(void *priv, int is_write, uint8_t *val)
{
    hp_xu_rombank_t *dev = (hp_xu_rombank_t *) priv;

    if (!(dev->reg898 & 0x40))
        return 0;

    if (is_write)
        dev->kbc_load_buf[(dev->kbc_load_wr++) & 0x7ff] = *val;
    else
        *val = dev->kbc_load_buf[(dev->kbc_load_rd++) & 0x7ff];

    return 1;
}

void
hp_xu_rombank_attach_kbc(void *kbc)
{
    kbc_at_set_data_hook(kbc, hp_xu_rombank_kbc_hook, device_get_priv(&hp_xu_rombank_device));
}

static void
hp_xu_rombank_reset(void *priv)
{
    hp_xu_rombank_t *dev = (hp_xu_rombank_t *) priv;

    dev->reg898      = 0x80;
    dev->reg899      = 0x20;
    dev->reg89a      = 0x00;
    dev->reg89b      = 0x00;
    dev->kbc_started = 0;
    if (dev->eeprom)
        nmc93cxx_eeprom_write(dev->eeprom, false, false, false);
}

static void *
hp_xu_rombank_init(UNUSED(const device_t *info))
{
    hp_xu_rombank_t *dev = (hp_xu_rombank_t *) calloc(1, sizeof(hp_xu_rombank_t));
    FILE            *fp;

    memset(dev->pages, 0xff, sizeof(dev->pages));

    fp = rom_fopen(XU_ROM_FILE, "rb");
    if (fp != NULL) {
        if (fseek(fp, XU_ROM_OFFSET, SEEK_SET) == 0)
            (void) !fread(dev->pages, 1, sizeof(dev->pages), fp);
        fclose(fp);
    }

    /* Serielles EEPROM (93C66, 16 Bit); das BIOS legt Setup-Daten und Seriennummer dort ab. */
    {
        nmc93cxx_eeprom_params_t params = {
            .type            = NMC_93C66_x16_256,
            .filename        = "hp_xu5_93c66.nvr",
            .default_content = NULL
        };
        dev->eeprom = device_add_params(&nmc93cxx_device, &params);
    }

    /* Zaehlerbaustein 8254 bei 89Ch-89Fh (Zaehler 0 = Verzoegerung des BIOS). */
    dev->pit = device_add(&i8254_ext_io_device);
    pit_handler(1, 0x089c, 4, dev->pit);
    pit_set_pit_const(dev->pit, PITCONST / 12);
    for (int i = 0; i < 3; i++)
        pit_ctr_set_gate(dev->pit, i, 1);

    hp_xu_rombank_reset(dev);

    io_sethandler(0x0898, 0x0004, hp_xu_rombank_in, NULL, NULL, hp_xu_rombank_out, NULL, NULL, dev);

    /* Muss nach dem BIOS-Abbild angelegt werden, damit es dessen Spiegel im obersten Fenster ueberdeckt. */
    mem_mapping_add(&dev->mapping, 0xffff0000, 0x10000,
                    hp_xu_rombank_read, hp_xu_rombank_readw, hp_xu_rombank_readl,
                    NULL, NULL, NULL, NULL, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);

    mem_mapping_add(&dev->opt_mapping, 0xe8000, 0x4000,
                    hp_xu_rombank_opt_read, hp_xu_rombank_opt_readw, hp_xu_rombank_opt_readl,
                    hp_xu_rombank_opt_write, hp_xu_rombank_opt_writew, hp_xu_rombank_opt_writel,
                    NULL, MEM_MAPPING_EXTERNAL, dev);

    return dev;
}

static void
hp_xu_rombank_speed_changed(void *priv)
{
    hp_xu_rombank_t *dev = (hp_xu_rombank_t *) priv;

    pit_set_pit_const(dev->pit, PITCONST / 12);
}

static void
hp_xu_rombank_close(void *priv)
{
    free(priv);
}

const device_t hp_xu_rombank_device = {
    .name          = "HP Vectra XU ROM Bank Switch",
    .internal_name = "hp_xu_rombank",
    .flags         = 0,
    .local         = 0,
    .init          = hp_xu_rombank_init,
    .close         = hp_xu_rombank_close,
    .reset         = hp_xu_rombank_reset,
    .available     = NULL,
    .speed_changed = hp_xu_rombank_speed_changed,
    .force_redraw  = NULL,
    .config        = NULL
};

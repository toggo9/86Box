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
#include <86box/timer.h>
#include <86box/nvr.h>
#include <86box/plat.h>
#include <86box/i2c.h>
#include <86box/machine.h>
#include "cpu.h"

/*
 * IBM PC 300GL (Typ 6272/6282/6284), BIOS "IBM PC Co. BIOS" (Quadtel-Kern), 256-KB-Flash.
 *
 * Das Abbild enthaelt zwei Hauptteile: unten (Offset 0) den vollstaendigen Boot-Block samt
 * komprimiertem Kern, oben (Offset 20000h) die Update-/Recovery-Variante, deren Kennwort bei
 * F000:0DD0 = 0004h ist ("Update unvollstaendig" - der Boot-Block haelt dann mit POST 81 an).
 * Beide Boot-Blocks sind bis F000:0DCFh identisch. Im ISA-Fenster E0000h-FFFFFh ist wahlweise
 * die obere oder die untere 128-KB-Haelfte sichtbar; das BIOS schaltet gleich zu Beginn ueber
 * GPIO-Port 78h Bit 4 des PC87307 um (1 = obere Haelfte, Zustand nach Reset; 0 = untere).
 * Das ist rueckentwickelt (aus dem Ablauf des Boot-Blocks), nicht an echter Hardware geprueft.
 * Der Flash-Chip selbst (Typ, Kennung) ist nicht bekannt: Es wird ein 28F002-kompatibler
 * Baustein angenommen (Kennung 89h/7Ch, Befehle 90h/70h/50h/40h/20h/D0h/FFh). Der Inhalt wird
 * bei Aenderung beim Beenden in nvr\pc300gl_vx.bin gespeichert.
 */
/*
 * Das BIOS liest die SPD-EEPROMs der Speichermodule ueber zwei Leitungen des GPIO-Ports 7Ch
 * des PC87307 aus (Bit 0 = SDA, Bit 1 = SCL; Richtung ueber Port 7Dh, 1 = Ausgang). Erkennbar
 * ist das an der Bytefolge A1h (Adresse 50h, Lesen). Ohne Antwort sieht es keinen Speicher
 * und meldet POST 88. Hier haengen bis zu drei SDRAM-Module auf 50h bis 52h, deren SPD aus
 * der eingestellten Speichergroesse erzeugt wird (rueckentwickelt/geraten: Anzahl der
 * Steckplaetze, Aufteilung und SPD-Inhalt sind nicht aus dem Original bekannt).
 */
#define PC300GL_SLOTS 3

typedef struct pc300gl_i2c_t {
    void   *i2c;
    void   *eeprom[PC300GL_SLOTS];
    uint8_t data_7c;
    uint8_t dir_7d;
    uint8_t spd[PC300GL_SLOTS][256];
} pc300gl_i2c_t;

static pc300gl_i2c_t *pc300gl_i2c_dev = NULL;

static void
pc300gl_spd_build(uint8_t *spd, uint32_t size_mb)
{
    uint32_t log2mb = 0;
    uint8_t  sum    = 0;

    while ((1u << (log2mb + 1)) <= size_mb)
        log2mb++;

    memset(spd, 0, 256);
    spd[0]  = 128;
    spd[1]  = 8;
    spd[2]  = 4;                       /* SDRAM */
    spd[3]  = (uint8_t) (log2mb + 7);   /* Zeilenadressen: Groesse = 2^(Zeilen+9+1+3) Byte */
    spd[4]  = 9;                       /* Spaltenadressen */
    spd[5]  = 1;                       /* Modulbaenke */
    spd[6]  = 64;                      /* Datenbreite */
    spd[8]  = 1;                       /* LVTTL */
    spd[9]  = 0xa0;                    /* 10 ns */
    spd[10] = 0x60;
    spd[12] = 0x82;
    spd[13] = 8;
    spd[15] = 1;
    spd[16] = 0x8f;
    spd[17] = 2;                       /* Banken im Baustein */
    spd[18] = 0x06;                    /* CAS-Latenz 2 und 3 */
    spd[19] = 0x01;
    spd[20] = 0x01;
    spd[22] = 0x0e;
    spd[23] = 0xa0;
    spd[24] = 0x60;
    spd[31] = (uint8_t) (1u << ((log2mb > 2) ? (log2mb - 2) : 0));
    spd[62] = 0x12;
    for (int i = 0; i < 63; i++)
        sum += spd[i];
    spd[63] = sum;
}

static void
pc300gl_i2c_update(pc300gl_i2c_t *dev)
{
    /* Open-Drain: Der PC87307 zieht eine Leitung nur bei Ausgang UND Datenbit 0 nach unten. */
    uint8_t sda = !(dev->dir_7d & 0x01) || (dev->data_7c & 0x01);
    uint8_t scl = !(dev->dir_7d & 0x02) || (dev->data_7c & 0x02);

    i2c_gpio_set(dev->i2c, scl, sda);
}

static void
pc300gl_i2c_write(uint16_t port, uint8_t val, void *priv)
{
    pc300gl_i2c_t *dev = (pc300gl_i2c_t *) priv;

    if (port & 1)
        dev->dir_7d = val;
    else
        dev->data_7c = val;
    pc300gl_i2c_update(dev);
}

/* Pegel der Eingangs-Pins; der PC87307 fragt das fuer die Bits ab, die kein Ausgang sind. */
uint32_t
machine_at_pc300gl_vx_gpio_handler(uint8_t write, uint32_t val)
{
    uint32_t ret = 0;

    if (write)
        ibm_flash_select_upper(!!(val & 0x10));

    if (!write) {
        /* Jumper fuer den Bustakt an GPIO 78h Bit 1:0: 00 = 50 MHz, 10 = 60 MHz, 01 = 66 MHz. */
        if (cpu_busspeed >= 63000000)
            ret |= 0x01;
        else if (cpu_busspeed >= 55000000)
            ret |= 0x02;

        /* Jumper fuer den Multiplikator an Bit 3:2: 00 = 2,5 / 01 = 3 / 10 = 2 / 11 = 1,5.
           Das BIOS zeigt als "Processor Speed" Bustakt mal Multiplikator aus diesen Jumpern an
           (es misst nicht). */
        if (cpu_dmulti >= 2.9)
            ret |= 0x04;
        else if (cpu_dmulti >= 2.4)
            ret |= 0x00;
        else if (cpu_dmulti >= 1.9)
            ret |= 0x08;
        else
            ret |= 0x0c;
    }

    if (!write && (pc300gl_i2c_dev != NULL)) {
        if (i2c_gpio_get_sda(pc300gl_i2c_dev->i2c))
            ret |= 0x0100;
        if (i2c_gpio_get_scl(pc300gl_i2c_dev->i2c))
            ret |= 0x0200;
    }

    return ret;
}

static void *
pc300gl_i2c_init(UNUSED(const device_t *info))
{
    pc300gl_i2c_t *dev = (pc300gl_i2c_t *) calloc(1, sizeof(pc300gl_i2c_t));
    uint32_t       left = mem_size >> 10;

    dev->data_7c = 0xff;
    dev->dir_7d  = 0x00;
    dev->i2c     = i2c_gpio_init("pc300gl_vx_i2c");

    /* Speicher gierig auf Module (Zweierpotenzen, je 128 MB hoechstens) verteilen. */
    for (int i = 0; (i < PC300GL_SLOTS) && (left != 0); i++) {
        uint32_t mod = 128;

        while (mod > left)
            mod >>= 1;
        pc300gl_spd_build(dev->spd[i], mod);
        dev->eeprom[i] = i2c_eeprom_init(i2c_gpio_get_bus(dev->i2c), 0x50 + i, dev->spd[i], sizeof(dev->spd[i]), 0);
        left -= mod;
    }

    io_sethandler(0x007c, 0x0002, NULL, NULL, NULL, pc300gl_i2c_write, NULL, NULL, dev);
    pc300gl_i2c_dev = dev;

    return dev;
}

static void
pc300gl_i2c_close(void *priv)
{
    pc300gl_i2c_t *dev = (pc300gl_i2c_t *) priv;

    pc300gl_i2c_dev = NULL;
    for (int i = 0; i < PC300GL_SLOTS; i++)
        if (dev->eeprom[i] != NULL)
            i2c_eeprom_close(dev->eeprom[i]);
    i2c_gpio_close(dev->i2c);
    free(dev);
}

const device_t pc300gl_i2c_device = {
    .name          = "IBM PC 300GL (6272) SPD-Bus",
    .internal_name = "pc300gl_vx_i2c",
    .flags         = 0,
    .local         = 0,
    .init          = pc300gl_i2c_init,
    .close         = pc300gl_i2c_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Compaq-Systemcontroller an den Ports 0C50h/0C51h (ProLinea/Deskpro 5xxx).
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/io.h>
#include <86box/device.h>
#include <86box/nvr.h>
#include <86box/mem.h>
#include <86box/hdd.h>
#include <86box/timer.h>
#include <86box/fdd.h>
#include <86box/machine.h>
#include "cpu.h"
#include <86box/chipset.h>
#include <86box/plat_unused.h>

typedef struct cpq_ctrl_t {
    uint8_t  pending;
    uint8_t  obf;
    uint8_t  out;
    uint8_t  reg[4];
    uint8_t  nvr[512];
} cpq_ctrl_t;

static void
cpq_ctrl_save(cpq_ctrl_t *dev)
{
    FILE *fp = nvr_fopen("propentium.eep", "wb");

    if (fp != NULL) {
        (void) !fwrite(dev->nvr, 1, sizeof(dev->nvr), fp);
        fclose(fp);
    }
}

static void
cpq_ctrl_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_ctrl_t *dev = (cpq_ctrl_t *) priv;

    if (port & 1) {
        if (dev->pending) {
            dev->reg[dev->pending & 3] = val;
            if ((dev->pending == 0xe1) && (val == 0x05)) {
                dev->nvr[(dev->reg[2] << 1) & 0x1fe]       = dev->reg[0];
                dev->nvr[((dev->reg[2] << 1) & 0x1fe) | 1] = dev->reg[3];
                cpq_ctrl_save(dev);
            }
            dev->pending = 0;
        }
    } else {
        switch (val) {
            case 0xe1:
            case 0xe2:
            case 0xe3:
            case 0xe4:
                dev->pending = val;
                break;
            case 0x63:
            case 0x64:
                dev->out = dev->nvr[((dev->reg[2] << 1) | (val == 0x63)) & 0x1ff];
                dev->obf = 1;
                break;
            default:
                break;
        }
    }
}

static uint8_t
cpq_ctrl_read(uint16_t port, void *priv)
{
    cpq_ctrl_t *dev = (cpq_ctrl_t *) priv;
    uint8_t     ret;

    if (port & 1) {
        ret      = dev->out;
        dev->obf = 0;
    } else
        ret = dev->obf;
    return ret;
}

/* Werkseinstellung des CMOS-RAM. Das BIOS verlangt beim ersten Start das Compaq-Setup
   (162-System Options Not Set) und kennt sonst weder Diskettenlaufwerk noch Festplatte.
   Wenn noch keine NVR-Datei existiert, wird sie hier einmalig mit der Konfiguration der
   emulierten Hardware angelegt, bevor der Super-I/O sie laedt. */
static void
cpq_ctrl_cmos_default(void)
{
    char     fn[128];
    FILE    *fp;
    uint8_t  d[256];
    uint32_t ext;

    snprintf(fn, sizeof(fn), "%s.nvr", machine_get_internal_name());
    fp = nvr_fopen(fn, "rb");
    if (fp != NULL) {
        fclose(fp);
        return;
    }

    memset(d, 0x00, sizeof(d));
    d[0x0a] = 0x26;
    d[0x0b] = 0x02;
    d[0x0d] = 0x80;

    /* Diskettenlaufwerk A: */
    if (drives[0].type != 0) {
        if (fdd_is_525(&drives[0]))
            d[0x10] = fdd_is_hd(&drives[0]) ? 0x20 : 0x10;
        else if (fdd_is_ed(&drives[0]))
            d[0x10] = 0x50;
        else
            d[0x10] = fdd_is_hd(&drives[0]) ? 0x40 : 0x30;
        d[0x14] |= 0x01;
    }

    /* Festplatte am primaeren IDE-Kanal (Master). Das BIOS kennt nur die festen Typen seiner ROM-Tabelle
       (ab Typ 16 ueber CMOS 19h); Typ 42 ist 1023 Zylinder, 16 Koepfe, 63 Sektoren (504 MB). Die
       Geometrie der Platte muss deshalb 16 Koepfe und 63 Sektoren pro Spur haben. */
    for (int i = 0; i < HDD_NUM; i++) {
        if ((hdd[i].bus_type == HDD_BUS_IDE) && (hdd[i].ide_channel == 0) && (hdd[i].tracks != 0)) {
            d[0x12] = 0xf0;
            d[0x19] = 42;
            break;
        }
    }

    /* Speichergroesse: Basisspeicher 640 KB, Erweiterungsspeicher in KB (max. 63 MB), darueber
       Speicher oberhalb 16 MB in 64-KB-Schritten */
    d[0x15] = 0x80;
    d[0x16] = 0x02;
    ext     = (mem_size > 1024) ? (mem_size - 1024) : 0;
    if (ext > 0xfc00)
        ext = 0xfc00;
    d[0x17] = ext & 0xff;
    d[0x18] = ext >> 8;
    d[0x30] = ext & 0xff;
    d[0x31] = ext >> 8;
    if (mem_size > 16384) {
        d[0x34] = ((mem_size - 16384) >> 6) & 0xff;
        d[0x35] = ((mem_size - 16384) >> 14) & 0xff;
    }

    {
        uint16_t sum = 0;

        for (int i = 0x10; i < 0x2e; i++)
            sum += d[i];
        d[0x2e] = sum >> 8;
        d[0x2f] = sum & 0xff;
    }

    fp = nvr_fopen(fn, "wb");
    if (fp != NULL) {
        (void) !fwrite(d, 1, sizeof(d), fp);
        fclose(fp);
    }
}

/* Port 84h liegt auf dem ISA-Bus: Die BIOS-Warteschleifen (6 Lesezugriffe pro Durchlauf)
   rechnen mit der Dauer eines echten ISA-Buszyklus. Ohne Wartezyklen laeuft ihre Zeitschranke
   ab, bevor der emulierte Diskettencontroller fertig ist. */
static uint8_t
cpq_ctrl_isa_read(UNUSED(uint16_t port), UNUSED(void *priv))
{
    cycles -= 40;

    return 0xff;
}

static uint16_t
cpq_ctrl_isa_readw(UNUSED(uint16_t port), UNUSED(void *priv))
{
    cycles -= 40;

    return 0xffff;
}

static void *
cpq_ctrl_init(UNUSED(const device_t *info))
{
    cpq_ctrl_t *dev = (cpq_ctrl_t *) calloc(1, sizeof(cpq_ctrl_t));

    cpq_ctrl_cmos_default();

    memset(dev->nvr, 0xff, sizeof(dev->nvr));
    {
        FILE *fp = nvr_fopen("propentium.eep", "rb");

        if (fp != NULL) {
            (void) !fread(dev->nvr, 1, sizeof(dev->nvr), fp);
            fclose(fp);
        } else {
            /* Erfundene elektronische Seriennummer: 17 Zeichen + Pruefsumme (Summe = 0) */
            uint8_t sum = 0;

            memcpy(dev->nvr, "CZ000000012345   ", 17);
            for (int i = 0; i < 17; i++)
                sum += dev->nvr[i];
            dev->nvr[17] = (uint8_t) (0x100 - sum);
        }
    }
    io_sethandler(0x0c50, 0x0002, cpq_ctrl_read, NULL, NULL, cpq_ctrl_write, NULL, NULL, dev);
    io_sethandler(0x0084, 0x0001, cpq_ctrl_isa_read, cpq_ctrl_isa_readw, NULL, NULL, NULL, NULL, dev);

    return dev;
}

static void
cpq_ctrl_close(void *priv)
{
    free(priv);
}

const device_t compaq_ctrl_device = {
    .name          = "Compaq System Controller",
    .internal_name = "compaq_ctrl",
    .flags         = 0,
    .local         = 0,
    .init          = cpq_ctrl_init,
    .close         = cpq_ctrl_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

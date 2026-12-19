/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Compaq-Systemcontroller der ProLinea/Deskpro-5xxx-Boards (CMC/ISC): Befehlsport 0C50h/0C51h
 *          (ESN-EEPROM, Statusabfragen), und Maschinen-ID 0C7Ch.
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

typedef struct cpq_pctrl_t {
    uint8_t  pending;
    uint8_t  obf;
    uint8_t  out;
    uint8_t  reg[4];
    uint8_t  nvr[512];
    uint8_t  bak[512];   /* batteriegepufferter 512-Byte-Speicher (Port 800h-803h, Zeile ueber 820h) */
    uint8_t  bak_row;
} cpq_pctrl_t;

static void
cpq_pctrl_bak_save(cpq_pctrl_t *dev)
{
    char  fn[128];
    FILE *fp;

    snprintf(fn, sizeof(fn), "%s.bak", machine_get_internal_name());
    fp = nvr_fopen(fn, "wb");

    if (fp != NULL) {
        (void) !fwrite(dev->bak, 1, sizeof(dev->bak), fp);
        fclose(fp);
    }
}

static uint8_t
cpq_pctrl_bak_read(uint16_t port, void *priv)
{
    cpq_pctrl_t *dev = (cpq_pctrl_t *) priv;

    if (port == 0x0820)
        return dev->bak_row;
    return dev->bak[((dev->bak_row << 2) | (port & 3)) & 0x1ff];
}

static void
cpq_pctrl_bak_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_pctrl_t *dev = (cpq_pctrl_t *) priv;

    if (port == 0x0820)
        dev->bak_row = val & 0x7f;
    else {
        dev->bak[((dev->bak_row << 2) | (port & 3)) & 0x1ff] = val;
        cpq_pctrl_bak_save(dev);
    }
}

static void
cpq_pctrl_save(cpq_pctrl_t *dev)
{
    char  fn[128];
    FILE *fp;

    snprintf(fn, sizeof(fn), "%s.eep", machine_get_internal_name());
    fp = nvr_fopen(fn, "wb");

    if (fp != NULL) {
        (void) !fwrite(dev->nvr, 1, sizeof(dev->nvr), fp);
        fclose(fp);
    }
}

static void
cpq_pctrl_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_pctrl_t *dev = (cpq_pctrl_t *) priv;

    if (port & 1) {
        if (dev->pending) {
            dev->reg[dev->pending & 3] = val;
            if ((dev->pending == 0xe1) && (val == 0x05)) {
                dev->nvr[(dev->reg[2] << 1) & 0x1fe]       = dev->reg[0];
                dev->nvr[((dev->reg[2] << 1) & 0x1fe) | 1] = dev->reg[3];
                cpq_pctrl_save(dev);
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
            case 0x10:
            case 0x20:
                dev->out = 0x00;
                dev->obf = 1;
                break;
            default:
                break;
        }
    }
}

static uint8_t
cpq_pctrl_read(uint16_t port, void *priv)
{
    cpq_pctrl_t *dev = (cpq_pctrl_t *) priv;
    uint8_t     ret;

    if (port & 1) {
        ret      = dev->out;
        dev->obf = 0;
    } else
        ret = dev->obf;
    return ret;
}

/* Port 84h liegt auf dem ISA-Bus: Die BIOS-Warteschleifen (6 Lesezugriffe pro Durchlauf)
   rechnen mit der Dauer eines echten ISA-Buszyklus. Ohne Wartezyklen laeuft ihre Zeitschranke
   ab, bevor der emulierte Diskettencontroller fertig ist. */
static uint8_t
cpq_pctrl_isa_read(UNUSED(uint16_t port), UNUSED(void *priv))
{
    cycles -= 40;

    return 0xff;
}

static uint16_t
cpq_pctrl_isa_readw(UNUSED(uint16_t port), UNUSED(void *priv))
{
    cycles -= 40;

    return 0xffff;
}

/* Maschinen-ID (Port 0C7Ch): Das BIOS schluesselt damit Bus- und CPU-Takt auf. Die Werte
   stammen aus der Tabelle des BIOS (Bustakt/CPU-Takt in MHz). */
static const struct {
    uint8_t id;
    uint8_t bus;
    uint8_t mhz;
} cpq_pctrl_ids[] = {
    { 0xf8, 50, 75 },  { 0xfc, 60, 90 },  { 0xf0, 50, 100 }, { 0xf4, 60, 120 },
    { 0xd0, 50, 125 }, { 0xd8, 50, 150 }, { 0xd4, 60, 150 }, { 0xdc, 60, 180 },
    { 0xe8, 66, 100 }, { 0xe0, 66, 133 }, { 0xc0, 66, 166 }, { 0xc8, 66, 200 }
};

static uint8_t
cpq_pctrl_id_read(UNUSED(uint16_t port), UNUSED(void *priv))
{
    int bus  = (int) ((cpu_busspeed / 1000000.0) + 0.5);
    int mhz  = (int) ((cpu_s->rspeed / 1000000.0) + 0.5);
    int best = -1;
    int diff = 0x7fffffff;

    if (bus >= 64)
        bus = 66;
    else if (bus >= 55)
        bus = 60;
    else
        bus = 50;

    for (int i = 0; i < (int) (sizeof(cpq_pctrl_ids) / sizeof(cpq_pctrl_ids[0])); i++) {
        int d = abs((int) cpq_pctrl_ids[i].mhz - mhz);

        if ((cpq_pctrl_ids[i].bus == bus) && (d < diff)) {
            diff = d;
            best = i;
        }
    }

    return cpq_pctrl_ids[(best >= 0) ? best : 0].id;
}

static void *
cpq_pctrl_init(UNUSED(const device_t *info))
{
    cpq_pctrl_t *dev = (cpq_pctrl_t *) calloc(1, sizeof(cpq_pctrl_t));

    memset(dev->nvr, 0xff, sizeof(dev->nvr));
    {
        char  fn[128];
        FILE *fp;

        snprintf(fn, sizeof(fn), "%s.eep", machine_get_internal_name());
        fp = nvr_fopen(fn, "rb");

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
    memset(dev->bak, 0x00, sizeof(dev->bak));
    {
        char  fn[128];
        FILE *fp;

        snprintf(fn, sizeof(fn), "%s.bak", machine_get_internal_name());
        fp = nvr_fopen(fn, "rb");

        if (fp != NULL) {
            (void) !fread(dev->bak, 1, sizeof(dev->bak), fp);
            fclose(fp);
        }
    }
    io_sethandler(0x0800, 0x0004, cpq_pctrl_bak_read, NULL, NULL, cpq_pctrl_bak_write, NULL, NULL, dev);
    io_sethandler(0x0820, 0x0001, cpq_pctrl_bak_read, NULL, NULL, cpq_pctrl_bak_write, NULL, NULL, dev);
    io_sethandler(0x0c50, 0x0002, cpq_pctrl_read, NULL, NULL, cpq_pctrl_write, NULL, NULL, dev);
    io_sethandler(0x0c7c, 0x0001, cpq_pctrl_id_read, NULL, NULL, NULL, NULL, NULL, dev);
    io_sethandler(0x0084, 0x0001, cpq_pctrl_isa_read, cpq_pctrl_isa_readw, NULL, NULL, NULL, NULL, dev);

    return dev;
}

static void
cpq_pctrl_close(void *priv)
{
    free(priv);
}

const device_t compaq_pctrl_device = {
    .name          = "Compaq System Controller (CMC/ISC)",
    .internal_name = "compaq_pctrl",
    .flags         = 0,
    .local         = 0,
    .init          = cpq_pctrl_init,
    .close         = cpq_pctrl_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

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

/* SNI D912: Kleines Board-Register-Paar (Index 26h / Daten 27h), wie beim D931.
   Der Boot-Block entsperrt es (Index 0 = 08h), liest Register 4 und prueft Bit 2: ist es
   gesetzt, wird die Konfiguration (Reg 5 = 20h, Reg 7 = EDh, Reg 5 = 00h) geschrieben und
   neu gestartet; danach muss Bit 2 geloescht sein. Danach wird das Haupt-BIOS statt des
   Boot-Blocks eingeblendet (A17 getauscht). Die Bedeutung ist aus dem BIOS-Ablauf abgeleitet. */
typedef struct d912_brd_t {
    uint8_t idx;
    uint8_t regs[8];
    uint8_t configured;
} d912_brd_t;

static uint8_t
d912_brd_read(uint16_t port, void *priv)
{
    const d912_brd_t *dev = (d912_brd_t *) priv;
    uint8_t           ret = 0xff;

    if (port == 0x0027) {
        ret = dev->regs[dev->idx & 7];
        if ((dev->idx & 7) == 4) {
            ret = dev->configured ? (ret & ~0x04) : (ret | 0x04);
            /* Bit 3 = Turbo-Schalter nicht gedrueckt. Ist es 0, meldet das BIOS bei jedem Start
               "Deturbo Mode activated" und schaltet die Geschwindigkeit ueber Register 5 Bit 0 herunter. */
            ret |= 0x08;
        }
    }

    return ret;
}

static void
d912_brd_write(uint16_t port, uint8_t val, void *priv)
{
    d912_brd_t *dev = (d912_brd_t *) priv;

    if (port == 0x0026)
        dev->idx = val;
    else {
        dev->regs[dev->idx & 7] = val;
        if (((dev->idx & 7) == 7) && (val == 0xed)) {
            dev->configured = 1;
            sst_flash_set_swap(0x20000, 0x20000);
        }
        /* Reg 5 Bit 5: 1 = normale Flash-Adressierung (ESCD-Bereich im oberen Chipteil sichtbar,
           Flash-Programmierung), 0 = Haupt-BIOS-Fenster (A17 getauscht). Aus dem Verhalten des BIOS
           abgeleitet (nur mit dieser Belegung beginnt das BIOS ESCD in den Flash zu schreiben). */
        if (dev->configured && ((dev->idx & 0xff) == 5)) {
            const uint32_t sw = (val & 0x20) ? 0x00000 : 0x20000;
            sst_flash_set_swap(sw, sw);
        }
    }
}

static void *
d912_brd_init(const device_t *info)
{
    d912_brd_t *dev = (d912_brd_t *) calloc(1, sizeof(d912_brd_t));

    io_sethandler(0x0026, 0x0002, d912_brd_read, NULL, NULL, d912_brd_write, NULL, NULL, dev);

    return dev;
}

static void
d912_brd_close(void *priv)
{
    free(priv);
}

const device_t d912_brd_device = {
    .name          = "SNI D912 Board Registers",
    .internal_name = "d912_board",
    .flags         = 0,
    .local         = 0,
    .init          = d912_brd_init,
    .close         = d912_brd_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
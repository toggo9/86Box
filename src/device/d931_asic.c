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

typedef struct d931_brd_t {
    uint8_t idx;
    uint8_t regs[8];
    uint8_t configured;
} d931_brd_t;
 
static uint8_t
d931_brd_read(uint16_t port, void *priv)
{
    const d931_brd_t *dev = (d931_brd_t *) priv;
    uint8_t            ret = 0xff;
 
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
d931_brd_write(uint16_t port, uint8_t val, void *priv)
{
    d931_brd_t *dev = (d931_brd_t *) priv;
 
    if (port == 0x0026) {
        dev->idx = val;
    } else {
        dev->regs[dev->idx & 7] = val;
        if (((dev->idx & 7) == 7) && (val == 0x6d)) {
            dev->configured = 1;
            /* Haupt-BIOS statt Boot-Block ins obere 128-KB-Fenster einblenden (A17 getauscht). */
            sst_flash_set_swap(0x20000, 0x20000);
        }
        /* Waehrend des Flash-Programmierens (ESCD) setzt das BIOS Register 2 Bit 2: dann gilt
           wieder die normale Adressierung (ESCD liegt im oberen Chip-Teil). */
        if (((dev->idx & 7) == 2) && dev->configured) {
            const uint32_t sw = (val & 0x04) ? 0x00000 : 0x20000;
            sst_flash_set_swap(sw, sw);
        }
    }
}
 
static void *
d931_brd_init(const device_t *info)
{
    d931_brd_t *dev = (d931_brd_t *) calloc(1, sizeof(d931_brd_t));
 
    io_sethandler(0x0026, 0x0002, d931_brd_read, NULL, NULL, d931_brd_write, NULL, NULL, dev);
 
    return dev;
}
 
static void
d931_brd_close(void *priv)
{
    free(priv);
}
 
const device_t d931_brd_device = {
    .name          = "SNI D931 Board Registers",
    .internal_name = "d931_board",
    .flags         = 0,
    .local         = 0,
    .init          = d931_brd_init,
    .close         = d931_brd_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};


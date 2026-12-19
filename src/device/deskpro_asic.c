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
#include <86box/i2c.h>
#include "cpu.h"
#include <86box/machine.h>
#include <86box/timer.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/nvr.h>
#include <86box/scsi_ncr53c8xx.h>
#include <86box/thread.h>
#include <86box/network.h>
#include <86box/pci.h>
#include <86box/acpi.h>

typedef struct deskpro_asic_t {
    uint8_t idx;
    uint8_t regs[256];
    uint8_t blk[16];
    uint8_t pw[2];
    uint8_t fill;
} deskpro_asic_t;

static void
deskpro_asic_write(uint16_t port, uint8_t val, void *priv)
{
    deskpro_asic_t *dev = (deskpro_asic_t *) priv;

    switch (port) {
        case 0x0c06:
        case 0x0c07:
            dev->pw[port & 1] = val;
            break;
        case 0x0c50:
            dev->idx = val;
            break;
        case 0x0c51:
            dev->regs[dev->idx] = val;
            break;
        default:
            if ((port >= 0x0c70) && (port <= 0x0c7f))
                dev->blk[port & 0x0f] = val;
            break;
    }
}

static uint8_t
deskpro_asic_read(uint16_t port, void *priv)
{
    deskpro_asic_t *dev = (deskpro_asic_t *) priv;
    uint8_t         ret = dev->fill;

    switch (port) {
        case 0x0c06:
        case 0x0c07:
            ret = dev->pw[port & 1];
            break;
        case 0x0c50:
            ret = dev->idx;
            break;
        case 0x0c51:
            ret = dev->regs[dev->idx];
            break;
        default:
            if ((port >= 0x0c70) && (port <= 0x0c7f))
                ret = dev->blk[port & 0x0f];
            break;
    }

    return ret;
}

static void *
deskpro_asic_init(const device_t *info)
{
    deskpro_asic_t *dev  = (deskpro_asic_t *) calloc(1, sizeof(deskpro_asic_t));
    (void) info;
    const char     *fill = getenv("DESKPRO_ASIC_FILL");

    dev->fill = fill ? (uint8_t) strtoul(fill, NULL, 16) : 0x00;
    memset(dev->regs, dev->fill, sizeof(dev->regs));
    memset(dev->blk, dev->fill, sizeof(dev->blk));

    io_sethandler(0x0c06, 0x0002, deskpro_asic_read, NULL, NULL, deskpro_asic_write, NULL, NULL, dev);
    io_sethandler(0x0c50, 0x0002, deskpro_asic_read, NULL, NULL, deskpro_asic_write, NULL, NULL, dev);
    io_sethandler(0x0c70, 0x0010, deskpro_asic_read, NULL, NULL, deskpro_asic_write, NULL, NULL, dev);

    return dev;
}

static void
deskpro_asic_close(void *priv)
{
    free(priv);
}

const device_t deskpro_asic_device = {
    .name          = "Compaq Deskpro System ASIC (stub)",
    .internal_name = "deskpro_asic",
    .flags         = 0,
    .local         = 0,
    .init          = deskpro_asic_init,
    .close         = deskpro_asic_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
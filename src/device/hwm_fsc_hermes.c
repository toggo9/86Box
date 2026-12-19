/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Emulation of the Fujitsu Siemens "Hermes" system management
 *          controller (SMBus address 0x73), as found on FSC system boards
 *          of the 2000 era (e.g. D1107). Register layout taken from the
 *          Linux "fscher" driver. The controller reports three temperatures
 *          (CPU, board, auxiliary/external LM75), three fans and three
 *          voltages; all sensors are reported as working and healthy.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define HAVE_STDARG_H
#include <wchar.h>
#include <86box/86box.h>
#include <86box/device.h>
#include <86box/i2c.h>
#include <86box/hwm.h>
#include <86box/plat_unused.h>

#define HERMES_I2C_ADDR 0x73

typedef struct fsc_hermes_t {
    uint8_t regs[256];
    uint8_t addr_register;
    uint8_t i2c_state;
} fsc_hermes_t;

static uint8_t
fsc_hermes_i2c_start(UNUSED(void *bus), UNUSED(uint8_t addr), UNUSED(uint8_t read), void *priv)
{
    fsc_hermes_t *dev = (fsc_hermes_t *) priv;

    dev->i2c_state = 0;

    return 1;
}

static uint8_t
fsc_hermes_i2c_read(UNUSED(void *bus), UNUSED(uint8_t addr), void *priv)
{
    fsc_hermes_t *dev = (fsc_hermes_t *) priv;
    uint8_t       ret = dev->regs[dev->addr_register];

    /* Block reads walk through the registers. */
    if (dev->i2c_state++ > 0)
        dev->addr_register++;

    return ret;
}

static uint8_t
fsc_hermes_i2c_write(UNUSED(void *bus), UNUSED(uint8_t addr), uint8_t data, void *priv)
{
    fsc_hermes_t *dev = (fsc_hermes_t *) priv;

    if (dev->i2c_state == 0) {
        dev->addr_register = data;
        dev->i2c_state     = 1;
        return 1;
    }

    switch (dev->addr_register) {
        /* Read-only: identification, revision. */
        case 0x00:
        case 0x01:
        case 0x02:
        case 0x03:
            break;

        /* Event state / control / watchdog state: write 1 clears events. */
        case 0x04:
            dev->regs[0x04] &= ~data;
            break;

        /* Status registers of temperatures (bit 0 = sensor works) and
           fans (bit 2 = fan event): writing a one clears the event bits. */
        case 0x71:
        case 0x81:
        case 0x91:
            dev->regs[dev->addr_register] = (dev->regs[dev->addr_register] & ~(data & 0x02)) | 0x01;
            break;
        case 0x0d:
        case 0x62:
        case 0xb2:
            dev->regs[dev->addr_register] &= ~(data & 0x04);
            break;

        /* Measured values are read-only. */
        case 0x0e:
        case 0x6b:
        case 0xbb:
        case 0x64:
        case 0x32:
        case 0x35:
        case 0x45:
        case 0x42:
        case 0x48:
            break;

        default:
            dev->regs[dev->addr_register] = data;
            break;
    }

    return 1;
}

static void
fsc_hermes_close(void *priv)
{
    fsc_hermes_t *dev = (fsc_hermes_t *) priv;

    i2c_removehandler(i2c_smbus, HERMES_I2C_ADDR, 1, fsc_hermes_i2c_start,
                      fsc_hermes_i2c_read, fsc_hermes_i2c_write, NULL, dev);

    free(dev);
}

static void *
fsc_hermes_init(UNUSED(const device_t *info))
{
    fsc_hermes_t *dev = (fsc_hermes_t *) calloc(1, sizeof(fsc_hermes_t));

    /* Identification "HER", revision. */
    dev->regs[0x00] = 'H';
    dev->regs[0x01] = 'E';
    dev->regs[0x02] = 'R';
    dev->regs[0x03] = 0x10;

    /* Temperatures: raw value = degrees C + 128. */
    dev->regs[0x64] = 128 + 35; /* CPU */
    dev->regs[0x32] = 128 + 30; /* board */
    dev->regs[0x35] = 128 + 28; /* auxiliary (external LM75 connector) */
    dev->regs[0x71] = 0x01;     /* sensor working, no thermal event */
    dev->regs[0x81] = 0x01;
    dev->regs[0x91] = 0x01;

    /* Fans: raw value * 60 = RPM; ripple/divider 2 pulses. */
    dev->regs[0x0e] = 50; /* power supply */
    dev->regs[0x6b] = 55; /* CPU */
    dev->regs[0xbb] = 50; /* auxiliary */
    dev->regs[0x0f] = 0x01;
    dev->regs[0x6f] = 0x01;
    dev->regs[0xbf] = 0x01;
    dev->regs[0x55] = 0xff; /* fan control (full speed) */
    dev->regs[0x65] = 0xff;
    dev->regs[0xb5] = 0xff;

    /* Voltages: raw value * 10 = hundredths of the scale set by the BIOS. */
    dev->regs[0x45] = 0xb4; /* +12 V */
    dev->regs[0x42] = 0xc8; /* +5 V */
    dev->regs[0x48] = 0xa8; /* battery */

    i2c_sethandler(i2c_smbus, HERMES_I2C_ADDR, 1, fsc_hermes_i2c_start,
                   fsc_hermes_i2c_read, fsc_hermes_i2c_write, NULL, dev);

    return dev;
}

const device_t fsc_hermes_device = {
    .name          = "Fujitsu Siemens Hermes System Management Controller",
    .internal_name = "fsc_hermes",
    .flags         = DEVICE_ISA,
    .local         = 0,
    .init          = fsc_hermes_init,
    .close         = fsc_hermes_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

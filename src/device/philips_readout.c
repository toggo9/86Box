/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Implementation of the Philips jumper readout.
 *
 *
 *
 * Authors: win2kgamer
 *
 *          Copyright 2025 win2kgamer
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define HAVE_STDARG_H
#include <86box/86box.h>
#include "cpu.h"
#include <86box/timer.h>
#include <86box/io.h>
#include <86box/device.h>
#include <86box/chipset.h>
#include <86box/plat_unused.h>

/*
    Bit 7 = Force flash;
    Bit 6 = Password disable;
    Bit 5 = Mono/Color primary video (0=Color/1=Mono);
    Bit 4 = Setup disable (0=Enable Setup/1=Disable Setup);
    Bit 3 = Enable onboard video (0=Enable/1=Disable);
    Bit 2 = ????;
    Bit 1 = ????;
    Bit 0 = ????.
*/

typedef struct philips_readout_t {
    uint8_t jumper;
} philips_readout_t;

#ifdef ENABLE_PHILIPS_READOUT_LOG
int philips_readout_do_log = ENABLE_PHILIPS_READOUT_LOG;

static void
philips_readout_log(const char *fmt, ...)
{
    va_list ap;

    if (philips_readout_do_log) {
        va_start(ap, fmt);
        pclog_ex(fmt, ap);
        va_end(ap);
    }
}
#else
#    define philips_readout_log(fmt, ...)
#endif

static void
philips_readout_write(UNUSED(uint16_t addr), uint8_t val, void *priv)
{
    philips_readout_t *dev = (philips_readout_t *) priv;
    philips_readout_log("Philips Readout: Write %02x\n", val);
    //dev->jumper = val;
}

static uint8_t
philips_readout_read(UNUSED(uint16_t addr), void *priv)
{
    const philips_readout_t *dev = (philips_readout_t *) priv;

    philips_readout_log("Philips Readout: Read %02x\n", dev->jumper);
    return dev->jumper;
}

static void
philips_readout_reset(void *priv)
{
    philips_readout_t *dev = (philips_readout_t *) priv;

    dev->jumper = 0x57;
}

static void
philips_readout_close(void *priv)
{
    philips_readout_t *dev = (philips_readout_t *) priv;

    free(dev);
}

static void *
philips_readout_init(const device_t *info)
{
    philips_readout_t *dev = (philips_readout_t *) calloc(1, sizeof(philips_readout_t));

    philips_readout_reset(dev);

    io_sethandler(0x00F0, 0x0001, philips_readout_read, NULL, NULL, philips_readout_write, NULL, NULL, dev);

    return dev;
}

const device_t philips_readout_device = {
    .name          = "Philips Readout",
    .internal_name = "philips_readout",
    .flags         = 0,
    .local         = 0,
    .init          = philips_readout_init,
    .close         = philips_readout_close,
    .reset         = philips_readout_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
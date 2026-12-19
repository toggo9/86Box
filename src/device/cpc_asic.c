/*
 * 86Box    -  Compaq Deskpro 4000/6000 OEM ASIC Stub
 *
 * Emuliert die wichtigsten Compaq-spezifischen Ports:
 *
 *  0C06, 0C07h   Reserved / Compaq proprietary
 *  0C50, 0C51h   Client Management Index/Data
 *  0C52h         General Purpose Port
 *  0C7Ch         Machine ID
 *  0C80, 0C81h   Scan Chain High/Low
 *  0C82h         Auto Rev Data
 *  0C83h         Machine ID (alias)
 *
 * Ziel: BIOS glücklich machen (ESN, Memory-History, Machine-ID),
 *       ohne andere Maschinen zu beeinflussen.
 */

#ifdef ENABLE_CPQ_ASIC_LOG
#include <stdarg.h>
#endif

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <wchar.h>

#define HAVE_STDARG_H

#include <86box/86box.h>
#include <86box/machine.h>
#include <86box/device.h>
#include <86box/io.h>
#include <86box/mem.h>
#include <86box/timer.h>
#include <86box/log.h>

#ifdef ENABLE_CPQ_ASIC_LOG
int cpq_asic_do_log = ENABLE_CPQ_ASIC_LOG;

static void
cpq_asic_log(void *priv, const char *fmt, ...)
{
    if (cpq_asic_do_log) {
        va_list ap;

        va_start(ap, fmt);
        log_out(priv, fmt, ap);
        va_end(ap);
    }
}
#else
#    define cpq_asic_log(fmt, ...)
#endif

typedef struct cpq_asic_t {
    /* Client Management block (0C50/0C51) */
    uint8_t  cm_index;
    uint8_t  cm_regs[256];

    /* General-purpose & ID stuff */
    uint8_t  gpp;          /* 0C52h */
    uint8_t  machine_id;   /* 0C7Ch + 0C83h */
    uint16_t scan_chain;   /* 0C80/0C81h */
    uint8_t  auto_rev;     /* 0C82h */

    uint8_t  c06;
    uint8_t  c07;

    void    *log;
} cpq_asic_t;

/* ------------------------------------------------------------------------- */
/* I/O handlers                                                              */
/* ------------------------------------------------------------------------- */

static uint8_t
cpq_asic_read(uint16_t port, void *priv)
{
    cpq_asic_t *dev = (cpq_asic_t *) priv;
    uint8_t      ret = 0xff;

    switch (port) {
        case 0x0C06:
            ret = dev->c06;
            break;
        case 0x0C07:
            ret = dev->c07;
            break;

        case 0x0C50: /* Client Management Index */
            ret = dev->cm_index;
            break;

        case 0x0C51: /* Client Management Data */
            ret = dev->cm_regs[dev->cm_index];
            break;

        case 0x0C52: /* General Purpose Port */
            ret = dev->gpp;
            break;

        case 0x0C7C: /* Machine ID */
            ret = dev->machine_id;
            break;

        case 0x0C80: /* Scan chain high byte */
            ret = (uint8_t) (dev->scan_chain >> 8);
            break;

        case 0x0C81: /* Scan chain low byte */
            ret = (uint8_t) (dev->scan_chain & 0xff);
            break;

        case 0x0C82: /* Auto Rev Data */
            ret = dev->auto_rev;
            break;

        case 0x0C83: /* Machine ID (alias) */
            ret = dev->machine_id;
            break;

        default:
            /* should not happen, we only register the ports above */
            break;
    }

    cpq_asic_log(dev->log, "CPQASIC R %04X -> %02X\n", port, ret);

    return ret;
}

static void
cpq_asic_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_asic_t *dev = (cpq_asic_t *) priv;

    cpq_asic_log(dev->log, "CPQASIC W %04X <- %02X\n", port, val);

    switch (port) {
        case 0x0C06:
            dev->c06 = val;
            break;
        case 0x0C07:
            dev->c07 = val;
            break;

        case 0x0C50: /* Client Management Index */
            dev->cm_index = val;
            break;

        case 0x0C51: /* Client Management Data */
            dev->cm_regs[dev->cm_index] = val;
            break;

        case 0x0C52: /* General Purpose Port */
            dev->gpp = val;
            break;

        case 0x0C7C:
            dev->machine_id = val;
            break;

        case 0x0C80:
            dev->scan_chain = (uint16_t) ((dev->scan_chain & 0x00ff) | (val << 8));
            break;

        case 0x0C81:
            dev->scan_chain = (uint16_t) ((dev->scan_chain & 0xff00) | val);
            break;

        case 0x0C82:
            dev->auto_rev = val;
            break;

        case 0x0C83:
            dev->machine_id = val;
            break;

        default:
            break;
    }
}

/* ------------------------------------------------------------------------- */
/* Lifecycle                                                                 */
/* ------------------------------------------------------------------------- */

static void *
cpq_asic_init(const device_t *info)
{
    cpq_asic_t *dev;

    (void) info;

    dev = (cpq_asic_t *) calloc(1, sizeof(cpq_asic_t));
    if (dev == NULL)
        return NULL;

    memset(dev, 0, sizeof(cpq_asic_t));

#ifdef ENABLE_CPQ_ASIC_LOG
    dev->log = log_open("CPQASIC");
#endif

    /* Sinnvolle Defaults:
     *  - Machine ID: irgendein stabiler Wert != FFh (z.B. 0x28)
     *  - AutoRev: 0x01 = "Revision 1"
     *  - Scan Chain: 0 = kein spezieller Scan
     *  - Client-Management-Register initial auf 0xFF (leer)
     */
    dev->machine_id = 0x28;
    dev->auto_rev   = 0x01;
    dev->scan_chain = 0x0000;
    dev->gpp        = 0x00;
    dev->c06        = 0x00;
    dev->c07        = 0x00;

    memset(dev->cm_regs, 0xff, sizeof(dev->cm_regs));

    /* I/O-Handler registrieren */
    io_sethandler(0x0C06, 0x0001,
                  cpq_asic_read, NULL, NULL,
                  cpq_asic_write, NULL, NULL, dev);
    io_sethandler(0x0C07, 0x0001,
                  cpq_asic_read, NULL, NULL,
                  cpq_asic_write, NULL, NULL, dev);

    io_sethandler(0x0C50, 0x0001,
                  cpq_asic_read, NULL, NULL,
                  cpq_asic_write, NULL, NULL, dev);
    io_sethandler(0x0C51, 0x0001,
                  cpq_asic_read, NULL, NULL,
                  cpq_asic_write, NULL, NULL, dev);

    io_sethandler(0x0C52, 0x0001,
                  cpq_asic_read, NULL, NULL,
                  cpq_asic_write, NULL, NULL, dev);

    io_sethandler(0x0C7C, 0x0001,
                  cpq_asic_read, NULL, NULL,
                  cpq_asic_write, NULL, NULL, dev);

    io_sethandler(0x0C80, 0x0004,
                  cpq_asic_read, NULL, NULL,
                  cpq_asic_write, NULL, NULL, dev);

    return dev;
}

static void
cpq_asic_close(void *priv)
{
    cpq_asic_t *dev = (cpq_asic_t *) priv;

    if (dev == NULL)
        return;

#ifdef ENABLE_CPQ_ASIC_LOG
    if (dev->log != NULL) {
        log_close(dev->log);
        dev->log = NULL;
    }
#endif

    free(dev);
}

static void
cpq_asic_reset(void *priv)
{
    cpq_asic_t *dev = (cpq_asic_t *) priv;

    if (dev == NULL)
        return;

    /* Reset auf bekannte Defaults, aber Client-Management-Reg nicht löschen,
     * damit eventuelle Logs / gespeicherte Daten überleben können.
     */
    dev->c06        = 0x00;
    dev->c07        = 0x00;
    dev->gpp        = 0x00;
    dev->machine_id = 0x28;
    dev->scan_chain = 0x0000;
    dev->auto_rev   = 0x01;
}

/* ------------------------------------------------------------------------- */
/* Device-Tabelle                                                            */
/* ------------------------------------------------------------------------- */

const device_t cpq_asic_device = {
    .name          = "Compaq Deskpro OEM ASIC (Client Mgmt / Machine ID)",
    .internal_name = "cpq_asic",
    .flags         = 0,
    .local         = 0,
    .init          = cpq_asic_init,
    .close         = cpq_asic_close,
    .reset         = cpq_asic_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

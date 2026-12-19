/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Compaq-Sicherheitslogik (Passwort-Schalter) an den Ports 0C06h/0C07h
 *          des Deskpro 4000/6000 (Pentium II).
 */
#include <stdint.h>
#include <stdlib.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/io.h>
#include <86box/device.h>
#include <86box/chipset.h>
#include <86box/plat_unused.h>

typedef struct compaq_security_t {
    uint8_t idx;
} compaq_security_t;

static void
compaq_security_write(uint16_t port, uint8_t val, void *priv)
{
    compaq_security_t *dev = (compaq_security_t *) priv;

    if (!(port & 1))
        dev->idx = val;
}

static uint8_t
compaq_security_read(uint16_t port, void *priv)
{
    (void) priv;

    return (port & 1) ? 0x00 : 0xff;
}

static void *
compaq_security_init(UNUSED(const device_t *info))
{
    compaq_security_t *dev = (compaq_security_t *) calloc(1, sizeof(compaq_security_t));

    io_sethandler(0x0c06, 0x0002, compaq_security_read, NULL, NULL, compaq_security_write, NULL, NULL, dev);

    return dev;
}

static void
compaq_security_close(void *priv)
{
    free(priv);
}

const device_t compaq_security_device = {
    .name          = "Compaq Security Logic",
    .internal_name = "compaq_security",
    .flags         = 0,
    .local         = 0,
    .init          = compaq_security_init,
    .close         = compaq_security_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

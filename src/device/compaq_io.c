/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          Emulation of the proprietary I/O controller of the Compaq
 *          Deskpro 5000 / ProLinea 5000 system boards (the chip next to
 *          the serial and parallel connectors). The BIOS programs it
 *          through an indexed table at ports C94h/C98h-C9Bh; it does not
 *          use a National Semiconductor Super I/O configuration port.
 *
 *          The chip also contains the floppy controller, the two UARTs,
 *          the parallel port, the keyboard controller and the RTC/CMOS.
 *
 * Authors: Generated for the user's personal 86Box tree.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/io.h>
#include <86box/timer.h>
#include <86box/device.h>
#include <86box/keyboard.h>
#include <86box/lpt.h>
#include <86box/mem.h>
#include <86box/nvr.h>
#include <86box/serial.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/chipset.h>
#include <86box/plat_unused.h>

typedef struct cpq_io_t {
    uint8_t   index;
    uint8_t   entry[8][4];
    fdc_t    *fdc;
    serial_t *uart[2];
    lpt_t    *lpt;
    uint8_t   xe;
    uint8_t   xl;
} cpq_io_t;

static void
cpq_io_apply(cpq_io_t *dev, int num)
{
    uint16_t addr = dev->entry[num][0] | (dev->entry[num][1] << 8);

    /* Deskpro XL: Eintrag 2 = Parallele Schnittstelle (Adresse 3BCh/378h/278h,
       Bit 0 des 4. Registers = freigegeben). Das BIOS sperrt sie, um auf eine
       externe Schnittstelle an derselben Adresse zu pruefen. */
    if (dev->xl && (num == 2)) {
        lpt_port_remove(dev->lpt);
        if ((dev->entry[2][3] & 0x01) && (addr != 0x0000) && (addr != 0xffff))
            lpt_port_setup(dev->lpt, addr & 0xfffc);
        return;
    }

    /* Eintrag 0 = Serielle 1, Eintrag 1 = Serielle 2 (Adresse, IRQ 4 bzw. 3) */
    if (num > 1)
        return;
    serial_remove(dev->uart[num]);
    /* Deskpro XE: Bit 0 des 4. Registers = Port freigegeben (das BIOS sperrt ihn zum Testen auf externe Ports) */
    if (dev->xe && !(dev->entry[num][3] & 0x01))
        return;
    if ((addr != 0x0000) && (addr != 0xffff))
        serial_setup(dev->uart[num], addr & 0xfff8, num ? COM2_IRQ : COM1_IRQ);
}

static void
cpq_io_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_io_t *dev = (cpq_io_t *) priv;

    if (port == 0x0c94) {
        dev->index = val;
        return;
    }
    if (dev->index > 7)
        return;
    dev->entry[dev->index][port & 3] = val;
    if ((port & 3) == 3)
        cpq_io_apply(dev, dev->index);
}

static uint8_t
cpq_io_read(uint16_t port, void *priv)
{
    cpq_io_t *dev = (cpq_io_t *) priv;

    if (port == 0x0c94)
        return dev->index;
    if (dev->index > 7)
        return 0xff;
    return dev->entry[dev->index][port & 3];
}

static void
cpq_io_close(void *priv)
{
    free(priv);
}

static void *
cpq_io_init(const device_t *info)
{
    void     *kbc;
    cpq_io_t *dev = (cpq_io_t *) calloc(1, sizeof(cpq_io_t));

    dev->xe = !!info->local;
    dev->xl = (info->local == 2);

    dev->fdc = device_add(&fdc_at_device);

    dev->uart[0] = device_add_inst(&ns16550_device, 1);
    dev->uart[1] = device_add_inst(&ns16550_device, 2);
    if (!dev->xe) {
        serial_setup(dev->uart[0], COM1_ADDR, COM1_IRQ);
        serial_setup(dev->uart[1], COM2_ADDR, COM2_IRQ);
    }

    dev->lpt = device_add_inst(&lpt_port_device, 1);
    if (!dev->xl)
        lpt_port_setup(dev->lpt, LPT1_ADDR);
    lpt_port_irq(dev->lpt, LPT1_IRQ);

    device_add_params(&nvr_at_device, (void *) (uintptr_t) NVR_AT_MB);
    kbc = device_add_params(&kbc_at_device, (void *) (KBC_VEN_AMI | 0x00003500));
    /* Deskpro XE: PS/2-style controller (command byte bit 5 = mouse disable, not XT mode) */
    if (dev->xe)
        kbc_at_set_ps2(kbc, 1);

    io_sethandler(0x0c94, 0x0001, cpq_io_read, NULL, NULL, cpq_io_write, NULL, NULL, dev);
    io_sethandler(0x0c98, 0x0004, cpq_io_read, NULL, NULL, cpq_io_write, NULL, NULL, dev);

    return dev;
}

const device_t compaq_io_device = {
    .name          = "Compaq I/O Controller",
    .internal_name = "compaq_io",
    .flags         = 0,
    .local         = 0,
    .init          = cpq_io_init,
    .close         = cpq_io_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

/* Variante fuer das Compaq Deskpro XE 560 */
const device_t compaq_io_xe_device = {
    .name          = "Compaq I/O Controller (Deskpro XE)",
    .internal_name = "compaq_io_xe",
    .flags         = 0,
    .local         = 1,
    .init          = cpq_io_init,
    .close         = cpq_io_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

/* Variante fuer das Compaq Deskpro XL (wie XE, zusaetzlich die parallele
   Schnittstelle ueber Eintrag 2) */
const device_t compaq_io_xl_device = {
    .name          = "Compaq I/O Controller (Deskpro XL)",
    .internal_name = "compaq_io_xl",
    .flags         = 0,
    .local         = 2,
    .init          = cpq_io_init,
    .close         = cpq_io_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

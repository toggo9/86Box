/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Emulation of the proprietary I/O controller of the Compaq
 *          ProLinea / Deskpro 5xxx system boards (CMC/ISC generation).
 *
 *          The chip holds the floppy controller, the two UARTs, the
 *          parallel port, the keyboard controller and the RTC/CMOS. The
 *          BIOS enables, moves and tests the devices through an indexed
 *          table (index at C94h, six data bytes at C98h-C9Dh):
 *
 *            entry 0, 1   COM1, COM2:   bytes 0/1 = base address,
 *                                       byte 3 bit 0 = enabled,
 *                                       bits 2:1 = IRQ (0 = 4, 1 = 3, 2 = 5)
 *            entry 2      parallel port: bytes 0/1 = base address,
 *                                       byte 5 bit 7 = enabled
 *            entry 3      floppy:       byte 0 bit 0 = enabled,
 *                                       bit 1 = secondary address (370h)
 *
 *          The layout was derived from the behaviour of the system BIOS.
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

typedef struct cpq_pio_t {
    uint8_t   index;
    uint8_t   entry[8][6];
    fdc_t    *fdc;
    serial_t *uart[2];
    lpt_t    *lpt;
} cpq_pio_t;

static void
cpq_pio_apply(cpq_pio_t *dev, int num)
{
    uint16_t addr = dev->entry[num][0] | (dev->entry[num][1] << 8);

    switch (num) {
        case 0:
        case 1:
            {
                static const uint8_t irqs[4] = { 4, 3, 5, 4 };

                serial_remove(dev->uart[num]);
                if ((dev->entry[num][3] & 0x01) && (addr != 0x0000) && (addr != 0xffff))
                    serial_setup(dev->uart[num], addr & 0xfff8, irqs[(dev->entry[num][3] >> 1) & 3]);
            }
            break;

        case 2:
            lpt_port_remove(dev->lpt);
            if ((dev->entry[2][5] & 0x80) && (addr != 0x0000) && (addr != 0xffff)) {
                lpt_port_setup(dev->lpt, addr);
                lpt_port_irq(dev->lpt, LPT1_IRQ);
            }
            break;

        case 3:
            fdc_remove(dev->fdc);
            if (dev->entry[3][0] & 0x01)
                fdc_set_base(dev->fdc, (dev->entry[3][0] & 0x02) ? 0x0370 : 0x03f0);
            break;

        default:
            break;
    }
}

static void
cpq_pio_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_pio_t *dev = (cpq_pio_t *) priv;

    if (port == 0x0c94) {
        dev->index = val;
        return;
    }
    if (dev->index > 7)
        return;
    dev->entry[dev->index][port - 0x0c98] = val;
    cpq_pio_apply(dev, dev->index);
}

static uint8_t
cpq_pio_read(uint16_t port, void *priv)
{
    cpq_pio_t *dev = (cpq_pio_t *) priv;

    if (port == 0x0c94)
        return dev->index;
    if (dev->index > 7)
        return 0xff;
    return dev->entry[dev->index][port - 0x0c98];
}

static void
cpq_pio_close(void *priv)
{
    free(priv);
}

static void *
cpq_pio_init(UNUSED(const device_t *info))
{
    cpq_pio_t *dev = (cpq_pio_t *) calloc(1, sizeof(cpq_pio_t));

    dev->fdc = device_add(&fdc_at_device);

    dev->uart[0] = device_add_inst(&ns16550_device, 1);
    dev->uart[1] = device_add_inst(&ns16550_device, 2);

    dev->lpt = device_add_inst(&lpt_port_device, 1);

    /* Nach dem Reset ist nichts freigegeben; das BIOS schaltet die Geraete ueber die Tabelle ein. */
    serial_remove(dev->uart[0]);
    serial_remove(dev->uart[1]);
    lpt_port_remove(dev->lpt);
    fdc_remove(dev->fdc);

    device_add_params(&nvr_at_device, (void *) (uintptr_t) NVR_AT_MB);
    device_add_params(&kbc_at_device, (void *) (KBC_VEN_AMI | 0x00003500));

    io_sethandler(0x0c94, 0x0001, cpq_pio_read, NULL, NULL, cpq_pio_write, NULL, NULL, dev);
    io_sethandler(0x0c98, 0x0006, cpq_pio_read, NULL, NULL, cpq_pio_write, NULL, NULL, dev);

    return dev;
}

const device_t compaq_pio_device = {
    .name          = "Compaq I/O Controller (CMC/ISC)",
    .internal_name = "compaq_pio",
    .flags         = 0,
    .local         = 0,
    .init          = cpq_pio_init,
    .close         = cpq_pio_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

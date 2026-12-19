/*
 * Hybrid SMC FDC37C669 kernel + FDC37C67x register layout (no KBC)
 *
 * This hybrid device uses the stable FDC37C669 core logic for FDC/UART/LPT etc.
 * It injects a simplified SMC FDC37C67x-style LDN register layout so BIOS/tools
 * see expected logical device registers (including LDN7 keyboard registers),
 * but it deliberately does NOT add or initialize any 8042 KBC device.
 *
 * Purpose: avoid double-KBC conflicts while keeping SMC 37C67x-like register layout.
 *
 * NOTE: This is a pragmatic prototype. It is conservative and intentionally avoids
 * emulating every single 37C67x behavior. It focuses on providing visible LDN
 * registers and defaults so BIOS/OS tooling sees expected registers while the real
 * keyboard controller remains provided by the chipset (PIIX/VIA/etc.).
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define HAVE_STDARG_H
#include <86box/86box.h>
#include <86box/io.h>
#include <86box/timer.h>
#include <86box/device.h>
#include <86box/pci.h>
#include <86box/lpt.h>
#include <86box/serial.h>
#include <86box/hdc.h>
#include <86box/hdc_ide.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/sio.h>
#include "cpu.h"

/* Minimal hybrid device struct: contains 669-like regs and 37x-like ld_regs */
typedef struct fdc37c669_67x_hybrid_t {
    uint8_t   id;
    uint8_t   tries;
    uint8_t   has_ide;
    uint8_t   dma_map[4];
    uint8_t   irq_map[16];
    uint8_t   regs[256];            /* main config registers (as in 669) */
    uint8_t   ld_regs[11][256];     /* 37x-style logical device registers (we expose these) */
    int       locked;
    int       rw_locked;
    int       cur_reg;
    fdc_t    *fdc;
    lpt_t    *lpt;
    serial_t *uart[2];
} fdc37c669_67x_hybrid_t;

static int next_id = 0;

static void fdc37c669_67x_lpt_handler(fdc37c669_67x_hybrid_t *dev);
static void fdc37c669_67x_uart_handler(fdc37c669_67x_hybrid_t *dev, uint8_t uart);
static void fdc37c669_67x_fdc_handler(fdc37c669_67x_hybrid_t *dev);

static void
fdc37c669_67x_write(uint16_t port, uint8_t val, void *priv)
{
    fdc37c669_67x_hybrid_t *dev    = (fdc37c669_67x_hybrid_t *) priv;
    uint8_t      index  = (port & 1) ? 0 : 1;
    uint8_t      valxor = val ^ dev->regs[dev->cur_reg];

    /* Keep primary 669 behavior for index handling and basic registers */
    if (index) {
        if ((val == 0x55) && !dev->locked) {
            dev->tries = (dev->tries + 1) & 1;
            if (!dev->tries)
                dev->locked = 1;
        } else {
            if (dev->locked) {
                if (val == 0xaa)
                    dev->locked = 0;
                else
                    dev->cur_reg = val;
            } else
                dev->tries = 0;
        }
        return;
    }

    /* Data port writes when unlocked or rw_locked conditions */
    if (!dev->rw_locked || (dev->cur_reg > 0x0f)) {
        /* If current register is below 0x30, operate on primary regs (like 669) */
        if (dev->cur_reg < 0x30) {
            dev->regs[dev->cur_reg] = val;
            /* mirror some behaviors from 669 for specific registers */
            switch (dev->cur_reg) {
                case 0x00:
                    dev->regs[dev->cur_reg] = (dev->regs[dev->cur_reg] & 0x74) | (val & 0x8b);
                    if (!dev->id && (valxor & 0x08))
                        fdc_set_power_down(dev->fdc, !(val & 0x08));
                    if (!dev->id && (valxor & 0x03))
                        fdc37c669_67x_fdc_handler(dev);
                    break;
                case 0x01:
                    dev->regs[dev->cur_reg] = (dev->regs[dev->cur_reg] & 0x73) | (val & 0x8c);
                    if (valxor & 0x0c)
                        fdc37c669_67x_lpt_handler(dev);
                    if (valxor & 0x80)
                        dev->rw_locked = !(val & 0x80);
                    break;
                case 0x02:
                    dev->regs[dev->cur_reg] = (dev->regs[dev->cur_reg] & 0x77) | (val & 0x88);
                    if (valxor & 0x08)
                        fdc37c669_67x_uart_handler(dev, 0);
                    if (valxor & 0x80)
                        fdc37c669_67x_uart_handler(dev, 1);
                    break;
                case 0x03:
                    dev->regs[dev->cur_reg] = (dev->regs[dev->cur_reg] & 0x08) | (val & 0xf7);
                    if ((valxor & 0x60) && (dev->fdc != NULL)) {
                        fdc_clear_flags(dev->fdc, FDC_FLAG_PS2 | FDC_FLAG_PS2_MCA);
                        switch (val & 0x0c) {
                            case 0x00:
                                fdc_set_flags(dev->fdc, FDC_FLAG_PS2);
                                break;
                            case 0x20:
                                fdc_set_flags(dev->fdc, FDC_FLAG_PS2_MCA);
                                break;
                        }
                    }
                    if (!dev->id && (valxor & 0x02))
                        /* IDE handler placeholder - not used for hybrid */
                        ;
                    break;
                case 0x04:
                    dev->regs[dev->cur_reg] = val;
                    if (valxor & 0x03)
                        fdc37c669_67x_lpt_handler(dev);
                    if (valxor & 0x10)
                        serial_set_clock_src(dev->uart[0], 24000000.0/13.0);
                    if (valxor & 0x20)
                        serial_set_clock_src(dev->uart[1], 24000000.0/13.0);
                    break;
                default:
                    dev->regs[dev->cur_reg] = val;
                    break;
            }
            return;
        } else {
            /* Handle Logical Device register space (37x-like LDNs) */
            uint8_t ldn = dev->regs[0x07]; /* register 0x07 used as LDN index in many SIOs */
            /* Bound check: create up to 10 LDNs */
            if (ldn <= 0x0a) {
                uint8_t old = dev->ld_regs[ldn][dev->cur_reg];
                dev->ld_regs[ldn][dev->cur_reg] = val;
                uint8_t valxorld = val ^ old;
                /* react to some important registers to keep devices useful */
                if (ldn == 0x03 && (dev->cur_reg == 0x30 || dev->cur_reg == 0x60 || dev->cur_reg == 0x61 || dev->cur_reg == 0x70)) {
                    /* Parallel port settings changed */
                    fdc37c669_67x_lpt_handler(dev);
                } else if ((ldn == 0x04 || ldn == 0x05) && (dev->cur_reg == 0x30 || dev->cur_reg == 0x60 || dev->cur_reg == 0x61 || dev->cur_reg == 0x70)) {
                    /* UART base/irq changed */
                    if (ldn == 0x04) fdc37c669_67x_uart_handler(dev, 0);
                    if (ldn == 0x05) fdc37c669_67x_uart_handler(dev, 1);
                } else if (ldn == 0x00 && (dev->cur_reg == 0x30 || dev->cur_reg == 0x60 || dev->cur_reg == 0x61 || dev->cur_reg == 0x70)) {
                    /* FDD register changed */
                    fdc37c669_67x_fdc_handler(dev);
                } else if (ldn == 0x07) {
                    /* Keyboard LDN writes are stored but do not create a KBC */
                    /* No KBC handling - intentionally omitted to avoid double KBC */
                }
            }
            return;
        }
    }
}

static uint8_t
fdc37c669_67x_read(uint16_t port, void *priv)
{
    fdc37c669_67x_hybrid_t *dev   = (fdc37c669_67x_hybrid_t *) priv;
    uint8_t            index = (port & 1) ? 0 : 1;
    uint8_t            ret   = 0xff;

    if (dev->locked) {
        if (index)
            ret = dev->cur_reg;
        else if (!dev->rw_locked || (dev->cur_reg > 0x0f)) {
            if (dev->cur_reg < 0x30) {
                ret = dev->regs[dev->cur_reg];
            } else {
                uint8_t ldn = dev->regs[0x07];
                if (ldn <= 0x0a) {
                    ret = dev->ld_regs[ldn][dev->cur_reg];
                } else {
                    ret = 0xff;
                }
            }
        }
    }

    return ret;
}

/* Minimal handlers that adapt 669 handlers to hybrid struct */

static void
fdc37c669_67x_fdc_handler(fdc37c669_67x_hybrid_t *dev)
{
    /* basic compatibility: forward to fdc if base change desired */
    /* This hybrid uses standard FDC at 0x03f0 by default; fine for most BIOS */
    /* No deep emulation needed here for prototype */
    (void)dev;
}

static void
fdc37c669_67x_lpt_handler(fdc37c669_67x_hybrid_t *dev)
{
    uint16_t ld_port = 0x0000;
    uint8_t ldn = dev->regs[0x07];
    if (ldn <= 0x0a) {
        uint16_t r0 = dev->ld_regs[ldn][0x60];
        uint16_t r1 = dev->ld_regs[ldn][0x61];
        ld_port = ((r0 << 8) | r1) & 0xfffc;
    }
    lpt_port_remove(dev->lpt);
    if (ld_port >= 0x0100 && ld_port <= 0x0ffc) {
        lpt_port_setup(dev->lpt, ld_port);
    }
    lpt_port_irq(dev->lpt, dev->ld_regs[0x03][0x70]);
    lpt_port_dma(dev->lpt, dev->ld_regs[0x03][0x74]);
}

static void
fdc37c669_67x_uart_handler(fdc37c669_67x_hybrid_t *dev, uint8_t uart)
{
    uint8_t ldn = (uint8_t)(4 + uart);
    uint16_t base = ((uint16_t)dev->ld_regs[ldn][0x60] << 8) | dev->ld_regs[ldn][0x61];
    uint8_t irq = dev->ld_regs[ldn][0x70] & 0xff;
    serial_remove(dev->uart[uart]);
    if ((base >= 0x0100) && (base <= 0x0ff8)) {
        serial_setup(dev->uart[uart], base, irq);
    }
}

/* Reset: call 669-like defaults then inject 37x LDN defaults (no KBC) */
static void
fdc37c669_67x_reset(void *priv)
{
    fdc37c669_67x_hybrid_t *dev = (fdc37c669_67x_hybrid_t *) priv;

    /* zero core regs and ld_regs */
    memset(dev->regs, 0x00, sizeof(dev->regs));
    for (int i = 0; i < 11; i++) memset(dev->ld_regs[i], 0x00, 256);

    /* adopt reasonable defaults inspired by FDC37C669 and FDC37C67x */

    dev->regs[0x00] = 0x28;
    dev->regs[0x01] = 0x9c;
    dev->regs[0x02] = 0x88;
    dev->regs[0x03] = 0x78;
    dev->regs[0x06] = 0xff;
    dev->regs[0x0d] = 0x03;
    dev->regs[0x0e] = 0x02;
    dev->regs[0x1e] = 0x3c;
    dev->regs[0x20] = 0x3c;
    dev->regs[0x21] = 0x3c;
    dev->regs[0x22] = 0x3d;

    /* LDN defaults (FDC37C67x-style) */
    /* Logical device 0: FDD */
    dev->ld_regs[0x00][0x30] = 0x00;
    dev->ld_regs[0x00][0x60] = 0x03;
    dev->ld_regs[0x00][0x61] = 0xf0;
    dev->ld_regs[0x00][0x70] = 0x06;
    dev->ld_regs[0x00][0xf0] = 0x0e;
    dev->ld_regs[0x00][0xf2] = 0xff;

    /* Logical device 3: Parallel Port */
    dev->ld_regs[0x03][0x30] = 0x00;
    dev->ld_regs[0x03][0x60] = 0x03;
    dev->ld_regs[0x03][0x61] = 0x78;
    dev->ld_regs[0x03][0x70] = 0x07;
    dev->ld_regs[0x03][0x74] = 0x04;
    dev->ld_regs[0x03][0xf0] = 0x3c;

    /* Logical device 4: Serial Port 1 */
    dev->ld_regs[0x04][0x30] = 0x00;
    dev->ld_regs[0x04][0x60] = 0x03;
    dev->ld_regs[0x04][0x61] = 0xf8;
    dev->ld_regs[0x04][0x70] = 0x04;

    /* Logical device 5: Serial Port 2 */
    dev->ld_regs[0x05][0x30] = 0x00;
    dev->ld_regs[0x05][0x60] = 0x02;
    dev->ld_regs[0x05][0x61] = 0xf8;
    dev->ld_regs[0x05][0x70] = 0x03;
    dev->ld_regs[0x05][0x74] = 0x04;
    dev->ld_regs[0x05][0xf1] = 0x02;
    dev->ld_regs[0x05][0xf2] = 0x03;

    /* Logical device 7: Keyboard - present but disabled by default (NO KBC created) */
    dev->ld_regs[0x07][0x30] = 0x00; /* disabled */
    dev->ld_regs[0x07][0x60] = 0x00; /* base high */
    dev->ld_regs[0x07][0x61] = 0x60; /* base low (visible but unused) */
    dev->ld_regs[0x07][0x70] = 0x01; /* irq visible */

    /* Logical device 8: Auxiliary I/O */
    dev->ld_regs[0x08][0x30] = 0x00;
    dev->ld_regs[0x08][0x60] = 0x00;
    dev->ld_regs[0x08][0x61] = 0x00;
    dev->ld_regs[0x08][0xc0] = 0x06;
    dev->ld_regs[0x08][0xc1] = 0x03;

    /* Setup attached subdevices similar to 669 defaults */
    if (!dev->id) {
        fdc_reset(dev->fdc);
        fdc37c669_67x_fdc_handler(dev);
    }
    fdc37c669_67x_uart_handler(dev, 0);
    fdc37c669_67x_uart_handler(dev, 1);
    fdc37c669_67x_lpt_handler(dev);

    dev->locked    = 0;
    dev->rw_locked = 0;
}

/* close/init similar to 669 */
static void
fdc37c669_67x_close(void *priv)
{
    fdc37c669_67x_hybrid_t *dev = (fdc37c669_67x_hybrid_t *) priv;
    free(dev);
}

static void *
fdc37c669_67x_init(const device_t *info)
{
    fdc37c669_67x_hybrid_t *dev = (fdc37c669_67x_hybrid_t *) calloc(1, sizeof(fdc37c669_67x_hybrid_t));

    dev->id = next_id;

    if (next_id != 1) {
        dev->fdc     = device_add(&fdc_at_smc_device);
        dev->has_ide = (info->local >> 8) & 0xff;
    }

    dev->uart[0] = device_add_inst(&ns16550_device, (next_id << 1) + 1);
    dev->uart[1] = device_add_inst(&ns16550_device, (next_id << 1) + 2);

    dev->lpt     = device_add_inst(&lpt_port_device, next_id + 1);
    lpt_set_cnfgb_readout(dev->lpt, 0x00);

    /* Set sensible irq_map defaults */
    memset(dev->irq_map, 0xff, sizeof(dev->irq_map));
    dev->irq_map[0]  = 0xff;
    for (int i = 1; i < 7; i++)
         dev->irq_map[i] = i;
    dev->irq_map[1]  = 5;
    dev->irq_map[5]  = 7;
    dev->irq_map[7]  = 0xff;
    dev->irq_map[8]  = 10;
    dev->irq_map[9]  = 9;
    dev->irq_map[11] = 11;

    /* register i/o port handler for SIO index/data ports like 669 */
    uint16_t base = (info->local & FDC37C6XX_370) ? FDC_SECONDARY_ADDR : ((next_id) ? FDC_SECONDARY_ADDR : FDC_PRIMARY_ADDR);
    io_sethandler(base, 0x0002, fdc37c669_67x_read, NULL, NULL, fdc37c669_67x_write, NULL, NULL, dev);

    fdc37c669_67x_reset(dev);

    next_id++;

    return dev;
}

const device_t fdc37c669_67x_hybrid_device = {
    .name          = "SMC FDC37C669/67x Hybrid (no KBC)",
    .internal_name = "fdc37c669_67x_hybrid",
    .flags         = 0,
    .local         = 0,
    .init          = fdc37c669_67x_init,
    .close         = fdc37c669_67x_close,
    .reset         = fdc37c669_67x_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

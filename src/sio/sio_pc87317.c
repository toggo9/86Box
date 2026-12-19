/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Emulation of the NatSemi PC87317 Super I/O chip.
 *
 *          Basis: sio_pc87307.c (Miran Grca); Register und Verhalten
 *          nach dem Datenblatt PC87317VUL (National Semiconductor).
 *
 *          Enthalten:
 *            - Logische Geraete 0-8 (KBC, Maus, RTC/APC, FDC, LPT, UART2,
 *              UART1, GPIO, Power Management) im "PnP-Motherboard"-Modus
 *            - RTC mit drei Baenken (Bank 0/1/2), oberes RAM, APC-Register
 *              APCR1-7, APSR/APSR1, Wake-up-Register, RAM-Lock, relocatable
 *              Century-/Alarmregister (nur Bank 1)
 *            - Software Off Command (APCR1 Bit 5) -> Emulator schliesst sich
 *            - ACPI-Festregister (PM1-Ereignis, PM1-Steuerung, PM-Timer,
 *              General-Purpose, SMI-Befehl) samt SCI-Leitung
 *
 *          Nicht emuliert: Aufwachen/Wake-up-Ereignisse, Fail-Safe-Timer,
 *          Watchdog, Power-Button, RAM-Lock-Wirkung auf den Bank-0-RAM,
 *          POR-Ausgang (-> SMI), RTC-Alarm als ACPI-Ereignis.
 *
 * Authors: Miran Grca, <mgrca8@gmail.com>
 *
 *          Copyright 2020-2025 Miran Grca.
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
#include <86box/lpt.h>
#include <86box/machine.h>
#include <86box/mem.h>
#include <86box/nvr.h>
#include <86box/nmi.h>
#include <86box/pic.h>
#include <86box/plat.h>
#include <86box/pci.h>
#include <86box/rom.h>
#include <86box/serial.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/keyboard.h>
#include <86box/sio.h>
#include <86box/video.h>
#include <86box/random.h>
#include <86box/plat_fallthrough.h>
#include "cpu.h"

#define PM_TIMER_FREQ 3579545.0

typedef struct pc87317_t {
    uint8_t    id;
    uint8_t    baddr;
    uint8_t    pm_idx;
    uint8_t    regs[48];
    uint8_t    ld_regs[9][256];
    uint8_t    pcregs[16];
    uint8_t    gpio[2][8];
    uint8_t    pm[32];
    uint16_t   superio_base;
    uint16_t   gpio_base;
    uint16_t   pm_base;

    /* ACPI-Festregister. */
    uint16_t   ev_base;
    uint16_t   cnt_base;
    uint16_t   tmr_base;
    uint16_t   gp_base;
    uint8_t    pm1_sts_lo;
    uint8_t    pm1_sts_hi;
    uint8_t    pm1_en_lo;
    uint8_t    pm1_en_hi;
    uint8_t    pm1_cnt_lo;
    uint8_t    pm1_cnt_hi;
    uint8_t    gp1_sts0;
    uint8_t    gp1_en0;
    uint8_t    gp2_en0;
    uint8_t    smi_cmd;
    uint8_t    tmr_latch[3];
    uint8_t    sci_state;
    pc_timer_t pm_timer;

    /* RTC (Logisches Geraet 2) mit Bank 0/1/2 und APC. */
    nvr_t     *nvr;
    uint8_t    rtc_idx;
    uint8_t    rtc_bank;
    uint8_t    uram_idx;
    uint8_t    uram[128];

    int        cur_reg;
    void      *kbc;
    fdc_t     *fdc;
    serial_t  *uart[2];
    lpt_t     *lpt;
} pc87317_t;

enum {
    LD_KBD   = 0,
    LD_MOUSE,
    LD_RTC,
    LD_FDC,
    LD_LPT,
    LD_UART2,
    LD_UART1,
    LD_GPIO,
    LD_PM
} pc87317_ld_t;

#define LD_MIN LD_KBD
#define LD_MAX LD_PM

static void    fdc_handler(pc87317_t *dev);
static void    lpt_handler(pc87317_t *dev);
static void    serial_handler(pc87317_t *dev, int uart);
static void    kbc_handler(pc87317_t *dev);
static void    gpio_handler(pc87317_t *dev);
static void    pm_handler(pc87317_t *dev);
static void    acpi_handlers(pc87317_t *dev);
static void    pc87317_sci_update(pc87317_t *dev);
static void    pc87317_write(uint16_t port, uint8_t val, void *priv);
static uint8_t pc87317_read(uint16_t port, void *priv);

#ifdef ENABLE_PC87317_LOG
int pc87317_do_log = ENABLE_PC87317_LOG;

static void
pc87317_log(const char *fmt, ...)
{
    va_list ap;

    if (pc87317_do_log) {
        va_start(ap, fmt);
        pclog_ex(fmt, ap);
        va_end(ap);
    }
}
#else
#    define pc87317_log(fmt, ...)
#endif

/* ------------------------------------------------------------------------
   GPIO (Logisches Geraet 7): ein 8-Byte-Fenster, Bank ueber SIOC2 Bit 7.
   ------------------------------------------------------------------------ */
static void
pc87317_gpio_write(uint16_t port, uint8_t val, void *priv)
{
    pc87317_t *dev  = (pc87317_t *) priv;
    uint8_t    bank = !!(dev->regs[0x22] & 0x80);

    pc87317_log("[%04X:%08X] [W] (%04X) Bank %i = %02X\n",
                CS, cpu_state.pc, port, bank, val);

    dev->gpio[bank][port & 0x0007] = val;

    if (bank == 0)
        machine_handle_gpio(1, ((dev->gpio[0][5] & dev->gpio[0][4]) << 8) |
                               (dev->gpio[0][0] & dev->gpio[0][1]));
}

static uint8_t
pc87317_gpio_read(uint16_t port, void *priv)
{
    const pc87317_t *dev  = (pc87317_t *) priv;
    uint8_t          pins = 0xff;
    uint8_t          bank = !!(dev->regs[0x22] & 0x80);
    uint8_t          ret  = dev->gpio[bank][port & 0x0007];

    switch (port & 0x0007) {
        case 0x0000:
            if (bank == 0) {
                uint8_t mask = dev->gpio[0][1];
                pins = machine_handle_gpio(0, 0xFFFF) & 0xFF;
                ret  = (ret & mask) | (pins & ~mask);
            }
            break;
        case 0x0004:
            if (bank == 0) {
                uint8_t mask = dev->gpio[0][5];
                pins = (machine_handle_gpio(0, 0xFFFF) >> 8) & 0xFF;
                ret  = (ret & mask) | (pins & ~mask);
            } else
                ret = 0xff;
            break;
        default:
            break;
    }

    pc87317_log("[%04X:%08X] [R] (%04X) Bank %i = %02X\n",
                CS, cpu_state.pc, port, bank, ret);

    return ret;
}

static void
pc87317_gpio_remove(pc87317_t *dev)
{
    if (dev->gpio_base != 0xffff) {
        io_removehandler(dev->gpio_base, 0x0008,
                         pc87317_gpio_read, NULL, NULL, pc87317_gpio_write, NULL, NULL, dev);
        dev->gpio_base = 0xffff;
    }
}

static void
pc87317_gpio_init(pc87317_t *dev, uint16_t addr)
{
    dev->gpio_base = addr;

    io_sethandler(dev->gpio_base, 0x0008,
                  pc87317_gpio_read, NULL, NULL, pc87317_gpio_write, NULL, NULL, dev);
}

/* ------------------------------------------------------------------------
   Power Management (Logisches Geraet 8): Index-/Datenregister.
   Index 00 FER1, 01 FER2, 02 PMC1, 03 PMC2, 04 PMC3, 05 WDTO, 06 WDCF,
   07 WDST, 08-0F ACPI-Basisadressen, 10 ACPI Support (nur Schreiben).
   ------------------------------------------------------------------------ */
static void
pc87317_pm_write(uint16_t port, uint8_t val, void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;

    if (!(port & 1)) {
        dev->pm_idx = val & 0x1f;
        return;
    }

    switch (dev->pm_idx) {
        /* FER1 - Function Enable Register 1. */
        case 0x00:
            dev->pm[0x00] = val;
            kbc_handler(dev);
            fdc_handler(dev);
            lpt_handler(dev);
            serial_handler(dev, 1);
            serial_handler(dev, 0);
            break;

        /* FER2 - Function Enable Register 2 (Bit 3-7: PM1-Ereignis, PM1-Steuerung,
                  GP-Ereignisse, SMI-Befehl, GPIO). */
        case 0x01:
            dev->pm[0x01] = val;
            acpi_handlers(dev);
            gpio_handler(dev);
            break;

        case 0x02: /* PMC1 */
            dev->pm[0x02] = val & 0x79;
            break;

        case 0x03: /* PMC2: Bit 7 (Valid Multiplier Clock) folgt Bit 2. */
            dev->pm[0x03] = val & 0x07;
            break;

        case 0x04: /* PMC3: Bit 0 = PM-Timer-Takt. Bits 7/6 sind Busy-Anzeigen. */
            dev->pm[0x04] = (dev->pm[0x04] & 0xc0) | (val & 0x3f);
            acpi_handlers(dev);
            break;

        case 0x05: /* WDTO */
            dev->pm[0x05] = val;
            break;
        case 0x06: /* WDCF */
            dev->pm[0x06] = val & 0x0f;
            break;
        case 0x07: /* WDST: nur lesbar. */
            break;

        case 0x08: /* PM1 Event Base, Bits 7-0 (Bits 1,0 fest 0). */
            dev->pm[0x08] = val & 0xfc;
            acpi_handlers(dev);
            break;
        case 0x0a: /* PM Timer Base, Bits 7-0 (Bits 1,0 fest 0). */
            dev->pm[0x0a] = val & 0xfc;
            acpi_handlers(dev);
            break;
        case 0x0c: /* PM1 Control Base, Bits 7-0 (Bit 0 fest 0). */
            dev->pm[0x0c] = val & 0xfe;
            acpi_handlers(dev);
            break;
        case 0x0e: /* General Purpose Status Base, Bits 7-0 (Bits 3-0 fest 0). */
            dev->pm[0x0e] = val & 0xf0;
            acpi_handlers(dev);
            break;
        case 0x09: case 0x0b: case 0x0d: case 0x0f:
            dev->pm[dev->pm_idx] = val;
            acpi_handlers(dev);
            break;

        case 0x10: /* ACPI Support Register: Bit 4 = BIOS Global Lock Release. */
            dev->pm[0x10] = val;
            if (val & 0x10) {
                dev->pm1_sts_lo |= 0x20; /* GBL_STS */
                pc87317_sci_update(dev);
            }
            break;

        default:
            break;
    }
}

static uint8_t
pc87317_pm_read(uint16_t port, void *priv)
{
    const pc87317_t *dev = (pc87317_t *) priv;
    uint8_t          ret;

    if (!(port & 1))
        return dev->pm_idx;

    ret = dev->pm[dev->pm_idx];

    switch (dev->pm_idx) {
        case 0x03:
            if (ret & 0x04)
                ret |= 0x80;
            break;
        case 0x10:
            ret = 0x00; /* write-only */
            break;
        default:
            break;
    }

    return ret;
}

static void
pc87317_pm_remove(pc87317_t *dev)
{
    if (dev->pm_base != 0xffff) {
        io_removehandler(dev->pm_base, 0x0002,
                         pc87317_pm_read, NULL, NULL, pc87317_pm_write, NULL, NULL, dev);
        dev->pm_base = 0xffff;
    }
}

static void
pc87317_pm_init(pc87317_t *dev, uint16_t addr)
{
    dev->pm_base = addr;

    io_sethandler(dev->pm_base, 0x0002,
                  pc87317_pm_read, NULL, NULL, pc87317_pm_write, NULL, NULL, dev);
}

/* ------------------------------------------------------------------------
   ACPI-Festregister (Datenblatt Kap. 4.6/4.7).
   Zugriff nur nach Freigabe in FER2 (Bit 3 PM1-Ereignis, Bit 4 PM1-Steuerung,
   Bit 5 GP-Ereignisse, Bit 6 SMI-Befehl); der PM-Timer wird ueber PMC3 Bit 0
   freigegeben. Die SCI-Leitung wird ueber SIOC3 (Index 25h) auf einen IRQ gelegt.
   ------------------------------------------------------------------------ */
static void
pc87317_sci_update(pc87317_t *dev)
{
    uint8_t sel  = (dev->regs[0x25] >> 4) & 0x0f;
    int     irq  = 0;
    int     want = 0;

    switch (sel) {
        case 0x01: case 0x03 ... 0x0c: case 0x0e: case 0x0f:
            irq = sel;
            break;
        default:
            irq = 0;
            break;
    }

    if (dev->pm1_cnt_lo & 0x01) /* SCI_EN */
        want = ((dev->pm1_sts_lo & dev->pm1_en_lo & 0x21) ||
                (dev->pm1_sts_hi & dev->pm1_en_hi & 0x05) ||
                (dev->gp1_sts0 & dev->gp1_en0));

    if (irq != 0) {
        if (want)
            picintlevel(1 << irq, &dev->sci_state);
        else
            picintclevel(1 << irq, &dev->sci_state);
    } else
        dev->sci_state = want;
}

static uint32_t
pc87317_pm_timer_get(void)
{
    return (uint32_t) ((uint64_t) ((double) tsc * (PM_TIMER_FREQ / cpuclock)) & 0xffffff);
}

static double
pc87317_pm_timer_period(void)
{
    uint64_t now  = (uint64_t) ((double) tsc * (PM_TIMER_FREQ / cpuclock));
    uint64_t next = (now + 0x800000ULL) & ~0x7fffffULL;

    return ((double) (next - now) / PM_TIMER_FREQ) * 1000000.0;
}

static void
pc87317_pm_timer_cb(void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;

    /* Bit 23 hat gewechselt -> TMR_STS. */
    dev->pm1_sts_lo |= 0x01;
    pc87317_sci_update(dev);

    if (dev->pm[0x04] & 0x01)
        timer_on_auto(&dev->pm_timer, pc87317_pm_timer_period());
}

static void
pc87317_ev_write(uint16_t port, uint8_t val, void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;

    switch (port & 3) {
        case 0: /* PM1_STS_LOW: Bits 0 und 5, durch Schreiben einer 1 loeschen. */
            dev->pm1_sts_lo &= ~(val & 0x21);
            break;
        case 1: /* PM1_STS_HIGH: Bits 0, 2, 3, 7. */
            dev->pm1_sts_hi &= ~(val & 0x8d);
            break;
        case 2: /* PM1_EN_LOW */
            dev->pm1_en_lo = val & 0x21;
            break;
        case 3: /* PM1_EN_HIGH */
            dev->pm1_en_hi = val & 0x05;
            break;
    }

    pc87317_sci_update(dev);
}

static uint8_t
pc87317_ev_read(uint16_t port, void *priv)
{
    const pc87317_t *dev = (pc87317_t *) priv;

    switch (port & 3) {
        case 0:
            return dev->pm1_sts_lo;
        case 1:
            return dev->pm1_sts_hi;
        case 2:
            return dev->pm1_en_lo;
        default:
            return dev->pm1_en_hi;
    }
}

static void
pc87317_cnt_write(uint16_t port, uint8_t val, void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;

    if (!(port & 1)) {
        dev->pm1_cnt_lo = val & 0x01; /* SCI_EN */
        if (val & 0x04)               /* GBL_RLS -> ACPI Global Lock Release (Status). */
            dev->pm[0x10] |= 0x04;
        pc87317_sci_update(dev);
    } else {
        dev->pm1_cnt_hi = val & 0x1c; /* SLP_TYP (hat keine Wirkung). */
        if (val & 0x20)               /* SLP_EN -> Sleep-Enable-Status; POR nicht emuliert. */
            dev->pm[0x10] |= 0x01;
    }
}

static uint8_t
pc87317_cnt_read(uint16_t port, void *priv)
{
    const pc87317_t *dev = (pc87317_t *) priv;

    return (port & 1) ? dev->pm1_cnt_hi : dev->pm1_cnt_lo;
}

static uint8_t
pc87317_tmr_read(uint16_t port, void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;

    switch (port & 3) {
        case 0: {
            uint32_t t = pc87317_pm_timer_get();

            dev->tmr_latch[0] = t & 0xff;
            dev->tmr_latch[1] = (t >> 8) & 0xff;
            dev->tmr_latch[2] = (t >> 16) & 0xff;
            return dev->tmr_latch[0];
        }
        case 1:
            return dev->tmr_latch[1];
        case 2:
            return dev->tmr_latch[2];
        default:
            return 0x00;
    }
}

static void
pc87317_gp_write(uint16_t port, uint8_t val, void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;

    switch (port & 0x0f) {
        case 0x00: /* GP1_STS0: durch Schreiben einer 1 loeschen. */
            if (dev->pm[0x01] & 0x20)
                dev->gp1_sts0 &= ~val;
            break;
        case 0x04: /* GP1_EN0 */
            if (dev->pm[0x01] & 0x20)
                dev->gp1_en0 = val;
            break;
        case 0x08: /* GP2_EN0 */
            if (dev->pm[0x01] & 0x20)
                dev->gp2_en0 = val;
            break;
        case 0x0c: /* SMI_CMD: jeder Schreibzugriff setzt Bit 5 des ACPI-Support-Registers. */
            if (dev->pm[0x01] & 0x40) {
                dev->smi_cmd = val;
                dev->pm[0x10] |= 0x20;
            }
            break;
        default:
            break;
    }

    pc87317_sci_update(dev);
}

static uint8_t
pc87317_gp_read(uint16_t port, void *priv)
{
    const pc87317_t *dev = (pc87317_t *) priv;

    switch (port & 0x0f) {
        case 0x00:
            return (dev->pm[0x01] & 0x20) ? dev->gp1_sts0 : 0x00;
        case 0x04:
            return (dev->pm[0x01] & 0x20) ? dev->gp1_en0 : 0x00;
        case 0x08:
            return (dev->pm[0x01] & 0x20) ? dev->gp2_en0 : 0x00;
        case 0x0c:
            return (dev->pm[0x01] & 0x40) ? dev->smi_cmd : 0x00;
        default:
            return 0x00;
    }
}

static void
acpi_handlers(pc87317_t *dev)
{
    if (dev->ev_base != 0xffff) {
        io_removehandler(dev->ev_base, 4, pc87317_ev_read, NULL, NULL,
                         pc87317_ev_write, NULL, NULL, dev);
        dev->ev_base = 0xffff;
    }
    if (dev->cnt_base != 0xffff) {
        io_removehandler(dev->cnt_base, 2, pc87317_cnt_read, NULL, NULL,
                         pc87317_cnt_write, NULL, NULL, dev);
        dev->cnt_base = 0xffff;
    }
    if (dev->tmr_base != 0xffff) {
        io_removehandler(dev->tmr_base, 4, pc87317_tmr_read, NULL, NULL,
                         NULL, NULL, NULL, dev);
        dev->tmr_base = 0xffff;
    }
    if (dev->gp_base != 0xffff) {
        io_removehandler(dev->gp_base, 16, pc87317_gp_read, NULL, NULL,
                         pc87317_gp_write, NULL, NULL, dev);
        dev->gp_base = 0xffff;
    }

    if (dev->pm[0x01] & 0x08) {
        dev->ev_base = ((dev->pm[0x09] << 8) | dev->pm[0x08]) & 0xfffc;
        io_sethandler(dev->ev_base, 4, pc87317_ev_read, NULL, NULL,
                      pc87317_ev_write, NULL, NULL, dev);
        pc87317_log("PM1 Event auf %04X\n", dev->ev_base);
    }
    if (dev->pm[0x01] & 0x10) {
        dev->cnt_base = ((dev->pm[0x0d] << 8) | dev->pm[0x0c]) & 0xfffe;
        io_sethandler(dev->cnt_base, 2, pc87317_cnt_read, NULL, NULL,
                      pc87317_cnt_write, NULL, NULL, dev);
        pc87317_log("PM1 Control auf %04X\n", dev->cnt_base);
    }
    if (dev->pm[0x04] & 0x01) {
        dev->tmr_base = ((dev->pm[0x0b] << 8) | dev->pm[0x0a]) & 0xfffc;
        io_sethandler(dev->tmr_base, 4, pc87317_tmr_read, NULL, NULL,
                      NULL, NULL, NULL, dev);
        pc87317_log("PM Timer auf %04X\n", dev->tmr_base);
        if (!timer_is_enabled(&dev->pm_timer))
            timer_on_auto(&dev->pm_timer, pc87317_pm_timer_period());
    } else
        timer_stop(&dev->pm_timer);
    /* GP-Ereignisregister (00h-08h) und SMI_CMD (0Ch) teilen sich den Block; der
       SMI-Befehl wird getrennt ueber FER2 Bit 6 freigegeben. */
    if (dev->pm[0x01] & 0x60) {
        dev->gp_base = ((dev->pm[0x0f] << 8) | dev->pm[0x0e]) & 0xfff0;
        io_sethandler(dev->gp_base, 16, pc87317_gp_read, NULL, NULL,
                      pc87317_gp_write, NULL, NULL, dev);
        pc87317_log("GP-Ereignisse auf %04X\n", dev->gp_base);
    }
}

/* ------------------------------------------------------------------------
   RTC mit drei Baenken und APC, Logisches Geraet 2.
   Datenblatt PC87317, Kap. 4.

   Bank wird ueber Register A (Bits 6-4 = DV2-0) gewaehlt:
       010 = Bank 0 (RTC + 2x64 Byte RAM), 011 = Bank 1 (Century, Alarme,
       oberes RAM), 100 = Bank 2 (APC).
   Bank 0 uebernimmt der normale AT-NVR. In Bank 1/2 wird dessen Handler
   abgeschaltet und dieser Block bedient Port 70h/71h.

   Ablage in der NVR-Datei:
       80h-91h = APC-Register (Bank 2, Index 40h-51h)
       92h     = Century, 93h = Day-of-Month-Alarm, 94h = Month-Alarm
   Das obere RAM (Bank 1, 128 Byte) liegt in "<maschine>.uram" im NVR-Ordner.
   Die Century-/Alarmregister sind nur dann verschiebbar, wenn sie in Bank 1
   liegen (Standard). Eine Verschiebung nach Bank 0 wird nicht abgebildet.
   ------------------------------------------------------------------------ */
#define APC_BASE     0x80
#define APC_CENTURY  0x92
#define APC_DOMALARM 0x93
#define APC_MONALARM 0x94

#define APC_RLR      (APC_BASE + 0x07)
#define APC_DADDR    (APC_BASE + 0x0f)
#define APC_MADDR    (APC_BASE + 0x10)
#define APC_CADDR    (APC_BASE + 0x11)

static uint8_t pc87317_rtc_read(uint16_t port, void *priv);
static void    pc87317_rtc_write(uint16_t port, uint8_t val, void *priv);

static uint8_t
pc87317_rtc_bank_of(uint8_t cra)
{
    switch ((cra >> 4) & 0x07) {
        case 0x03:
            return 1;
        case 0x04:
            return 2;
        default:
            return 0;
    }
}

static void
pc87317_rtc_set_bank(pc87317_t *dev, uint8_t bank)
{
    if (bank == dev->rtc_bank)
        return;

    if (dev->rtc_bank == 0) {
        nvr_at_handler(0, 0x0070, dev->nvr);
        io_sethandler(0x0070, 2, pc87317_rtc_read, NULL, NULL,
                      pc87317_rtc_write, NULL, NULL, dev);
    } else if (bank == 0) {
        io_removehandler(0x0070, 2, pc87317_rtc_read, NULL, NULL,
                         pc87317_rtc_write, NULL, NULL, dev);
        nvr_at_handler(1, 0x0070, dev->nvr);
    }

    dev->rtc_bank = bank;
}

static void
pc87317_uram_path(char *buf, size_t len)
{
    snprintf(buf, len, "%s.uram", machines[machine].internal_name);
}

static void
pc87317_uram_load(pc87317_t *dev)
{
    char  name[128];
    FILE *fp;

    memset(dev->uram, 0x00, sizeof(dev->uram));
    pc87317_uram_path(name, sizeof(name));
    fp = plat_fopen(nvr_path(name), "rb");
    if (fp != NULL) {
        if (fread(dev->uram, 1, sizeof(dev->uram), fp) != sizeof(dev->uram))
            memset(dev->uram, 0x00, sizeof(dev->uram));
        fclose(fp);
    }
}

static void
pc87317_uram_save(pc87317_t *dev)
{
    char  name[128];
    FILE *fp;

    pc87317_uram_path(name, sizeof(name));
    fp = plat_fopen(nvr_path(name), "wb");
    if (fp != NULL) {
        (void) fwrite(dev->uram, 1, sizeof(dev->uram), fp);
        fclose(fp);
    }
}

/* Ordnet einen Bank-1-Index einem der drei verschiebbaren Register zu (0 = keines). */
static uint8_t
pc87317_reloc_reg(pc87317_t *dev, uint8_t idx)
{
    const uint8_t *r = dev->nvr->regs;

    if ((r[APC_CADDR] & 0x80) && (idx == (r[APC_CADDR] & 0x7f)))
        return APC_CENTURY;
    if ((r[APC_DADDR] & 0x80) && (idx == (r[APC_DADDR] & 0x7f)))
        return APC_DOMALARM;
    if ((r[APC_MADDR] & 0x80) && (idx == (r[APC_MADDR] & 0x7f)))
        return APC_MONALARM;

    return 0;
}

static uint8_t
pc87317_apc_read(pc87317_t *dev, uint8_t idx)
{
    uint8_t ret = dev->nvr->regs[APC_BASE + (idx - 0x40)];

    switch (idx) {
        case 0x40: /* APCR1: Bits 0, 3, 5, 6 lesen immer 0. */
            ret &= 0x96;
            break;
        case 0x41: /* APCR2: Bit 7 (Software On) lesen immer 0. */
            ret &= 0x7f;
            break;
        case 0x42: /* APSR: Bits 5-0 werden beim Lesen geloescht. */
            dev->nvr->regs[APC_BASE + 2] &= 0xc0;
            nvr_dosave = 1;
            break;
        case 0x47: /* RLR: Bits 2-0 reserviert. */
            ret &= 0xf8;
            break;
        case 0x4e: /* APSR1: Bit 1 (Switch-On Detect) wird beim Lesen geloescht,
                      Bit 0 = SWITCH-Pin (nicht gedrueckt = 1). */
            dev->nvr->regs[APC_BASE + 0x0e] &= 0xfc;
            ret = (ret & 0x02) | 0x01;
            nvr_dosave = 1;
            break;
        default:
            break;
    }

    return ret;
}

static void
pc87317_apc_write(pc87317_t *dev, uint8_t idx, uint8_t val)
{
    uint8_t *reg = &dev->nvr->regs[APC_BASE + (idx - 0x40)];

    switch (idx) {
        case 0x40: /* APCR1 */
            /* Bit 7 (Power Failure): durch Schreiben einer 1 loeschen. */
            *reg = (val & 0x16) | (*reg & 0x80 & ~val);
            /* Bit 5: Software Off Command -> ONCTL wird inaktiv, der Rechner geht aus.
               Die HP Vectra VL 6/xxx Series 7 schreibt beim Start 28h (Bit 5 und Bit 3 zusammen),
               ohne auszugehen; dort darf Bit 3 deshalb nicht gesetzt sein. */
            if ((val & 0x28) == 0x20) {
                pc87317_uram_save(dev);
                plat_power_off();
            }
            break;
        case 0x41: /* APCR2 */
            *reg = val & 0x7f;
            break;
        case 0x42: /* APSR: nur lesbar */
        case 0x4e: /* APSR1: nur lesbar */
            break;
        case 0x47: /* RLR: einmal gesetzte Bits bleiben bis zum Master Reset */
            *reg |= (val & 0xf8);
            break;
        case 0x4b: /* APCR5: Bit 7 reserviert */
            *reg = val & 0x7f;
            break;
        case 0x4d: /* APCR7: Bits 7-5 reserviert */
            *reg = val & 0x1f;
            break;
        default:
            if (idx <= 0x51)
                *reg = val;
            break;
    }

    nvr_dosave = 1;
}

static uint8_t
pc87317_uram_read(pc87317_t *dev)
{
    const uint8_t rlr = dev->nvr->regs[APC_RLR];

    if (rlr & 0x08)
        return 0xff;
    if ((rlr & 0x10) && (dev->uram_idx < 0x20))
        return 0xff;

    return dev->uram[dev->uram_idx];
}

static void
pc87317_uram_write(pc87317_t *dev, uint8_t val)
{
    const uint8_t rlr = dev->nvr->regs[APC_RLR];

    if ((rlr & 0x08) || (rlr & 0x40))
        return;
    if ((rlr & 0x20) && (dev->uram_idx < 0x20))
        return;

    dev->uram[dev->uram_idx] = val;
}

static uint8_t
pc87317_rtc_read(uint16_t port, void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;
    uint8_t    idx = dev->rtc_idx;
    uint8_t    reloc;

    if (!(port & 1))
        return 0xff;

    if (idx < 0x40)
        return dev->nvr->regs[idx];

    if (dev->rtc_bank == 2)
        return (idx <= 0x51) ? pc87317_apc_read(dev, idx) : 0x00;

    /* Bank 1 */
    if ((reloc = pc87317_reloc_reg(dev, idx)) != 0)
        return dev->nvr->regs[reloc];

    switch (idx) {
        case 0x50:
            return dev->uram_idx;
        case 0x53:
            return pc87317_uram_read(dev);
        default:
            return 0x00;
    }
}

static void
pc87317_rtc_write(uint16_t port, uint8_t val, void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;
    uint8_t    idx = dev->rtc_idx;
    uint8_t    reloc;

    if (!(port & 1)) {
        dev->rtc_idx = val & 0x7f;
        nmi_mask     = (~val & 0x80);
        return;
    }

    if (idx == 0x0a) {
        nvr_reg_write(0x0a, val, dev->nvr);
        pc87317_rtc_set_bank(dev, pc87317_rtc_bank_of(val));
    } else if (idx < 0x40)
        nvr_reg_write(idx, val, dev->nvr);
    else if (dev->rtc_bank == 2) {
        if (idx <= 0x51)
            pc87317_apc_write(dev, idx, val);
    } else if ((reloc = pc87317_reloc_reg(dev, idx)) != 0) {
        dev->nvr->regs[reloc] = val;
        nvr_dosave = 1;
    } else {
        switch (idx) {
            case 0x50:
                dev->uram_idx = val & 0x7f;
                break;
            case 0x53:
                pc87317_uram_write(dev, val);
                break;
            default:
                break;
        }
    }
}

/* Beobachtet Schreibzugriffe auf 70h/71h solange Bank 0 aktiv ist. */
static void
pc87317_rtc_spy_write(uint16_t port, uint8_t val, void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;

    if (dev->rtc_bank != 0)
        return;

    if (!(port & 1))
        dev->rtc_idx = val & 0x7f;
    else if (dev->rtc_idx == 0x0a)
        pc87317_rtc_set_bank(dev, pc87317_rtc_bank_of(val));
}

static void
pc87317_rtc_init(pc87317_t *dev)
{
    uint8_t *r;

    /* Das BIOS schaltet den NVR der Southbridge ab und nutzt diese RTC. Sie muss
       als letzte NVR-Instanz angelegt werden (nur die zuletzt angelegte wird gespeichert). */
    dev->nvr = device_add_params(&nvr_at_device, (void *) (uintptr_t) NVR_AT_ZERO_DEFAULT);

    nvr_bank_set(0, 0, dev->nvr);
    nvr_bank_set(1, 0xff, dev->nvr);
    nvr_at_handler(1, 0x0070, dev->nvr);

    r = dev->nvr->regs;

    /* Nach dem Einschalten ist Bank 0 mit laufendem Oszillator gewaehlt. */
    r[0x0a]       = (r[0x0a] & 0x8f) | 0x20;
    dev->rtc_bank = 0;

    /* Erstes Einschalten (DADDR ist nie 0, wenn schon initialisiert): Standardwerte. */
    if (r[APC_DADDR] == 0x00) {
        r[APC_BASE + 0x02] = 0x01; /* APSR: Timer Match Detect */
        r[APC_BASE + 0x03] = 0xc0; /* Wake-up Wochentag */
        r[APC_BASE + 0x04] = 0xc0; /* Wake-up Tag */
        r[APC_BASE + 0x05] = 0xc0; /* Wake-up Monat */
        r[APC_BASE + 0x06] = 0xc0; /* Wake-up Jahr */
        r[APC_BASE + 0x08] = 0xc0; /* Wake-up Century */
        r[APC_BASE + 0x09] = 0xa0; /* APCR3 */
        r[APC_BASE + 0x0a] = 0x2d; /* APCR4 */
        r[APC_BASE + 0x0b] = 0x2d; /* APCR5 */
        r[APC_BASE + 0x0c] = 0x2d; /* APCR6 */
        r[APC_BASE + 0x0d] = 0x05; /* APCR7 */
        r[APC_DADDR]       = 0xc9;
        r[APC_MADDR]       = 0xca;
        r[APC_CADDR]       = 0xc8;
        r[APC_DOMALARM]    = 0xc0;
        r[APC_MONALARM]    = 0xc0;
    }

    r[APC_BASE]  &= 0x96; /* APCR1: nicht-klebrige Bits loeschen */
    r[APC_RLR]    = 0x00; /* RAM Lock wird beim Master Reset geloescht */

    pc87317_uram_load(dev);

    io_sethandler(0x0070, 2, NULL, NULL, NULL, pc87317_rtc_spy_write, NULL, NULL, dev);
}

/* ------------------------------------------------------------------------
   Logische Geraete
   ------------------------------------------------------------------------ */
static void
kbc_handler(pc87317_t *dev)
{
    uint8_t  active   = (dev->ld_regs[LD_KBD][0x30] & 0x01) &&
                        (dev->pm[0x00] & 0x01);
    uint8_t  active_2 = dev->ld_regs[LD_MOUSE][0x30] & 0x01;
    uint8_t  irq      = (dev->ld_regs[LD_KBD][0x70] & 0x0f);
    uint8_t  irq_2    = (dev->ld_regs[LD_MOUSE][0x70] & 0x0f);
    uint16_t addr     = (dev->ld_regs[LD_KBD][0x60] << 8) |
                        dev->ld_regs[LD_KBD][0x61];
    uint16_t addr_2   = (dev->ld_regs[LD_KBD][0x62] << 8) |
                        dev->ld_regs[LD_KBD][0x63];

    pc87317_log("%02X, %02X, %02X, %02X, %04X, %04X\n",
                active, active_2, irq, irq_2, addr, addr_2);

    if (addr <= 0xfff8) {
        pc87317_log("Enabling KBC #1 on %04X...\n", addr);
        kbc_at_port_handler(0, active, addr, dev->kbc);
    }

    if (addr_2 <= 0xfff8) {
        pc87317_log("Enabling KBC #2 on %04X...\n", addr_2);
        kbc_at_port_handler(1, active, addr_2, dev->kbc);
    }

    kbc_at_set_irq(0, active               ? irq   : 0xffff, dev->kbc);
    kbc_at_set_irq(1, (active && active_2) ? irq_2 : 0xffff, dev->kbc);
}

static void
fdc_handler(pc87317_t *dev)
{
    fdc_remove(dev->fdc);

    uint8_t  active = (dev->ld_regs[LD_FDC][0x30] & 0x01) &&
                      (dev->pm[0x00] & 0x08);
    uint8_t  irq    = (dev->ld_regs[LD_FDC][0x70] & 0x0f);
    uint8_t  dma    = (dev->ld_regs[LD_FDC][0x74] & 0x0f);
    uint16_t addr   = ((dev->ld_regs[LD_FDC][0x60] << 8) |
                       dev->ld_regs[LD_FDC][0x61]) & 0xfff8;

    if (active && (addr <= 0xfff8)) {
        pc87317_log("Enabling FDC on %04X, IRQ %i...\n", addr, irq);
        fdc_set_base(dev->fdc, addr);
        fdc_set_irq(dev->fdc, irq);
        fdc_set_dma_ch(dev->fdc, dma);
    }
}

static void
lpt_handler(pc87317_t *dev)
{
    uint8_t  active = (dev->ld_regs[LD_LPT][0x30] & 0x01) &&
                      (dev->pm[0x00] & 0x10);
    uint8_t  irq    = (dev->ld_regs[LD_LPT][0x70] & 0x0f);
    uint8_t  dma    = (dev->ld_regs[LD_LPT][0x74] & 0x0f);
    uint16_t addr   = (dev->ld_regs[LD_LPT][0x60] << 8) |
                      dev->ld_regs[LD_LPT][0x61];
    uint8_t  mode   = (dev->ld_regs[LD_LPT][0xf0] >> 5) & 0x07;
    uint16_t mask   = 0xfffc;

    if (irq > 15)
        irq = 0xff;

    if (dma >= 4)
        dma = 0xff;

    lpt_port_remove(dev->lpt);

    switch (mode) {
        default:
        case 0x00:
            lpt_set_epp(dev->lpt, 0);
            lpt_set_ecp(dev->lpt, 0);
            lpt_set_ext(dev->lpt, 0);
            break;
        case 0x01:
            lpt_set_epp(dev->lpt, 0);
            lpt_set_ecp(dev->lpt, 0);
            lpt_set_ext(dev->lpt, 1);
            break;
        case 0x02: case 0x03:
            mask = 0xfff8;
            lpt_set_epp(dev->lpt, 1);
            lpt_set_ecp(dev->lpt, 0);
            lpt_set_ext(dev->lpt, 0);
            break;
        case 0x04:
            lpt_set_epp(dev->lpt, 0);
            lpt_set_ecp(dev->lpt, 1);
            lpt_set_ext(dev->lpt, 0);
            break;
        case 0x07:
            mask = 0xfff8;
            lpt_set_epp(dev->lpt, 1);
            lpt_set_ecp(dev->lpt, 1);
            lpt_set_ext(dev->lpt, 0);
            break;
    }

    lpt_set_cfg_regs_enabled(dev->lpt, !!(dev->ld_regs[LD_LPT][0xf0] & 0x10));

    if (active && (addr <= (0xfffc & mask))) {
        pc87317_log("Enabling LPT1 on %04X...\n", addr);
        lpt_port_setup(dev->lpt, addr & mask);
    } else
        lpt_port_setup(dev->lpt, 0xffff);

    lpt_port_irq(dev->lpt, irq);
    lpt_port_dma(dev->lpt, dma);
}

static void
serial_handler(pc87317_t *dev, int uart)
{
    serial_remove(dev->uart[uart]);

    uint8_t  active = (dev->ld_regs[LD_UART1 - uart][0x30] & 0x01) &&
                      (dev->pm[0x00] & (1 << (6 - uart)));
    uint8_t  irq    = (dev->ld_regs[LD_UART1 - uart][0x70] & 0x0f);
    uint16_t addr   = (dev->ld_regs[LD_UART1 - uart][0x60] << 8) |
                      dev->ld_regs[LD_UART1 - uart][0x61];

    if (active && (addr <= 0xfff8)) {
        pc87317_log("Enabling COM%i on %04X...\n", uart + 1, addr);
        serial_setup(dev->uart[uart], addr, irq);
    } else
        serial_setup(dev->uart[uart], 0x0000, irq);
}

static void
gpio_handler(pc87317_t *dev)
{
    pc87317_gpio_remove(dev);

    uint8_t  active = (dev->ld_regs[LD_GPIO][0x30] & 0x01) &&
                      (dev->pm[0x01] & 0x80);
    uint16_t addr   = (dev->ld_regs[LD_GPIO][0x60] << 8) |
                      dev->ld_regs[LD_GPIO][0x61];

    if (active) {
        pc87317_log("Enabling GPIO on %04X...\n", addr);
        pc87317_gpio_init(dev, addr);
    }
}

static void
pm_handler(pc87317_t *dev)
{
    pc87317_pm_remove(dev);

    uint8_t  active = (dev->ld_regs[LD_PM][0x30] & 0x01);
    uint16_t addr   = (dev->ld_regs[LD_PM][0x60] << 8) |
                      dev->ld_regs[LD_PM][0x61];

    if (active) {
        pc87317_log("Enabling power management on %04X...\n", addr);
        pc87317_pm_init(dev, addr);
    }
}

static void
superio_handler(pc87317_t *dev)
{
    if (dev->superio_base != 0x0000)
        io_removehandler(dev->superio_base, 0x0002,
                         pc87317_read, NULL, NULL,
                         pc87317_write, NULL, NULL, dev);

    switch (dev->regs[0x22] & 0x03) {
        default:
            dev->superio_base = 0x0000;
            break;
        case 0x02:
            dev->superio_base = 0x015c;
            break;
        case 0x03:
            dev->superio_base = 0x002e;
            break;
    }

    if (dev->superio_base != 0x0000) {
        pc87317_log("Enabling Super I/O on %04X...\n", dev->superio_base);
        io_sethandler(dev->superio_base, 0x0002,
                      pc87317_read, NULL, NULL,
                      pc87317_write, NULL, NULL, dev);
    }
}

static void
ld_update(pc87317_t *dev, uint8_t ld)
{
    switch (ld) {
        case LD_KBD: case LD_MOUSE:
            kbc_handler(dev);
            break;
        case LD_FDC:
            fdc_handler(dev);
            break;
        case LD_LPT:
            lpt_handler(dev);
            break;
        case LD_UART2:
            serial_handler(dev, 1);
            break;
        case LD_UART1:
            serial_handler(dev, 0);
            break;
        case LD_GPIO:
            gpio_handler(dev);
            break;
        case LD_PM:
            pm_handler(dev);
            break;
        default:
            break;
    }
}

static void
ld_write(pc87317_t *dev, uint8_t ld, uint8_t reg, uint8_t val)
{
    uint8_t *p   = &dev->ld_regs[ld][reg];
    uint8_t  old = *p;

    switch (reg) {
        /* Activate. */
        case 0x30:
            *p = val & 0x01;
            ld_update(dev, ld);
            break;
        /* I/O Range Check. */
        case 0x31:
            if (ld != LD_MOUSE)
                *p = val & 0x03;
            break;
        /* Base Address 0 MSB. */
        case 0x60:
            switch (ld) {
                case LD_KBD: case LD_RTC: case LD_FDC: case LD_UART2:
                case LD_UART1: case LD_GPIO: case LD_PM:
                    *p = val;
                    ld_update(dev, ld);
                    break;
                case LD_LPT:
                    *p = (old & 0xfc) | (val & 0x03);
                    ld_update(dev, ld);
                    break;
                default:
                    break;
            }
            break;
        /* Base Address 0 LSB. */
        case 0x61:
            switch (ld) {
                case LD_KBD:
                    *p = (old & 0x04) | (val & 0xfb);
                    break;
                case LD_RTC:
                    *p = (old & 0x01) | (val & 0xfe);
                    break;
                case LD_FDC:
                    *p = (old & 0x05) | (val & 0xfa);
                    break;
                case LD_LPT:
                    *p = (old & 0x03) | (val & 0xfc);
                    break;
                case LD_UART2: case LD_UART1: case LD_GPIO:
                    *p = (old & 0x07) | (val & 0xf8);
                    break;
                case LD_PM:
                    *p = (old & 0x01) | (val & 0xfe);
                    break;
                default:
                    break;
            }
            if ((ld != LD_MOUSE) && (ld != LD_RTC))
                ld_update(dev, ld);
            break;
        /* Command Base Address (nur KBC). */
        case 0x62:
            if (ld == LD_KBD) {
                *p = val;
                kbc_handler(dev);
            }
            break;
        case 0x63:
            if (ld == LD_KBD) {
                *p = (old & 0x04) | (val & 0xfb);
                kbc_handler(dev);
            }
            break;
        /* Interrupt Select. */
        case 0x70:
            if (ld <= LD_UART1) {
                *p = val & 0x0f;
                ld_update(dev, ld);
            }
            break;
        /* Interrupt Type. */
        case 0x71:
            if (ld <= LD_UART1) {
                if ((ld == LD_KBD) || (ld == LD_MOUSE))
                    *p = (old & 0xfc) | (val & 0x03);
                else
                    *p = (old & 0xfd) | (val & 0x02);
            }
            break;
        /* DMA Channel Select 0. */
        case 0x74:
            if ((ld == LD_FDC) || (ld == LD_LPT) || (ld == LD_UART2)) {
                *p = val;
                ld_update(dev, ld);
            }
            break;
        /* DMA Channel Select 1. */
        case 0x75:
            if (ld == LD_UART2)
                *p = val;
            break;
        /* Configuration Register 0. */
        case 0xf0:
            switch (ld) {
                case LD_KBD: case LD_UART2: case LD_UART1:
                    *p = val;
                    break;
                case LD_FDC:
                    *p = val;
                    fdc_update_densel_polarity(dev->fdc, (val & 0x20) ? 1 : 0);
                    fdc_update_enh_mode(dev->fdc, (val & 0x40) ? 1 : 0);
                    break;
                case LD_LPT:
                    *p = val;
                    lpt_handler(dev);
                    break;
                default:
                    break;
            }
            break;
        /* Drive ID Register (FDC). */
        case 0xf1:
            if (ld == LD_FDC)
                *p = val & 0x0f;
            break;
        default:
            break;
    }
}

static void
pc87317_write(uint16_t port, uint8_t val, void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;
    uint8_t    ld  = dev->regs[0x07];

    if (!(port & 1)) {
        dev->cur_reg = val;
        return;
    }

    pc87317_log("[%04X:%08X] [W] (%04X) %02X:%02X = %02X\n",
                CS, cpu_state.pc, port, ld, dev->cur_reg, val);

    if (dev->cur_reg >= 0x30) {
        if (ld <= LD_MAX)
            ld_write(dev, ld, dev->cur_reg, val);
        return;
    }

    switch (dev->cur_reg) {
        case 0x00:
        case 0x02: case 0x03:
        case 0x06: case 0x07:
            dev->regs[dev->cur_reg] = val;
            break;
        /* SIOC1. Bit 2: 1 = PC-AT-, 0 = PS/2-Laufwerksmodus. */
        case 0x21:
            dev->regs[0x21] = val;
            fdc_toggle_flag(dev->fdc, FDC_FLAG_PS2_MCA, !(val & 0x04));
            break;
        /* SIOC2. Bits 1-0 = BADDR1/0. */
        case 0x22:
            dev->regs[0x22] = val;
            superio_handler(dev);
            break;
        /* Programmable Chip Select Index/Data. */
        case 0x23:
            dev->regs[0x23] = val & 0x0f;
            break;
        case 0x24:
            dev->pcregs[dev->regs[0x23]] = val;
            break;
        /* SIOC3: Bits 7-4 = SCI-IRQ, Bit 3 = SCI-Polaritaet. */
        case 0x25:
            dev->regs[0x25] = val;
            pc87317_sci_update(dev);
            break;
        default:
            break;
    }
}

static uint8_t
pc87317_read(uint16_t port, void *priv)
{
    const pc87317_t *dev = (pc87317_t *) priv;
    uint8_t          ld  = dev->regs[0x07];
    uint8_t          ret = 0xff;

    if (!(port & 1))
        return dev->cur_reg;

    if (dev->cur_reg >= 0x30)
        ret = (ld <= LD_MAX) ? dev->ld_regs[ld][dev->cur_reg] : 0x00;
    else if (dev->cur_reg == 0x24)
        ret = dev->pcregs[dev->regs[0x23]];
    /* Write-only registers. */
    else if ((dev->cur_reg == 0x00) ||
             (dev->cur_reg == 0x02) || (dev->cur_reg == 0x03))
        ret = 0x00;
    else
        ret = dev->regs[dev->cur_reg];

    pc87317_log("[%04X:%08X] [R] (%04X) %02X:%02X = %02X\n",
                CS, cpu_state.pc, port, ld, dev->cur_reg, ret);

    return ret;
}

void
pc87317_reset(void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;

    memset(dev->regs, 0x00, sizeof(dev->regs));
    for (uint16_t i = 0; i < 9; i++)
        memset(dev->ld_regs[i], 0x00, 256);
    memset(dev->pcregs, 0x00, sizeof(dev->pcregs));
    memset(dev->gpio, 0xff, sizeof(dev->gpio));
    memset(dev->pm, 0x00, sizeof(dev->pm));

    dev->regs[0x20] = dev->id;
    dev->regs[0x21] = 0x04;
    dev->regs[0x22] = dev->baddr;

    /* Strap CFG0 = 1: KBC, RTC und FDC sind nach dem Reset aktiv. */
    dev->ld_regs[LD_KBD  ][0x30] = 0x01;
    dev->ld_regs[LD_KBD  ][0x61] = 0x60;
    dev->ld_regs[LD_KBD  ][0x63] = 0x64;
    dev->ld_regs[LD_KBD  ][0x70] = 0x01;
    dev->ld_regs[LD_KBD  ][0x71] = 0x02;
    dev->ld_regs[LD_KBD  ][0x74] = 0x04;
    dev->ld_regs[LD_KBD  ][0x75] = 0x04;
    dev->ld_regs[LD_KBD  ][0xf0] = 0x40;

    dev->ld_regs[LD_MOUSE][0x70] = 0x0c;
    dev->ld_regs[LD_MOUSE][0x71] = 0x02;
    dev->ld_regs[LD_MOUSE][0x74] = 0x04;
    dev->ld_regs[LD_MOUSE][0x75] = 0x04;

    dev->ld_regs[LD_RTC  ][0x30] = 0x01;
    dev->ld_regs[LD_RTC  ][0x61] = 0x70;
    dev->ld_regs[LD_RTC  ][0x70] = 0x08;
    dev->ld_regs[LD_RTC  ][0x74] = 0x04;
    dev->ld_regs[LD_RTC  ][0x75] = 0x04;

    dev->ld_regs[LD_FDC  ][0x30] = 0x01;
    dev->ld_regs[LD_FDC  ][0x60] = 0x03;
    dev->ld_regs[LD_FDC  ][0x61] = 0xf2;
    dev->ld_regs[LD_FDC  ][0x70] = 0x06;
    dev->ld_regs[LD_FDC  ][0x71] = 0x03;
    dev->ld_regs[LD_FDC  ][0x74] = 0x02;
    dev->ld_regs[LD_FDC  ][0x75] = 0x04;
    dev->ld_regs[LD_FDC  ][0xf0] = 0x20;

    dev->ld_regs[LD_LPT  ][0x60] = 0x02;
    dev->ld_regs[LD_LPT  ][0x61] = 0x78;
    dev->ld_regs[LD_LPT  ][0x70] = 0x07;
    dev->ld_regs[LD_LPT  ][0x74] = 0x04;
    dev->ld_regs[LD_LPT  ][0x75] = 0x04;
    dev->ld_regs[LD_LPT  ][0xf0] = 0xf2;

    dev->ld_regs[LD_UART2][0x60] = 0x02;
    dev->ld_regs[LD_UART2][0x61] = 0xf8;
    dev->ld_regs[LD_UART2][0x70] = 0x03;
    dev->ld_regs[LD_UART2][0x71] = 0x03;
    dev->ld_regs[LD_UART2][0x74] = 0x04;
    dev->ld_regs[LD_UART2][0x75] = 0x04;
    dev->ld_regs[LD_UART2][0xf0] = 0x02;

    dev->ld_regs[LD_UART1][0x60] = 0x03;
    dev->ld_regs[LD_UART1][0x61] = 0xf8;
    dev->ld_regs[LD_UART1][0x70] = 0x04;
    dev->ld_regs[LD_UART1][0x71] = 0x03;
    dev->ld_regs[LD_UART1][0x74] = 0x04;
    dev->ld_regs[LD_UART1][0x75] = 0x04;
    dev->ld_regs[LD_UART1][0xf0] = 0x02;

    dev->ld_regs[LD_GPIO ][0x74] = 0x04;
    dev->ld_regs[LD_GPIO ][0x75] = 0x04;

    dev->ld_regs[LD_PM   ][0x74] = 0x04;
    dev->ld_regs[LD_PM   ][0x75] = 0x04;

    dev->gpio[0][0] = 0xff;
    dev->gpio[0][1] = 0x00;
    dev->gpio[0][2] = 0x00;
    dev->gpio[0][3] = 0xff;
    dev->gpio[0][4] = 0xff;
    dev->gpio[0][5] = 0x00;
    dev->gpio[0][6] = 0x00;
    dev->gpio[0][7] = 0xff;
    dev->gpio[1][1] = 0x00;

    dev->pm[0x00] = 0xff; /* FER1 */
    dev->pm[0x01] = 0x87; /* FER2 */
    dev->pm[0x03] = 0x03; /* PMC2 (Taktquelle: Multiplier, CFG0 = 0) */
    dev->pm[0x04] = 0x0e; /* PMC3 */
    dev->pm[0x07] = 0x01; /* WDST */

    dev->gpio_base = dev->pm_base = 0xffff;
    dev->ev_base = dev->cnt_base = dev->tmr_base = dev->gp_base = 0xffff;

    dev->pm1_sts_lo = dev->pm1_sts_hi = 0x00;
    dev->pm1_en_lo = dev->pm1_en_hi = 0x00;
    dev->pm1_cnt_lo = dev->pm1_cnt_hi = 0x00;
    dev->gp1_sts0 = dev->gp1_en0 = dev->gp2_en0 = 0x00;
    dev->smi_cmd = 0x00;
    timer_stop(&dev->pm_timer);
    pc87317_sci_update(dev);

    /*
        0 = 360 rpm @ 500 kbps for 3.5"
        1 = Default, 300 rpm @ 500, 300, 250, 1000 kbps for 3.5"
    */
    fdc_toggle_flag(dev->fdc, FDC_FLAG_PS2_MCA, 0);
    fdc_reset(dev->fdc);

    kbc_handler(dev);
    fdc_handler(dev);
    lpt_handler(dev);
    serial_handler(dev, 0);
    serial_handler(dev, 1);
    gpio_handler(dev);
    pm_handler(dev);
    acpi_handlers(dev);
    superio_handler(dev);
}

static void
pc87317_close(void *priv)
{
    pc87317_t *dev = (pc87317_t *) priv;

    if (dev->nvr != NULL)
        pc87317_uram_save(dev);

    free(dev);
}

static void *
pc87317_init(const device_t *info)
{
    pc87317_t *dev = (pc87317_t *) calloc(1, sizeof(pc87317_t));

    dev->id = info->local & 0xff;

    dev->fdc = device_add_params(&fdc_at_nsc_device, (void *) FDC_FLAG_PNP);

    dev->uart[0] = device_add_inst(&ns16550_device, 1);
    dev->uart[1] = device_add_inst(&ns16550_device, 2);

    dev->lpt     = device_add_inst(&lpt_port_device, 1);
    lpt_set_cnfga_readout(dev->lpt, 0x14);

    switch (info->local & PCX730X_KBC) {
        case PCX730X_AMI:
        default:
            dev->kbc = device_add_params(&kbc_at_device, (void *) (KBC_VEN_AMI | 0x00003500));
            break;
        case PCX730X_PHOENIX_42:
            dev->kbc = device_add_params(&kbc_at_device, (void *) (KBC_VEN_PHOENIX | 0x00013700));
            break;
        case PCX730X_PHOENIX_42I:
            dev->kbc = device_add_params(&kbc_at_device, (void *) (KBC_VEN_PHOENIX | 0x00041600));
            break;
    }

    if (info->local & PCX730X_15C)
        dev->baddr = 0x02;
    else
        dev->baddr = 0x03;

    timer_add(&dev->pm_timer, pc87317_pm_timer_cb, dev, 0);

    pc87317_rtc_init(dev);

    pc87317_reset(dev);

    return dev;
}

const device_t pc87317_device = {
    .name          = "National Semiconductor PC87317 Super I/O",
    .internal_name = "pc87317",
    .flags         = 0,
    .local         = 0x1d0,
    .init          = pc87317_init,
    .close         = pc87317_close,
    .reset         = pc87317_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

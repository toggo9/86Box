/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Intel 82350 EISA chip set: the 82357 Integrated System
 *          Peripheral (ISP) and the 82358 EISA Bus Controller (EBC).
 *
 *          The ISP is the EISA south bridge of its day: two DMA
 *          controllers with the EISA extensions, two interrupt
 *          controllers with edge/level control, two timers (the second
 *          one at 0048h carries the fail-safe timer, whose output is an
 *          NMI, and the speed control counter) and the extended NMI
 *          logic at 0461h. The 82374 ESC that followed it keeps the same
 *          register set, so that is what this follows. The EBC has no
 *          register software can reach.
 *
 *          The 82350 has no memory controller; the boards that use it
 *          bring their own, and with it their own registers. Neither does
 *          the ISP hold the EISA configuration RAM: that is a battery
 *          backed SRAM on the board. Almost every board puts it where
 *          Compaq did, a page register at 0C00h and a 256 byte window at
 *          0800h, so that is offered here for the boards that want it.
 *
 * Authors: Michael Pratte, <mpratte@makefox.group>
 *
 *          Copyright 2026 Michael Pratte.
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
#include <86box/mem.h>
#include <86box/dma.h>
#include <86box/pic.h>
#include <86box/pit.h>
#include <86box/pit_fast.h>
#include <86box/nmi.h>
#include <86box/nvr.h>
#include <86box/eisa.h>
#include <86box/machine.h>
#include <86box/plat_unused.h>
#include <86box/chipset.h>

#ifdef ENABLE_I82350_LOG
int i82350_do_log = ENABLE_I82350_LOG;

static void
i82350_log(const char *fmt, ...)
{
    va_list ap;

    if (i82350_do_log) {
        va_start(ap, fmt);
        pclog_ex(fmt, ap);
        va_end(ap);
    }
}
#else
#    define i82350_log(fmt, ...)
#endif

#define CRAM_SIZE 8192

typedef struct i82350_t {
    /* NMI status and control at 0461h, the EISA extension of port B. */
    uint8_t nmi_ext;

    /* The configuration RAM on the board, when there is one. */
    int      has_cram;
    uint8_t  cram[CRAM_SIZE];
    uint8_t  cram_page;
    char     cram_file[64];

    uint8_t board_id[4];
} i82350_t;

static i82350_t *i82350_inst = NULL;

static const uint8_t i82350_cram_tag[8] = { 'E', 'I', 'S', 'A', 'C', 'F', 'G', 0x02 };

static void
i82350_cram_load(i82350_t *dev)
{
    FILE   *fp;
    uint8_t tag[sizeof(i82350_cram_tag)];

    fp = nvr_fopen(dev->cram_file, "rb");
    if (fp == NULL)
        return;

    if ((fread(dev->cram, 1, sizeof(dev->cram), fp) != sizeof(dev->cram)) ||
        (fread(tag, 1, sizeof(tag), fp) != sizeof(tag)) ||
        memcmp(tag, i82350_cram_tag, sizeof(tag)))
        memset(dev->cram, 0, sizeof(dev->cram));

    fclose(fp);
}

static void
i82350_cram_save(i82350_t *dev)
{
    FILE *fp;

    fp = nvr_fopen(dev->cram_file, "wb");
    if (fp == NULL)
        return;

    fwrite(dev->cram, 1, sizeof(dev->cram), fp);
    fwrite(i82350_cram_tag, 1, sizeof(i82350_cram_tag), fp);
    fclose(fp);
}

/* The second timer's counter 0 is the fail-safe timer; running out is an
   NMI when 0461h bit 2 allows it. */
static void
i82350_fail_safe(int new_out, int old_out, UNUSED(void *priv))
{
    i82350_t *dev = i82350_inst;

    if ((dev == NULL) || !new_out || old_out || !(dev->nmi_ext & 0x04))
        return;

    i82350_log("ISP: the fail-safe timer ran out\n");
    dev->nmi_ext |= 0x80;
    nmi            = 1;
    nmi_auto_clear = 1;
}

static void
i82350_write(uint16_t port, uint8_t val, void *priv)
{
    i82350_t *dev = (i82350_t *) priv;

    switch (port) {
        case 0x0461:
            /* Bits 3:0 are the enables and the software NMI; the status
               bits above them are read only. Clearing an enable also
               clears the status it gates. */
            dev->nmi_ext = (dev->nmi_ext & 0xf0) | (val & 0x0f);
            if (!(val & 0x02))
                dev->nmi_ext &= ~0x20;
            if (!(val & 0x04))
                dev->nmi_ext &= ~0x80;
            if (!(val & 0x08))
                dev->nmi_ext &= ~0x40;
            if (!(dev->nmi_ext & 0xe0))
                nmi = 0;
            break;

        case 0x0462:
            /* Software NMI: any write raises it when 0461h bit 1 allows. */
            if (dev->nmi_ext & 0x02) {
                dev->nmi_ext |= 0x20;
                nmi            = 1;
                nmi_auto_clear = 1;
            }
            break;

        case 0x0c00:
            dev->cram_page = val & 0x1f;
            break;

        case 0x0800 ... 0x08ff:
            dev->cram[(dev->cram_page << 8) | (port & 0xff)] = val;
            break;

        default:
            break;
    }
}

static uint8_t
i82350_read(uint16_t port, void *priv)
{
    const i82350_t *dev = (i82350_t *) priv;
    uint8_t         ret = 0xff;

    switch (port) {
        case 0x0461:
            ret = dev->nmi_ext;
            break;

        case 0x0c00:
            ret = dev->cram_page;
            break;

        case 0x0800 ... 0x08ff:
            ret = dev->cram[(dev->cram_page << 8) | (port & 0xff)];
            break;

        case 0x0c80 ... 0x0c83:
            ret = dev->board_id[port & 3];
            break;

        default:
            break;
    }

    return ret;
}

void
i82350_set_board_id(const char *mfg, uint16_t product, uint8_t rev)
{
    i82350_t *dev = i82350_inst;

    if (dev == NULL)
        return;

    eisa_make_id(dev->board_id, mfg, product, rev);
    eisa_set_board_id(dev->board_id);
}

static void
i82350_reset(void *priv)
{
    i82350_t *dev = (i82350_t *) priv;

    dev->nmi_ext   = 0x00;
    dev->cram_page = 0x00;

    if (pit_devs[1].data != NULL) {
        pit_devs[1].set_gate(pit_devs[1].data, 0, 1);
        pit_devs[1].set_gate(pit_devs[1].data, 1, 1);
    }
}

static void
i82350_close(void *priv)
{
    i82350_t *dev = (i82350_t *) priv;

    if (dev->has_cram)
        i82350_cram_save(dev);

    i82350_inst = NULL;
    free(dev);
}

static void *
i82350_init(const device_t *info)
{
    i82350_t *dev = (i82350_t *) calloc(1, sizeof(i82350_t));

    i82350_inst   = dev;
    dev->has_cram = !!(info->local & 1);

    /* The ISP's EISA extensions to the DMA and interrupt controllers. */
    dma_set_params(1, 0xffffffff);
    dma_ext_mode_init();
    dma_high_page_init();
    dma_eisa_init();

    pic_elcr_set_enabled(1);
    pic_elcr_io_handler(1);

    /* The second timer at 0048h, of the same kind as the first. */
    if (pit_devs[0].set_out_func == pit_fast_intf.set_out_func) {
        pit_devs[1]      = pit_fast_intf;
        pit_devs[1].data = device_add(&i8254_sec_fast_device);
    } else {
        pit_devs[1]      = pit_classic_intf;
        pit_devs[1].data = device_add(&i8254_sec_device);
    }
    pit_devs[1].set_gate(pit_devs[1].data, 0, 1);
    pit_devs[1].set_gate(pit_devs[1].data, 1, 1);
    pit_devs[1].set_out_func(pit_devs[1].data, 0, i82350_fail_safe);

    io_sethandler(0x0461, 0x0002, i82350_read, NULL, NULL, i82350_write, NULL, NULL, dev);
    io_sethandler(0x0c80, 0x0004, i82350_read, NULL, NULL, NULL, NULL, NULL, dev);

    if (dev->has_cram) {
        io_sethandler(0x0c00, 0x0001, i82350_read, NULL, NULL, i82350_write, NULL, NULL, dev);
        io_sethandler(0x0800, 0x0100, i82350_read, NULL, NULL, i82350_write, NULL, NULL, dev);

        snprintf(dev->cram_file, sizeof(dev->cram_file), "%s_eisa.nvr",
                 machine_get_internal_name());
        i82350_cram_load(dev);
    }

    /* Until the machine names itself. */
    memset(dev->board_id, 0xff, sizeof(dev->board_id));

    i82350_reset(dev);

    return dev;
}

const device_t i82350_device = {
    .name          = "Intel 82350 (82357 ISP, 82358 EBC)",
    .internal_name = "i82350",
    .flags         = 0,
    .local         = 0,
    .init          = i82350_init,
    .close         = i82350_close,
    .reset         = i82350_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

const device_t i82350_cram_device = {
    .name          = "Intel 82350 (82357 ISP, 82358 EBC) with configuration RAM",
    .internal_name = "i82350_cram",
    .flags         = 0,
    .local         = 1,
    .init          = i82350_init,
    .close         = i82350_close,
    .reset         = i82350_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

/*
 * Dell OptiPlex XL 5xx system board: indexed register file at E8h/E9h.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/io.h>
#include <86box/device.h>
#include <86box/machine.h>
#include <86box/chipset.h>
#include <86box/plat_unused.h>

typedef struct dell_xl_board_t {
    uint8_t index;
    uint8_t regs[256];
} dell_xl_board_t;

static void
dell_xl_board_write(uint16_t addr, uint8_t val, void *priv)
{
    dell_xl_board_t *dev = (dell_xl_board_t *) priv;

    if (addr & 1)
        dev->regs[dev->index] = val;
    else
        dev->index = val;
}

static uint8_t
dell_xl_board_read(uint16_t addr, void *priv)
{
    const dell_xl_board_t *dev = (dell_xl_board_t *) priv;

    return (addr & 1) ? dev->regs[dev->index] : dev->index;
}

static void
dell_xl_board_reset(void *priv)
{
    dell_xl_board_t *dev = (dell_xl_board_t *) priv;

    dev->index = 0x00;
    memset(dev->regs, 0x00, 256);
    dev->regs[0x09] = 0x02;
}

static void
dell_xl_board_close(void *priv)
{
    free(priv);
}

static void *
dell_xl_board_init(UNUSED(const device_t *info))
{
    dell_xl_board_t *dev = (dell_xl_board_t *) calloc(1, sizeof(dell_xl_board_t));

    dell_xl_board_reset(dev);
    io_sethandler(0x00e8, 0x0002, dell_xl_board_read, NULL, NULL, dell_xl_board_write, NULL, NULL, dev);

    return dev;
}

const device_t dell_xl_board_device = {
    .name          = "Dell OptiPlex XL System Board",
    .internal_name = "dell_xl_board",
    .flags         = 0,
    .local         = 0,
    .init          = dell_xl_board_init,
    .close         = dell_xl_board_close,
    .reset         = dell_xl_board_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

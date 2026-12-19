#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <time.h>
#define HAVE_STDARG_H
#include <86box/86box.h>
#include <86box/io.h>
#include <86box/timer.h>
#include <86box/nmi.h>
#include <86box/mem.h>
#include <86box/pit.h>
#include <86box/rom.h>
#include <86box/device.h>
#include <86box/nvr.h>
#include <86box/keyboard.h>
#include <86box/mouse.h>
#include <86box/gameport.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/hdc.h>
#include <86box/video.h>
#include <86box/machine.h>
#include <86box/plat_unused.h>

#define EUROPC_DEBUG 0 /* current debugging level */

typedef struct bigjim_t {
    uint16_t base;

    uint8_t regs[16];
    uint8_t toggle;
} bigjim_t;

static void jim_set(bigjim_t *sys, uint8_t reg, uint8_t val);
static void jim_write(uint16_t addr, uint8_t val, void *priv);
static uint8_t jim_read(uint16_t addr, void *priv);

/* Execute a JIM control command. */
static void
jim_set(bigjim_t *sys, uint8_t reg, uint8_t val)
{
    switch (reg) {
        case 0: /* MISC control (WO) */
            // bit0: enable MOUSE
            // bit1: enable joystick
            break;

        case 2: /* AGA control */
            if (!(val & 0x80)) {
                /* Reset AGA. */
                break;
            }

            switch (val) {
                case 0x1f: /* 0001 1111 */
                case 0x0b: /* 0000 1011 */
#if 0
                    europc_jim.mode=AGA_MONO;
#endif
                    break;

                case 0x18: /* 0001 1000 */
                case 0x1a: /* 0001 1010 */
#if 0
                    europc_jim.mode=AGA_COLOR;
#endif
                    break;

                case 0x0e: /* 0000 1100 */
                    /*80 columns? */
                    break;

                case 0x0d: /* 0000 1011 */
                    /*40 columns? */
                    break;

                default:
#if 0
                    europc_jim.mode=AGA_OFF;
#endif
                    break;
            }
            break;

        case 4: /* CPU Speed control */
            switch (val & 0xc0) {
                case 0x00: /* 4.77 MHz */
#if 0
                    cpu_set_clockscale(0, 1.0/2);
#endif
                    break;

                case 0x40: /* 7.16 MHz */
#if 0
                    cpu_set_clockscale(0, 3.0/4);
#endif
                    break;

                default: /* 9.54 MHz */
#if 0
                    cpu_set_clockscale(0, 1);break;
#endif
                    break;
            }
            break;

        default:
            break;
    }

    sys->regs[reg] = val;
}

/* Write to one of the JIM registers: 250h..253h, mirrored at 254h..257h. */
static void
jim_write(uint16_t addr, uint8_t val, void *priv)
{
    bigjim_t *sys = (bigjim_t *) priv;

    if ((addr & 0x000f) < 0x08)
        jim_set(sys, addr & 0x03, val);
}

/* Read from one of the JIM registers. */
static uint8_t
jim_read(uint16_t addr, void *priv)
{
    bigjim_t *sys = (bigjim_t *) priv;
    uint8_t   ret = 0xff;

    if ((addr & 0x000f) < 0x08)
        ret = sys->regs[addr & 0x03];

    return ret;
}

/* Free-running status port at base - 20h: bit 7 changes with every read. */
static uint8_t
jim_status_read(UNUSED(uint16_t addr), void *priv)
{
    bigjim_t *sys = (bigjim_t *) priv;

    sys->toggle ^= 0x80;

    return sys->toggle;
}

static void *
bigjim_init(UNUSED(const device_t *info))
{
    bigjim_t *dev;

    dev = calloc(1, sizeof(bigjim_t));

    dev->base = device_get_config_hex16("base");

    io_sethandler(dev->base, 16,
                  jim_read, NULL, NULL,
                  jim_write, NULL, NULL,
                  dev);
    io_sethandler(dev->base - 0x20, 1,
                  jim_status_read, NULL, NULL,
                  NULL, NULL, NULL,
                  dev);

    return dev;
}

static const device_config_t bigjim_config[] = {
    {
        .name           = "base",
        .description    = "BIGJIM I/O Base",
        .type           = CONFIG_HEX16,
        .default_string = NULL,
        .default_int    = 0x0250,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = {
            { .description = "250h", .value = 0x0250 },
            { .description = "350h", .value = 0x0350 },
            { .description = "" }
        },
        .bios           = { { 0 } }
    },
    { .name = "", .description = "", .type = CONFIG_END }
};

const device_t bigjim_device = {
    .name          = "Schneider BIGJIM",
    .internal_name = "bigjim",
	.flags         = 0,
    .local         = 0,
    .init          = bigjim_init,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = bigjim_config
};
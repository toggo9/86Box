#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/mem.h>
#include <86box/io.h>
#include <86box/rom.h>
#include <86box/device.h>
#include <86box/pci.h>
#include <86box/chipset.h>
#include <86box/hdc.h>
#include <86box/hdc_ide.h>
#include <86box/keyboard.h>
#include <86box/flash.h>
#include <86box/sio.h>
#include <86box/video.h>
#include <86box/plat_unused.h>
#include <86box/timer.h>
#include <86box/nvr.h>
#include <86box/plat.h>
#include <86box/i2c.h>
#include <86box/spd.h>
#include <86box/machine.h>
#include "cpu.h"

static void
dp_cmos_cap_out(UNUSED(uint16_t port), UNUSED(uint8_t val), UNUSED(void *priv))
{
    nvr_t *nvr = (nvr_t *) device_get_priv(&nvr_at_device);

    if ((nvr != NULL) && (nvr->regs[0x31] > 0x3c)) {
        nvr->regs[0x31] = 0x3c;
        nvr->regs[0x30] = 0x00;
    }
}

static void *
dp_cmos_cap_init(UNUSED(const device_t *info))
{
    io_sethandler(0x0070, 0x0002, NULL, NULL, NULL, dp_cmos_cap_out, NULL, NULL, NULL);
    return (void *) &dp_cmos_cap_init;
}

static void
dp_cmos_cap_close(UNUSED(void *priv))
{
    io_removehandler(0x0070, 0x0002, NULL, NULL, NULL, dp_cmos_cap_out, NULL, NULL, NULL);
}

const device_t dp_cmos_cap_device = {
    .name          = "Compaq Deskpro 2000 CMOS 30h/31h (15-MB-Kappung)",
    .internal_name = "dp_cmos_cap",
    .flags         = 0,
    .local         = 0,
    .init          = dp_cmos_cap_init,
    .close         = dp_cmos_cap_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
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
#include <86box/timer.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/fdc_ext.h>
#include <86box/hdc.h>
#include <86box/hdc_ide.h>
#include <86box/keyboard.h>
#include <86box/flash.h>
#include <86box/sio.h>
#include <86box/hwm.h>
#include <86box/spd.h>
#include <86box/video.h>
#include "cpu.h"
#include <86box/machine.h>
#include <86box/thread.h>
#include <86box/network.h>
#include <86box/sound.h>
#include <86box/clock.h>
#include <86box/snd_ac97.h>
#include <86box/scsi.h>
#include <86box/scsi_aic7890.h>

static void
d963_fdc_default(void)
{
    outb(0x3f0, 0x55);
    outb(0x3f0, 0x55);
    outb(0x3f0, 0x20);
    outb(0x3f1, 0xfc);
    outb(0x3f0, 0xaa);
}

static void *
d963_fdc_init(const device_t *info)
{
    d963_fdc_default();

    return (void *) &d963_fdc_default;
}

static void
d963_fdc_close(void *priv)
{
}

static void
d963_fdc_reset(void *priv)
{
    d963_fdc_default();
}

const device_t d963_fdc_device = {
    .name          = "SNI D963 FDC Default",
    .internal_name = "d963_fdc",
    .flags         = 0,
    .local         = 0,
    .init          = d963_fdc_init,
    .close         = d963_fdc_close,
    .reset         = d963_fdc_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

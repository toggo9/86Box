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
#include <86box/timer.h>
#include <86box/nvr.h>
#include "cpu.h"
#include <86box/machine.h>

/* Der FDC37C669 dieses Boards steht nach dem Reset auf "Diskettencontroller aktiv bei
   3F0h" (Konfiguration ueber Pins). Das BIOS prueft den Controller VOR der Konfiguration
   des Chips; ohne aktiven Controller wird kein Diskettenlaufwerk erkannt. Nach jedem
   Reset wird deshalb Register 20h (FDC-Adresse) auf FCh gesetzt. */
static void
d970_fdc_default(void)
{
    outb(0x3f0, 0x55);
    outb(0x3f0, 0x55);
    outb(0x3f0, 0x20);
    outb(0x3f1, 0xfc);
    outb(0x3f0, 0xaa);
}

static void *
d970_fdc_init(const device_t *info)
{
    d970_fdc_default();

    return (void *) &d970_fdc_default;
}

static void
d970_fdc_close(void *priv)
{
}

static void
d970_fdc_reset(void *priv)
{
    d970_fdc_default();
}

const device_t d970_fdc_device = {
    .name          = "SNI D970 FDC Default",
    .internal_name = "d970_fdc",
    .flags         = 0,
    .local         = 0,
    .init          = d970_fdc_init,
    .close         = d970_fdc_close,
    .reset         = d970_fdc_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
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

typedef struct d970_asic_t {
    uint8_t regs[256];
} d970_asic_t;

static uint8_t
d970_asic_read(int func, int addr, int len, void *priv)
{
    const d970_asic_t *dev = (d970_asic_t *) priv;

    if (func != 0)
        return 0xff;

    /* Register 41h Bit 3: Flash-Schreibschutz freigegeben (Jumper-Zustand),
       wird von FLASHBIO ueber INT 15h AX=FB05h abgefragt. */
    if ((addr & 0xff) == 0x41)
        return dev->regs[0x41] | 0x08;

    return dev->regs[addr & 0xff];
}

static void
d970_asic_write(int func, int addr, int len, uint8_t val, void *priv)
{
    d970_asic_t *dev = (d970_asic_t *) priv;

    if (func != 0)
        return;

    switch (addr & 0xff) {
        case 0x45:
            dev->regs[0x45] = val;
            {
                /* Bit 3 schaltet A17, Bit 4 schaltet A18 des 512-KB-Flash (0 = vertauscht). */
                const uint32_t sw = ((val & 0x08) ? 0x00000 : 0x20000) ^ ((val & 0x10) ? 0x00000 : 0x40000);
                sst_flash_set_swap(sw, sw);
            }
            break;
        default:
            if ((addr & 0xff) >= 0x40 && (addr & 0xff) <= 0x79)
                dev->regs[addr & 0xff] = val;
            break;
    }
}

static void *
d970_asic_init(const device_t *info)
{
    d970_asic_t *dev = (d970_asic_t *) calloc(1, sizeof(d970_asic_t));
    uint8_t      slot;

    dev->regs[0x00] = 0x0a;
    dev->regs[0x01] = 0x11;
    dev->regs[0x02] = 0x05;
    dev->regs[0x0a] = 0x80;
    dev->regs[0x0b] = 0x06;
    dev->regs[0x45] = 0xff;
    dev->regs[0x46] = 0xff;

    pci_add_card(PCI_ADD_BRIDGE, d970_asic_read, d970_asic_write, dev, &slot);

    return dev;
}

static void
d970_asic_close(void *priv)
{
    free(priv);
}

const device_t d970_asic_device = {
    .name          = "SNI D970 Board-ASIC",
    .internal_name = "d970_asic",
    .flags         = DEVICE_PCI,
    .local         = 0,
    .init          = d970_asic_init,
    .close         = d970_asic_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
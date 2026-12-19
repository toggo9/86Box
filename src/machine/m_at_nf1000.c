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
#include <86box/spd.h>
#include <86box/video.h>
#include <86box/machine.h>
#include <86box/i2c.h>

/* Minimale SMBus-Slaves (Security-/Asset-Control-Bausteine, 7-Bit-Adressen
   0x5C und 0x55). Das BIOS fragt sie dauernd ab. Register werden nur
   gespeichert und zurueckgegeben; Register 6 des Bausteins 0x5C meldet
   "Hardware vorhanden" (Bits 0/1). */
typedef struct nf1000_sm_t {
    uint8_t regs[256];
    uint8_t ptr;
    uint8_t state;
} nf1000_sm_t;

static nf1000_sm_t nf1000_sm[2];

static uint8_t
nf1000_sm_start(void *bus, uint8_t addr, uint8_t read, void *priv)
{
    nf1000_sm_t *d = (nf1000_sm_t *) priv;
    (void) bus; (void) addr;
    if (!read)
        d->state = 0;
    return 1;
}

static uint8_t
nf1000_sm_read(void *bus, uint8_t addr, void *priv)
{
    nf1000_sm_t *d = (nf1000_sm_t *) priv;
    (void) bus; (void) addr;
    return d->regs[d->ptr];
}

static uint8_t
nf1000_sm_write(void *bus, uint8_t addr, uint8_t data, void *priv)
{
    nf1000_sm_t *d = (nf1000_sm_t *) priv;
    (void) bus; (void) addr;
    if (d->state == 0) {
        d->ptr   = data;
        d->state = 1;
    } else
        d->regs[d->ptr] = data;
    return 1;
}

int
machine_at_nf1000_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/nf1000/BIOS.ROM", 0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0f, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      3, 4, 1, 2);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX3 | FDC37XXXX_370));
    device_add(&sst_flash_39sf020_device);
    memset(nf1000_sm, 0, sizeof(nf1000_sm));
    nf1000_sm[0].regs[0x06] = 0x03;
    i2c_sethandler(i2c_smbus, 0x5c, 1, nf1000_sm_start, nf1000_sm_read, nf1000_sm_write, NULL, &nf1000_sm[0]);
    i2c_sethandler(i2c_smbus, 0x55, 1, nf1000_sm_start, nf1000_sm_read, nf1000_sm_write, NULL, &nf1000_sm[1]);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    return ret;
}

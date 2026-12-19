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
#include <86box/chipset.h>
#include <86box/hdc.h>
#include <86box/hdc_ide.h>
#include <86box/keyboard.h>
#include <86box/flash.h>
#include <86box/sio.h>
#include <86box/sound.h>
#include <86box/hwm.h>
#include <86box/video.h>
#include <86box/spd.h>
#include <86box/i2c.h>
#include "cpu.h"
#include <86box/machine.h>
#include <86box/timer.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/nvr.h>
#include <86box/scsi_ncr53c8xx.h>
#include <86box/thread.h>
#include <86box/network.h>
#include <86box/pci.h>
#include <86box/acpi.h>

/* Serial EEPROM of the Deskpro (ownership tag etc.). The BIOS bit-bangs it through the
   GPIO pins of the VT82C586B (GPIO1 = SDA, GPIO2 = SCL). Four 24C02-like pages
   (I2C addresses 0x50-0x53) are kept in a file in the nvr directory. */
#define DESKPRO_EEPROM_SIZE 1024

typedef struct deskpro_eeprom_t {
    void       *i2c;
    void       *eeprom;
    pc_timer_t  timer;
    uint8_t     data[DESKPRO_EEPROM_SIZE];
    uint8_t     saved[DESKPRO_EEPROM_SIZE];
} deskpro_eeprom_t;

static void
deskpro_eeprom_save(deskpro_eeprom_t *dev)
{
    FILE *fp;

    if (!memcmp(dev->data, dev->saved, sizeof(dev->data)))
        return;

    fp = nvr_fopen("deskpro4000.eeprom", "wb");
    if (fp != NULL) {
        fwrite(dev->data, 1, sizeof(dev->data), fp);
        fclose(fp);
    }
    memcpy(dev->saved, dev->data, sizeof(dev->data));
}

static void
deskpro_eeprom_timer(void *priv)
{
    deskpro_eeprom_t *dev = (deskpro_eeprom_t *) priv;

    deskpro_eeprom_save(dev);
    timer_on_auto(&dev->timer, 1000000.0);
}

static void *
deskpro_eeprom_init(const device_t *info)
{
    deskpro_eeprom_t *dev = (deskpro_eeprom_t *) calloc(1, sizeof(deskpro_eeprom_t));
    FILE             *fp;
    (void) info;

    memset(dev->data, 0xff, sizeof(dev->data));
    fp = nvr_fopen("deskpro4000.eeprom", "rb");
    if (fp != NULL) {
        if (fread(dev->data, 1, sizeof(dev->data), fp) != sizeof(dev->data))
            memset(dev->data, 0xff, sizeof(dev->data));
        fclose(fp);
    }
    memcpy(dev->saved, dev->data, sizeof(dev->saved));

    dev->i2c    = i2c_gpio_init("deskpro_eeprom");
    dev->eeprom = i2c_eeprom_init(i2c_gpio_get_bus(dev->i2c), 0x50, dev->data, sizeof(dev->data), 1);

    /* Wire it to the GPIO pins of the southbridge (SDA = GPIO1, SCL = GPIO2). */
    acpi_gpio_i2c      = dev->i2c;
    acpi_gpio_i2c_swap = 1;

    timer_add(&dev->timer, deskpro_eeprom_timer, dev, 0);
    timer_on_auto(&dev->timer, 1000000.0);

    return dev;
}

static void
deskpro_eeprom_close(void *priv)
{
    deskpro_eeprom_t *dev = (deskpro_eeprom_t *) priv;

    deskpro_eeprom_save(dev);
    acpi_gpio_i2c      = NULL;
    acpi_gpio_i2c_swap = 0;
    i2c_eeprom_close(dev->eeprom);
    i2c_gpio_close(dev->i2c);
    free(dev);
}

const device_t deskpro_eeprom_device = {
    .name          = "Compaq Deskpro Serial EEPROM",
    .internal_name = "deskpro_eeprom",
    .flags         = 0,
    .local         = 0,
    .init          = deskpro_eeprom_init,
    .close         = deskpro_eeprom_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
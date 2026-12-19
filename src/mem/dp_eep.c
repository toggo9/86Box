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

/* CPU-Wahlschalter (SW1): 4-Bit-Code, den das BIOS ueber Port E8h Bit 0-3 liest. Aus der BIOS-Tabelle
   bei F000:EF02 rueckentwickelt: Bit 1-0 = Bus-Takt (0 = 50, 1 = 66, 2 = 60, 3 = 55 MHz),
   Bit 3-2 = Multiplikator (0 = 2,5x; 1 = 3x; 2 = 2x; 3 = 1,5x). Passt zur SW1-Tabelle im Handbuch
   (z. B. 66/133 = Code 9, 50/75 = Code 12, 66/200 = Code 5). Der Code folgt dem im Emulator
   eingestellten Prozessor. */
static uint8_t
dp_cpu_switch(void)
{
    double  bus = cpu_busspeed / 1000000.0;
    double  mul = cpu_dmulti;
    uint8_t b;
    uint8_t m;

    if (bus < 52.5)
        b = 0;
    else if (bus < 57.5)
        b = 3;
    else if (bus < 63.0)
        b = 2;
    else
        b = 1;

    if (mul < 1.75)
        m = 3;
    else if (mul < 2.25)
        m = 2;
    else if (mul < 2.75)
        m = 0;
    else
        m = 1;

    return (uint8_t) ((m << 2) | b);
}

typedef struct dp_eep_t {
    void   *i2c;
    void   *eeprom[8];
    uint8_t data[4096];
    uint8_t orig[4096];
    uint8_t val;
} dp_eep_t;

static char dp_eep_path[1024];

static void
dp_eep_write(UNUSED(uint16_t port), uint8_t val, void *priv)
{
    dp_eep_t *dev = (dp_eep_t *) priv;

    
    dev->val = val;
    i2c_gpio_set(dev->i2c, !!(val & 0x20), !!(val & 0x10));
}

static uint8_t
dp_eep_read(UNUSED(uint16_t port), void *priv)
{
    dp_eep_t *dev = (dp_eep_t *) priv;
    uint8_t   ret = dev->val;

    /* Bits 0-3: Eingaenge fuer den CPU-Wahlschalter (SW1, Bus-Takt und Multiplikator). Das BIOS
       setzt sie auf 1 und liest sie zurueck; die Tabelle bei F000:EF02 macht daraus Bus-Takt und
       CPU-Takt (Anzeige im Setup). Pins sind offen (Leitungspegel = Ausgangswert UND Schalter). */
    ret &= (uint8_t) (0xf0 | dp_cpu_switch());

    /* Die Leitung (SDA) liest man nur bei hohem SCL zurueck (ACK/Datenbit des Bausteins);
       sonst kommt der eigene Ausgangswert - so erzeugt das Lesen-Aendern-Schreiben des BIOS
       keine falschen Start-/Stop-Bedingungen. */
    if (dev->val & 0x20) {
        ret &= ~0x10;
        if (i2c_gpio_get_sda(dev->i2c))
            ret |= 0x10;
    }

    return ret;
}

static void *
dp_eep_init(UNUSED(const device_t *info))
{
    dp_eep_t *dev = (dp_eep_t *) calloc(1, sizeof(dp_eep_t));
    FILE     *fp;

    memset(dev->data, 0xff, sizeof(dev->data));
    sprintf(dp_eep_path, "%s.eep", machine_get_nvr_name_ex(machine));
    fp = nvr_fopen(dp_eep_path, "rb");
    if (fp != NULL) {
        if (fread(dev->data, sizeof(dev->data), 1, fp) != 1)
            memset(dev->data, 0xff, sizeof(dev->data));
        fclose(fp);
    }
    memcpy(dev->orig, dev->data, sizeof(dev->data));

    dev->val = 0xff;
    dev->i2c = i2c_gpio_init("deskpro2000_eeprom");
    for (int i = 0; i < 8; i++)
        dev->eeprom[i] = i2c_eeprom_init(i2c_gpio_get_bus(dev->i2c), 0x50 + i, dev->data + i * 256, 256, 1);

    io_sethandler(0x00e8, 0x0001, dp_eep_read, NULL, NULL, dp_eep_write, NULL, NULL, dev);

    return dev;
}

static void
dp_eep_close(void *priv)
{
    dp_eep_t *dev = (dp_eep_t *) priv;
    FILE     *fp;

    if (memcmp(dev->data, dev->orig, sizeof(dev->data)) != 0) {
        fp = nvr_fopen(dp_eep_path, "wb");
        if (fp != NULL) {
            fwrite(dev->data, sizeof(dev->data), 1, fp);
            fclose(fp);
        }
    }
    for (int i = 0; i < 8; i++)
        i2c_eeprom_close(dev->eeprom[i]);
    i2c_gpio_close(dev->i2c);
    free(dev);
}

const device_t dp_eep_device = {
    .name          = "Compaq Deskpro 2000 EEPROM (ESN)",
    .internal_name = "deskpro2000_eeprom",
    .flags         = 0,
    .local         = 0,
    .init          = dp_eep_init,
    .close         = dp_eep_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
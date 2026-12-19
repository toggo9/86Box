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
#include <86box/nvr.h>
#include <86box/scsi_aic7890.h>

#define D963_NVRAM_SIZE 0x4000

typedef struct d963_asic_t {
    uint8_t  regs[256];
    uint8_t  brd_index;         /* 0C88h/0C89h: Index-/Datenregister der Platine   */
    uint8_t  brd_regs[256];
    uint16_t nv_wr;             /* 0C8Ah/0C8Bh: Schreibadresse des EISA-NVRAM      */
    uint16_t nv_rd;             /* 0C8Ch/0C8Dh: Leseadresse                        */
    uint8_t  nvram[D963_NVRAM_SIZE];
    char     nv_file[64];
} d963_asic_t;

static uint8_t
d963_asic_read(int func, int addr, int len, void *priv)
{
    const d963_asic_t *dev = (d963_asic_t *) priv;

    if (func != 0)
        return 0xff;

    /* Register 41h Bit 3: Flash-Schreibschutz freigegeben (Jumper-Zustand),
       wird von FLASHBIO ueber INT 15h AX=FB05h abgefragt. */
    if ((addr & 0xff) == 0x41)
        return dev->regs[0x41] | 0x08;

    return dev->regs[addr & 0xff];
}

static void
d963_asic_write(int func, int addr, int len, uint8_t val, void *priv)
{
    d963_asic_t *dev = (d963_asic_t *) priv;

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

/* Platinen-Register 0C88h-0C8Eh: 0C88h/0C89h sind ein Index-/Datenpaar, 0C8Ah/0C8Bh
   die Schreib- und 0C8Ch/0C8Dh die Leseadresse des batteriegepufferten
   EISA-Konfigurations-RAMs, 0C8Eh ist dessen Datenport. */
static uint8_t
d963_brd_read(uint16_t port, void *priv)
{
    d963_asic_t *dev = (d963_asic_t *) priv;

    switch (port) {
        case 0x0c88:
            return dev->brd_index;
        case 0x0c89:
            return dev->brd_regs[dev->brd_index];
        case 0x0c8a:
            return dev->nv_wr & 0xff;
        case 0x0c8b:
            return dev->nv_wr >> 8;
        case 0x0c8c:
            return dev->nv_rd & 0xff;
        case 0x0c8d:
            return dev->nv_rd >> 8;
        case 0x0c8e:
            return dev->nvram[dev->nv_rd & (D963_NVRAM_SIZE - 1)];
        default:
            return 0xff;
    }
}

static void
d963_brd_write(uint16_t port, uint8_t val, void *priv)
{
    d963_asic_t *dev = (d963_asic_t *) priv;

    switch (port) {
        case 0x0c88:
            dev->brd_index = val;
            break;
        case 0x0c89:
            dev->brd_regs[dev->brd_index] = val;
            break;
        case 0x0c8a:
            dev->nv_wr = (dev->nv_wr & 0xff00) | val;
            break;
        case 0x0c8b:
            dev->nv_wr = (dev->nv_wr & 0x00ff) | (val << 8);
            break;
        case 0x0c8c:
            dev->nv_rd = (dev->nv_rd & 0xff00) | val;
            break;
        case 0x0c8d:
            dev->nv_rd = (dev->nv_rd & 0x00ff) | (val << 8);
            break;
        case 0x0c8e:
            dev->nvram[dev->nv_wr & (D963_NVRAM_SIZE - 1)] = val;
            break;
        default:
            break;
    }
}

/* Port 92h Bit 7: Der Boot-Block loest damit nach dem ersten Anlegen der
   EISA-Konfiguration einen Neustart der Baugruppe aus und wartet danach in
   einer Schleife (CLI / JMP $). */
static void
d963_p92_write(uint16_t port, uint8_t val, void *priv)
{
    if (val & 0x80)
        pc_reset_hard();
}

static void *
d963_asic_init(const device_t *info)
{
    d963_asic_t *dev = (d963_asic_t *) calloc(1, sizeof(d963_asic_t));
    uint8_t      slot;

    dev->regs[0x00] = 0x0a;
    dev->regs[0x01] = 0x11;
    dev->regs[0x02] = 0x05;
    dev->regs[0x0a] = 0x80;
    dev->regs[0x0b] = 0x06;
    dev->regs[0x45] = 0xff;
    dev->regs[0x46] = 0xff;

    pci_add_card(PCI_ADD_BRIDGE, d963_asic_read, d963_asic_write, dev, &slot);

    io_sethandler(0x0092, 0x0001, NULL, NULL, NULL, d963_p92_write, NULL, NULL, dev);

    /* Das EISA-Konfigurations-RAM ist batteriegepuffert und beginnt leer. */
    memset(dev->brd_regs, 0xff, sizeof(dev->brd_regs));
    memset(dev->nvram, 0xff, sizeof(dev->nvram));
    snprintf(dev->nv_file, sizeof(dev->nv_file), "%s_board.nvr", machine_get_internal_name());
    {
        FILE *fp = nvr_fopen(dev->nv_file, "rb");
        if (fp != NULL) {
            if (fread(dev->nvram, 1, sizeof(dev->nvram), fp) != sizeof(dev->nvram))
                memset(dev->nvram, 0xff, sizeof(dev->nvram));
            fclose(fp);
        }
    }
    io_sethandler(0x0c88, 0x0007, d963_brd_read, NULL, NULL, d963_brd_write, NULL, NULL, dev);

    return dev;
}

static void
d963_asic_close(void *priv)
{
    d963_asic_t *dev = (d963_asic_t *) priv;
    FILE        *fp;

    io_removehandler(0x0092, 0x0001, NULL, NULL, NULL, d963_p92_write, NULL, NULL, priv);
    io_removehandler(0x0c88, 0x0007, d963_brd_read, NULL, NULL, d963_brd_write, NULL, NULL, priv);

    fp = nvr_fopen(dev->nv_file, "wb");
    if (fp != NULL) {
        fwrite(dev->nvram, 1, sizeof(dev->nvram), fp);
        fclose(fp);
    }
    free(priv);
}

const device_t d963_asic_device = {
    .name          = "SNI D963 Board-ASIC",
    .internal_name = "d963_asic",
    .flags         = DEVICE_PCI,
    .local         = 0,
    .init          = d963_asic_init,
    .close         = d963_asic_close,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

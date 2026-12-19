/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          ROM-Bankumschaltung der HP-Vectra-Boards (VE 5/xxx mit VLSI SuperCore):
 *          Das 256-KB-BIOS besteht aus vier 64-KB-Baenken. Ueber Port 98h (Bits 0-1)
 *          waehlt das BIOS, welche Bank im obersten 64-KB-Fenster des Adressraums
 *          (FFFF0000h-FFFFFFFFh) sichtbar ist; der Bereich F0000h-FFFFFh bleibt
 *          unveraendert (Bank 3). Das BIOS laedt seine Module (POST-Hauptteil usw.)
 *          ueber dieses Fenster mit INT 15h/87h ins RAM. Rueckentwickelt aus dem
 *          BIOS GL.05.11, nicht an echter Hardware geprueft.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include "cpu.h"
#include <86box/device.h>
#include <86box/io.h>
#include <86box/mem.h>
#include <86box/rom.h>
#include <86box/video.h>
#include <86box/plat_unused.h>
#include <86box/timer.h>
#include <86box/keyboard.h>
#include <86box/flash.h>

typedef struct hp_rombank_t {
    uint8_t       reg98;
    uint8_t       delay_done;
    uint8_t       kbc_load_buf[2048];
    uint16_t      kbc_load_wr;
    uint16_t      kbc_load_rd;
    pc_timer_t    delay_timer;
    mem_mapping_t mapping;
    mem_mapping_t isa_mapping;
} hp_rombank_t;

static uint8_t
hp_rombank_read(uint32_t addr, void *priv)
{
    const hp_rombank_t *dev = (hp_rombank_t *) priv;

    return rom[(((uint32_t) (3 - (dev->reg98 & 3)) << 16) | (addr & 0xffff)) & biosmask];
}

static uint16_t
hp_rombank_readw(uint32_t addr, void *priv)
{
    return hp_rombank_read(addr, priv) | (hp_rombank_read(addr + 1, priv) << 8);
}

static uint32_t
hp_rombank_readl(uint32_t addr, void *priv)
{
    return hp_rombank_readw(addr, priv) | ((uint32_t) hp_rombank_readw(addr + 2, priv) << 16);
}

static uint8_t
hp_rombank_isa_read(uint32_t addr, UNUSED(void *priv))
{
    return rom[(addr - 0xc0000) & biosmask];
}

static uint16_t
hp_rombank_isa_readw(uint32_t addr, void *priv)
{
    return hp_rombank_isa_read(addr, priv) | (hp_rombank_isa_read(addr + 1, priv) << 8);
}

static uint32_t
hp_rombank_isa_readl(uint32_t addr, void *priv)
{
    return hp_rombank_isa_readw(addr, priv) | ((uint32_t) hp_rombank_isa_readw(addr + 2, priv) << 16);
}

/* Verzoegerungs-Zaehler des BIOS: Schreiben auf Port 9Ch startet ihn, Bit 1 von Port 9Ah zeigt "abgelaufen". */
static void
hp_rombank_delay_cb(void *priv)
{
    hp_rombank_t *dev = (hp_rombank_t *) priv;

    dev->delay_done = 1;
}

static void
hp_rombank_out(uint16_t port, uint8_t val, void *priv)
{
    hp_rombank_t *dev = (hp_rombank_t *) priv;

    if (port == 0x98) {
        /* Bit 6: der Tastaturcontroller nimmt sein Programm (2 KB) ueber Port 60h entgegen. */
        if ((val & 0x40) && !(dev->reg98 & 0x40)) {
            dev->kbc_load_wr = 0;
            dev->kbc_load_rd = 0;
        }
        dev->reg98 = val;
    } else if (port == 0x9c) {
        dev->delay_done = 0;
        timer_set_delay_u64(&dev->delay_timer, 15 * TIMER_USEC);
    }
}

static uint8_t
hp_rombank_in(uint16_t port, void *priv)
{
    const hp_rombank_t *dev = (hp_rombank_t *) priv;

    /* Port 90h Bit 5:4 = Bustakt-Strap (30h = 50 MHz, 10h = 60 MHz, sonst 66 MHz),
       Port 98h Bit 4 = Multiplikator-Strap (1 = 1,5-fach, 0 = 2-fach). Das BIOS
       bildet daraus die Taktangabe der Anzeige (Tabelle 75/90/100/100/120/133). */
    if (port == 0x90) {
        if (cpu_busspeed <= 55000000)
            return 0xff;
        else if (cpu_busspeed <= 63000000)
            return 0xdf;
        else
            return 0xcf;
    }
    if (port == 0x98)
        return (dev->reg98 & ~0x10) | ((cpu_dmulti <= 1.5) ? 0x10 : 0x00);
    if (port == 0x9a)
        return dev->delay_done ? 0xff : 0xfd;
    return 0xff;
}

/* Waehrend des Ladens (Port 98h Bit 6) landen Schreibzugriffe auf Port 60h im Controller-Programm
   statt als Befehle bei der Tastatur; beim Zuruecklesen kommen dieselben Bytes zurueck. */
static int
hp_rombank_kbc_hook(void *priv, int is_write, uint8_t *val)
{
    hp_rombank_t *dev = (hp_rombank_t *) priv;

    if (!(dev->reg98 & 0x40))
        return 0;

    if (is_write)
        dev->kbc_load_buf[(dev->kbc_load_wr++) & 0x7ff] = *val;
    else
        *val = dev->kbc_load_buf[(dev->kbc_load_rd++) & 0x7ff];

    return 1;
}

void
hp_rombank_attach_kbc(void *kbc)
{
    kbc_at_set_data_hook(kbc, hp_rombank_kbc_hook, device_get_priv(&hp_rombank_device));
}

static void
hp_rombank_reset(void *priv)
{
    hp_rombank_t *dev = (hp_rombank_t *) priv;

    dev->reg98      = 0x80;
    dev->delay_done = 1;
}

static void *
hp_rombank_init(UNUSED(const device_t *info))
{
    hp_rombank_t *dev = (hp_rombank_t *) calloc(1, sizeof(hp_rombank_t));

    dev->reg98      = 0x80;
    dev->delay_done = 1;

    timer_add(&dev->delay_timer, hp_rombank_delay_cb, dev, 0);

    io_sethandler(0x0090, 0x0001, hp_rombank_in, NULL, NULL, NULL, NULL, NULL, dev);
    io_sethandler(0x0098, 0x0001, hp_rombank_in, NULL, NULL, hp_rombank_out, NULL, NULL, dev);
    io_sethandler(0x009a, 0x0001, hp_rombank_in, NULL, NULL, NULL, NULL, NULL, dev);
    io_sethandler(0x009c, 0x0001, NULL, NULL, NULL, hp_rombank_out, NULL, NULL, dev);

    /* Muss nach dem Flash-Baustein angelegt werden, damit es dessen Abbild im obersten Fenster ueberdeckt. */
    mem_mapping_add(&dev->mapping, 0xffff0000, 0x10000,
                    hp_rombank_read, hp_rombank_readw, hp_rombank_readl,
                    NULL, NULL, NULL, NULL, MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS | MEM_MAPPING_ROM_WS, dev);

    /* Das 256-KB-BIOS liegt auch in C0000h-DFFFFh (Video-BIOS in C0000h); der Standard-ROM-Pfad bildet nur E0000h-FFFFFh ab. */
    mem_mapping_add(&dev->isa_mapping, 0xc0000, 0x20000,
                    hp_rombank_isa_read, hp_rombank_isa_readw, hp_rombank_isa_readl,
                    NULL, NULL, NULL, &rom[0], MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS, dev);

    /* Mit externer Grafikkarte gehoert C0000h-DFFFFh deren Video-BIOS, nicht dem Onboard-Abbild. */
    if (gfxcard[0] != VID_INTERNAL)
        mem_mapping_disable(&dev->isa_mapping);
    else
        mem_set_mem_state_both(0xc0000, 0x20000, MEM_READ_ROMCS | MEM_WRITE_ROMCS);

    return dev;
}

static void
hp_rombank_close(void *priv)
{
    free(priv);
}

const device_t hp_rombank_device = {
    .name          = "HP Vectra ROM Bank Switch",
    .internal_name = "hp_rombank",
    .flags         = 0,
    .local         = 0,
    .init          = hp_rombank_init,
    .close         = hp_rombank_close,
    .reset         = hp_rombank_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

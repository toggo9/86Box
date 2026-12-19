/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Boardregister der HP Vectra XU 6/xxx (Board "Mars", BIOS GG.06.13).
 *
 *          Index-Port 96h / Daten-Port 97h. Bisher bekannt (aus dem BIOS-Code
 *          erschlossen, nicht aus Unterlagen): Die Warteroutinen des BIOS
 *          (F000:0801h und F000:0833h im 32-Bit-Segment) gehen so vor:
 *
 *            Register 0Eh, Bits 1:0 : Zeitbasis (BIOS nutzt 1 und 0)
 *            Register 0Fh           : Zaehlwert; Schreiben startet die Wartezeit
 *            Register 11h, Bit 5    : 1 = Wartezeit abgelaufen (BIOS fragt es ab)
 *
 *          Register 12h, Bits 7:5 (bei 0 = Grundstellung): ROM-Seite im Fenster
 *          FFFF0000h-FFFFFFFFh. Das BIOS besteht aus 64-KB-Seiten (hier vier: C000h, D000h,
 *          E000h, F000h) und blendet sie beim Modul-Scan der Reihe nach in dieses Fenster ein.
 *          Seite = 3 - Bits 7:5 (0 = oberste Seite mit dem Reset-Vektor, 1 = E000h,
 *          2 = D000h, 3 = C000h). Entspricht dem Schema des Vectra XU 5 (Seite = Bank xor 3).
 *          Werte 4 bis 7 (Seiten, die im Abbild fehlen) liefern FFh. GERATEN, aus dem
 *          BIOS-Ablauf erschlossen.
 *
 *          Die Dauer einer Einheit ist GERATEN: Zeitbasis 1 = 15 us (wie der
 *          Refresh-Takt), Zeitbasis 0 = 1 us. Alle uebrigen Register speichern nur.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/device.h>
#include <86box/io.h>
#include <86box/mem.h>
#include <86box/rom.h>
#include <86box/dma.h>
#include <86box/timer.h>
#include <86box/plat_unused.h>
#include <86box/hp_xu6_board.h>
#include <86box/machine.h>
#include <86box/i2c.h>

extern void spd_populate(uint16_t *rows, uint8_t slot_count, uint16_t total_size, uint16_t min_module_size,
                         uint16_t max_module_size, uint8_t enable_asym);

#define HP_XU6_BOARD_BASE_REG   0x0e
#define HP_XU6_BOARD_COUNT_REG  0x0f
#define HP_XU6_BOARD_STATUS_REG 0x11
#define HP_XU6_BOARD_DONE       0x20
#define HP_XU6_BOARD_SECURE     0x04   /* lesbar/schreibbar: das BIOS setzt/loescht es und liest es zurueck */
#define HP_XU6_BOARD_SWITCH_OFF 0x08   /* 1 = Schalter SECUR auf OFF (aktiv-low); GERATEN: Setup ist sonst gesperrt */
#define HP_XU6_BOARD_WINDOW_REG 0x12
#define HP_XU6_BOARD_SIMM_REG   0x04   /* Bit 6 = 0: Modulkennung bei Adresse 0 lesbar */
#define HP_XU6_BOARD_SIMM_OFF   0x40
#define HP_XU6_BOARD_SIMM_SIZE  0x4000

typedef struct hp_xu6_board_t {
    mem_mapping_t mapping;
    mem_mapping_t simm_mapping;
    uint8_t    simm_on;
    uint8_t    simm_id[16];
    uint8_t    index;
    uint8_t    regs[256];
    uint8_t    busy;
    pc_timer_t delay_timer;
} hp_xu6_board_t;

static uint8_t
hp_xu6_board_read(uint32_t addr, void *priv)
{
    hp_xu6_board_t *dev  = (hp_xu6_board_t *) priv;
    uint8_t         bank = (dev->regs[HP_XU6_BOARD_WINDOW_REG] >> 5) & 7;

    if (bank > 3)
        return 0xff;

    return rom[((3 - bank) << 16) | (addr & 0xffff)];
}

static uint16_t
hp_xu6_board_readw(uint32_t addr, void *priv)
{
    return hp_xu6_board_read(addr, priv) | (hp_xu6_board_read(addr + 1, priv) << 8);
}

static uint32_t
hp_xu6_board_readl(uint32_t addr, void *priv)
{
    return hp_xu6_board_readw(addr, priv) | ((uint32_t) hp_xu6_board_readw(addr + 2, priv) << 16);
}

/* Modulkennung der SIMMs (Presence Detect). Das BIOS blendet sie ueber Register 04h
   (Bit 6 = 0) in die ersten 16 Bytes des Adressraums ein und liest 8 Woerter:
   Bank b (0..3) = Wort 2b (SIMM 1) und Wort 8+2b (SIMM 2), je ein 5-Bit-Code ab Bit 2
   (gerade Bank) bzw. Bit 4 (ungerade Bank); 1Fh = Bank leer. Beide SIMMs einer Bank
   muessen gleich gross sein, sonst meldet das BIOS 20x8A "Zwei unterschiedlich grosse
   Speichermodule in einer Bank". Codes aus der Tabelle des BIOS (F000:4E21) abgelesen:
   Modulgroesse 4/8/16/32/64/128 MB = Code 2/4/9/11/13/15. Alle weiteren Attributbits
   (oberhalb des Codes) sind GERATEN = 0. */
static uint8_t
hp_xu6_board_simm_code(uint16_t mb)
{
    switch (mb) {
        case 4:
            return 0x02;
        case 8:
            return 0x04;
        case 16:
            return 0x09;
        case 32:
            return 0x0b;
        case 64:
            return 0x0d;
        case 128:
            return 0x0f;
        default:
            return 0x1f;
    }
}

static void
hp_xu6_board_simm_fill(hp_xu6_board_t *dev)
{
    uint16_t rows[16];

    /* Dieselbe Aufteilung wie bei den DRAM-Row-Limit-Registern im Chipsatz. */
    spd_populate(rows, 4, mem_size >> 10, 4, 1 << log2i((machines[machine].ram.max >> 10) / 4), 0);

    for (int bank = 0; bank < 4; bank++) {
        uint16_t code = (rows[bank] >= 8) ? hp_xu6_board_simm_code(rows[bank] >> 1) : 0x1f;
        uint16_t word = code << ((bank & 1) ? 4 : 2);

        dev->simm_id[(bank * 2) + 0]     = word & 0xff;
        dev->simm_id[(bank * 2) + 1]     = word >> 8;
        dev->simm_id[8 + (bank * 2) + 0] = word & 0xff;
        dev->simm_id[8 + (bank * 2) + 1] = word >> 8;
    }
}

static uint8_t
hp_xu6_board_simm_read(uint32_t addr, void *priv)
{
    hp_xu6_board_t *dev = (hp_xu6_board_t *) priv;

    if (addr < sizeof(dev->simm_id))
        return dev->simm_id[addr];

    return ram[addr];
}

static uint16_t
hp_xu6_board_simm_readw(uint32_t addr, void *priv)
{
    return hp_xu6_board_simm_read(addr, priv) | (hp_xu6_board_simm_read(addr + 1, priv) << 8);
}

static uint32_t
hp_xu6_board_simm_readl(uint32_t addr, void *priv)
{
    return hp_xu6_board_simm_readw(addr, priv) | ((uint32_t) hp_xu6_board_simm_readw(addr + 2, priv) << 16);
}

static void
hp_xu6_board_simm_write(uint32_t addr, uint8_t val, UNUSED(void *priv))
{
    mem_write_ramb_page(addr, val, &pages[addr >> 12]);
}

static void
hp_xu6_board_simm_writew(uint32_t addr, uint16_t val, UNUSED(void *priv))
{
    mem_write_ramw_page(addr, val, &pages[addr >> 12]);
}

static void
hp_xu6_board_simm_writel(uint32_t addr, uint32_t val, UNUSED(void *priv))
{
    mem_write_raml_page(addr, val, &pages[addr >> 12]);
}

static void
hp_xu6_board_simm_update(hp_xu6_board_t *dev, uint8_t on)
{
    if (on == dev->simm_on)
        return;

    dev->simm_on = on;

    if (on) {
        mem_set_mem_state_both(0x00000000, HP_XU6_BOARD_SIMM_SIZE, MEM_READ_EXTERNAL | MEM_WRITE_EXTERNAL);
        mem_mapping_enable(&dev->simm_mapping);
    } else {
        mem_mapping_disable(&dev->simm_mapping);
        mem_set_mem_state_both(0x00000000, HP_XU6_BOARD_SIMM_SIZE, MEM_READ_INTERNAL | MEM_WRITE_INTERNAL);
    }

    flushmmucache();
}

static void
hp_xu6_board_update(hp_xu6_board_t *dev)
{
    if ((dev->regs[HP_XU6_BOARD_WINDOW_REG] >> 5) & 7)
        mem_mapping_enable(&dev->mapping);
    else
        mem_mapping_disable(&dev->mapping);
    flushmmucache();
}

static void
hp_xu6_board_delay_cb(void *priv)
{
    hp_xu6_board_t *dev = (hp_xu6_board_t *) priv;

    dev->busy = 0;
    timer_disable(&dev->delay_timer);
}

static void
hp_xu6_board_out(uint16_t port, uint8_t val, void *priv)
{
    hp_xu6_board_t *dev = (hp_xu6_board_t *) priv;

    if (port == 0x96) {
        dev->index = val;
        return;
    }

    dev->regs[dev->index] = val;

    if (dev->index == HP_XU6_BOARD_SIMM_REG)
        hp_xu6_board_simm_update(dev, !(val & HP_XU6_BOARD_SIMM_OFF));

    if (dev->index == HP_XU6_BOARD_WINDOW_REG)
        hp_xu6_board_update(dev);

    if (dev->index == HP_XU6_BOARD_COUNT_REG) {
        uint64_t unit = ((dev->regs[HP_XU6_BOARD_BASE_REG] & 3) == 1) ? 15 : 1;

        dev->busy = 1;
        timer_set_delay_u64(&dev->delay_timer, (uint64_t) (val ? val : 256) * unit * TIMER_USEC);
    }
}

static uint8_t
hp_xu6_board_in(uint16_t port, void *priv)
{
    hp_xu6_board_t *dev = (hp_xu6_board_t *) priv;

    if (port == 0x96)
        return dev->index;

    if (dev->index == HP_XU6_BOARD_STATUS_REG)
        return (dev->regs[dev->index] & ~HP_XU6_BOARD_DONE) | HP_XU6_BOARD_SWITCH_OFF | (dev->busy ? 0x00 : HP_XU6_BOARD_DONE);

    return dev->regs[dev->index];
}

/* Port 98h: Statusbyte. Bit 0 gesetzt = "Prozessorluefter nicht angeschlossen"
   (Fehler 0900). GERATEN: Rest auf 1, Bit 0 = 0 (Luefter vorhanden). */
static uint8_t
hp_xu6_board_status_in(UNUSED(uint16_t port), UNUSED(void *priv))
{
    return 0xfe;
}

static void
hp_xu6_board_reset(void *priv)
{
    hp_xu6_board_t *dev = (hp_xu6_board_t *) priv;

    memset(dev->regs, 0x00, sizeof(dev->regs));
    dev->index = 0x00;
    dev->busy  = 0;
    timer_disable(&dev->delay_timer);
    hp_xu6_board_simm_update(dev, 0);
    hp_xu6_board_update(dev);
}

static void *
hp_xu6_board_init(UNUSED(const device_t *info))
{
    hp_xu6_board_t *dev = (hp_xu6_board_t *) calloc(1, sizeof(hp_xu6_board_t));

    /* Die Ports 96h/97h gehoeren dem Board-ASIC. Der Spiegel der DMA-Seitenregister
       (90h-9Fh) im Chipsatz wuerde sonst mitantworten und das Lesen verfaelschen. */
    dma_alias_remove();

    mem_mapping_add(&dev->mapping, 0xffff0000, 0x10000,
                    hp_xu6_board_read, hp_xu6_board_readw, hp_xu6_board_readl,
                    NULL, NULL, NULL, NULL,
                    MEM_MAPPING_EXTERNAL | MEM_MAPPING_ROM | MEM_MAPPING_ROMCS, dev);
    mem_set_mem_state_both(0xffff0000, 0x10000, MEM_READ_ROMCS | MEM_WRITE_ROMCS);
    mem_mapping_disable(&dev->mapping);

    hp_xu6_board_simm_fill(dev);
    mem_mapping_add(&dev->simm_mapping, 0x00000000, HP_XU6_BOARD_SIMM_SIZE,
                    hp_xu6_board_simm_read, hp_xu6_board_simm_readw, hp_xu6_board_simm_readl,
                    hp_xu6_board_simm_write, hp_xu6_board_simm_writew, hp_xu6_board_simm_writel,
                    NULL, MEM_MAPPING_EXTERNAL, dev);
    mem_mapping_disable(&dev->simm_mapping);

    timer_add(&dev->delay_timer, hp_xu6_board_delay_cb, dev, 0);
    io_sethandler(0x0096, 0x0002, hp_xu6_board_in, NULL, NULL, hp_xu6_board_out, NULL, NULL, dev);
    io_sethandler(0x0098, 0x0001, hp_xu6_board_status_in, NULL, NULL, NULL, NULL, NULL, dev);

    return dev;
}

static void
hp_xu6_board_close(void *priv)
{
    free(priv);
}

const device_t hp_xu6_board_device = {
    .name          = "HP Vectra XU 6/xxx Board",
    .internal_name = "hp_xu6_board",
    .flags         = 0,
    .local         = 0,
    .init          = hp_xu6_board_init,
    .close         = hp_xu6_board_close,
    .reset         = hp_xu6_board_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

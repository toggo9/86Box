/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Emulation of the Compaq proprietary ASIC chipset of the
 *          Pentium-based ProLinea / Deskpro 5xxx family: CMC (host/PCI
 *          bridge and DRAM controller, PCI 0E11:1000) and ISC (PCI/ISA
 *          bridge, PCI 0E11:0002, with dual EIDE controller and PCI IRQ
 *          routing), plus the I2C EEPROM holding the ESCD.
 *
 *          The register layouts were derived from the Compaq technical
 *          reference guide and from the behaviour of the system BIOS.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define HAVE_STDARG_H
#include <86box/86box.h>
#include "cpu.h"
#include <86box/mem.h>
#include <86box/io.h>
#include <86box/device.h>
#include <86box/pci.h>
#include <86box/plat_unused.h>
#include <86box/chipset.h>
#include <86box/machine.h>
#include <86box/nvr.h>
#include <86box/i2c.h>
#include <86box/pic.h>
#include <86box/hdc.h>
#include <86box/hdc_ide.h>


typedef struct cpq_cmc_t {
    uint8_t regs[256];
    uint8_t mem_state[256];
    uint8_t pci_slot;
    uint8_t bank_mb[8];     /* installed size of each DRAM bank in MB (0 = empty) */
    int     probe_bank;     /* bank currently decoded at address 0 while the BIOS sizes memory, -1 = none */
    int     probe_mode;
    int     xl;             /* processor card of the Deskpro XL 5xxx */
    mem_mapping_t map_low;
    mem_mapping_t map_alias[5];
} cpq_cmc_t;

/* Sizing aid: while the BIOS probes the DRAM banks one by one (DRB programmed
   so that the bank under test appears at address 0), emulate an empty bank
   (page 0 floats) or a bank smaller than the probe window (address wrap). */
static uint32_t
cpq_alias_off(cpq_cmc_t *dev, uint32_t addr)
{
    uint32_t sz = ((uint32_t) (dev->probe_bank >= 0 ? dev->bank_mb[dev->probe_bank] : 0)) << 20;

    if (sz == 0)
        return 0xffffffff;
    return addr & (sz - 1);
}

static uint8_t
cpq_alias_rb(uint32_t addr, void *priv)
{
    cpq_cmc_t *dev = (cpq_cmc_t *) priv;
    uint32_t   off = cpq_alias_off(dev, addr);

    return (off == 0xffffffff) ? 0xff : ram[off];
}

static uint16_t
cpq_alias_rw(uint32_t addr, void *priv)
{
    return cpq_alias_rb(addr, priv) | (cpq_alias_rb(addr + 1, priv) << 8);
}

static uint32_t
cpq_alias_rl(uint32_t addr, void *priv)
{
    return cpq_alias_rw(addr, priv) | (cpq_alias_rw(addr + 2, priv) << 16);
}

static void
cpq_alias_wb(uint32_t addr, uint8_t val, void *priv)
{
    cpq_cmc_t *dev = (cpq_cmc_t *) priv;
    uint32_t   off = cpq_alias_off(dev, addr);
    if (off != 0xffffffff)
        ram[off] = val;
}

static void
cpq_alias_ww(uint32_t addr, uint16_t val, void *priv)
{
    cpq_alias_wb(addr, val & 0xff, priv);
    cpq_alias_wb(addr + 1, val >> 8, priv);
}

static void
cpq_alias_wl(uint32_t addr, uint32_t val, void *priv)
{
    cpq_alias_ww(addr, val & 0xffff, priv);
    cpq_alias_ww(addr + 2, val >> 16, priv);
}

static void
cpq_cmc_drb_update(cpq_cmc_t *dev)
{
    int      identity = 1;
    int      first    = -1;
    uint32_t cum      = 0;

    for (int i = 0; i < 8; i++) {
        cum += dev->bank_mb[i];
        if (((cum - ((dev->xl && (i == 7)) ? 1 : 0)) & 0xff) != dev->regs[0x60 + i])
            identity = 0;
        if ((first < 0) && dev->regs[0x60 + i])
            first = i;
    }

    dev->probe_mode = !identity;
    dev->probe_bank = first;

    if (identity) {
        mem_mapping_disable(&dev->map_low);
        for (int i = 0; i < 5; i++)
            mem_mapping_disable(&dev->map_alias[i]);
    } else {
        if ((first < 0) || (dev->bank_mb[first] == 0))
            mem_mapping_enable(&dev->map_low);
        else
            mem_mapping_disable(&dev->map_low);
        /* Highest first: a mapping recalculation re-applies RAM to every
           page below the one being changed. */
        for (int i = 4; i >= 0; i--) {
            mem_set_mem_state_both(0x00100000 << i, 0x1000, MEM_READ_INTERNAL | MEM_WRITE_INTERNAL);
            mem_mapping_enable(&dev->map_alias[i]);
        }
    }
    flushmmucache_nopc();
}

static void
cpq_cmc_map(cpq_cmc_t *dev, uint32_t addr, uint32_t size, int state)
{
    uint32_t base      = addr >> 12;
    int      states[4] = { MEM_READ_EXTANY | MEM_WRITE_EXTANY, MEM_READ_INTERNAL | MEM_WRITE_EXTANY,
                           MEM_READ_EXTANY | MEM_WRITE_INTERNAL, MEM_READ_INTERNAL | MEM_WRITE_INTERNAL };

    state &= 3;
    if (dev->mem_state[base] != state) {
        mem_set_mem_state_both(addr, size, states[state]);
        dev->mem_state[base] = state;
        flushmmucache_nopc();
    }
}

static void
cpq_cmc_write(UNUSED(int func), int addr, UNUSED(int len), uint8_t val, void *priv)
{
    cpq_cmc_t *dev = (cpq_cmc_t *) priv;
    switch (addr) {
        case 0x00 ... 0x03:
        case 0x06 ... 0x0b:
        case 0x0e:
        case 0x10 ... 0x3b: /* keine Basisadressregister (sonst haelt Windows sie fuer Ressourcen) */
            return;
        case 0x59:
            cpq_cmc_map(dev, 0xf0000, 0x10000, val >> 4);
            shadowbios = (val & 0x10);
            break;
        case 0x5a: cpq_cmc_map(dev, 0xc0000, 0x4000, val & 0xf); cpq_cmc_map(dev, 0xc4000, 0x4000, val >> 4); break;
        case 0x5b: cpq_cmc_map(dev, 0xc8000, 0x4000, val & 0xf); cpq_cmc_map(dev, 0xcc000, 0x4000, val >> 4); break;
        case 0x5c: cpq_cmc_map(dev, 0xd0000, 0x4000, val & 0xf); cpq_cmc_map(dev, 0xd4000, 0x4000, val >> 4); break;
        case 0x5d: cpq_cmc_map(dev, 0xd8000, 0x4000, val & 0xf); cpq_cmc_map(dev, 0xdc000, 0x4000, val >> 4); break;
        case 0x5e: cpq_cmc_map(dev, 0xe0000, 0x4000, val & 0xf); cpq_cmc_map(dev, 0xe4000, 0x4000, val >> 4); break;
        case 0x5f: cpq_cmc_map(dev, 0xe8000, 0x4000, val & 0xf); cpq_cmc_map(dev, 0xec000, 0x4000, val >> 4); break;
        case 0x60 ... 0x67:
            dev->regs[addr] = val;
            cpq_cmc_drb_update(dev);
            return;
        case 0x72:
            mem_set_mem_state_both(0xb0000, 0x10000, (val & 0x20) ? (MEM_READ_INTERNAL | MEM_WRITE_INTERNAL) : (MEM_READ_EXTANY | MEM_WRITE_EXTANY));
            flushmmucache_nopc();
            break;
        default:
            break;
    }
    dev->regs[addr] = val;
}

static uint8_t
cpq_cmc_read(UNUSED(int func), int addr, UNUSED(int len), void *priv)
{
    cpq_cmc_t *dev = (cpq_cmc_t *) priv;
    return dev->regs[addr];
}

static void
cpq_cmc_reset(void *priv)
{
    cpq_cmc_t *dev = (cpq_cmc_t *) priv;
    memset(dev->regs, 0, 256);
    dev->regs[0x00] = 0x11; dev->regs[0x01] = 0x0e;
    dev->regs[0x02] = 0x00; dev->regs[0x03] = 0x10;
    dev->regs[0x04] = 0x06; dev->regs[0x06] = 0x80; dev->regs[0x07] = 0x02;
    dev->regs[0x08] = 0x01; dev->regs[0x0b] = 0x06;
    for (int i = 0x60; i < 0x68; i++) dev->regs[i] = 0x01;
    /* Register 40h of the XL card carries its clock straps; the system
       ROM looks the processor and bus clocks up from bits 5-0 (table at
       F000:2089h) for the model name and the bridge timings. */
    if (dev->xl) {
        static const struct { int bus; int cpu; uint8_t strap; } straps[] = {
            { 50,  75, 0x2a }, { 50, 100, 0x28 }, { 60,  90, 0x2f }, { 60, 120, 0x2c },
            { 60, 150, 0x2e }, { 66, 100, 0x26 }, { 66, 133, 0x24 }
        };
        int     bus  = (int) (cpu_busspeed / 1000000);
        int     mhz  = (int) (cpu_s->rspeed / 1000000);
        int     best = -1;
        int     diff = 0x7fffffff;

        for (int i = 0; i < (int) (sizeof(straps) / sizeof(straps[0])); i++) {
            int d = abs(straps[i].bus - bus) * 1000 + abs(straps[i].cpu - mhz);
            if (d < diff) {
                diff = d;
                best = i;
            }
        }
        dev->regs[0x40] = straps[best].strap;
    }

    /* The Deskpro XL 5xxx system ROM never sizes the banks: it reads the
       DRBs as it finds them, each holding the last megabyte of its bank
       (F000:1532h, base = DRB1, extended = DRB6 - DRB1; F000:1C42h raises
       DRB7 by one around a test). */
    if (dev->xl) {
        uint32_t cum = 0;
        for (int i = 0; i < 8; i++) {
            cum += dev->bank_mb[i];
            dev->regs[0x60 + i] = (cum - ((i == 7) ? 1 : 0)) & 0xff;
        }
    }
    cpq_cmc_drb_update(dev);
}

static void *
cpq_cmc_init(const device_t *info)
{
    cpq_cmc_t *dev = (cpq_cmc_t *) calloc(1, sizeof(cpq_cmc_t));
    dev->xl         = (info != NULL) && (info->local == 1);
    uint32_t left = mem_size >> 10;
    static const uint8_t sizes[6] = { 32, 16, 8, 4, 2, 1 };

    for (int i = 0; (i < 8) && left; i++) {
        for (int j = 0; j < 6; j++) {
            if (left >= sizes[j]) {
                dev->bank_mb[i] = sizes[j];
                left -= sizes[j];
                break;
            }
        }
    }
    mem_mapping_add(&dev->map_low, 0x00000000, 0x1000, cpq_alias_rb, cpq_alias_rw, cpq_alias_rl,
                    cpq_alias_wb, cpq_alias_ww, cpq_alias_wl, NULL, MEM_MAPPING_INTERNAL, dev);
    mem_mapping_disable(&dev->map_low);
    for (int i = 0; i < 5; i++) {
        mem_mapping_add(&dev->map_alias[i], 0x00100000 << i, 0x1000, cpq_alias_rb, cpq_alias_rw, cpq_alias_rl,
                        cpq_alias_wb, cpq_alias_ww, cpq_alias_wl, NULL, MEM_MAPPING_INTERNAL, dev);
        mem_mapping_disable(&dev->map_alias[i]);
    }
    pci_add_card(PCI_ADD_NORTHBRIDGE, cpq_cmc_read, cpq_cmc_write, dev, &dev->pci_slot);
    cpq_cmc_reset(dev);
    return dev;
}

static void
cpq_cmc_close(void *priv)
{
    free(priv);
}

const device_t cpq_cmc_device = {
    .name = "Compaq CMC", .internal_name = "cpq_cmc", .flags = DEVICE_PCI, .local = 0,
    .init = cpq_cmc_init, .close = cpq_cmc_close, .reset = cpq_cmc_reset,
};

/* The CMC on the Triflex processor card of the Deskpro XL 5xxx. */
const device_t cpq_cmc_xl_device = {
    .name = "Compaq CMC (Deskpro XL)", .internal_name = "cpq_cmc_xl", .flags = DEVICE_PCI, .local = 1,
    .init = cpq_cmc_init, .close = cpq_cmc_close, .reset = cpq_cmc_reset,
};

/* ---- OSB ---- */
typedef struct cpq_isc_t {
    uint8_t regs[1][256];
    uint8_t pci_slot;
    uint8_t c00_idx;
    uint8_t c00_reg[256];
    uint8_t cd6_idx;
    uint8_t cd6_reg[256];
    void   *i2c;
    void   *eeprom;
    uint8_t esn[4096];
    uint8_t esn_saved[4096];
    uint8_t last_sda;
} cpq_isc_t;

static void
cpq_isc_ide_handlers(cpq_isc_t *dev)
{
    /* Die IDE-Kanaele sind Teil des ISC (laut Handbuch kein eigenes PCI-Geraet, alle Geraete der
       Systemplatine sind Single-Function). Sie liegen auf den Standardadressen; Register 78h
       schaltet sie: Bit 0 = primaerer, Bit 1 = sekundaerer Kanal aktiv (gesetzt = an). */
    ide_pri_disable();
    ide_sec_disable();
    ide_set_base(0, 0x1f0);
    ide_set_side(0, 0x3f6);
    ide_set_base(1, 0x170);
    ide_set_side(1, 0x376);
    if (dev->regs[0][0x78] & 0x01)
        ide_pri_enable();
    if (dev->regs[0][0x78] & 0x02)
        ide_sec_enable();
}

static void
cpq_isc_c00_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_isc_t *dev = (cpq_isc_t *) priv;

    if (!(port & 1)) {
        dev->c00_idx = val;
        return;
    }
    dev->c00_reg[dev->c00_idx] = val;
    /* Register 4..7: Routing der PCI-Interrupts INTA..INTD (Bit 3..0 = IRQ, 0 = aus) */
    if ((dev->c00_idx >= 4) && (dev->c00_idx <= 7))
        pci_set_irq_routing(PCI_INTA + dev->c00_idx - 4, (val & 0x0f) ? (val & 0x0f) : PCI_IRQ_DISABLED);
}

static uint8_t
cpq_isc_c00_read(uint16_t port, void *priv)
{
    cpq_isc_t *dev = (cpq_isc_t *) priv;

    if (!(port & 1))
        return dev->c00_idx;
    return dev->c00_reg[dev->c00_idx];
}

static void
cpq_isc_cd6_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_isc_t *dev = (cpq_isc_t *) priv;

    if (!(port & 1)) {
        dev->cd6_idx = val;
        return;
    }
    dev->cd6_reg[dev->cd6_idx] = val;
    if (dev->cd6_idx == 0x12) {
        uint8_t scl = !!(val & 0x80);
        uint8_t sda = !!(val & 0x40);

        i2c_gpio_set(dev->i2c, scl, sda);
        /* STOP-Bedingung: Inhalt sichern, falls geschrieben wurde */
        if (scl && sda && !dev->last_sda && (memcmp(dev->esn, dev->esn_saved, sizeof(dev->esn)) != 0)) {
            FILE *fp = nvr_fopen("deskpro5000_escd.eep", "wb");

            if (fp != NULL) {
                fwrite(dev->esn, 1, sizeof(dev->esn), fp);
                fclose(fp);
            }
            memcpy(dev->esn_saved, dev->esn, sizeof(dev->esn));
        }
        dev->last_sda = sda;
    }
}

static uint8_t
cpq_isc_cd6_read(uint16_t port, void *priv)
{
    cpq_isc_t *dev = (cpq_isc_t *) priv;
    uint8_t    ret;

    if (!(port & 1))
        return dev->cd6_idx;
    ret = dev->cd6_reg[dev->cd6_idx];
    if (dev->cd6_idx == 0x12) {
        ret &= ~0x30;
        ret |= i2c_gpio_get_scl(dev->i2c) << 5;
        ret |= i2c_gpio_get_sda(dev->i2c) << 4;
    }
    return ret;
}

static void
cpq_isc_write(int func, int addr, UNUSED(int len), uint8_t val, void *priv)
{
    cpq_isc_t *dev = (cpq_isc_t *) priv;
    if (func > 0)
        return;
    switch (addr) {
        case 0x00 ... 0x03:
        case 0x06 ... 0x0b:
        case 0x0e:
            return;
        default:
            break;
    }
    if ((addr >= 0x10) && (addr <= 0x3b))
        return; /* die ISA-Bruecke hat keine Basisadressregister */
    dev->regs[func][addr] = val;
    if (addr == 0x78)
        cpq_isc_ide_handlers(dev);
}

static uint8_t
cpq_isc_read(int func, int addr, UNUSED(int len), void *priv)
{
    cpq_isc_t *dev = (cpq_isc_t *) priv;
    if (func > 0)
        return 0xff;
    return dev->regs[func][addr];
}

static void
cpq_isc_reset(void *priv)
{
    cpq_isc_t *dev = (cpq_isc_t *) priv;
    memset(dev->regs, 0, sizeof(dev->regs));
    memset(dev->c00_reg, 0, sizeof(dev->c00_reg));
    for (int i = 0; i < 4; i++)
        pci_set_irq_routing(PCI_INTA + i, PCI_IRQ_DISABLED);
    dev->regs[0][0x00] = 0x11; dev->regs[0][0x01] = 0x0e; dev->regs[0][0x02] = 0x02; dev->regs[0][0x03] = 0x00;
    dev->regs[0][0x04] = 0x07; dev->regs[0][0x06] = 0x80; dev->regs[0][0x07] = 0x02;
    dev->regs[0][0x0a] = 0x01; dev->regs[0][0x0b] = 0x06; dev->regs[0][0x0e] = 0x80;
    dev->regs[0][0x60] = dev->regs[0][0x61] = dev->regs[0][0x62] = dev->regs[0][0x63] = 0x80;
    dev->regs[0][0x70] = 0x80; dev->regs[0][0x76] = dev->regs[0][0x77] = 0x04;
    dev->regs[0][0x78] = 0x03; dev->regs[0][0xa0] = 0x08; dev->regs[0][0xa8] = 0x0f; dev->regs[0][0xac] = 0x4d;
    cpq_isc_ide_handlers(dev);
}

static void *
cpq_isc_init(UNUSED(const device_t *info))
{
    cpq_isc_t *dev = (cpq_isc_t *) calloc(1, sizeof(cpq_isc_t));
    pci_add_card(PCI_ADD_SOUTHBRIDGE, cpq_isc_read, cpq_isc_write, dev, &dev->pci_slot);
    device_add(&ide_isa_2ch_device);
    cpq_isc_reset(dev);
    memset(dev->esn, 0xff, sizeof(dev->esn));
    {
        FILE *fp = nvr_fopen("deskpro5000_escd.eep", "rb");
        int   loaded = 0;

        if (fp != NULL) {
            loaded = (fread(dev->esn, 1, sizeof(dev->esn), fp) == sizeof(dev->esn));
            fclose(fp);
        }
        if (!loaded) {
            /* Keine Datei: leeres EEPROM. Die ersten 128 Byte sind das "obere CMOS" des BIOS
               (Erweiterte Adressen 80h..FFh, u. a. Passwort-Flags) und muessen 0 sein; 0xFF wuerde
               ein gesetztes Setup-Kennwort bedeuten. Die ESN bleibt leer (wird im Setup eingetragen). */
            memset(dev->esn, 0xff, sizeof(dev->esn));
            memset(dev->esn, 0x00, 0x80);
        }
        memcpy(dev->esn_saved, dev->esn, sizeof(dev->esn));
    }
    dev->cd6_reg[0x12] = 0xc0;
    dev->i2c    = i2c_gpio_init("cpq_esn");
    dev->eeprom = i2c_eeprom_init(i2c_gpio_get_bus(dev->i2c), 0x50, dev->esn, sizeof(dev->esn), 1);
    io_sethandler(0x0c00, 0x0002, cpq_isc_c00_read, NULL, NULL, cpq_isc_c00_write, NULL, NULL, dev);
    pic_elcr_io_handler(0);
    io_sethandler(0x0cd6, 0x0002, cpq_isc_cd6_read, NULL, NULL, cpq_isc_cd6_write, NULL, NULL, dev);
    return dev;
}

static void
cpq_isc_close(void *priv)
{
    cpq_isc_t *dev = (cpq_isc_t *) priv;

    i2c_eeprom_close(dev->eeprom);
    i2c_gpio_close(dev->i2c);
    free(dev);
}

const device_t cpq_isc_device = {
    .name = "Compaq ISC", .internal_name = "cpq_isc", .flags = DEVICE_PCI, .local = 0,
    .init = cpq_isc_init, .close = cpq_isc_close, .reset = cpq_isc_reset,
};

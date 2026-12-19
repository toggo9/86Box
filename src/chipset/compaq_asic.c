/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Emulation of the Compaq proprietary ASIC chipset of the
 *          Pentium-based Deskpro 4000: TCR (host/PCI bridge and DRAM
 *          controller, PCI 0E11:4000) and OSB (PCI/ISA bridge, dual EIDE
 *          controller, PCI IRQ routing, PCI 0E11:AE33), plus the I2C
 *          EEPROM holding the electronic serial number and the ESCD.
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
#include <86box/hdc_ide_sff8038i.h>


typedef struct cpq_tcr_t {
    uint8_t regs[256];
    uint8_t mem_state[256];
    uint8_t pci_slot;
    uint8_t bank_mb[8];     /* installed size of each DRAM bank in MB (0 = empty) */
    int     probe_bank;     /* bank currently decoded at address 0 while the BIOS sizes memory, -1 = none */
    int     probe_mode;
    mem_mapping_t map_low;
    mem_mapping_t map_alias[5];
} cpq_tcr_t;

/* Sizing aid: while the BIOS probes the DRAM banks one by one (DRB programmed
   so that the bank under test appears at address 0), emulate an empty bank
   (page 0 floats) or a bank smaller than the probe window (address wrap). */
static uint32_t
cpq_alias_off(cpq_tcr_t *dev, uint32_t addr)
{
    uint32_t sz = ((uint32_t) (dev->probe_bank >= 0 ? dev->bank_mb[dev->probe_bank] : 0)) << 20;

    if (sz == 0)
        return 0xffffffff;
    return addr & (sz - 1);
}

static uint8_t
cpq_alias_rb(uint32_t addr, void *priv)
{
    cpq_tcr_t *dev = (cpq_tcr_t *) priv;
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
    cpq_tcr_t *dev = (cpq_tcr_t *) priv;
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
cpq_tcr_drb_update(cpq_tcr_t *dev)
{
    int      identity = 1;
    int      first    = -1;
    uint32_t cum      = 0;

    for (int i = 0; i < 8; i++) {
        cum += dev->bank_mb[i];
        if ((cum & 0xff) != dev->regs[0x60 + i])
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
cpq_tcr_map(cpq_tcr_t *dev, uint32_t addr, uint32_t size, int state)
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
cpq_tcr_write(UNUSED(int func), int addr, UNUSED(int len), uint8_t val, void *priv)
{
    cpq_tcr_t *dev = (cpq_tcr_t *) priv;
    if (getenv("NOPAM") && (addr >= 0x58) && (addr <= 0x5f)) { dev->regs[addr] = val; return; }
    switch (addr) {
        case 0x00 ... 0x03:
        case 0x06 ... 0x0b:
        case 0x0e:
        case 0x10 ... 0x3b: /* keine Basisadressregister (sonst haelt Windows sie fuer Ressourcen) */
            return;
        case 0x59:
            cpq_tcr_map(dev, 0xf0000, 0x10000, val >> 4);
            shadowbios = (val & 0x10);
            break;
        case 0x5a: cpq_tcr_map(dev, 0xc0000, 0x4000, val & 0xf); cpq_tcr_map(dev, 0xc4000, 0x4000, val >> 4); break;
        case 0x5b: cpq_tcr_map(dev, 0xc8000, 0x4000, val & 0xf); cpq_tcr_map(dev, 0xcc000, 0x4000, val >> 4); break;
        case 0x5c: cpq_tcr_map(dev, 0xd0000, 0x4000, val & 0xf); cpq_tcr_map(dev, 0xd4000, 0x4000, val >> 4); break;
        case 0x5d: cpq_tcr_map(dev, 0xd8000, 0x4000, val & 0xf); cpq_tcr_map(dev, 0xdc000, 0x4000, val >> 4); break;
        case 0x5e: cpq_tcr_map(dev, 0xe0000, 0x4000, val & 0xf); cpq_tcr_map(dev, 0xe4000, 0x4000, val >> 4); break;
        case 0x5f: cpq_tcr_map(dev, 0xe8000, 0x4000, val & 0xf); cpq_tcr_map(dev, 0xec000, 0x4000, val >> 4); break;
        case 0x60 ... 0x67:
            dev->regs[addr] = val;
            cpq_tcr_drb_update(dev);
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
cpq_tcr_read(UNUSED(int func), int addr, UNUSED(int len), void *priv)
{
    cpq_tcr_t *dev = (cpq_tcr_t *) priv;
    return dev->regs[addr];
}

static void
cpq_tcr_reset(void *priv)
{
    cpq_tcr_t *dev = (cpq_tcr_t *) priv;
    memset(dev->regs, 0, 256);
    dev->regs[0x00] = 0x11; dev->regs[0x01] = 0x0e;
    dev->regs[0x02] = 0x00; dev->regs[0x03] = 0x40;
    dev->regs[0x04] = 0x06; dev->regs[0x06] = 0x80; dev->regs[0x07] = 0x02;
    dev->regs[0x08] = 0x01; dev->regs[0x0b] = 0x06;
    for (int i = 0x60; i < 0x68; i++) dev->regs[i] = 0x01;
    cpq_tcr_drb_update(dev);
}

static void *
cpq_tcr_init(UNUSED(const device_t *info))
{
    cpq_tcr_t *dev = (cpq_tcr_t *) calloc(1, sizeof(cpq_tcr_t));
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
    pci_add_card(PCI_ADD_NORTHBRIDGE, cpq_tcr_read, cpq_tcr_write, dev, &dev->pci_slot);
    cpq_tcr_reset(dev);
    return dev;
}

static void
cpq_tcr_close(void *priv)
{
    free(priv);
}

const device_t cpq_tcr_device = {
    .name = "Compaq TCR", .internal_name = "cpq_tcr", .flags = DEVICE_PCI, .local = 0,
    .init = cpq_tcr_init, .close = cpq_tcr_close, .reset = cpq_tcr_reset,
};

/* ---- OSB ---- */
typedef struct cpq_osb_t {
    uint8_t regs[2][256];
    uint8_t pci_slot;
    uint8_t c00_idx;
    uint8_t c00_reg[256];
    uint8_t cd6_idx;
    uint8_t cd6_reg[256];
    void   *i2c;
    void   *eeprom;
    uint8_t  esn[8192];
    uint8_t  esn_saved[8192];
    uint32_t esn_size;      /* 4 KB (Deskpro 4000) or 8 KB (Professional Workstation) */
    char     esn_file[64];
    uint8_t  last_sda;
    uint8_t  cm_idx;        /* client management, 0C50h/0C51h (Professional Workstation) */
    uint8_t  cm_reg[256];
    void   *bm[2];
} cpq_osb_t;

static void
cpq_osb_ide_handlers(cpq_osb_t *dev)
{
    uint8_t *r  = dev->regs[1];
    uint16_t base;
    uint16_t main;
    uint16_t side;

    ide_pri_disable();
    ide_sec_disable();

    /* Nicht programmierte Basisadressen (0): Standardadressen des Legacy-Modus */
    main = (r[0x11] << 8) | (r[0x10] & 0xf8);
    side = ((r[0x15] << 8) | (r[0x14] & 0xfc));
    if ((main == 0) || (side == 0)) {
        main = 0x1f0;
        side = 0x3f4;
    }
    side += 2;
    ide_set_base(0, main);
    ide_set_side(0, side);
    if ((r[0x04] & 0x01) && (r[0x80] & 0x01))
        ide_pri_enable();

    main = (r[0x19] << 8) | (r[0x18] & 0xf8);
    side = ((r[0x1d] << 8) | (r[0x1c] & 0xfc));
    if ((main == 0) || (side == 0)) {
        main = 0x170;
        side = 0x374;
    }
    side += 2;
    ide_set_base(1, main);
    ide_set_side(1, side);
    if ((r[0x04] & 0x01) && (r[0x80] & 0x02))
        ide_sec_enable();

    base = (r[0x20] & 0xf0) | (r[0x21] << 8);
    sff_bus_master_handler(dev->bm[0], r[0x04] & 0x01, base);
    sff_bus_master_handler(dev->bm[1], r[0x04] & 0x01, base + 8);
}

static void
cpq_osb_c00_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_osb_t *dev = (cpq_osb_t *) priv;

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
cpq_osb_c00_read(uint16_t port, void *priv)
{
    cpq_osb_t *dev = (cpq_osb_t *) priv;

    if (!(port & 1))
        return dev->c00_idx;
    return dev->c00_reg[dev->c00_idx];
}

/* I2C lines of the configuration EEPROM (bits 7/6 out, 5/4 in). */
static void
cpq_osb_i2c_write(cpq_osb_t *dev, uint8_t val)
{
    uint8_t scl = !!(val & 0x80);
    uint8_t sda = !!(val & 0x40);

    i2c_gpio_set(dev->i2c, scl, sda);
    /* STOP-Bedingung: Inhalt sichern, falls geschrieben wurde */
    if (scl && sda && !dev->last_sda && (memcmp(dev->esn, dev->esn_saved, dev->esn_size) != 0)) {
        FILE *fp = nvr_fopen(dev->esn_file, "wb");

        if (fp != NULL) {
            fwrite(dev->esn, 1, dev->esn_size, fp);
            fclose(fp);
        }
        memcpy(dev->esn_saved, dev->esn, dev->esn_size);
    }
    dev->last_sda = sda;
}

static uint8_t
cpq_osb_i2c_read(cpq_osb_t *dev, uint8_t ret)
{
    ret &= ~0x30;
    ret |= i2c_gpio_get_scl(dev->i2c) << 5;
    ret |= i2c_gpio_get_sda(dev->i2c) << 4;

    return ret;
}

static void
cpq_osb_cd6_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_osb_t *dev = (cpq_osb_t *) priv;

    if (!(port & 1)) {
        dev->cd6_idx = val;
        return;
    }
    dev->cd6_reg[dev->cd6_idx] = val;
    if (dev->cd6_idx == 0x12)
        cpq_osb_i2c_write(dev, val);
}

static uint8_t
cpq_osb_cd6_read(uint16_t port, void *priv)
{
    cpq_osb_t *dev = (cpq_osb_t *) priv;
    uint8_t    ret;

    if (!(port & 1))
        return dev->cd6_idx;
    ret = dev->cd6_reg[dev->cd6_idx];
    if (dev->cd6_idx == 0x12)
        ret = cpq_osb_i2c_read(dev, ret);
    return ret;
}

/* Client management registers, 0C50h (index) / 0C51h (data). The BIOS reads
   the security control (80h) to decide whether a password has to be asked
   for; with nothing behind the port it read FFh and always asked. Index 00h
   bit 0 tells the BIOS to reach the EEPROM through 0CD6h/0CD7h index 12h; 12h
   here leads to the same I2C lines. */
static void
cpq_osb_cm_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_osb_t *dev = (cpq_osb_t *) priv;

    if (!(port & 1)) {
        dev->cm_idx = val;
        return;
    }
    switch (dev->cm_idx) {
        case 0x00: /* ID, read-only */
            break;
        case 0x02: /* temperature status: write 1 to clear */
            dev->cm_reg[0x02] &= ~val;
            break;
        case 0x12:
            dev->cm_reg[0x12] = val;
            cpq_osb_i2c_write(dev, val);
            break;
        default:
            dev->cm_reg[dev->cm_idx] = val;
            break;
    }
}

static uint8_t
cpq_osb_cm_read(uint16_t port, void *priv)
{
    cpq_osb_t *dev = (cpq_osb_t *) priv;

    if (!(port & 1))
        return dev->cm_idx;
    switch (dev->cm_idx) {
        case 0x00:
            return 0x01;
        case 0x12:
            return cpq_osb_i2c_read(dev, dev->cm_reg[0x12]);
        default:
            return dev->cm_reg[dev->cm_idx];
    }
}

static void
cpq_osb_write(int func, int addr, UNUSED(int len), uint8_t val, void *priv)
{
    cpq_osb_t *dev = (cpq_osb_t *) priv;
    if (func > 1)
        return;
    switch (addr) {
        case 0x00 ... 0x03:
        case 0x06 ... 0x0b:
        case 0x0e:
            return;
        default:
            break;
    }
    if (func == 1) {
        switch (addr) {
            case 0x04:
                dev->regs[1][0x04] = val & 0x45;
                break;
            case 0x05:
                dev->regs[1][0x05] = 0x00;
                break;
            case 0x10: case 0x18:
                dev->regs[1][addr] = (val & 0xf8) | 0x01;
                break;
            case 0x14: case 0x1c:
                dev->regs[1][addr] = (val & 0xfc) | 0x01;
                break;
            case 0x11: case 0x15: case 0x19: case 0x1d: case 0x21:
                dev->regs[1][addr] = val;
                break;
            case 0x20:
                dev->regs[1][addr] = (val & 0xf0) | 0x01;
                break;
            case 0x3c:
                dev->regs[1][addr] = val;
                break;
            case 0x80: /* Bit 0: primaerer, Bit 1: sekundaerer Kanal der Systemplatine aktiv */
                dev->regs[1][addr] = val & 0x03;
                break;
            default:
                return;
        }
        cpq_osb_ide_handlers(dev);
        return;
    }
    if ((addr >= 0x10) && (addr <= 0x3b))
        return; /* die ISA-Bruecke hat keine Basisadressregister */
    dev->regs[func][addr] = val;
}

static uint8_t
cpq_osb_read(int func, int addr, UNUSED(int len), void *priv)
{
    cpq_osb_t *dev = (cpq_osb_t *) priv;
    if (func > 1)
        return 0xff;
    return dev->regs[func][addr];
}

static void
cpq_osb_reset(void *priv)
{
    cpq_osb_t *dev = (cpq_osb_t *) priv;
    memset(dev->regs, 0, sizeof(dev->regs));
    memset(dev->c00_reg, 0, sizeof(dev->c00_reg));
    memset(dev->cm_reg, 0, sizeof(dev->cm_reg));
    dev->cm_idx = 0;
    for (int i = 0; i < 4; i++)
        pci_set_irq_routing(PCI_INTA + i, PCI_IRQ_DISABLED);
    dev->regs[0][0x00] = 0x11; dev->regs[0][0x01] = 0x0e; dev->regs[0][0x02] = 0x33; dev->regs[0][0x03] = 0xae;
    dev->regs[0][0x04] = 0x07; dev->regs[0][0x06] = 0x80; dev->regs[0][0x07] = 0x02;
    dev->regs[0][0x0a] = 0x01; dev->regs[0][0x0b] = 0x06; dev->regs[0][0x0e] = 0x80;
    dev->regs[0][0x60] = dev->regs[0][0x61] = dev->regs[0][0x62] = dev->regs[0][0x63] = 0x80;
    dev->regs[0][0x70] = 0x80; dev->regs[0][0x76] = dev->regs[0][0x77] = 0x04;
    dev->regs[0][0x78] = 0x02; dev->regs[0][0xa0] = 0x08; dev->regs[0][0xa8] = 0x0f; dev->regs[0][0xac] = 0x4d;
    dev->regs[1][0x00] = 0x11; dev->regs[1][0x01] = 0x0e; dev->regs[1][0x02] = 0x33; dev->regs[1][0x03] = 0xae;
    dev->regs[1][0x0a] = 0x01; dev->regs[1][0x0b] = 0x01; dev->regs[1][0x0e] = 0x00;
    dev->regs[1][0x04] = 0x01; /* die Kanaele antworten nach dem Reset an den Standardadressen */
    dev->regs[1][0x09] = 0x8a;
    dev->regs[1][0x10] = 0xf1; dev->regs[1][0x11] = 0x01;
    dev->regs[1][0x14] = 0xf5; dev->regs[1][0x15] = 0x03;
    dev->regs[1][0x18] = 0x71; dev->regs[1][0x19] = 0x01;
    dev->regs[1][0x1c] = 0x75; dev->regs[1][0x1d] = 0x03;
    dev->regs[1][0x20] = 0x01;
    dev->regs[1][0x3d] = 0x01;
    dev->regs[1][0x80] = 0x03;
    if (dev->bm[0] != NULL) {
        sff_bus_master_reset(dev->bm[0]);
        sff_bus_master_reset(dev->bm[1]);
        sff_set_slot(dev->bm[0], dev->pci_slot);
        sff_set_irq_pin(dev->bm[0], PCI_INTA);
        sff_set_irq_line(dev->bm[0], 14);
        sff_set_irq_mode(dev->bm[0], IRQ_MODE_LEGACY);
        sff_set_slot(dev->bm[1], dev->pci_slot);
        sff_set_irq_pin(dev->bm[1], PCI_INTA);
        sff_set_irq_line(dev->bm[1], 15);
        sff_set_irq_mode(dev->bm[1], IRQ_MODE_LEGACY);
        cpq_osb_ide_handlers(dev);
    }
}

static void *
cpq_osb_init(const device_t *info)
{
    cpq_osb_t *dev = (cpq_osb_t *) calloc(1, sizeof(cpq_osb_t));

    /* local bit 0: 8 KB EEPROM on the backplane (Professional Workstation 5000),
       otherwise the 4 KB one of the Deskpro 4000. One file per machine. */
    dev->esn_size = (info->local & 1) ? 8192 : 4096;
    snprintf(dev->esn_file, sizeof(dev->esn_file), "%s.eep", machine_get_internal_name());
    pci_add_card(PCI_ADD_SOUTHBRIDGE, cpq_osb_read, cpq_osb_write, dev, &dev->pci_slot);
    dev->bm[0] = device_add_inst(&sff8038i_device, 1);
    dev->bm[1] = device_add_inst(&sff8038i_device, 2);
    cpq_osb_reset(dev);
    memset(dev->esn, 0xff, sizeof(dev->esn));
    {
        FILE *fp = nvr_fopen(dev->esn_file, "rb");
        int   loaded = 0;

        if (fp != NULL) {
            loaded = (fread(dev->esn, 1, dev->esn_size, fp) == dev->esn_size);
            fclose(fp);
        }
        if (!loaded) {
            /* Keine Datei: leeres EEPROM. Die ersten 128 Byte sind das "obere CMOS" des BIOS
               (Erweiterte Adressen 80h..FFh, u. a. Passwort-Flags) und muessen 0 sein; 0xFF wuerde
               ein gesetztes Setup-Kennwort bedeuten. Die ESN bleibt leer (wird im Setup eingetragen). */
            memset(dev->esn, 0xff, sizeof(dev->esn));
            memset(dev->esn, 0x00, 0x80);
        }
        if (info->local & 1) {
            /* Professional Workstation: EEPROM 80h-91h is the chassis serial
               number record (BIOS extended CMOS 100h-111h, INT 15h E819h):
               length, 16 characters, checksum. The factory always writes it;
               left blank (FFh) Compaq's Computer Setup takes FFh as the length
               and crashes (GPF in CSWCPU.DLL). A blank record therefore starts
               out as an empty, valid one - no serial number is filled in. */
            int blank = 1;

            for (int i = 0x80; i < 0x92; i++)
                if (dev->esn[i] != 0xff)
                    blank = 0;
            if (blank)
                memset(&dev->esn[0x80], 0x00, 0x12);
        }
        memcpy(dev->esn_saved, dev->esn, dev->esn_size);
    }
    dev->cd6_reg[0x12] = 0xc0;
    dev->i2c    = i2c_gpio_init("cpq_esn");
    dev->eeprom = i2c_eeprom_init(i2c_gpio_get_bus(dev->i2c), 0x50, dev->esn, dev->esn_size, 1);
    io_sethandler(0x0c00, 0x0002, cpq_osb_c00_read, NULL, NULL, cpq_osb_c00_write, NULL, NULL, dev);
    pic_elcr_io_handler(0);
    io_sethandler(0x0cd6, 0x0002, cpq_osb_cd6_read, NULL, NULL, cpq_osb_cd6_write, NULL, NULL, dev);
    if (info->local & 1)
        io_sethandler(0x0c50, 0x0002, cpq_osb_cm_read, NULL, NULL, cpq_osb_cm_write, NULL, NULL, dev);
    return dev;
}

static void
cpq_osb_close(void *priv)
{
    cpq_osb_t *dev = (cpq_osb_t *) priv;

    i2c_eeprom_close(dev->eeprom);
    i2c_gpio_close(dev->i2c);
    free(dev);
}

const device_t cpq_osb_device = {
    .name = "Compaq OSB", .internal_name = "cpq_osb", .flags = DEVICE_PCI, .local = 0,
    .init = cpq_osb_init, .close = cpq_osb_close, .reset = cpq_osb_reset,
};

/* Professional Workstation 5000: 8 KB configuration EEPROM. */
const device_t cpq_osb_pw_device = {
    .name = "Compaq OSB (8 KB EEPROM)", .internal_name = "cpq_osb_pw", .flags = DEVICE_PCI, .local = 1,
    .init = cpq_osb_init, .close = cpq_osb_close, .reset = cpq_osb_reset,
};

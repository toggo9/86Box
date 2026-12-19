/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Board logic of the Intel 403E 486 EISA board (Intel 82350 EISA,
 *          Phoenix 80486 EISA ROM BIOS 1.10 of 10/11/91).
 *
 *          There is no data book; what follows is what the BIOS does with
 *          the registers in the system board's EISA I/O range:
 *
 *          0C01h   bits 1-0  memory map mode:
 *                              00  map bypassed, bank 0 linear
 *                              10  normal, memory decoded through the map
 *                              01  map write: a memory write stores the
 *                                  0C0Dh latch into the entry of its block
 *                              11  map read: 0C0Dh returns the entry of the
 *                                  block of the last memory write
 *                  bit 2     A20 gate (set around protected mode moves)
 *                  bit 3     shadow write: shadowed areas read the ROM and
 *                            write the RAM (used to copy the ROMs)
 *                  bit 4     shadow E0000h-FFFFFh (system BIOS)
 *                  bit 5     shadow C0000h-C7FFFh (video BIOS)
 *          0C0Dh   memory map data latch.
 *          0C02h-0C06h  other board controls (cache, on-board I/O); kept.
 *          0C04h   bit 5 read as 0 (memory sizing is skipped when set).
 *
 *          The map is an 8K x 8 RAM with one entry for each 32 KB block of
 *          the first 256 MB. Bits 5-3 of an entry select the bank (7 minus
 *          the bank number), bit 0 is set for a block that has memory; the
 *          other bits are attributes (the BIOS toggles bits 6 and 2 in its
 *          cache test). A bank answers with the low address bits, so a
 *          bank smaller than the distance between the blocks mapped to it
 *          wraps: that is how the BIOS sizes it. Banks come in pairs of
 *          the same size, 2 MB or 8 MB each, eight banks at most; the
 *          memory size is made up from them, 8 MB banks first. Sizes they
 *          cannot make up (46, 54, 58, 60 and 62 MB) leave the rest unused.
 *
 *          While the map gives every block its own address (what the BIOS
 *          programs in the end), memory runs through the normal RAM
 *          mappings; only memory writes pass through here, for the latch.
 *          While the map aliases (memory sizing), all of memory is
 *          translated here.
 *
 * Authors: Michael Pratte, <mpratte@makefox.group>
 *
 *          Copyright 2026 Michael Pratte.
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define HAVE_STDARG_H
#include <86box/86box.h>
#include "cpu.h"
#include <86box/io.h>
#include <86box/device.h>
#include <86box/mem.h>
#include <86box/chipset.h>
#include <86box/plat_unused.h>

#define MAP_BLOCKS 8192
#define MAP_SHIFT  15
#define MAP_TOP    0x10000000

#define MODE_BYPASS 0x00
#define MODE_WRITE  0x01
#define MODE_NORMAL 0x02
#define MODE_READ   0x03

typedef struct intel403e_t {
    uint8_t  regs[16];
    uint8_t  latch;
    uint8_t  map[MAP_BLOCKS];
    uint32_t last_write;

    int      translate;
    int      mid_added;
    int      map_dirty;
    int      map_linear;

    uint32_t bank_size[8];
    uint32_t bank_base[8];
    uint32_t total; /* bytes of memory in the banks */

    mem_mapping_t low_mapping;  /* 00000000-0009FFFF */
    mem_mapping_t mid_mapping;  /* 000A0000-000FFFFF, map modes only */
    mem_mapping_t high_mapping; /* 00100000-0FFFFFFF */
} intel403e_t;

static uint8_t  intel403e_readb(uint32_t addr, void *priv);
static uint16_t intel403e_readw(uint32_t addr, void *priv);
static uint32_t intel403e_readl(uint32_t addr, void *priv);

/* Where a processor address lands in the RAM, or -1 for no memory. */
static int64_t
intel403e_phys(const intel403e_t *dev, uint32_t addr)
{
    uint8_t mode = dev->regs[1] & 0x03;
    uint8_t e;
    uint8_t n;

    if (mode != MODE_NORMAL)
        return (addr < dev->total) ? (int64_t) addr : -1;

    if (addr >= MAP_TOP)
        return -1;

    e = dev->map[addr >> MAP_SHIFT];
    if (!(e & 0x01))
        return -1;

    n = 7 - ((e >> 3) & 0x07);
    if (!dev->bank_size[n])
        return -1;

    return (int64_t) dev->bank_base[n] + (addr & (dev->bank_size[n] - 1));
}

static void
intel403e_note_write(intel403e_t *dev, uint32_t addr)
{
    dev->last_write = addr;

    if ((addr < MAP_TOP) && ((dev->regs[1] & 0x03) == MODE_WRITE) &&
        (dev->map[addr >> MAP_SHIFT] != dev->latch)) {
        dev->map[addr >> MAP_SHIFT] = dev->latch;
        dev->map_dirty              = 1;
    }
}

/* In the map modes a memory write goes to the map, not to the DRAM. */
static int
intel403e_dram_write(const intel403e_t *dev)
{
    return !(dev->regs[1] & 0x01);
}

static void
intel403e_ram_writeb(uint32_t phys, uint8_t val)
{
    if (cpu_use_exec)
        mem_write_ramb_page(phys, val, &pages[phys >> 12]);
    else
        ram[phys] = val;
}

static void
intel403e_writeb(uint32_t addr, uint8_t val, void *priv)
{
    intel403e_t *dev = (intel403e_t *) priv;
    int64_t     phys;

    intel403e_note_write(dev, addr);

    if (!intel403e_dram_write(dev) || (addr >= 0xa0000 && addr < 0x100000))
        return;

    phys = intel403e_phys(dev, addr);
    if (phys >= 0)
        intel403e_ram_writeb((uint32_t) phys, val);
}

/* The common case: memory at its own address, the access within one
   block and within the RAM. */
static int
intel403e_plain(const intel403e_t *dev, uint32_t addr, uint32_t len)
{
    return !dev->translate && intel403e_dram_write(dev) &&
           (((addr ^ (addr + len - 1)) >> MAP_SHIFT) == 0) &&
           ((addr + len) <= dev->total) &&
           ((addr < 0xa0000) || (addr >= 0x100000));
}

static void
intel403e_writew(uint32_t addr, uint16_t val, void *priv)
{
    intel403e_t *dev = (intel403e_t *) priv;

    if (intel403e_plain(dev, addr, 2)) {
        dev->last_write = addr;
        if (cpu_use_exec)
            mem_write_ramw_page(addr, val, &pages[addr >> 12]);
        else
            *(uint16_t *) &ram[addr] = val;
        return;
    }

    intel403e_writeb(addr, val & 0xff, priv);
    intel403e_writeb(addr + 1, val >> 8, priv);
}

static void
intel403e_writel(uint32_t addr, uint32_t val, void *priv)
{
    intel403e_t *dev = (intel403e_t *) priv;

    if (intel403e_plain(dev, addr, 4)) {
        dev->last_write = addr;
        if (cpu_use_exec)
            mem_write_raml_page(addr, val, &pages[addr >> 12]);
        else
            *(uint32_t *) &ram[addr] = val;
        return;
    }

    intel403e_writew(addr, val & 0xffff, priv);
    intel403e_writew(addr + 2, val >> 16, priv);
}

static uint8_t
intel403e_readb(uint32_t addr, void *priv)
{
    const intel403e_t *dev  = (intel403e_t *) priv;
    int64_t           phys = intel403e_phys(dev, addr);

    return (phys >= 0) ? ram[phys] : 0xff;
}

static uint16_t
intel403e_readw(uint32_t addr, void *priv)
{
    return intel403e_readb(addr, priv) | (intel403e_readb(addr + 1, priv) << 8);
}

static uint32_t
intel403e_readl(uint32_t addr, void *priv)
{
    return intel403e_readw(addr, priv) | (intel403e_readw(addr + 2, priv) << 16);
}

/* Does every block answer at its own address, as the plain RAM mappings
   do? Blocks past the end of memory must have no memory. */
static int
intel403e_map_is_linear(intel403e_t *dev)
{
    uint32_t top = dev->total;
    uint32_t addr;
    int64_t  phys;

    if ((dev->regs[1] & 0x03) != MODE_NORMAL)
        return 1;

    if (!dev->map_dirty)
        return dev->map_linear;

    dev->map_dirty  = 0;
    dev->map_linear = 0;

    for (uint32_t b = 0; b < MAP_BLOCKS; b++) {
        addr = b << MAP_SHIFT;
        if ((addr >= 0xa0000) && (addr < 0x100000))
            continue;
        phys = intel403e_phys(dev, addr);
        if (addr < top) {
            if (phys != (int64_t) addr)
                return 0;
        } else if (phys >= 0)
            return 0;
    }

    dev->map_linear = 1;
    return 1;
}

static void
intel403e_recalc_map(intel403e_t *dev, int force)
{
    int translate = !intel403e_map_is_linear(dev);

    if (!force && (translate == dev->translate))
        ;
    else if (translate) {
        mem_mapping_disable(&ram_low_mapping);
        if (mem_size > 1024)
            mem_mapping_disable(&ram_high_mapping);
        mem_mapping_set_handler(&dev->low_mapping, intel403e_readb, intel403e_readw, intel403e_readl,
                                intel403e_writeb, intel403e_writew, intel403e_writel);
        mem_mapping_set_handler(&dev->high_mapping, intel403e_readb, intel403e_readw, intel403e_readl,
                                intel403e_writeb, intel403e_writew, intel403e_writel);
    } else {
        mem_mapping_set_handler(&dev->low_mapping, NULL, NULL, NULL,
                                intel403e_writeb, intel403e_writew, intel403e_writel);
        mem_mapping_set_handler(&dev->high_mapping, NULL, NULL, NULL,
                                intel403e_writeb, intel403e_writew, intel403e_writel);
        mem_mapping_enable(&ram_low_mapping);
        if (mem_size > 1024)
            mem_mapping_enable(&ram_high_mapping);
    }

    /* The ROM and video area only reach the map in the map modes. The
       mapping is added when it is first needed, so that it comes after the
       video card's and wins over it. */
    if (dev->regs[1] & 0x01) {
        if (!dev->mid_added) {
            mem_mapping_add(&dev->mid_mapping, 0x000a0000, 0x00060000,
                            NULL, NULL, NULL, intel403e_writeb, intel403e_writew, intel403e_writel,
                            NULL, 0, dev);
            dev->mid_added = 1;
        } else
            mem_mapping_enable(&dev->mid_mapping);
    } else if (dev->mid_added)
        mem_mapping_disable(&dev->mid_mapping);

    if (force || (translate != dev->translate)) {
        dev->translate = translate;
        flushmmucache();
    }
}

static void
intel403e_recalc_shadow(intel403e_t *dev)
{
    uint8_t  r    = dev->regs[1];
    uint32_t mode = (r & 0x08) ? (MEM_READ_EXTANY | MEM_WRITE_INTERNAL) :
                                 (MEM_READ_INTERNAL | MEM_WRITE_EXTANY);

    mem_set_mem_state_both(0xc0000, 0x08000, (r & 0x20) ? mode : (MEM_READ_EXTANY | MEM_WRITE_EXTANY));
    mem_set_mem_state_both(0xe0000, 0x20000, (r & 0x10) ? mode : (MEM_READ_EXTANY | MEM_WRITE_EXTANY));

    shadowbios       = (r & 0x10) && !(r & 0x08);
    shadowbios_write = (r & 0x10) && (r & 0x08);

    flushmmucache_nopc();
}

static void
intel403e_write(uint16_t port, uint8_t val, void *priv)
{
    intel403e_t *dev = (intel403e_t *) priv;
    uint8_t     old;

    switch (port) {
        case 0x0c01:
            old          = dev->regs[1];
            dev->regs[1] = val;
            if ((old ^ val) & 0x04) {
                mem_a20_alt = !!(val & 0x04);
                mem_a20_recalc();
            }
            if ((old ^ val) & 0x38)
                intel403e_recalc_shadow(dev);
            if ((old ^ val) & 0x03)
                intel403e_recalc_map(dev, 0);
            break;

        case 0x0c0d:
            dev->latch = val;
            break;

        case 0x0c02 ... 0x0c06:
            dev->regs[port & 0x0f] = val;
            break;

        default:
            break;
    }
}

static uint8_t
intel403e_read(uint16_t port, void *priv)
{
    const intel403e_t *dev = (intel403e_t *) priv;
    uint8_t           ret = 0xff;

    switch (port) {
        case 0x0c0d:
            if ((dev->regs[1] & 0x03) == MODE_READ)
                ret = (dev->last_write < MAP_TOP) ? dev->map[dev->last_write >> MAP_SHIFT] : 0xff;
            else
                ret = dev->latch;
            break;

        case 0x0c04:
            ret = dev->regs[4] & ~0x20;
            break;

        case 0x0c01 ... 0x0c03:
        case 0x0c05 ... 0x0c06:
            ret = dev->regs[port & 0x0f];
            break;

        default:
            break;
    }

    return ret;
}

/* Make up the banks from the memory size: pairs of equal banks, 8 MB banks
   first so that each bank starts on a multiple of its size. */
static void
intel403e_setup_banks(intel403e_t *dev)
{
    static const uint32_t sizes[2] = { 8192, 2048 };
    uint32_t              best     = 0;
    uint32_t              best_cfg = 0;
    uint32_t              base;
    uint32_t              cfg;
    uint32_t              total;
    uint32_t              c;
    int                   n;

    /* Each of the four pairs: 0 empty, 1/2 one/two 8 MB banks, 3/4 one/two
       2 MB banks. Pairs of 8 MB banks come first. */
    for (cfg = 0; cfg < 625; cfg++) {
        total = 0;
        c     = cfg;
        int ok    = 1;
        int small = 0;
        for (int p = 0; p < 4; p++) {
            uint32_t k = c % 5;
            c /= 5;
            if (k == 0)
                continue;
            if (k <= 2) {
                if (small)
                    ok = 0;
                total += k * 8192;
            } else {
                small = 1;
                total += (k - 2) * 2048;
            }
        }
        if (ok && (total <= mem_size) && (total > best)) {
            best     = total;
            best_cfg = cfg;
        }
    }

    memset(dev->bank_size, 0, sizeof(dev->bank_size));
    memset(dev->bank_base, 0, sizeof(dev->bank_base));

    base = 0;
    c    = best_cfg;
    for (int p = 0; p < 4; p++) {
        uint32_t k = c % 5;
        c /= 5;
        if (k == 0)
            continue;
        uint32_t sz  = (k <= 2) ? sizes[0] : sizes[1];
        int      cnt = (k <= 2) ? k : (k - 2);
        for (n = 0; n < cnt; n++) {
            dev->bank_size[(p << 1) + n] = sz << 10;
            dev->bank_base[(p << 1) + n] = base << 10;
            base += sz;
        }
    }

    dev->total = base << 10;
}

static void
intel403e_reset(void *priv)
{
    intel403e_t *dev = (intel403e_t *) priv;

    memset(dev->regs, 0x00, sizeof(dev->regs));
    dev->latch      = 0x00;
    dev->last_write = 0x00000000;

    mem_a20_alt = 0;
    mem_a20_recalc();

    intel403e_recalc_shadow(dev);
    dev->map_dirty = 1;
    intel403e_recalc_map(dev, 1);
}

static void
intel403e_close(void *priv)
{
    intel403e_t *dev = (intel403e_t *) priv;

    mem_mapping_enable(&ram_low_mapping);
    if (mem_size > 1024)
        mem_mapping_enable(&ram_high_mapping);

    free(dev);
}

static void *
intel403e_init(UNUSED(const device_t *info))
{
    intel403e_t *dev = (intel403e_t *) calloc(1, sizeof(intel403e_t));

    /* The map RAM has no defined contents at power on. */
    memset(dev->map, 0x7e, sizeof(dev->map));

    intel403e_setup_banks(dev);

    mem_mapping_add(&dev->low_mapping, 0x00000000, 0x000a0000,
                    NULL, NULL, NULL, intel403e_writeb, intel403e_writew, intel403e_writel,
                    NULL, 0, dev);
    mem_mapping_add(&dev->high_mapping, 0x00100000, MAP_TOP - 0x00100000,
                    NULL, NULL, NULL, intel403e_writeb, intel403e_writew, intel403e_writel,
                    NULL, 0, dev);
    io_sethandler(0x0c01, 0x0006, intel403e_read, NULL, NULL, intel403e_write, NULL, NULL, dev);
    io_sethandler(0x0c0d, 0x0001, intel403e_read, NULL, NULL, intel403e_write, NULL, NULL, dev);

    intel403e_reset(dev);

    return dev;
}

const device_t intel403e_device = {
    .name          = "Intel 403E board logic",
    .internal_name = "intel403e",
    .flags         = 0,
    .local         = 0,
    .init          = intel403e_init,
    .close         = intel403e_close,
    .reset         = intel403e_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Implementation of the Western Digital FE3600 chip set
 *          (FE3001 / FE3010B / FE3021 / FE3031), AT variant.
 *
 *          FE3021 register file: memory addresses FFF00h..FFFFFh inside the
 *          BIOS ROM area, unlocked by eight writes to FFF00h and locked again
 *          by reading FFFFFh; FFF01h returns the version number and a bit
 *          that toggles on every read.  The registers are 4 bits wide.
 *
 *          Emulated: up to four DRAM banks (256 Kbit or 1 Mbit chips, 16
 *          bit wide), the address windows of the banks (bank 0 with its
 *          three splits), the bank size and interleave configuration, the
 *          RAM write protect block, and the write-only FE3001 timing
 *          registers.  EMS page registers and the DRAM timing modes are
 *          stored but have no effect.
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
#include <86box/rom.h>
#include <86box/chipset.h>
#include <86box/plat_unused.h>

#define WD_SLOTS 16

struct wd_fe3600_t;

typedef struct wd_slot_t {
    mem_mapping_t       map;
    struct wd_fe3600_t *dev;
    uint32_t            base;
    uint32_t            size;
    uint32_t            off;   /* offset into ram[] of the first byte        */
    uint32_t            wbase; /* start of the window the slot belongs to    */
    uint8_t             alias; /* chip is smaller than the configured size   */
} wd_slot_t;

typedef struct wd_fe3600_t {
    uint8_t       unlocked;
    uint8_t       need_top; /* CS base still to be set to FFFF0000h after a hard reset */
    uint8_t       count;
    uint8_t       toggle;
    uint8_t       regs[256];
    uint8_t       fe3001_ptr;
    uint8_t       fe3001_regs[16];
    uint8_t       chip[4];  /* installed chips: 0 none, 1 = 256 Kbit, 4 = 1 Mbit */
    uint32_t      cap[4];   /* capacity of each bank in bytes                     */
    uint32_t      ram_size; /* bytes of installed RAM                             */
    wd_slot_t     slot[WD_SLOTS];
    mem_mapping_t mapw_lo;
    mem_mapping_t mapw_hi;
    mem_mapping_t mapr_lo;
    mem_mapping_t mapr_hi;
    mem_mapping_t map_romhi;
    mem_mapping_t map_romtop;
} wd_fe3600_t;

static void wd_recalc(wd_fe3600_t *dev);

static uint8_t
wd_rom_byte(uint32_t addr)
{
    return rom[addr & biosmask];
}

/* ---- RAM slot handlers --------------------------------------------- */

static inline uint32_t
wd_index(wd_slot_t *s, uint32_t addr)
{
    uint32_t rel = addr - s->wbase;

    /* 256 Kbit chips on a 1 Mbit multiplexer: A10 and A20 are lost. */
    if (s->alias)
        rel &= ~(0x00000400UL | 0x00100000UL);

    return s->off + (rel - (s->base - s->wbase));
}

static int
wd_protected(wd_fe3600_t *dev, uint32_t addr)
{
    uint32_t up = dev->regs[0x53] & 0x0f;
    uint32_t lo = dev->regs[0x55] & 0x0f;

    if (addr < 0x80000 || addr >= 0x100000)
        return 0;
    if (up < lo)
        return 0;
    {
        uint32_t blk = (addr >> 16) & 0x0f; /* 8..F */
        return (blk >= lo) && (blk <= up);
    }
}

static uint8_t
wd_ram_read(uint32_t addr, void *priv)
{
    wd_slot_t *s   = (wd_slot_t *) priv;
    uint32_t   idx = wd_index(s, addr);

    if (idx >= s->dev->ram_size)
        return 0xff;
    return ram[idx];
}

static uint16_t
wd_ram_readw(uint32_t addr, void *priv)
{
    return (uint16_t) (wd_ram_read(addr, priv) | (wd_ram_read(addr + 1, priv) << 8));
}

static uint32_t
wd_ram_readl(uint32_t addr, void *priv)
{
    return wd_ram_readw(addr, priv) | ((uint32_t) wd_ram_readw(addr + 2, priv) << 16);
}

static void
wd_ram_write(uint32_t addr, uint8_t val, void *priv)
{
    wd_slot_t *s   = (wd_slot_t *) priv;
    uint32_t   idx = wd_index(s, addr);

    if (idx >= s->dev->ram_size)
        return;
    if (wd_protected(s->dev, addr))
        return;
    ram[idx] = val;
}

static void
wd_ram_writew(uint32_t addr, uint16_t val, void *priv)
{
    wd_ram_write(addr, val & 0xff, priv);
    wd_ram_write(addr + 1, val >> 8, priv);
}

static void
wd_ram_writel(uint32_t addr, uint32_t val, void *priv)
{
    wd_ram_writew(addr, val & 0xffff, priv);
    wd_ram_writew(addr + 2, val >> 16, priv);
}

/* ---- window decoding ------------------------------------------------ */

static void
wd_slot_set(wd_fe3600_t *dev, int n, uint32_t base, uint32_t size, uint32_t off,
            uint32_t wbase, uint8_t alias)
{
    wd_slot_t *s = &dev->slot[n];

    s->base  = base;
    s->size  = size;
    s->off   = off;
    s->wbase = wbase;
    s->alias = alias;
    mem_mapping_set_addr(&s->map, base, size);
    mem_mapping_set_p(&s->map, s);
    if (!alias && (off + size <= dev->ram_size))
        mem_mapping_set_exec(&s->map, ram + off);
    else
        mem_mapping_set_exec(&s->map, NULL);
}

static uint8_t
wd_reg2(wd_fe3600_t *dev, int hi)
{
    return (uint8_t) (((dev->regs[hi] & 0x0f) << 4) | (dev->regs[hi + 1] & 0x0f));
}

static void
wd_recalc(wd_fe3600_t *dev)
{
    /* window registers: {upper MSD, lower MSD} per window */
    static const struct {
        uint8_t up;
        uint8_t lo;
        uint8_t bank;
    } win[] = {
        { 0x56, 0x58, 0 }, /* bank 0, lower split  */
        { 0x5e, 0x60, 0 }, /* bank 0, middle split */
        { 0x5a, 0x5c, 0 }, /* bank 0, upper split  */
        { 0x62, 0x64, 1 },
        { 0x66, 0x68, 2 },
        { 0x6a, 0x6c, 3 }
    };
    uint32_t used[4] = { 0, 0, 0, 0 }; /* bytes of the bank group already assigned */
    uint32_t grpcap[4];
    uint32_t grpoff[4];
    int      grp[4];
    int      cfg = dev->regs[0x6f] & 0x07;
    int      n   = 0;
    int      i;

    /* Interleave groups: leader bank owns the capacity of its partners. */
    for (i = 0; i < 4; i++) {
        grp[i]    = i;
        grpcap[i] = dev->cap[i];
    }
    switch (cfg) {
        case 3: /* 2 paired with 3 */
            grp[3] = 2;
            break;
        case 5: /* 0 paired with 1 */
            grp[1] = 0;
            break;
        case 7: /* 0-1 and 2-3 */
            grp[1] = 0;
            grp[3] = 2;
            break;
        case 6: /* all four */
            grp[1] = grp[2] = grp[3] = 0;
            break;
        default:
            break;
    }
    for (i = 0; i < 4; i++)
        grpcap[i] = 0;
    for (i = 0; i < 4; i++)
        grpcap[grp[i]] += dev->cap[i];
    {
        /* offset of each group's storage inside ram[]: in bank order */
        uint32_t o = 0;
        for (i = 0; i < 4; i++) {
            grpoff[i] = 0;
            if (grp[i] == i) {
                grpoff[i] = o;
                o += grpcap[i];
            }
        }
    }

    for (i = 0; i < WD_SLOTS; i++)
        mem_mapping_disable(&dev->slot[i].map);

    for (i = 0; i < 6; i++) {
        int      b = win[i].bank;
        uint32_t up, lo, base, end, size, remain;
        int      csz;
        uint8_t  alias = 0;

        if (grp[b] != b || dev->cap[b] == 0)
            continue;

        up = wd_reg2(dev, win[i].up);
        lo = wd_reg2(dev, win[i].lo);
        if (lo > up)
            continue;

        /* configured size of bank b (FFF70/FFF71): 00 = 256K, 01 = 1M, 11 = 64K */
        csz = (b < 2) ? ((dev->regs[0x70] >> (b * 2)) & 3) : ((dev->regs[0x71] >> ((b - 2) * 2)) & 3);
        if ((csz == 1) && (dev->chip[b] == 1))
            alias = 1;

        base = lo << 16;
        end  = ((up + 1) << 16);
        if (end > 0x1000000)
            end = 0x1000000;
        size = end - base;

        remain = grpcap[b] - used[b];
        if (size > remain)
            size = remain;
        if (size == 0)
            continue;

        /* Split into pieces so that E0000h..FFFFFh gets its own slots. */
        {
            uint32_t pos = base;
            uint32_t off = grpoff[b] + used[b];

            while (pos < base + size) {
                uint32_t lim = base + size;
                uint32_t seg_end;

                if (pos < 0xe0000 && lim > 0xe0000)
                    seg_end = 0xe0000;
                else if (pos < 0xf0000 && pos >= 0xe0000 && lim > 0xf0000)
                    seg_end = 0xf0000;
                else if (pos >= 0xf0000 && pos < 0x100000 && lim > 0x100000)
                    seg_end = 0x100000;
                else
                    seg_end = lim;

                if (n < WD_SLOTS) {
                    wd_slot_set(dev, n, pos, seg_end - pos, off + (pos - base), base, alias);
                    n++;
                }
                pos = seg_end;
            }
            used[b] += size;
        }
    }
}

/* ---- FE3021 register file in the ROM area --------------------------- */

static void
wd_set_unlocked(wd_fe3600_t *dev, int on)
{
    dev->unlocked = on;
    dev->count    = 0;
    if (on) {
        dev->toggle = 0;
        mem_mapping_enable(&dev->mapr_lo);
        mem_mapping_enable(&dev->mapr_hi);
    } else {
        mem_mapping_disable(&dev->mapr_lo);
        mem_mapping_disable(&dev->mapr_hi);
    }
}

static uint8_t
wd_reg_read(uint32_t addr, void *priv)
{
    wd_fe3600_t *dev = (wd_fe3600_t *) priv;
    uint8_t      reg = addr & 0xff;
    uint8_t      ret = wd_rom_byte(addr);

    if (reg == 0xff) {
        /* Reading FFFFF locks the register set again. */
        wd_set_unlocked(dev, 0);
        return ret;
    }

    if (reg == 0x01) {
        /* Version: 000 when T = 0, 111 when T = 1. */
        ret = dev->toggle ? 0x0f : 0x00;
        dev->toggle ^= 1;
        return ret;
    }

    return dev->regs[reg] & 0x0f;
}

static void
wd_reg_write(uint32_t addr, uint8_t val, void *priv)
{
    wd_fe3600_t *dev = (wd_fe3600_t *) priv;
    uint8_t      reg = addr & 0xff;

    if (!dev->unlocked) {
        int i;

        /* The write also reaches the RAM behind the register area. */
        for (i = 0; i < WD_SLOTS; i++) {
            wd_slot_t *sl = &dev->slot[i];

            if (sl->map.enable && (addr >= sl->base) && (addr < sl->base + sl->size))
                wd_ram_write(addr, val, sl);
        }

        if (reg == 0x00) {
            if (++dev->count >= 8)
                wd_set_unlocked(dev, 1);
        } else
            dev->count = 0;
        return;
    }

    dev->regs[reg] = val & 0x0f;

    if ((reg >= 0x50) && (reg <= 0x71))
        wd_recalc(dev);
}

/*
   The 386SX starts with the hidden CS base at FFFF0000h.  The BIOS reset
   vector is a near jump, so the BIOS keeps running with that base (ROM at
   FF0000h) until its first far transfer, and copies itself with CS:SI (ROM)
   to ES:DI (the shadow RAM at F0000h).  86Box loads CS with F000h, base
   F0000h, on a reset, so the base is restored here: at the BIOS' first POST
   code after a hard reset (port 80h = 00h) and after the reset by port EFh.
   Later POST code 00h writes (the BIOS writes them in its debugger context
   save) must not touch the CS base.
*/
static void
wd_cs_top(void)
{
    cpu_state.seg_cs.base = 0xffff0000;
    flushmmucache();
}

static void
wd_post_write(UNUSED(uint16_t addr), uint8_t val, void *priv)
{
    wd_fe3600_t *dev = (wd_fe3600_t *) priv;

    if ((val == 0x00) && dev->need_top) {
        dev->need_top = 0;
        wd_cs_top();
    }
}

/*
   Zenith board ports.  The cache card (ports 09F4h, 0AF4h, 0BF4h, 0EF4h) is
   absent: 0EF4h reads 0, which makes the BIOS skip the cache test.
*/
static uint8_t
wd_cache_read(UNUSED(uint16_t addr), UNUSED(void *priv))
{
    return 0x00;
}

/* Reading port EFh resets the CPU; the BIOS uses it to leave protected mode. */
static uint8_t
wd_ef_read(UNUSED(uint16_t addr), UNUSED(void *priv))
{
    softresetx86();
    cpu_set_edx();
    wd_cs_top();
    return 0xff;
}

static void
wd_fe3001_write(uint16_t addr, uint8_t val, void *priv)
{
    wd_fe3600_t *dev = (wd_fe3600_t *) priv;

    switch (addr) {
        case 0x72:
            dev->fe3001_ptr = ((val >> 2) & 0x03) | ((val >> 4) & 0x0c);
            break;
        case 0x73:
            dev->fe3001_regs[dev->fe3001_ptr & 0x0f] = ((val >> 2) & 0x03) | ((val >> 4) & 0x0c);
            break;
        default:
            /* 63h: speed select / lock register, write only. */
            break;
    }
}

static uint8_t
wd_romhi_read(uint32_t addr, UNUSED(void *priv))
{
    return wd_rom_byte(addr);
}

/* ---- reset / init ---------------------------------------------------- */

static void
wd_reset_regs(wd_fe3600_t *dev)
{
    memset(dev->regs, 0x00, sizeof(dev->regs));

    /* Master reset values (FE3021 data book). */
    dev->regs[0x55] = 0x0f;
    dev->regs[0x57] = 0x09;
    dev->regs[0x59] = 0x08;
    dev->regs[0x5c] = 0x0f;
    dev->regs[0x5d] = 0x0f;
    dev->regs[0x60] = 0x0f;
    dev->regs[0x61] = 0x0f;
    dev->regs[0x62] = 0x00;
    dev->regs[0x63] = 0x07;
    dev->regs[0x64] = 0x00;
    dev->regs[0x65] = 0x00;
    dev->regs[0x68] = 0x0f;
    dev->regs[0x69] = 0x0f;
    dev->regs[0x6c] = 0x0f;
    dev->regs[0x6d] = 0x0f;
    dev->regs[0x76] = 0x0f;
    dev->regs[0x77] = 0x0f;
    dev->unlocked   = 0;
    dev->count      = 0;
    dev->toggle     = 0;
}

static void
wd_fe3600_reset(void *priv)
{
    wd_fe3600_t *dev = (wd_fe3600_t *) priv;

    wd_reset_regs(dev);
    wd_set_unlocked(dev, 0);
    wd_recalc(dev);
    dev->need_top = 1;
}

static void
wd_fe3600_close(void *priv)
{
    wd_fe3600_t *dev = (wd_fe3600_t *) priv;

    free(dev);
}

static void *
wd_fe3600_init(UNUSED(const device_t *info))
{
    wd_fe3600_t *dev = (wd_fe3600_t *) calloc(1, sizeof(wd_fe3600_t));
    int          i;

    dev->need_top = 1;

    /*
       Installed DRAM, chosen from the amount of RAM of the machine.  The
       BIOS only knows the combinations of its configuration table:
       512 KB banks (256 Kbit chips) and 2 MB banks (1 Mbit chips).
     */
    {
        int mb = mem_size >> 10;

        static const uint8_t cfgs[9][4] = {
            { 0, 0, 0, 0 }, /* 0  */
            { 1, 1, 0, 0 }, /* 1 MB */
            { 4, 0, 0, 0 }, /* 2 MB */
            { 1, 1, 4, 0 }, /* 3 MB */
            { 4, 4, 0, 0 }, /* 4 MB */
            { 1, 1, 4, 4 }, /* 5 MB */
            { 4, 4, 4, 0 }, /* 6 MB */
            { 4, 4, 4, 0 }, /* 7 MB: only 6 MB are used */
            { 4, 4, 4, 4 }  /* 8 MB */
        };

        if (mb > 8)
            mb = 8;
        for (i = 0; i < 4; i++) {
            dev->chip[i] = cfgs[mb][i];
            dev->cap[i]  = (dev->chip[i] == 4) ? (2U << 20) : (dev->chip[i] == 1 ? (512U << 10) : 0);
            dev->ram_size += dev->cap[i];
        }
    }

    /* The generic RAM mappings are replaced by the memory controller. */
    mem_mapping_disable(&ram_low_mapping);
    mem_mapping_disable(&ram_mid_mapping);
    mem_mapping_disable(&ram_remapped_mapping);
    mem_mapping_disable(&ram_high_mapping);

    for (i = 0; i < WD_SLOTS; i++) {
        dev->slot[i].dev = dev;
        mem_mapping_add(&dev->slot[i].map, 0, 0,
                        wd_ram_read, wd_ram_readw, wd_ram_readl,
                        wd_ram_write, wd_ram_writew, wd_ram_writel,
                        NULL, 0, &dev->slot[i]);
        mem_mapping_disable(&dev->slot[i].map);
    }

    io_sethandler(0x0063, 0x0001, NULL, NULL, NULL, wd_fe3001_write, NULL, NULL, dev);
    io_sethandler(0x0072, 0x0002, NULL, NULL, NULL, wd_fe3001_write, NULL, NULL, dev);
    io_sethandler(0x09f4, 0x0001, wd_cache_read, NULL, NULL, NULL, NULL, NULL, dev);
    io_sethandler(0x0af4, 0x0001, wd_cache_read, NULL, NULL, NULL, NULL, NULL, dev);
    io_sethandler(0x0bf4, 0x0001, wd_cache_read, NULL, NULL, NULL, NULL, NULL, dev);
    io_sethandler(0x0ef4, 0x0001, wd_cache_read, NULL, NULL, NULL, NULL, NULL, dev);
    io_sethandler(0x00ef, 0x0001, wd_ef_read, NULL, NULL, NULL, NULL, NULL, dev);
    io_sethandler(0x0080, 0x0001, NULL, NULL, NULL, wd_post_write, NULL, NULL, dev);

    /* The 64 KB BIOS ROM answers at FE0000h and FF0000h (24 bit bus). */
    mem_mapping_add(&dev->map_romhi, 0x00fe0000, 0x10000,
                    wd_romhi_read, NULL, NULL,
                    NULL, NULL, NULL,
                    NULL, MEM_MAPPING_EXTERNAL, dev);
    mem_mapping_add(&dev->map_romtop, 0x00ff0000, 0x10000,
                    wd_romhi_read, NULL, NULL,
                    NULL, NULL, NULL,
                    rom, MEM_MAPPING_EXTERNAL, dev);

    mem_mapping_add(&dev->mapw_lo, 0x000fff00, 0x100,
                    NULL, NULL, NULL,
                    wd_reg_write, NULL, NULL,
                    NULL, 0, dev);
    mem_mapping_add(&dev->mapw_hi, 0x00ffff00, 0x100,
                    NULL, NULL, NULL,
                    wd_reg_write, NULL, NULL,
                    NULL, 0, dev);
    mem_mapping_add(&dev->mapr_lo, 0x000fff00, 0x100,
                    wd_reg_read, NULL, NULL,
                    NULL, NULL, NULL,
                    NULL, 0, dev);
    mem_mapping_add(&dev->mapr_hi, 0x00ffff00, 0x100,
                    wd_reg_read, NULL, NULL,
                    NULL, NULL, NULL,
                    NULL, 0, dev);
    mem_mapping_disable(&dev->mapr_lo);
    mem_mapping_disable(&dev->mapr_hi);
    wd_reset_regs(dev);
    wd_recalc(dev);

    return dev;
}

const device_t wd_fe3600_device = {
    .name          = "Western Digital FE3600",
    .internal_name = "wd_fe3600",
    .flags         = 0,
    .local         = 0,
    .init          = wd_fe3600_init,
    .close         = wd_fe3600_close,
    .reset         = wd_fe3600_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

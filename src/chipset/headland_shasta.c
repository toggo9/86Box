/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Implementation of the Headland HTK340 "Shasta" 486 chipset,
 *          consisting of the HT321 ISA controller and the HT342 memory
 *          control unit (MCU), according to the HTK340 data sheet,
 *          755-0017-01 Rev. 2 (11/92).
 *
 *          Both chips are programmed through the same pair of ports:
 *
 *              28h  index (write; read returns the current index)
 *              24h  data
 *
 *          Indices 00h-1Fh belong to the HT321, 20h-2Dh to the HT342.
 *
 *          HT321 (what is emulated here):
 *              00h  chip / revision ID (read-only)
 *              01h  system clocking (sets the ISA bus speed)
 *              02h  system parameters (EN_PORT92 gates port 92h)
 *              04h  co-processor, 06h  DMA (extended DMA page registers)
 *              07h  EPROM, 08h  hole enables, 10h/11h/19h/1Ah/1Ch/1Dh  holes
 *          The integrated 8237/8259/8254 are the standard AT ones that
 *          the machine already provides.
 *
 *          HT342:
 *              20h  ID, 21h  features, 22h  cache enable
 *              24h-27h  DRAM options, 2Bh  other options, 2Dh  DRAM option 5
 *              28h/29h/2Ah  double-indexing scheme (transfer control, RAM
 *              address, data transfer) giving access to
 *                  - EMS translation RAM (4 entries)
 *                  - REMAP RAM
 *                  - EMS page descriptor RAM (24 pages, A0000h-FFFFFh)
 *                  - NON_CACHEHIMEM, NON_CACHE1MLO/HI
 *                  - TOP_OF_REMAP_MEMORY, TOP_OF_MEMORY
 *
 *          Memory model: the installed DRAM is one contiguous block that
 *          starts at address 0. TOP_OF_MEMORY (TM) is the first address
 *          above the contiguous DRAM, TOP_OF_REMAP_MEMORY (TRM) - TM is the
 *          amount of 16 kB pages from A0000h-FFFFFh that is re-mapped above
 *          TM. A0000h-FFFFFh is split in 24 pages of 16 kB, each one of
 *          which has a descriptor (shadow / read / write / EMS enable).
 *          DRAM bank, interleave, paging and timing registers are kept so
 *          that software can read them back, but do not influence the
 *          emulated memory map.
 *
 * Authors: (the 86Box project)
 *
 *          Copyright 2026 the 86Box authors.
 */
#ifdef ENABLE_HEADLAND_SHASTA_LOG
#include <stdarg.h>
#endif
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#ifdef ENABLE_HEADLAND_SHASTA_LOG
#define HAVE_STDARG_H
#endif
#include <86box/86box.h>
#include "cpu.h"
#include "x86.h"
#include <86box/timer.h>
#include <86box/io.h>
#include <86box/mem.h>
#include <86box/dma.h>
#include <86box/device.h>
#include <86box/plat_unused.h>
#include <86box/port_92.h>
#include <86box/chipset.h>
#include <86box/log.h>

#ifdef ENABLE_HEADLAND_SHASTA_LOG
int shasta_do_log = ENABLE_HEADLAND_SHASTA_LOG;

static void
shasta_log(void *priv, const char *fmt, ...)
{
    if (shasta_do_log) {
        va_list ap;
        va_start(ap, fmt);
        log_out(priv, fmt, ap);
        va_end(ap);
    }
}
#else
#    define shasta_log(fmt, ...)
#endif

/* HT321 chip revisions (INDEX 00h bits 3:0). */
#define SHASTA_HT321_REV_C 0x02
#define SHASTA_HT321_REV_D 0x03

/* HT342 identifier (INDEX 20h): DRAM controller ID 2, revision A. */
#define SHASTA_HT342_ID    0x20

/* EMS page descriptor bits. */
#define EMS_DESC_SHADOW    0x01
#define EMS_DESC_READ      0x02
#define EMS_DESC_WRITE     0x04
#define EMS_DESC_CACHE     0x08
#define EMS_DESC_EMS       0x20

/* HT342 transfer destinations (INDEX 28h bits 3:0). */
#define XFER_ETR_MSB       0x0
#define XFER_ETR_LSB       0x1
#define XFER_REMAP         0x2
#define XFER_EMS_DESC      0x3
#define XFER_NC_HIMEM_MSB  0x8
#define XFER_NC_HIMEM_LSB  0x9
#define XFER_NC_1M_LO      0xa
#define XFER_NC_1M_HI      0xb
#define XFER_TRM_MSB       0xc
#define XFER_TRM_LSB       0xd
#define XFER_TM_MSB        0xe
#define XFER_TM_LSB        0xf

#define SHASTA_PAGES       24
#define SHASTA_PAGE_SIZE   0x4000
#define SHASTA_PAGE_BASE   0x0a0000
#define SHASTA_NO_PHYS     0xffffffff

typedef struct shasta_pg_t {
    struct shasta_t *dev;
    uint32_t         phys; /* Offset into ram[], or SHASTA_NO_PHYS. */
} shasta_pg_t;

typedef struct shasta_t {
    uint8_t rev;
    uint8_t idx;

    /* HT321 */
    uint8_t ht321_regs[0x20];
    uint8_t ht321_mask[0x20];
    uint8_t dma_high_page_added;

    /* HT342 */
    uint8_t  cache_opt;      /* 22h */
    uint8_t  dram_opt[4];    /* 24h-27h */
    uint8_t  xfer_ctrl;      /* 28h */
    uint8_t  ram_addr;       /* 29h */
    uint8_t  xfer_data;      /* 2Ah */
    uint8_t  other_opt;      /* 2Bh */
    uint8_t  dram_opt5;      /* 2Dh */
    uint8_t  nc_1m_lo;
    uint8_t  nc_1m_hi;
    uint16_t nc_himem;
    uint16_t tm;
    uint16_t trm;
    uint16_t etr[4];
    uint8_t  remap[32];
    uint8_t  ems_desc[32];

    void *port_92;
    uint8_t p92_on;

    shasta_pg_t ems_pg[SHASTA_PAGES];
    shasta_pg_t remap_pg[SHASTA_PAGES];

    mem_mapping_t ems_mapping[SHASTA_PAGES];
    mem_mapping_t remap_mapping[SHASTA_PAGES];

    void *log;
} shasta_t;

/* ------------------------------------------------------------------ */
/*  Memory                                                            */
/* ------------------------------------------------------------------ */

static uint8_t
shasta_pg_read_b(uint32_t addr, void *priv)
{
    const shasta_pg_t *pg = (shasta_pg_t *) priv;

    if (pg->phys == SHASTA_NO_PHYS)
        return 0xff;

    return ram[pg->phys + (addr & (SHASTA_PAGE_SIZE - 1))];
}

static uint16_t
shasta_pg_read_w(uint32_t addr, void *priv)
{
    const shasta_pg_t *pg = (shasta_pg_t *) priv;

    if (pg->phys == SHASTA_NO_PHYS)
        return 0xffff;

    return *(uint16_t *) &ram[pg->phys + (addr & (SHASTA_PAGE_SIZE - 1))];
}

static uint32_t
shasta_pg_read_l(uint32_t addr, void *priv)
{
    const shasta_pg_t *pg = (shasta_pg_t *) priv;

    if (pg->phys == SHASTA_NO_PHYS)
        return 0xffffffff;

    return *(uint32_t *) &ram[pg->phys + (addr & (SHASTA_PAGE_SIZE - 1))];
}

static void
shasta_pg_write_b(uint32_t addr, uint8_t val, void *priv)
{
    const shasta_pg_t *pg = (shasta_pg_t *) priv;

    if (pg->phys != SHASTA_NO_PHYS)
        ram[pg->phys + (addr & (SHASTA_PAGE_SIZE - 1))] = val;
}

static void
shasta_pg_write_w(uint32_t addr, uint16_t val, void *priv)
{
    const shasta_pg_t *pg = (shasta_pg_t *) priv;

    if (pg->phys != SHASTA_NO_PHYS)
        *(uint16_t *) &ram[pg->phys + (addr & (SHASTA_PAGE_SIZE - 1))] = val;
}

static void
shasta_pg_write_l(uint32_t addr, uint32_t val, void *priv)
{
    const shasta_pg_t *pg = (shasta_pg_t *) priv;

    if (pg->phys != SHASTA_NO_PHYS)
        *(uint32_t *) &ram[pg->phys + (addr & (SHASTA_PAGE_SIZE - 1))] = val;
}

/* A physical 16 kB page is usable only if it lies completely inside the installed DRAM. */
static uint32_t
shasta_phys_valid(uint32_t phys)
{
    return ((phys + SHASTA_PAGE_SIZE) <= (mem_size << 10)) ? phys : SHASTA_NO_PHYS;
}

static void
shasta_recalc(shasta_t *dev)
{
    const uint32_t ram_bytes = mem_size << 10;
    const uint32_t tm_addr   = ((uint32_t) dev->tm) << 14;
    const uint32_t trm_addr  = ((uint32_t) dev->trm) << 14;
    uint32_t       top       = (tm_addr < ram_bytes) ? tm_addr : ram_bytes;
    uint32_t       end       = ((trm_addr > ram_bytes) ? trm_addr : ram_bytes) + 0x60000;
    uint32_t       n_remap   = 0;

    /* Everything above 1 MB is external unless a rule below says otherwise. */
    mem_set_mem_state_both(0x100000, end - 0x100000, MEM_READ_EXTANY | MEM_WRITE_EXTANY);

    /* Contiguous DRAM from 1 MB up to TOP_OF_MEMORY. */
    if (mem_size > 1024) {
        if (top > 0x100000) {
            mem_set_mem_state_both(0x100000, top - 0x100000,
                                   MEM_READ_INTERNAL | MEM_WRITE_INTERNAL);
            mem_mapping_set_addr(&ram_high_mapping, 0x100000, top - 0x100000);
            mem_mapping_enable(&ram_high_mapping);
        } else
            mem_mapping_disable(&ram_high_mapping);
    }

    /* Start from a clean slate for the EMS and remap windows. */
    for (uint8_t i = 0; i < SHASTA_PAGES; i++) {
        mem_mapping_disable(&dev->ems_mapping[i]);
        mem_mapping_disable(&dev->remap_mapping[i]);
    }

    /* A0000h-FFFFFh: 24 pages of 16 kB, each with its own descriptor. */
    for (uint8_t i = 0; i < SHASTA_PAGES; i++) {
        const uint8_t  desc = dev->ems_desc[i + 8];
        const uint32_t base = SHASTA_PAGE_BASE + (i * SHASTA_PAGE_SIZE);
        uint32_t       rd;
        uint32_t       wr;

        if (desc & EMS_DESC_EMS) {
            /* EMS takes precedence over shadowing; always a DRAM cycle. */
            dev->ems_pg[i].phys = shasta_phys_valid(((uint32_t) dev->etr[i & 3]) << 14);
            mem_mapping_set_exec(&dev->ems_mapping[i],
                                 (dev->ems_pg[i].phys == SHASTA_NO_PHYS) ?
                                 NULL : (ram + dev->ems_pg[i].phys));
            mem_mapping_enable(&dev->ems_mapping[i]);
            rd = MEM_READ_INTERNAL;
            wr = MEM_WRITE_INTERNAL;
        } else if (desc & EMS_DESC_SHADOW) {
            rd = (desc & EMS_DESC_READ) ? MEM_READ_INTERNAL : MEM_READ_EXTANY;
            wr = (desc & EMS_DESC_WRITE) ? MEM_WRITE_INTERNAL : MEM_WRITE_EXTANY;
        } else {
            rd = MEM_READ_EXTANY;
            wr = MEM_WRITE_EXTANY;
        }

        mem_set_mem_state_both(base, SHASTA_PAGE_SIZE, rd | wr);
    }

    /* Re-mapping: TM <= address < TRM translates through the REMAP RAM. */
    if (dev->trm > dev->tm)
        n_remap = ((uint32_t) (dev->trm - dev->tm) > SHASTA_PAGES) ?
                  SHASTA_PAGES : (uint32_t) (dev->trm - dev->tm);

    for (uint32_t i = 0; i < n_remap; i++) {
        const uint8_t  val  = dev->remap[i + 1];
        const uint32_t base = tm_addr + (i * SHASTA_PAGE_SIZE);

        /* Valid entries are 08h-1Fh, i.e. EMS page number + 8. */
        if ((val < 0x08) || (val > 0x1f))
            continue;

        dev->remap_pg[i].phys = shasta_phys_valid(SHASTA_PAGE_BASE +
                                                  ((uint32_t) (val - 8) * SHASTA_PAGE_SIZE));
        mem_mapping_set_addr(&dev->remap_mapping[i], base, SHASTA_PAGE_SIZE);
        mem_mapping_set_exec(&dev->remap_mapping[i],
                             (dev->remap_pg[i].phys == SHASTA_NO_PHYS) ?
                             NULL : (ram + dev->remap_pg[i].phys));
        mem_mapping_enable(&dev->remap_mapping[i]);
        mem_set_mem_state_both(base, SHASTA_PAGE_SIZE, MEM_READ_INTERNAL | MEM_WRITE_INTERNAL);
    }

    flushmmucache();
}

/* ------------------------------------------------------------------ */
/*  HT342                                                             */
/* ------------------------------------------------------------------ */

static void
shasta_xfer(shasta_t *dev, uint8_t val)
{
    const uint8_t dest  = val & 0x0f;
    const uint8_t write = !!(val & 0x40);
    const uint8_t addr  = dev->ram_addr & 0x1f;
    uint16_t     *reg16 = NULL;
    uint8_t      *reg8  = NULL;
    uint8_t       msb   = 0;
    uint8_t       mask  = 0xff;

    switch (dest) {
        case XFER_ETR_MSB:
        case XFER_ETR_LSB:
            /* 24 EMS pages share 4 ETR entries: page N uses entry N & 3. */
            reg16 = &dev->etr[addr & 3];
            msb   = (dest == XFER_ETR_MSB);
            break;
        case XFER_REMAP:
            reg8 = &dev->remap[addr];
            mask = 0x1f;
            break;
        case XFER_EMS_DESC:
            reg8 = &dev->ems_desc[addr];
            mask = 0x3f;
            break;
        case XFER_NC_HIMEM_MSB:
        case XFER_NC_HIMEM_LSB:
            reg16 = &dev->nc_himem;
            msb   = (dest == XFER_NC_HIMEM_MSB);
            break;
        case XFER_NC_1M_LO:
            reg8 = &dev->nc_1m_lo;
            mask = 0x3f;
            break;
        case XFER_NC_1M_HI:
            reg8 = &dev->nc_1m_hi;
            mask = 0x3f;
            break;
        case XFER_TRM_MSB:
        case XFER_TRM_LSB:
            reg16 = &dev->trm;
            msb   = (dest == XFER_TRM_MSB);
            break;
        case XFER_TM_MSB:
        case XFER_TM_LSB:
            reg16 = &dev->tm;
            msb   = (dest == XFER_TM_MSB);
            break;
        default:
            /* 4h-7h are reserved. */
            return;
    }

    if (write) {
        if (reg8 != NULL)
            *reg8 = dev->xfer_data & mask;
        else if (msb)
            *reg16 = (*reg16 & 0x00ff) | ((uint16_t) (dev->xfer_data & 0x3f) << 8);
        else
            *reg16 = (*reg16 & 0x3f00) | dev->xfer_data;

        shasta_log(dev->log, "HT342: write transfer, dest = %X, ram addr = %02X, data = %02X\n",
                   dest, addr, dev->xfer_data);

        /* Only the memory-map related destinations need a recalc. */
        if ((dest != XFER_NC_HIMEM_MSB) && (dest != XFER_NC_HIMEM_LSB) &&
            (dest != XFER_NC_1M_LO) && (dest != XFER_NC_1M_HI))
            shasta_recalc(dev);
    } else {
        if (reg8 != NULL)
            dev->xfer_data = *reg8;
        else if (msb)
            dev->xfer_data = (*reg16 >> 8) & 0x3f;
        else
            dev->xfer_data = *reg16 & 0xff;

        shasta_log(dev->log, "HT342: read transfer, dest = %X, ram addr = %02X, data = %02X\n",
                   dest, addr, dev->xfer_data);
    }
}

static void
shasta_ht342_write(shasta_t *dev, uint8_t idx, uint8_t val)
{
    switch (idx) {
        case 0x22:
            dev->cache_opt = val & 0x01;
            break;

        case 0x24:
        case 0x25:
        case 0x26:
        case 0x27:
            dev->dram_opt[idx - 0x24] = val;
            break;

        case 0x28:
            dev->xfer_ctrl = val & 0x4f;
            if (val & 0x80)
                shasta_xfer(dev, val);
            break;

        case 0x29:
            dev->ram_addr = val & 0x1f;
            break;

        case 0x2a:
            dev->xfer_data = val;
            break;

        case 0x2b:
            dev->other_opt = val;
            break;

        case 0x2d:
            dev->dram_opt5 = val & 0x1f;
            break;

        default:
            /* 20h and 21h are read-only, the rest is reserved. */
            break;
    }
}

static uint8_t
shasta_ht342_read(const shasta_t *dev, uint8_t idx)
{
    uint8_t ret = 0x00;

    switch (idx) {
        case 0x20:
            ret = SHASTA_HT342_ID;
            break;
        case 0x21:
            ret = 0x00;
            break;
        case 0x22:
            ret = dev->cache_opt;
            break;
        case 0x24:
        case 0x25:
        case 0x26:
        case 0x27:
            ret = dev->dram_opt[idx - 0x24];
            break;
        case 0x28:
            ret = dev->xfer_ctrl;
            break;
        case 0x29:
            ret = dev->ram_addr;
            break;
        case 0x2a:
            ret = dev->xfer_data;
            break;
        case 0x2b:
            ret = dev->other_opt;
            break;
        case 0x2d:
            ret = dev->dram_opt5;
            break;
        default:
            break;
    }

    return ret;
}

/* ------------------------------------------------------------------ */
/*  HT321                                                             */
/* ------------------------------------------------------------------ */

static void
shasta_set_isa_speed(uint8_t val)
{
    /* The ISA clock is the CPU clock divided so that BCLK ends up at 8 MHz-ish. */
    double div;

    switch (val & 0x0f) {
        case 0x06: /* 33 MHz */
            div = 4.0;
            break;
        case 0x07: /* 25 MHz */
            div = 3.0;
            break;
        case 0x08: /* 20 MHz */
            div = 2.5;
            break;
        case 0x09: /* 16 MHz */
            div = 2.0;
            break;
        default:
            return;
    }

    cpu_set_isa_speed((int) (cpu_busspeed / div));
}

static void
shasta_ht321_write(shasta_t *dev, uint8_t idx, uint8_t val)
{
    const uint8_t old = dev->ht321_regs[idx];

    /* 00h is read-only; reserved indices ignore writes (their mask is 0). */
    dev->ht321_regs[idx] = (old & ~dev->ht321_mask[idx]) | (val & dev->ht321_mask[idx]);

    switch (idx) {
        case 0x01:
            shasta_set_isa_speed(dev->ht321_regs[idx]);
            break;

        case 0x02:
            /* EN_PORT92 */
            if ((dev->ht321_regs[idx] & 0x04) && !dev->p92_on) {
                port_92_add(dev->port_92);
                dev->p92_on = 1;
            } else if (!(dev->ht321_regs[idx] & 0x04) && dev->p92_on) {
                port_92_remove(dev->port_92);
                dev->p92_on = 0;
            }
            break;

        case 0x06:
            /* EXTEND_DMA: extended DMA page registers at 480h-48Fh. */
            if ((dev->ht321_regs[idx] & 0x02) && !dev->dma_high_page_added) {
                dma_high_page_init();
                dev->dma_high_page_added = 1;
            }
            break;

        default:
            break;
    }
}

/* ------------------------------------------------------------------ */
/*  I/O                                                               */
/* ------------------------------------------------------------------ */

static void
shasta_write(uint16_t addr, uint8_t val, void *priv)
{
    shasta_t *dev = (shasta_t *) priv;

    switch (addr) {
        case 0x28:
            dev->idx = val;
            break;

        case 0x24:
            shasta_log(dev->log, "[%04X:%08X] Shasta: [W] index %02X = %02X\n",
                       CS, cpu_state.pc, dev->idx, val);
            if (dev->idx < 0x20)
                shasta_ht321_write(dev, dev->idx, val);
            else if (dev->idx <= 0x2d)
                shasta_ht342_write(dev, dev->idx, val);
            break;

        default:
            break;
    }
}

static uint8_t
shasta_read(uint16_t addr, void *priv)
{
    shasta_t *dev = (shasta_t *) priv;
    uint8_t   ret = 0xff;

    switch (addr) {
        case 0x28:
            ret = dev->idx;
            break;

        case 0x24:
            if (dev->idx == 0x00)
                ret = dev->rev;
            else if (dev->idx < 0x20)
                ret = dev->ht321_regs[dev->idx];
            else if (dev->idx <= 0x2d)
                ret = shasta_ht342_read(dev, dev->idx);

            shasta_log(dev->log, "[%04X:%08X] Shasta: [R] index %02X = %02X\n",
                       CS, cpu_state.pc, dev->idx, ret);
            break;

        default:
            break;
    }

    return ret;
}

/* ------------------------------------------------------------------ */
/*  Device                                                            */
/* ------------------------------------------------------------------ */

static void
shasta_close(void *priv)
{
    shasta_t *dev = (shasta_t *) priv;

    if (dev->log != NULL) {
        log_close(dev->log);
        dev->log = NULL;
    }

    free(dev);
}

/* Power-on / reset state of every register. */
static void
shasta_power_on(shasta_t *dev)
{
    dev->idx = 0x00;
    memset(dev->ht321_regs, 0x00, sizeof(dev->ht321_regs));
    dev->cache_opt = 0x00;
    memset(dev->dram_opt, 0x00, sizeof(dev->dram_opt));
    dev->dram_opt[2] = 0xff;
    dev->dram_opt[3] = 0xff;
    dev->xfer_ctrl   = 0x00;
    dev->ram_addr    = 0x00;
    dev->xfer_data   = 0x00;
    dev->other_opt   = 0x00;
    dev->dram_opt5   = 0x03;
    dev->nc_himem    = 0x0040;
    dev->nc_1m_lo    = 0x00;
    dev->nc_1m_hi    = 0x28;
    dev->tm          = 0x0040;
    dev->trm         = 0x0040;
    for (uint8_t i = 0; i < 4; i++)
        dev->etr[i] = 0x0040;
    memset(dev->remap, 0x00, sizeof(dev->remap));
    memset(dev->ems_desc, 0x00, sizeof(dev->ems_desc));

    /* Port 92h is gated by EN_PORT92, which is off after reset. */
    if (dev->p92_on) {
        port_92_remove(dev->port_92);
        dev->p92_on = 0;
    }

    shasta_set_isa_speed(dev->ht321_regs[0x01]);
    shasta_recalc(dev);
}

static void
shasta_reset(void *priv)
{
    shasta_power_on((shasta_t *) priv);
}

static void *
shasta_init(const device_t *info)
{
    shasta_t *dev = (shasta_t *) calloc(1, sizeof(shasta_t));

    dev->log = log_open("Headland HTK340");
    dev->rev = info->local & 0x0f;

    /*
       Writable bits of the HT321 indices. Bits that are only available in later
       revisions are masked off on Rev. C: 02h bits 7:6 (I/O recovery) and 07h bit 5
       (cached BIOS write-protect) are Rev. D or later.
     */
    memset(dev->ht321_mask, 0x00, sizeof(dev->ht321_mask));
    dev->ht321_mask[0x01] = 0x0f;
    dev->ht321_mask[0x02] = (dev->rev >= SHASTA_HT321_REV_D) ? 0xff : 0x3f;
    dev->ht321_mask[0x04] = 0x07;
    dev->ht321_mask[0x06] = 0x7f;
    dev->ht321_mask[0x07] = (dev->rev >= SHASTA_HT321_REV_D) ? 0x3f : 0x1f;
    dev->ht321_mask[0x08] = 0x0a;
    dev->ht321_mask[0x10] = 0xff;
    dev->ht321_mask[0x11] = 0xff;
    dev->ht321_mask[0x19] = 0xff;
    dev->ht321_mask[0x1a] = 0x3f;
    dev->ht321_mask[0x1c] = 0xff;
    dev->ht321_mask[0x1d] = 0x3f;

    /* Power-on defaults. */
    dev->port_92 = device_add(&port_92_device);
    dev->p92_on  = 1; /* the device registers the port itself */

    io_sethandler(0x0024, 1, shasta_read, NULL, NULL, shasta_write, NULL, NULL, dev);
    io_sethandler(0x0028, 1, shasta_read, NULL, NULL, shasta_write, NULL, NULL, dev);

    for (uint8_t i = 0; i < SHASTA_PAGES; i++) {
        dev->ems_pg[i].dev   = dev;
        dev->ems_pg[i].phys  = SHASTA_NO_PHYS;
        dev->remap_pg[i].dev = dev;
        dev->remap_pg[i].phys = SHASTA_NO_PHYS;

        mem_mapping_add(&dev->ems_mapping[i],
                        SHASTA_PAGE_BASE + (i * SHASTA_PAGE_SIZE), SHASTA_PAGE_SIZE,
                        shasta_pg_read_b, shasta_pg_read_w, shasta_pg_read_l,
                        shasta_pg_write_b, shasta_pg_write_w, shasta_pg_write_l,
                        NULL, MEM_MAPPING_INTERNAL, &dev->ems_pg[i]);
        mem_mapping_disable(&dev->ems_mapping[i]);

        mem_mapping_add(&dev->remap_mapping[i],
                        0x100000 + (i * SHASTA_PAGE_SIZE), SHASTA_PAGE_SIZE,
                        shasta_pg_read_b, shasta_pg_read_w, shasta_pg_read_l,
                        shasta_pg_write_b, shasta_pg_write_w, shasta_pg_write_l,
                        NULL, MEM_MAPPING_INTERNAL, &dev->remap_pg[i]);
        mem_mapping_disable(&dev->remap_mapping[i]);
    }

    shasta_power_on(dev);

    return dev;
}

const device_t headland_ht340c_device = {
    .name          = "Headland HTK340 \"Shasta\" (HT321 Rev. C / HT342)",
    .internal_name = "headland_ht340c",
    .flags         = 0,
    .local         = SHASTA_HT321_REV_C,
    .init          = shasta_init,
    .close         = shasta_close,
    .reset         = shasta_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

const device_t headland_ht340d_device = {
    .name          = "Headland HTK340 \"Shasta\" (HT321 Rev. D / HT342)",
    .internal_name = "headland_ht340d",
    .flags         = 0,
    .local         = SHASTA_HT321_REV_D,
    .init          = shasta_init,
    .close         = shasta_close,
    .reset         = shasta_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};

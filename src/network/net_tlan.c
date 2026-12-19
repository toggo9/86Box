/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Texas Instruments ThunderLAN (TNETE100 / TNETE100A) PCI bus
 *          master Ethernet controller, as used on the Compaq Netelligent
 *          and NetFlex-3 adapters and on the mainboards of several Compaq
 *          Deskpro models.
 *
 *          Modelled after the "ThunderLAN Programmer's Guide" (TI
 *          SPWU013A): the four host registers (HOST_CMD, CH_PARM, DIO_ADR/
 *          HOST_INT, DIO_DATA), the internal DIO register file, the
 *          list-based transmit/receive channels with EOF/EOC interrupts,
 *          the interrupt pacing timer and Tx EOF threshold, the 24C02
 *          configuration EEPROM and the MII management interface (both
 *          bit-banged through NetSio), the on-chip 10BASE-T PHY at MII
 *          address 31 and, on the 10/100 boards, an external National
 *          DP83840A 100BASE-TX PHY at MII address 1.
 *
 *          The TNETE100A (PCI revision 30h) can fold the Tx/Rx EOC
 *          interrupts into the EOF interrupts (Int_Dis register, EOC bit
 *          in the list CSTAT); the older TNETE100 always posts them as
 *          separate interrupts.
 *
 * Authors: Claude (Anthropic),
 *
 *          Copyright 2026 Claude (Anthropic).
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#define HAVE_STDARG_H
#include <86box/86box.h>
#include <86box/device.h>
#include <86box/dma.h>
#include <86box/i2c.h>
#include <86box/io.h>
#include <86box/mem.h>
#include <86box/pci.h>
#include <86box/random.h>
#include <86box/timer.h>
#include <86box/thread.h>
#include <86box/network.h>
#include <86box/plat_unused.h>

#ifdef ENABLE_TLAN_LOG
int tlan_do_log = ENABLE_TLAN_LOG;

static void
tlan_log(const char *fmt, ...)
{
    va_list ap;

    if (tlan_do_log) {
        va_start(ap, fmt);
        pclog_ex(fmt, ap);
        va_end(ap);
    }
}
#else
#    define tlan_log(fmt, ...)
#endif

/* ---- board types (device_t .local) ------------------------------------------ */

#define TLAN_BOARD_MASK      0x00ff
#define TLAN_BOARD_NETEL100  0x01 /* Netelligent 10/100 TX PCI UTP (0E11:AE32) */
#define TLAN_BOARD_NETEL10   0x02 /* Netelligent 10 T PCI UTP (0E11:AE34) */
#define TLAN_BOARD_EMBEDDED  0x03 /* Netelligent 10/100 TX Embedded UTP (0E11:B011) */
#define TLAN_BOARD_NF3P_INT  0x04 /* Integrated NetFlex-3/P, 10 Mbit (0E11:AE35) */
#define TLAN_REV_OLD         0x0100 /* TNETE100 instead of TNETE100A */

/* ---- host registers ---------------------------------------------------------- */

#define HOST_CMD 0x00
#define CH_PARM  0x04
#define DIO_ADR  0x08
#define HOST_INT 0x0a
#define DIO_DATA 0x0c

#define HC_GO        0x80000000
#define HC_STOP      0x40000000
#define HC_ACK       0x20000000
#define HC_CS_MASK   0x1fe00000
#define HC_EOC       0x00100000
#define HC_RT        0x00080000
#define HC_NES       0x00040000
#define HC_AD_RST    0x00008000
#define HC_LD_TMR    0x00004000
#define HC_LD_THR    0x00002000
#define HC_REQ_INT   0x00001000
#define HC_INTS_OFF  0x00000800
#define HC_INTS_ON   0x00000400
#define HC_ACK_COUNT 0x000000ff

#define DA_ADR_INC 0x8000
#define DA_RAM_ADR 0x4000
#define DA_ADR_SEL 0x3fff

/* Int_type (HOST_INT bits 4-2, HOST_CMD bits 20-18). */
#define INT_NONE     0
#define INT_TX_EOF   1
#define INT_STAT_OVF 2
#define INT_RX_EOF   3
#define INT_DUMMY    4
#define INT_TX_EOC   5
#define INT_STATUS   6 /* network status (Int_Vec 0) or adapter check */
#define INT_RX_EOC   7

/* ---- internal (DIO) registers ---------------------------------------------- */

#define NET_CMD    0x00
#define NET_SIO    0x01
#define NET_STS    0x02
#define NET_MASK   0x03
#define NET_CONFIG 0x04 /* 16 bits */
#define MAN_TEST   0x06
#define DEF_VENDOR 0x08
#define DEF_DEVICE 0x0a
#define DEF_REV    0x0c
#define DEF_SUBCLS 0x0d
#define DEF_MINLAT 0x0e
#define DEF_MAXLAT 0x0f
#define AREG_0     0x10
#define HASH_1     0x28
#define HASH_2     0x2c
#define STATS_BASE 0x30
#define STATS_END  0x42
#define ACOMMIT    0x43
#define LED_REG    0x44
#define BSIZE_REG  0x45
#define MAX_RX     0x46 /* 16 bits */
#define INT_DIS    0x48
#define DIO_REGS   0x50

#define NC_NRESET 0x80
#define NC_NWRAP  0x40
#define NC_CSF    0x20
#define NC_CAF    0x10
#define NC_NOBRX  0x08
#define NC_DUPLEX 0x04

#define SIO_MINTEN 0x80
#define SIO_ECLOK  0x40
#define SIO_ETXEN  0x20
#define SIO_EDATA  0x10
#define SIO_NMRST  0x08
#define SIO_MCLK   0x04
#define SIO_MTXEN  0x02
#define SIO_MDATA  0x01

#define STS_MIRQ   0x80
#define STS_HBEAT  0x40
#define STS_TXSTOP 0x20
#define STS_RXSTOP 0x10

#define CFG_RXCRC  0x1000
#define CFG_1FRAG  0x0400
#define CFG_PHY_EN 0x0080

#define ID_TX_EOC 0x04
#define ID_RX_EOF 0x02
#define ID_RX_EOC 0x01

/* ---- lists -------------------------------------------------------------------- */

#define CSTAT_FRM_CMP  0x4000
#define CSTAT_EOC      0x0800
#define CSTAT_RX_ERROR 0x0400
#define LAST_BUFFER    0x80000000
#define LIST_BUFFERS   10
#define LIST_LOOP_MAX  256 /* guard against a guest-corrupted list chain */
#define MAX_FRAME      1518

/* ---- MII ---------------------------------------------------------------------- */

#define PHY_INTERNAL 0x1f
#define PHY_EXTERNAL 0x01

typedef struct tlan_phy_t {
    uint16_t bmcr;
    uint16_t anar;
    uint16_t tlphy_ctl; /* internal PHY only (register 11h) */
} tlan_phy_t;

typedef struct tlan_t {
    uint8_t  pci_slot;
    uint8_t  irq_state;
    uint8_t  pci_conf[256];
    uint16_t io_base;
    uint8_t  io_installed;
    uint32_t mem_base;
    mem_mapping_t mmio_mapping;

    netcard_t *card;
    uint8_t    mac[6];
    uint16_t   vendor_id;
    uint16_t   device_id;
    uint8_t    revision;
    uint8_t    has_ext_phy;

    /* Host side. */
    uint32_t ch_parm;
    uint16_t dio_adr;
    uint8_t  ints_on;       /* Ints_on / Ints_off */
    uint8_t  host_int_hold; /* a non-zero HOST_INT write, until the next Ack */
    uint8_t  pacing;        /* the pacing timer is running */
    uint8_t  ld_tmr;
    uint8_t  ld_thr;
    pc_timer_t pace_timer;
    pc_timer_t engine_timer; /* channel work happens a little after the command */
    uint8_t    tx_kick;
    uint8_t    req_int;

    /* Channels (one transmit channel, One_Chn). */
    uint32_t tx_list;
    uint32_t rx_list;
    uint8_t  tx_active;
    uint8_t  rx_active;
    uint8_t  rx_started;
    uint32_t tx_eof_pending;
    uint32_t rx_eof_pending;
    uint8_t  tx_eoc_pending;
    uint8_t  rx_eoc_pending;
    uint8_t  dummy_pending;
    uint8_t  stat_ovf_pending;
    uint8_t  adapter_check;

    /* Internal registers and the on-chip RAM (only reachable through DIO). */
    uint8_t  regs[DIO_REGS];
    uint8_t  sram[0x4000];
    uint8_t  sram_tag[0x1000]; /* 4 extra bits per 32-bit FIFO RAM word */

    /* Configuration EEPROM (24C02) on the NetSio EDCLK/EDIO pins. */
    void    *i2c;
    void    *eeprom;
    uint8_t  eeprom_data[256];

    /* MII management frame decoder on the NetSio MDCLK/MDIO pins. */
    uint8_t  mii_prev_clk;
    uint8_t  mii_state;
    uint8_t  mii_bits;
    uint32_t mii_shift;
    uint8_t  mii_op;
    uint8_t  mii_phy;
    uint8_t  mii_reg;
    uint16_t mii_rdata;
    uint8_t  mii_out; /* what the PHY drives on MDIO */

    tlan_phy_t phy_int;
    tlan_phy_t phy_ext;
} tlan_t;

enum {
    MII_IDLE = 0,
    MII_HEADER,    /* collecting start(2nd bit)/op/phy/reg */
    MII_READ_TA,   /* turnaround, PHY drives 0 (ack) */
    MII_READ_DATA, /* PHY drives 16 bits */
    MII_WRITE_DATA /* turnaround + 16 bits from the host */
};

static void tlan_update_irq(tlan_t *dev);

/* ---- helpers ------------------------------------------------------------------ */

static int
tlan_link_up(tlan_t *dev)
{
    return !(net_cards_conf[dev->card->card_num].link_state & (NET_LINK_DOWN | NET_LINK_TEMP_DOWN));
}

static uint16_t
tlan_net_config(const tlan_t *dev)
{
    return dev->regs[NET_CONFIG] | (dev->regs[NET_CONFIG + 1] << 8);
}

static uint32_t
tlan_crc32(const uint8_t *buf, int len)
{
    uint32_t crc = 0xffffffff;

    for (int i = 0; i < len; i++) {
        crc ^= buf[i];
        for (int b = 0; b < 8; b++)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
    }
    return ~crc;
}

/* ---- MII PHYs ------------------------------------------------------------------- */

static void
tlan_phy_reset(tlan_phy_t *phy, int internal)
{
    phy->bmcr      = internal ? 0x0000 : 0x3000; /* external: auto-neg on, 100 Mbps */
    phy->anar      = internal ? 0x0061 : 0x01e1;
    phy->tlphy_ctl = 0x0000;
}

/* Whether a PHY answers at this MII address right now. */
static tlan_phy_t *
tlan_phy_get(tlan_t *dev, uint8_t addr, int *internal)
{
    if ((addr == PHY_INTERNAL) && (tlan_net_config(dev) & CFG_PHY_EN)) {
        *internal = 1;
        return &dev->phy_int;
    }
    if (dev->has_ext_phy && (addr == PHY_EXTERNAL) && (dev->regs[NET_SIO] & SIO_NMRST)) {
        *internal = 0;
        return &dev->phy_ext;
    }
    return NULL;
}

static uint16_t
tlan_phy_read(tlan_t *dev, tlan_phy_t *phy, int internal, uint8_t reg)
{
    int      link = tlan_link_up(dev) && !(phy->bmcr & 0x0c00); /* not powered down/isolated */
    uint16_t val  = 0x0000;

    switch (reg) {
        case 0x00: /* control */
            val = phy->bmcr;
            break;
        case 0x01: /* status */
            if (internal)
                val = 0x1800 | 0x0001;                  /* 10BASE-T FD/HD, extended regs */
            else
                val = 0x7800 | 0x0008 | 0x0001;         /* 100TX FD/HD, 10T FD/HD, AN able */
            if (link) {
                val |= 0x0004;                          /* link status */
                if (!internal && (phy->bmcr & 0x1000))
                    val |= 0x0020;                      /* auto-negotiation complete */
            }
            break;
        case 0x02:
            val = internal ? 0x4000 : 0x2000;
            break;
        case 0x03:
            val = internal ? 0x5014 : 0x5c01;
            break;
        case 0x04:
            val = phy->anar;
            break;
        case 0x05: /* link partner: everything, with acknowledge */
            if (link)
                val = internal ? 0x0061 : 0x45e1;
            break;
        case 0x06:
            val = internal ? 0x0000 : 0x0001;
            break;
        case 0x10:
            if (internal)
                val = 0x0001; /* TLPHY_id: 10BASE-T PHY */
            break;
        case 0x11:
            if (internal)
                val = phy->tlphy_ctl;
            break;
        case 0x12: /* TLPHY_sts: PHOK, POLOK, TPENERGY */
            if (internal && link)
                val = 0x7000;
            break;
        case 0x19: /* DP83840A PHY address register: auto-neg on, full duplex, 100 Mbps */
            if (!internal)
                val = 0x0400 | 0x0080 | PHY_EXTERNAL;
            break;
        default:
            break;
    }
    return val;
}

static void
tlan_phy_write(UNUSED(tlan_t *dev), tlan_phy_t *phy, int internal, uint8_t reg, uint16_t val)
{
    switch (reg) {
        case 0x00:
            if (val & 0x8000)
                tlan_phy_reset(phy, internal); /* reset completes at once */
            else
                phy->bmcr = val & ~0x0200;     /* restart-AN is self-clearing */
            break;
        case 0x04:
            phy->anar = val;
            break;
        case 0x11:
            if (internal)
                phy->tlphy_ctl = val;
            break;
        default:
            break;
    }
}

/* Loopback in the PHY that carries the traffic (BMCR bit 14): frames come back
   to the receiver and nothing reaches the wire. */
static int
tlan_phy_loopback(const tlan_t *dev)
{
    const tlan_phy_t *phy;

    if (tlan_net_config(dev) & CFG_PHY_EN)
        phy = &dev->phy_int;
    else if (dev->has_ext_phy)
        phy = &dev->phy_ext;
    else
        return 0;
    return !!(phy->bmcr & 0x4000);
}

/* One MDCLK rising edge; 'bit' is what is on MDIO (1 when nobody drives). */
static void
tlan_mii_clock(tlan_t *dev, int bit)
{
    tlan_phy_t *phy;
    int         internal = 0;

    switch (dev->mii_state) {
        case MII_IDLE:
            dev->mii_out = 1;
            if (!bit) { /* first bit of the 01 start pattern */
                dev->mii_state = MII_HEADER;
                dev->mii_bits  = 0;
                dev->mii_shift = 0;
            }
            break;

        case MII_HEADER:
            dev->mii_shift = (dev->mii_shift << 1) | bit;
            if (++dev->mii_bits == 13) { /* 1 + op(2) + phy(5) + reg(5) */
                if (!(dev->mii_shift & 0x1000)) {
                    dev->mii_state = MII_IDLE; /* not a start pattern */
                    break;
                }
                dev->mii_op   = (dev->mii_shift >> 10) & 3;
                dev->mii_phy  = (dev->mii_shift >> 5) & 0x1f;
                dev->mii_reg  = dev->mii_shift & 0x1f;
                dev->mii_bits = 0;
                if (dev->mii_op == 2) {
                    phy = tlan_phy_get(dev, dev->mii_phy, &internal);
                    dev->mii_rdata = phy ? tlan_phy_read(dev, phy, internal, dev->mii_reg) : 0xffff;
                    dev->mii_state = phy ? MII_READ_TA : MII_IDLE;
                } else if (dev->mii_op == 1) {
                    dev->mii_shift = 0;
                    dev->mii_state = MII_WRITE_DATA;
                } else
                    dev->mii_state = MII_IDLE;
            }
            break;

        case MII_READ_TA:
            /* First turnaround clock: from here on the PHY drives MDIO,
               first the 0 of the turnaround (the "ack" the drivers check). */
            dev->mii_out   = 0;
            dev->mii_bits  = 0;
            dev->mii_state = MII_READ_DATA;
            break;

        case MII_READ_DATA:
            if (dev->mii_bits < 16) {
                dev->mii_out = (dev->mii_rdata >> (15 - dev->mii_bits)) & 1;
                dev->mii_bits++;
            } else {
                dev->mii_out   = 1;
                dev->mii_state = MII_IDLE;
            }
            break;

        case MII_WRITE_DATA:
            dev->mii_shift = (dev->mii_shift << 1) | bit;
            if (++dev->mii_bits == 18) { /* turnaround 10 + 16 data bits */
                phy = tlan_phy_get(dev, dev->mii_phy, &internal);
                if (phy)
                    tlan_phy_write(dev, phy, internal, dev->mii_reg, dev->mii_shift & 0xffff);
                dev->mii_state = MII_IDLE;
            }
            break;

        default:
            dev->mii_state = MII_IDLE;
            break;
    }
}

/* ---- NetSio: EEPROM and MII pins -------------------------------------------------- */

static void
tlan_netsio_write(tlan_t *dev, uint8_t val)
{
    uint8_t old = dev->regs[NET_SIO];

    dev->regs[NET_SIO] = val;

    /* EEPROM: EDCLK is ECLOK, EDIO is driven by EDATA only while ETXEN. */
    i2c_gpio_set(dev->i2c, !!(val & SIO_ECLOK), (val & SIO_ETXEN) ? !!(val & SIO_EDATA) : 1);

    /* MII: count rising MDCLK edges. */
    if ((val & SIO_MCLK) && !(old & SIO_MCLK))
        tlan_mii_clock(dev, (val & SIO_MTXEN) ? (val & SIO_MDATA) : 1);

    /* Releasing the external PHY from reset (NMRST) starts it afresh. */
    if (!(val & SIO_NMRST))
        tlan_phy_reset(&dev->phy_ext, 0);
}

static uint8_t
tlan_netsio_read(tlan_t *dev)
{
    uint8_t val = dev->regs[NET_SIO] & ~(SIO_EDATA | SIO_MDATA);

    if (dev->regs[NET_SIO] & SIO_ETXEN)
        val |= dev->regs[NET_SIO] & SIO_EDATA;
    else if (i2c_gpio_get_sda(dev->i2c))
        val |= SIO_EDATA;

    if (dev->regs[NET_SIO] & SIO_MTXEN)
        val |= dev->regs[NET_SIO] & SIO_MDATA;
    else if (dev->mii_out)
        val |= SIO_MDATA;

    return val;
}

/* ---- statistics ---------------------------------------------------------------- */

static void
tlan_stat_inc(tlan_t *dev, uint8_t addr, int width)
{
    uint32_t v = 0;

    for (int i = 0; i < width; i++)
        v |= dev->regs[addr + i] << (8 * i);
    v++;
    for (int i = 0; i < width; i++)
        dev->regs[addr + i] = (v >> (8 * i)) & 0xff;

    /* The counters' MSBs are ORed into the statistics overflow interrupt. */
    if (dev->regs[addr + width - 1] & 0x80)
        dev->stat_ovf_pending = 1;
}

/* ---- interrupts --------------------------------------------------------------- */

static int
tlan_tx_eof_visible(const tlan_t *dev)
{
    if (!dev->tx_eof_pending || !dev->ld_thr)
        return 0;
    /* Posted once the threshold is reached, or when the channel stopped
       (EOC) so that the driver gets the remaining frames back. */
    return (dev->tx_eof_pending >= dev->ld_thr) || !dev->tx_active;
}

static uint16_t
tlan_host_int(const tlan_t *dev)
{
    int type = INT_NONE;
    int vec  = 0;

    if (dev->adapter_check) {
        type = INT_STATUS;
        vec  = 0x01;
    } else if (dev->regs[NET_STS] & dev->regs[NET_MASK] & 0xf0)
        type = INT_STATUS;
    else if (dev->stat_ovf_pending)
        type = INT_STAT_OVF;
    else if (tlan_tx_eof_visible(dev))
        type = INT_TX_EOF;
    else if (dev->rx_eof_pending)
        type = INT_RX_EOF;
    else if (dev->tx_eoc_pending && (!dev->tx_eof_pending || !dev->ld_thr))
        type = INT_TX_EOC;
    else if (dev->rx_eoc_pending && !dev->rx_eof_pending)
        type = INT_RX_EOC;
    else if (dev->dummy_pending)
        type = INT_DUMMY;

    return (vec << 5) | (type << 2);
}

static void
tlan_update_irq(tlan_t *dev)
{
    int level = dev->ints_on && !dev->pacing && !dev->host_int_hold && tlan_host_int(dev);

    if (dev->pci_slot == PCI_CARD_INVALID)
        return; /* not (yet) on the bus */

    if (level)
        pci_set_irq(dev->pci_slot, PCI_INTA, &dev->irq_state);
    else
        pci_clear_irq(dev->pci_slot, PCI_INTA, &dev->irq_state);
}

static void tlan_tx_run(tlan_t *dev);

/* Like the real chip, the adapter acts on GO and Req_Int a few microseconds
   after the host's write, not in the middle of it: drivers set up their own
   state right after issuing a command and only then expect the interrupt. */
#define TLAN_ENGINE_US 10.0

static void
tlan_engine(void *priv)
{
    tlan_t *dev = (tlan_t *) priv;

    if (dev->tx_kick) {
        dev->tx_kick = 0;
        tlan_tx_run(dev);
    }
    if (dev->req_int) {
        dev->req_int       = 0;
        dev->dummy_pending = 1;
    }
    tlan_update_irq(dev);
}

static void
tlan_kick(tlan_t *dev)
{
    if (!timer_is_enabled(&dev->engine_timer))
        timer_on_auto(&dev->engine_timer, TLAN_ENGINE_US);
}

static void
tlan_pace_timer(void *priv)
{
    tlan_t *dev = (tlan_t *) priv;

    dev->pacing = 0;
    tlan_update_irq(dev);
}

/* ---- transmit channel ---------------------------------------------------------- */

static int tlan_receive_frame(tlan_t *dev, uint8_t *buf, int len, int wrap);

static void
tlan_tx_run(tlan_t *dev)
{
    uint32_t addr  = dev->tx_list;
    int      guard = LIST_LOOP_MAX;

    while (dev->tx_active && addr && guard--) {
        uint32_t hdr[2];
        uint32_t frag[2];
        uint8_t  buf[MAX_FRAME + 4];
        int      len = 0;
        uint16_t cstat;

        dma_bm_read(addr, (uint8_t *) hdr, 8, 4);
        cstat = hdr[1] & 0xffff;

        for (int i = 0; i < LIST_BUFFERS; i++) {
            uint32_t cnt;

            dma_bm_read(addr + 8 + (i * 8), (uint8_t *) frag, 8, 4);
            cnt = frag[0] & 0x7fffffff;
            if ((len + cnt) > MAX_FRAME)
                cnt = MAX_FRAME - len;
            if (cnt)
                dma_bm_read(frag[1], &buf[len], cnt, 1);
            len += cnt;
            if (frag[0] & LAST_BUFFER)
                break;
        }

        if (len && (dev->regs[NET_CMD] & NC_NRESET)) {
            if (len < 60) {
                memset(&buf[len], 0x00, 60 - len);
                len = 60; /* the MAC pads short frames */
            }
            if (!(dev->regs[NET_CMD] & NC_NWRAP) || tlan_phy_loopback(dev))
                tlan_receive_frame(dev, buf, len, 1); /* internal wrap or PHY loopback */
            else
                network_tx(dev->card, buf, len);
            tlan_stat_inc(dev, STATS_BASE + 0x00, 3); /* good Tx frames */
        }

        cstat |= CSTAT_FRM_CMP;
        if (!hdr[0]) {
            /* End of channel. */
            dev->tx_active = 0;
            if (dev->regs[INT_DIS] & ID_TX_EOC)
                cstat |= CSTAT_EOC;
            else
                dev->tx_eoc_pending = 1;
        }
        dma_bm_write(addr + 4, (uint8_t *) &cstat, 2, 2);
        dev->tx_eof_pending++;

        tlan_log("TLAN: Tx list %08x, %d bytes, next %08x\n", addr, len, hdr[0]);

        addr = hdr[0];
    }

    dev->tx_list = addr;
    tlan_update_irq(dev);
}

/* ---- receive channel ----------------------------------------------------------- */

static int
tlan_hash(const uint8_t *a)
{
    uint8_t hash;

    hash = a[0] ^ a[3];
    hash ^= (a[0] ^ a[3]) >> 6;
    hash ^= (a[1] ^ a[4]) << 2;
    hash ^= (a[1] ^ a[4]) >> 4;
    hash ^= (a[2] ^ a[5]) << 4;
    hash ^= (a[2] ^ a[5]) >> 2;
    return hash & 0x3f;
}

static int
tlan_accept(tlan_t *dev, const uint8_t *dst)
{
    static const uint8_t bcast[6] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };

    if (dev->regs[NET_CMD] & NC_CAF)
        return 1;
    if (!memcmp(dst, bcast, 6))
        return !(dev->regs[NET_CMD] & NC_NOBRX);
    for (int i = 0; i < 4; i++) {
        const uint8_t *a = &dev->regs[AREG_0 + (i * 6)];
        if ((a[0] | a[1] | a[2] | a[3] | a[4] | a[5]) && !memcmp(dst, a, 6))
            return 1;
    }
    if (dst[0] & 1) {
        int h = tlan_hash(dst);
        return !!(dev->regs[HASH_1 + (h >> 3)] & (1 << (h & 7)));
    }
    return 0;
}

static int
tlan_receive_frame(tlan_t *dev, uint8_t *buf, int len, int wrap)
{
    uint32_t addr = dev->rx_list;
    uint32_t hdr[2];
    uint16_t cstat;
    uint16_t max_rx = dev->regs[MAX_RX] | (dev->regs[MAX_RX + 1] << 8);
    uint8_t  frame[MAX_FRAME + 4];
    int      flen = len;
    int      pos  = 0;
    int      nbuf = (tlan_net_config(dev) & CFG_1FRAG) ? 1 : LIST_BUFFERS;

    if (!(dev->regs[NET_CMD] & NC_NRESET) || !dev->rx_started)
        return 1; /* receiver off: the frame is lost */
    if (len < 14 || len > MAX_FRAME)
        return 1;
    if (!tlan_accept(dev, buf))
        return 1;
    if (!dev->rx_active || !addr)
        return wrap ? 1 : 0; /* out of lists: hold it until the driver catches up */

    memcpy(frame, buf, len);
    if (tlan_net_config(dev) & CFG_RXCRC) {
        uint32_t crc = tlan_crc32(frame, len);
        memcpy(&frame[len], &crc, 4);
        flen += 4;
    }
    if (max_rx && (flen > max_rx))
        return 1;

    dma_bm_read(addr, (uint8_t *) hdr, 8, 4);
    cstat = hdr[1] & 0xffff;

    for (int i = 0; (i < nbuf) && (pos < flen); i++) {
        uint32_t frag[2];
        uint32_t cnt;

        dma_bm_read(addr + 8 + (i * 8), (uint8_t *) frag, 8, 4);
        cnt = frag[0] & 0x7fffffff;
        if (cnt > (uint32_t) (flen - pos))
            cnt = flen - pos;
        if (cnt)
            dma_bm_write(frag[1], &frame[pos], cnt, 1);
        pos += cnt;
        if (frag[0] & LAST_BUFFER)
            break;
    }

    /* The forward pointer is fetched once the frame is in. */
    dma_bm_read(addr, (uint8_t *) &hdr[0], 4, 4);

    cstat |= CSTAT_FRM_CMP;
    if (!hdr[0]) {
        dev->rx_active = 0;
        if (dev->regs[INT_DIS] & ID_RX_EOC)
            cstat |= CSTAT_EOC;
        else
            dev->rx_eoc_pending = 1;
    }
    hdr[1] = cstat | ((uint32_t) pos << 16);
    dma_bm_write(addr + 4, (uint8_t *) &hdr[1], 4, 4);

    if (!(dev->regs[INT_DIS] & ID_RX_EOF))
        dev->rx_eof_pending++;
    tlan_stat_inc(dev, STATS_BASE + 0x04, 3); /* good Rx frames */

    tlan_log("TLAN: Rx list %08x, %d bytes, next %08x\n", addr, pos, hdr[0]);

    dev->rx_list = hdr[0];
    tlan_update_irq(dev);
    return 1;
}

static int
tlan_do_receive(void *priv, uint8_t *buf, int len)
{
    tlan_t *dev = (tlan_t *) priv;

    /* With internal wrap the receiver only sees what the transmitter
       loops back, not the wire. */
    if (!(dev->regs[NET_CMD] & NC_NWRAP) || tlan_phy_loopback(dev))
        return 1;

    return tlan_receive_frame(dev, buf, len, 0);
}

static int
tlan_set_link_status(void *priv, UNUSED(uint32_t link_state))
{
    tlan_t *dev = (tlan_t *) priv;

    /* A link change raises MIRQ through the internal PHY when enabled. */
    if ((dev->regs[NET_SIO] & SIO_MINTEN) && (dev->phy_int.tlphy_ctl & 0x0002)) {
        dev->regs[NET_STS] |= STS_MIRQ;
        tlan_update_irq(dev);
    }
    return 1;
}

/* ---- adapter reset -------------------------------------------------------------- */

static void
tlan_adapter_reset(tlan_t *dev)
{
    dev->tx_active = dev->rx_active = dev->rx_started = 0;
    dev->tx_list = dev->rx_list = 0;
    dev->tx_eof_pending = dev->rx_eof_pending = 0;
    dev->tx_eoc_pending = dev->rx_eoc_pending = 0;
    dev->dummy_pending = dev->stat_ovf_pending = 0;
    dev->adapter_check = 0;
    dev->host_int_hold = 0;
    dev->pacing        = 0;
    dev->ints_on       = 1;
    dev->ld_tmr        = 0;
    dev->ld_thr        = 1;
    timer_disable(&dev->pace_timer);
    timer_disable(&dev->engine_timer);
    dev->tx_kick = 0;
    dev->req_int = 0;

    dev->regs[NET_CMD]        = 0x00;
    dev->regs[NET_STS]        = 0x00;
    dev->regs[NET_MASK]       = 0x00;
    dev->regs[NET_CONFIG]     = 0x00;
    dev->regs[NET_CONFIG + 1] = 0x00;
    dev->regs[MAN_TEST]       = 0x00;
    dev->regs[MAN_TEST + 1]   = 0x00;
    memset(&dev->regs[STATS_BASE], 0x00, STATS_END - STATS_BASE + 1);
    dev->regs[ACOMMIT]    = 0x00;
    dev->regs[LED_REG]    = 0x00;
    dev->regs[BSIZE_REG]  = 0x22;
    dev->regs[MAX_RX]     = 0x00;
    dev->regs[MAX_RX + 1] = 0x00;
    dev->regs[INT_DIS]    = 0x00;

    /* NetSio goes to 0 too: MII held in reset (NMRST) until the driver
       releases it. The EEPROM pins are left released. */
    tlan_netsio_write(dev, 0x00);
    dev->mii_state = MII_IDLE;
    dev->mii_out   = 1;
    tlan_phy_reset(&dev->phy_int, 1);
    tlan_phy_reset(&dev->phy_ext, 0);

    tlan_update_irq(dev);
}

/* ---- HOST_CMD ------------------------------------------------------------------- */

static void
tlan_host_cmd(tlan_t *dev, uint32_t cmd)
{
    tlan_log("TLAN: HOST_CMD %08x (CH_PARM %08x)\n", cmd, dev->ch_parm);

    if (cmd & HC_AD_RST) {
        tlan_adapter_reset(dev);
        return;
    }

    if (cmd & HC_LD_TMR)
        dev->ld_tmr = cmd & HC_ACK_COUNT;
    if (cmd & HC_LD_THR)
        dev->ld_thr = cmd & HC_ACK_COUNT;
    if (cmd & HC_INTS_OFF)
        dev->ints_on = 0;
    if (cmd & HC_INTS_ON)
        dev->ints_on = 1;
    if (cmd & HC_REQ_INT) {
        dev->req_int = 1;
        tlan_kick(dev);
    }

    if (cmd & HC_ACK) {
        int      type  = (cmd >> 18) & 7;
        uint32_t count = cmd & HC_ACK_COUNT;

        switch (type) {
            case INT_TX_EOF:
                dev->tx_eof_pending -= (count < dev->tx_eof_pending) ? count : dev->tx_eof_pending;
                break;
            case INT_RX_EOF:
                dev->rx_eof_pending -= (count < dev->rx_eof_pending) ? count : dev->rx_eof_pending;
                break;
            case INT_STAT_OVF:
                dev->stat_ovf_pending = 0;
                break;
            case INT_DUMMY:
                dev->dummy_pending = 0;
                break;
            case INT_TX_EOC:
                dev->tx_eoc_pending = 0;
                break;
            case INT_RX_EOC:
                dev->rx_eoc_pending = 0;
                break;
            default: /* network status: cleared through NetSts */
                break;
        }

        dev->host_int_hold = 0;

        /* Interrupt pacing: hold off for Ld_Tmr x 4 us after each Ack. */
        if (dev->ld_tmr) {
            dev->pacing = 1;
            timer_on_auto(&dev->pace_timer, dev->ld_tmr * 4.0);
        }
    }

    if (cmd & HC_STOP) {
        if (cmd & HC_RT) {
            dev->rx_active = 0;
            dev->regs[NET_STS] |= STS_RXSTOP;
        } else {
            dev->tx_active = 0;
            dev->regs[NET_STS] |= STS_TXSTOP;
        }
    }

    if (cmd & HC_GO) {
        if (cmd & HC_RT) {
            dev->rx_list    = dev->ch_parm & ~7;
            dev->rx_active  = 1;
            dev->rx_started = 1;
        } else {
            dev->tx_list   = dev->ch_parm & ~7;
            dev->tx_active = 1;
            dev->tx_kick   = 1;
            tlan_kick(dev);
        }
    }

    tlan_update_irq(dev);
}

/* ---- internal registers through DIO ---------------------------------------------- */

static uint8_t
tlan_dio_readb(tlan_t *dev, uint16_t addr)
{
    uint8_t ret = 0x00;

    if (dev->dio_adr & DA_RAM_ADR) {
        /* The FIFO RAM is 36 bits wide: address bit 1 selects the 4-bit extension
           of the word instead of the 32 data bits. */
        if (dev->dio_adr & 0x0002)
            return ((addr & 3) == 0) ? (dev->sram_tag[(addr & 0x3ffc) >> 2] & 0x0f) : 0x00;
        return dev->sram[addr & 0x3fff];
    }

    if (addr >= DIO_REGS)
        return 0x00;

    switch (addr) {
        case NET_SIO:
            ret = tlan_netsio_read(dev);
            break;
        case DEF_VENDOR:
            ret = 0x4c;
            break;
        case DEF_VENDOR + 1:
            ret = 0x10;
            break;
        case DEF_DEVICE:
            ret = 0x00;
            break;
        case DEF_DEVICE + 1:
            ret = 0x05;
            break;
        case DEF_REV:
            ret = dev->revision;
            break;
        case DEF_SUBCLS:
            ret = 0x00;
            break;
        case DEF_MINLAT:
        case DEF_MAXLAT:
            ret = 0x00;
            break;
        default:
            ret = dev->regs[addr];
            if ((addr >= STATS_BASE) && (addr <= STATS_END))
                dev->regs[addr] = 0x00; /* statistics clear on read */
            break;
    }
    return ret;
}

static void
tlan_dio_writeb(tlan_t *dev, uint16_t addr, uint8_t val)
{
    if (dev->dio_adr & DA_RAM_ADR) {
        if (dev->dio_adr & 0x0002) {
            if ((addr & 3) == 0)
                dev->sram_tag[(addr & 0x3ffc) >> 2] = val & 0x0f;
        } else
            dev->sram[addr & 0x3fff] = val;
        return;
    }

    if (addr >= DIO_REGS)
        return;

    switch (addr) {
        case NET_CMD:
            dev->regs[NET_CMD] = val;
            break;
        case NET_SIO:
            tlan_netsio_write(dev, val);
            break;
        case NET_STS: /* write 1 to clear */
            dev->regs[NET_STS] &= ~(val & 0xf0);
            break;
        case NET_MASK:
            dev->regs[NET_MASK] = val & 0xf0;
            break;
        case NET_CONFIG:
        case NET_CONFIG + 1:
        case INT_DIS:
            /* Only while the controller is held in reset. */
            /* The Rclk/Tclk test bits (NetConfig 15/14) are cleared by the
               clocks themselves, which are always running here. */
            if (!(dev->regs[NET_CMD] & NC_NRESET))
                dev->regs[addr] = (addr == INT_DIS) ? (val & 0x07) :
                                  ((addr == NET_CONFIG + 1) ? (val & 0x3f) : val);
            break;
        case DEF_VENDOR ... DEF_MAXLAT:
            break; /* read-only */
        case ACOMMIT:
            dev->regs[ACOMMIT] = val & 0x7f; /* bit 7 reads as 0 */
            break;
        default:
            if ((addr >= STATS_BASE) && (addr <= STATS_END))
                break; /* read-only counters */
            dev->regs[addr] = val;
            break;
    }
    tlan_update_irq(dev);
}

/* ---- host register file ------------------------------------------------------------ */

static uint8_t
tlan_readb(tlan_t *dev, uint8_t off)
{
    uint8_t  ret = 0xff;
    uint16_t hi;

    off &= 0x0f;
    switch (off) {
        case 0x00 ... 0x03: /* HOST_CMD: the command bits read back as 0 */
            ret = 0x00;
            break;
        case 0x04 ... 0x07:
            /* Bit 0 reads back as 1 and bits 2:1 as 0 (Compaq's diagnostics
               check for exactly that). */
            ret = (((dev->ch_parm | 0x00000001) & ~0x00000006) >> (8 * (off - 4))) & 0xff;
            break;
        case 0x08:
            ret = dev->dio_adr & 0xff;
            break;
        case 0x09:
            ret = dev->dio_adr >> 8;
            break;
        case 0x0a:
        case 0x0b:
            /* Reads 0 while the pacing timer runs. Ints_off only gates INTA#: Compaq's
               interrupt handler turns interrupts off first and then reads Host_Int. */
            hi  = !dev->pacing ? tlan_host_int(dev) : 0;
            ret = (off == 0x0a) ? (hi & 0xff) : (hi >> 8);
            break;
        case 0x0c ... 0x0f:
            ret = tlan_dio_readb(dev, (dev->dio_adr & DA_ADR_SEL & ~3) + (off - 0x0c));
            break;
        default:
            break;
    }
    return ret;
}

static void
tlan_dio_autoinc(tlan_t *dev)
{
    if (dev->dio_adr & DA_ADR_INC)
        dev->dio_adr = (dev->dio_adr & ~DA_ADR_SEL) | ((dev->dio_adr + 4) & DA_ADR_SEL);
}

/* Writes of any width: 'val' holds the bytes written starting at 'off'. */
static void
tlan_write(tlan_t *dev, uint8_t off, uint32_t val, int len)
{
    off &= 0x0f;

    if (off < 0x04) {
        tlan_host_cmd(dev, val << (8 * off));
        return;
    }

    for (int i = 0; i < len; i++) {
        uint8_t o = off + i;
        uint8_t b = (val >> (8 * i)) & 0xff;

        switch (o) {
            case 0x04 ... 0x07:
                dev->ch_parm = (dev->ch_parm & ~(0xffu << (8 * (o - 4)))) | ((uint32_t) b << (8 * (o - 4)));
                break;
            case 0x08:
                dev->dio_adr = (dev->dio_adr & 0xff00) | b;
                break;
            case 0x09:
                dev->dio_adr = (dev->dio_adr & 0x00ff) | (b << 8);
                break;
            case 0x0a:
            case 0x0b:
                /* A non-zero HOST_INT write deasserts INTA# until the next Ack. */
                if (b) {
                    dev->host_int_hold = 1;
                    tlan_update_irq(dev);
                }
                break;
            case 0x0c ... 0x0f:
                tlan_dio_writeb(dev, (dev->dio_adr & DA_ADR_SEL & ~3) + (o - 0x0c), b);
                break;
            default:
                break;
        }
    }

    if ((off >= 0x0c) || ((off + len) > 0x0c))
        tlan_dio_autoinc(dev);
}

static uint8_t
tlan_io_readb(uint16_t addr, void *priv)
{
    tlan_t *dev = (tlan_t *) priv;
    uint8_t ret = tlan_readb(dev, addr);

    if ((addr & 0x0f) >= 0x0c)
        tlan_dio_autoinc(dev);
    return ret;
}

static uint16_t
tlan_io_readw(uint16_t addr, void *priv)
{
    tlan_t  *dev = (tlan_t *) priv;
    uint16_t ret = tlan_readb(dev, addr) | (tlan_readb(dev, addr + 1) << 8);

    if ((addr & 0x0f) >= 0x0c)
        tlan_dio_autoinc(dev);
    return ret;
}

static uint32_t
tlan_io_readl(uint16_t addr, void *priv)
{
    tlan_t  *dev = (tlan_t *) priv;
    uint32_t ret = tlan_readb(dev, addr) | (tlan_readb(dev, addr + 1) << 8) |
                   (tlan_readb(dev, addr + 2) << 16) | ((uint32_t) tlan_readb(dev, addr + 3) << 24);

    if ((addr & 0x0f) >= 0x0c)
        tlan_dio_autoinc(dev);
    return ret;
}

static void
tlan_io_writeb(uint16_t addr, uint8_t val, void *priv)
{
    tlan_write((tlan_t *) priv, addr, val, 1);
}

static void
tlan_io_writew(uint16_t addr, uint16_t val, void *priv)
{
    tlan_write((tlan_t *) priv, addr, val, 2);
}

static void
tlan_io_writel(uint16_t addr, uint32_t val, void *priv)
{
    tlan_write((tlan_t *) priv, addr, val, 4);
}

static uint8_t
tlan_mem_readb(uint32_t addr, void *priv)
{
    return tlan_io_readb(addr & 0x0f, priv);
}

static uint16_t
tlan_mem_readw(uint32_t addr, void *priv)
{
    return tlan_io_readw(addr & 0x0f, priv);
}

static uint32_t
tlan_mem_readl(uint32_t addr, void *priv)
{
    return tlan_io_readl(addr & 0x0f, priv);
}

static void
tlan_mem_writeb(uint32_t addr, uint8_t val, void *priv)
{
    tlan_write((tlan_t *) priv, addr & 0x0f, val, 1);
}

static void
tlan_mem_writew(uint32_t addr, uint16_t val, void *priv)
{
    tlan_write((tlan_t *) priv, addr & 0x0f, val, 2);
}

static void
tlan_mem_writel(uint32_t addr, uint32_t val, void *priv)
{
    tlan_write((tlan_t *) priv, addr & 0x0f, val, 4);
}

/* ---- PCI configuration --------------------------------------------------------- */

static void
tlan_io_remap(tlan_t *dev, int enable)
{
    if (dev->io_installed)
        io_removehandler(dev->io_base, 0x10,
                         tlan_io_readb, tlan_io_readw, tlan_io_readl,
                         tlan_io_writeb, tlan_io_writew, tlan_io_writel, dev);
    dev->io_installed = 0;

    dev->io_base = (dev->pci_conf[0x11] << 8) | (dev->pci_conf[0x10] & 0xf0);

    if (enable && dev->io_base) {
        io_sethandler(dev->io_base, 0x10,
                      tlan_io_readb, tlan_io_readw, tlan_io_readl,
                      tlan_io_writeb, tlan_io_writew, tlan_io_writel, dev);
        dev->io_installed = 1;
    }
}

/* The memory window is decoded only while Memory Space is enabled and a
   non-zero base has been programmed. */
static void
tlan_mem_remap(tlan_t *dev)
{
    dev->mem_base = (dev->pci_conf[0x17] << 24) | (dev->pci_conf[0x16] << 16) |
                    (dev->pci_conf[0x15] << 8) | (dev->pci_conf[0x14] & 0xf0);

    mem_mapping_disable(&dev->mmio_mapping);
    if ((dev->pci_conf[0x04] & PCI_COMMAND_MEM) && dev->mem_base)
        mem_mapping_set_addr(&dev->mmio_mapping, dev->mem_base, 0x10);
}

static uint8_t
tlan_pci_read(UNUSED(int func), int addr, UNUSED(int len), void *priv)
{
    const tlan_t *dev = (tlan_t *) priv;

    if (func > 0)
        return 0xff;

    return dev->pci_conf[addr & 0xff];
}

static void
tlan_pci_write(UNUSED(int func), int addr, UNUSED(int len), uint8_t val, void *priv)
{
    tlan_t *dev = (tlan_t *) priv;

    if (func > 0)
        return;

    switch (addr) {
        case 0x04:
            dev->pci_conf[addr] = val & 0x57; /* I/O, memory, master, MWI, parity */
            tlan_io_remap(dev, val & PCI_COMMAND_IO);
            tlan_mem_remap(dev);
            break;
        case 0x05:
            dev->pci_conf[addr] = val & 0x01; /* SERR# enable */
            break;
        case 0x07:
            dev->pci_conf[addr] &= ~(val & 0xf9); /* write 1 to clear */
            break;
        case 0x0c:
        case 0x0d:
        case 0x3c:
            dev->pci_conf[addr] = val;
            break;
        case 0x10: /* BAR0: I/O, 16 bytes */
            dev->pci_conf[addr] = (val & 0xf0) | 0x01;
            tlan_io_remap(dev, dev->pci_conf[0x04] & PCI_COMMAND_IO);
            break;
        case 0x11:
            dev->pci_conf[addr] = val;
            tlan_io_remap(dev, dev->pci_conf[0x04] & PCI_COMMAND_IO);
            break;
        case 0x14: /* BAR1: memory, 16 bytes */
            dev->pci_conf[addr] = val & 0xf0;
            tlan_mem_remap(dev);
            break;
        case 0x15:
        case 0x16:
        case 0x17:
            dev->pci_conf[addr] = val;
            tlan_mem_remap(dev);
            break;
        default:
            break;
    }
}

static void
tlan_pci_reset(tlan_t *dev)
{
    uint8_t *c = dev->pci_conf;

    memset(c, 0x00, 256);
    c[0x00] = dev->vendor_id & 0xff;
    c[0x01] = dev->vendor_id >> 8;
    c[0x02] = dev->device_id & 0xff;
    c[0x03] = dev->device_id >> 8;
    c[0x06] = 0x80; /* fast back-to-back capable */
    c[0x07] = 0x02; /* medium DEVSEL# */
    c[0x08] = dev->revision;
    c[0x0b] = 0x02; /* network controller, Ethernet */
    c[0x10] = 0x01; /* I/O space indicator */
    c[0x3d] = PCI_INTA;
}

/* ---- EEPROM ------------------------------------------------------------------------ */

/* Check word of the EEPROM address item, as NETFLX3.SYS computes it: a
   16-bit shift register fed MSB first, with taps at bits 6, 8, 11 and 15. */
static uint16_t
tlan_eeprom_crc(uint8_t byte, uint16_t crc)
{
    for (int i = 0; i < 8; i++) {
        int bit = (byte >> 7) & 1;

        bit ^= (crc >> 6) & 1;
        bit ^= (crc >> 8) & 1;
        bit ^= (crc >> 11) & 1;
        bit ^= (crc >> 15) & 1;
        crc  = (crc << 1) | bit;
        byte <<= 1;
    }
    return crc;
}

static void
tlan_eeprom_init(tlan_t *dev)
{
    uint32_t mac = device_get_config_mac("mac", -1);
    uint8_t *e   = dev->eeprom_data;
    uint8_t  sum = 0;
    uint16_t crc;

    dev->mac[0] = 0x00; /* a Compaq OUI */
    dev->mac[1] = 0x80;
    dev->mac[2] = 0x5f;
    if (mac & 0xff000000) {
        dev->mac[3] = random_generate();
        dev->mac[4] = random_generate();
        dev->mac[5] = random_generate();
        device_set_config_mac("mac", (dev->mac[3] << 16) | (dev->mac[4] << 8) | dev->mac[5]);
    } else {
        dev->mac[3] = (mac >> 16) & 0xff;
        dev->mac[4] = (mac >> 8) & 0xff;
        dev->mac[5] = mac & 0xff;
    }

    memset(e, 0xff, 256);

    /* Board configuration item at 00h. NETFLX3.SYS requires a large item of
       type 51h here that contains a small item of type 0Dh holding a 16-bit
       check word; the check word covers every byte from the 51h tag up to and
       including the 0Dh tag (same shift register as below, seeded with 1).
       Without it the driver fails with 104h. Nothing else in the item is
       required, so it holds only the check word; an end tag follows. */
    e[0x00] = 0xd1;        /* large item, type 51h */
    e[0x01] = 0x03;        /* length 3 */
    e[0x02] = 0x00;
    e[0x03] = 0x6a;        /* small item, type 0Dh, length 2 */
    crc = 0x0001;
    for (int i = 0; i <= 3; i++)
        crc = tlan_eeprom_crc(e[i], crc);
    e[0x04] = crc & 0xff;
    e[0x05] = crc >> 8;
    e[0x06] = 0x78;        /* end tag */

    /* Station address. The Compaq NDIS driver (NETFLX3.SYS) walks a chain of
       resource-style items starting at 80h and takes the address from the
       first large item of type 2 ("network address"): tag 82h, length 8,
       the six address bytes, then a 16-bit check word over them. With no
       valid item it refuses to load. Linux simply reads the bytes at 83h,
       which is the same place. An end tag (78h) closes the chain. */
    e[0x80] = 0x82;
    e[0x81] = 0x08;
    e[0x82] = 0x00;
    memcpy(&e[0x83], dev->mac, 6);
    crc = 0x0001;
    for (int i = 0; i < 6; i++)
        crc = tlan_eeprom_crc(dev->mac[i], crc);
    e[0x89] = crc & 0xff;
    e[0x8a] = crc >> 8;
    e[0x8b] = 0x78;

    /* PCI autoload block (C0h-C7h, checksum at C8h). */
    e[0xc0] = dev->vendor_id & 0xff;
    e[0xc1] = dev->vendor_id >> 8;
    e[0xc2] = dev->device_id & 0xff;
    e[0xc3] = dev->device_id >> 8;
    e[0xc4] = dev->revision;
    e[0xc5] = 0x00;
    e[0xc6] = 0x00; /* Min_Gnt */
    e[0xc7] = 0x00; /* Max_Lat */
    for (int i = 0xc0; i < 0xc8; i++)
        sum += e[i];
    e[0xc8] = -sum;
}

/* ---- device lifecycle -------------------------------------------------------------- */

static void
tlan_reset(void *priv)
{
    tlan_t *dev = (tlan_t *) priv;

    tlan_io_remap(dev, 0);
    mem_mapping_disable(&dev->mmio_mapping);
    dev->io_base  = 0;
    dev->mem_base = 0;

    tlan_pci_reset(dev);

    dev->ch_parm = 0;
    dev->dio_adr = 0;
    memset(dev->regs, 0x00, sizeof(dev->regs));
    tlan_adapter_reset(dev);
}

static void *
tlan_init(const device_t *info)
{
    tlan_t *dev = calloc(1, sizeof(tlan_t));
    int     old = !!(info->local & TLAN_REV_OLD);

    if (!dev)
        return NULL;

    dev->pci_slot  = PCI_CARD_INVALID;
    dev->vendor_id = 0x0e11;
    switch (info->local & TLAN_BOARD_MASK) {
        case TLAN_BOARD_NETEL10:
            dev->device_id   = 0xae34;
            dev->has_ext_phy = 0;
            break;
        case TLAN_BOARD_EMBEDDED:
            dev->device_id   = 0xb011;
            dev->has_ext_phy = 1;
            break;
		case TLAN_BOARD_NF3P_INT:
            dev->device_id   = 0xae35;
            dev->has_ext_phy = 0;
            break;	
        case TLAN_BOARD_NETEL100:
        default:
            dev->device_id   = 0xae32;
            dev->has_ext_phy = 1;
            break;
    }
    dev->revision = old ? 0x23 : 0x30;

    tlan_eeprom_init(dev);
    dev->i2c    = i2c_gpio_init("nvr_tlan");
    dev->eeprom = i2c_eeprom_init(i2c_gpio_get_bus(dev->i2c), 0x50, dev->eeprom_data, sizeof(dev->eeprom_data), 1);

    mem_mapping_add(&dev->mmio_mapping, 0, 0,
                    tlan_mem_readb, tlan_mem_readw, tlan_mem_readl,
                    tlan_mem_writeb, tlan_mem_writew, tlan_mem_writel,
                    NULL, MEM_MAPPING_EXTERNAL, dev);
    mem_mapping_disable(&dev->mmio_mapping);

    timer_add(&dev->pace_timer, tlan_pace_timer, dev, 0);
    timer_add(&dev->engine_timer, tlan_engine, dev, 0);

    dev->card = network_attach(dev, dev->mac, tlan_do_receive, tlan_set_link_status);
    dev->card->byte_period = dev->has_ext_phy ? NET_PERIOD_100M : NET_PERIOD_10M;

    tlan_reset(dev);

    /* On-board: the slot the machine registered as PCI_CARD_NETWORK. */
    if (info->flags & DEVICE_ONBOARD)
        pci_add_card(PCI_ADD_NETWORK, tlan_pci_read, tlan_pci_write, dev, &dev->pci_slot);
    else
        pci_add_card(PCI_ADD_NORMAL, tlan_pci_read, tlan_pci_write, dev, &dev->pci_slot);

    tlan_log("TLAN: init %04x:%04x rev %02x, MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
             dev->vendor_id, dev->device_id, dev->revision,
             dev->mac[0], dev->mac[1], dev->mac[2], dev->mac[3], dev->mac[4], dev->mac[5]);

    return dev;
}

static void
tlan_close(void *priv)
{
    tlan_t *dev = (tlan_t *) priv;

    netcard_close(dev->card);
    i2c_eeprom_close(dev->eeprom);
    i2c_gpio_close(dev->i2c);
    free(dev);
}

static const device_config_t tlan_config[] = {
    // clang-format off
    {
        .name           = "mac",
        .description    = "MAC Address",
        .type           = CONFIG_MAC,
        .default_string = NULL,
        .default_int    = -1,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = { { 0 } }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t compaq_netelligent_100_device = {
    .name          = "Compaq Netelligent 10/100 TX PCI UTP",
    .internal_name = "netel100",
    .flags         = DEVICE_PCI,
    .local         = TLAN_BOARD_NETEL100,
    .init          = tlan_init,
    .close         = tlan_close,
    .reset         = tlan_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = tlan_config
};

const device_t compaq_netelligent_10_device = {
    .name          = "Compaq Netelligent 10 T PCI UTP",
    .internal_name = "netel10",
    .flags         = DEVICE_PCI,
    .local         = TLAN_BOARD_NETEL10,
    .init          = tlan_init,
    .close         = tlan_close,
    .reset         = tlan_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = tlan_config
};

/* On-board versions (Compaq Deskpro): TNETE100A, and the older TNETE100. */
const device_t compaq_tlan_onboard_device = {
    .name          = "Compaq Netelligent 10/100 TX Embedded (TNETE100A)",
    .internal_name = "tlan_onboard",
    .flags         = DEVICE_PCI | DEVICE_ONBOARD,
    .local         = TLAN_BOARD_EMBEDDED,
    .init          = tlan_init,
    .close         = tlan_close,
    .reset         = tlan_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = tlan_config
};

const device_t compaq_tlan_onboard_old_device = {
    .name          = "Compaq Netelligent 10/100 TX Embedded (TNETE100)",
    .internal_name = "tlan_onboard_old",
    .flags         = DEVICE_PCI | DEVICE_ONBOARD,
    .local         = TLAN_BOARD_EMBEDDED | TLAN_REV_OLD,
    .init          = tlan_init,
    .close         = tlan_close,
    .reset         = tlan_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = tlan_config
};

const device_t compaq_tlan_nf3p_onboard_device = {
    .name          = "Compaq Integrated NetFlex-3/P (TNETE100)",
    .internal_name = "tlan_nf3p_onboard",
    .flags         = DEVICE_PCI | DEVICE_ONBOARD,
    .local         = TLAN_BOARD_NF3P_INT | TLAN_REV_OLD,
    .init          = tlan_init,
    .close         = tlan_close,
    .reset         = tlan_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = tlan_config
};

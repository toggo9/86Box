/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Emulation of the system board logic of the Compaq Deskpro XL
 *          (EISA/PCI bridge ASIC with its EISA extensions, PCI interrupt
 *          redirector and 8 KB EISA configuration memory).
 *
 *          Register descriptions from the Compaq Deskpro XL Technical
 *          Reference Guide (182A/0494, August 1994) and the Compaq EISA
 *          Technical Reference Guide (1990).
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/io.h>
#include <86box/timer.h>
#include <86box/device.h>
#include <86box/dma.h>
#include <86box/pic.h>
#include <86box/pit.h>
#include <86box/pit_fast.h>
#include <86box/pci.h>
#include <86box/port_92.h>
#include <86box/nvr.h>
#include <86box/mem.h>
#include <86box/rom.h>
#include <86box/flash.h>
#include <86box/machine.h>
#include <86box/chipset.h>
#include <86box/plat_unused.h>

#define CPQ_XL_NVRAM_SIZE 0x2000

typedef struct cpq_xl_t {
    uint8_t pirq_index;               /* 0C00h */
    uint8_t pirq_map[8];              /* 0C01h, one per redirector input */
    uint8_t pci_load;                 /* 0C02h */
    uint8_t nmi_ctl;                  /* 0461h */
    uint8_t page;                     /* 0820h, 32-byte page of the NVRAM */
    uint8_t board_id[4];              /* 0C80h-0C83h */
    uint8_t flash_wp;                 /* SW1-1 off: flash ROM write protected */
    uint8_t regs[0x100];              /* the rest of 0C00h-0CFFh */
    uint8_t nvram[CPQ_XL_NVRAM_SIZE]; /* x28C64, 0800h-081Fh */
    uint8_t pci_slot;
    uint8_t pci_regs[256];            /* EISA/PCI bridge configuration space */
    char    nvram_file[64];
} cpq_xl_t;

/* ---- 8 KB EISA configuration memory ----------------------------------
   "Being an EISA system, the Compaq Deskpro XL provides 8-KB NVRAM support
   with a 200 ns x28C64 EEPROM" (TRG 5.7). The BIOS selects a 32-byte page
   by writing (offset / 32) to 0820h and reaches the bytes of that page at
   0800h-081Fh. */
static void
cpq_xl_nvram_save(const cpq_xl_t *dev)
{
    FILE *fp = nvr_fopen(dev->nvram_file, "wb");

    if (fp != NULL) {
        (void) !fwrite(dev->nvram, 1, sizeof(dev->nvram), fp);
        fclose(fp);
    }
}

static uint8_t
cpq_xl_nvram_read(uint16_t port, void *priv)
{
    const cpq_xl_t *dev = (cpq_xl_t *) priv;

    if (port == 0x0820)
        return dev->page;

    return dev->nvram[(dev->page << 5) | (port & 0x1f)];
}

static void
cpq_xl_nvram_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_xl_t *dev = (cpq_xl_t *) priv;

    if (port == 0x0820) {
        dev->page = val;
        return;
    }

    dev->nvram[(dev->page << 5) | (port & 0x1f)] = val;
    cpq_xl_nvram_save(dev);
}

/* ---- PCI interrupt redirector ----------------------------------------
   0C00h selects one of the redirector inputs, 0C01h bits 7-4 give the
   IRQ it is steered to and bit 0 masks it (TRG 5.5). Inputs 0 and 1 are
   the on-board SCSI and Ethernet interfaces, 4/5 and 6/7 the A/C and B/D
   pairs of PCI slots 4 and 5. Each input is a PCI interrupt line of its
   own here (PCI_INTA + index). */
static void
cpq_xl_pirq_apply(cpq_xl_t *dev, int index)
{
    uint8_t val = dev->pirq_map[index];
    int     irq = val >> 4;

    /* "Mapping IRQA, B, C, or D to IRQ0, 1, 2, 8, or 13 effectively masks
       that PCI interrupt." */
    if ((val & 0x01) || (irq <= 2) || (irq == 8) || (irq == 13))
        irq = PCI_IRQ_DISABLED;

    pci_set_irq_routing(PCI_INTA + index, irq);
}

/* ---- EISA extended NMI and reset control, 0461h ----------------------
   Bit 0 drives RESDRV, bit 1 enables the fail-safe timer NMI, bit 2 the
   software NMI port, bit 3 the bus timeout NMI; bits 7-5 report which
   of them fired (Compaq EISA TRG 9.3). Nothing here raises those NMIs,
   so the status bits read back clear. */

static uint8_t
cpq_xl_read(uint16_t port, void *priv)
{
    const cpq_xl_t *dev = (cpq_xl_t *) priv;

    switch (port) {
        case 0x0461:
            return dev->nmi_ctl & 0x0f;
        case 0x0c00:
            return dev->pirq_index;
        case 0x0c01:
            return dev->pirq_map[dev->pirq_index & 0x07];
        case 0x0c02:
            return dev->pci_load;
        case 0x0c80 ... 0x0c83:
            return dev->board_id[port & 3];
        default:
            if ((port & 0xff00) == 0x0c00)
                return dev->regs[port & 0xff];
            break;
    }

    return 0xff;
}

static void
cpq_xl_write(uint16_t port, uint8_t val, void *priv)
{
    cpq_xl_t *dev = (cpq_xl_t *) priv;

    switch (port) {
        case 0x0461:
            dev->nmi_ctl = val & 0x0f;
            break;
        case 0x0462: /* software NMI, write only */
            break;
        case 0x0c00:
            dev->pirq_index = val & 0x0f;
            break;
        case 0x0c01:
            if (dev->pirq_index < 8) {
                dev->pirq_map[dev->pirq_index] = val & 0xf1;
                cpq_xl_pirq_apply(dev, dev->pirq_index);
            }
            break;
        case 0x0c02:
            dev->pci_load = val;
            break;
        case 0x0c80 ... 0x0c83: /* read only */
            break;
        default:
            if ((port & 0xff00) == 0x0c00)
                dev->regs[port & 0xff] = val;
            break;
    }
}

/* "The aliased 128 KB region and the top 64 KB block (000F0000h to
   000FFFFFh) is always enabled while the decode for the bottom 64 KB block
   (000E0000h to 000EFFFFh) is enabled if bit 4 of the PCI Miscellaneous
   Function Register (CF41h) is set." (TRG 5.8) */
/* ROMCS- (TRG 5.9, "BIOS Flash ROM"): F0000h-FFFFFh and the 128 KB alias at
   FFFE0000h are always decoded, E0000h-EFFFFh only with bit 4 of the PCI
   Miscellaneous Function Register (CF41h), the further 128 KB at FFFC0000h
   only with its bit 1. */
static int
cpq_xl_romcs(uint32_t addr, void *priv)
{
    const cpq_xl_t *dev = (const cpq_xl_t *) priv;

    if ((addr >= 0x000e0000) && (addr < 0x000f0000))
        return !!(dev->pci_regs[0x41] & 0x10);
    if ((addr >= 0xfffc0000) && (addr < 0xfffe0000))
        return !!(dev->pci_regs[0x41] & 0x02);

    return 1;
}

/* Writes reach the flash only with the Flash Write Protect Switch SW1-1 ON
   and the +12 V programming voltage switched on through bit 6 of 0C6Fh
   (TRG 5.9: "hardware and software conditions must be met"); ROMPAQ asks
   for the switch, sets the bit before it programs the part and clears it
   again afterwards. */
static int
cpq_xl_romcs_write(uint32_t addr, void *priv)
{
    const cpq_xl_t *dev = (const cpq_xl_t *) priv;

    return !dev->flash_wp && (dev->regs[0x6f] & 0x40) && cpq_xl_romcs(addr, priv);
}

/* Keyboard controller input port: SW1-1 (flash write protect) is P16,
   1 = ON (writes allowed); ROMPAQ reads it through command C0h. The
   other switches come from the machine's P1 default (.kbc_p1). */
static uint8_t cpq_xl_sw1_1;

uint8_t
compaq_xl_p1_handler(void)
{
    return 0xb0 | (cpq_xl_sw1_1 ? 0x40 : 0x00);
}

static void
cpq_xl_rom_decode(cpq_xl_t *dev)
{
    /* Without a flash device the plain ROM mapping follows the decode. */
    if (bios_mapping.enable) {
        if (dev->pci_regs[0x41] & 0x10) {
            mem_mapping_set_addr(&bios_mapping, 0x000e0000, 0x00020000);
            mem_mapping_set_exec(&bios_mapping, &rom[biosmask + 1 - 0x20000]);
        } else {
            mem_mapping_set_addr(&bios_mapping, 0x000f0000, 0x00010000);
            mem_mapping_set_exec(&bios_mapping, &rom[biosmask + 1 - 0x10000]);
        }
    }

    flash_bios_decode_changed();
}

static uint8_t
cpq_xl_pci_read(int func, int addr, UNUSED(int len), void *priv)
{
    const cpq_xl_t *dev = (cpq_xl_t *) priv;

    return (func == 0) ? dev->pci_regs[addr & 0xff] : 0xff;
}

static void
cpq_xl_pci_write(int func, int addr, UNUSED(int len), uint8_t val, void *priv)
{
    cpq_xl_t *dev = (cpq_xl_t *) priv;
    if ((func == 0) && (addr >= 0x40))
        dev->pci_regs[addr & 0xff] = val;
    if ((func == 0) && (addr == 0x41))
        cpq_xl_rom_decode(dev);
}

static void
cpq_xl_reset(void *priv)
{
    cpq_xl_t *dev = (cpq_xl_t *) priv;

    dev->pirq_index = 0x00;
    for (int i = 0; i < 8; i++) {
        dev->pirq_map[i] = 0x01; /* reset value 00000001b: masked */
        cpq_xl_pirq_apply(dev, i);
    }
    dev->pci_load = 0x00;
    dev->nmi_ctl  = 0x00;
    dev->pci_regs[0x41] = 0x00;
    cpq_xl_rom_decode(dev);
    dev->page     = 0x00;
}

static void
cpq_xl_close(void *priv)
{
    cpq_xl_t *dev = (cpq_xl_t *) priv;

    cpq_xl_nvram_save(dev);

    if (flash_bios_read_gate == cpq_xl_romcs)
        flash_bios_read_gate = NULL;
    if (flash_bios_write_gate == cpq_xl_romcs_write)
        flash_bios_write_gate = NULL;

    free(dev);
}

static void *
cpq_xl_init(UNUSED(const device_t *info))
{
    cpq_xl_t *dev = (cpq_xl_t *) calloc(1, sizeof(cpq_xl_t));
    FILE     *fp;

    snprintf(dev->nvram_file, sizeof(dev->nvram_file), "%s_eisa.nvr", machine_get_internal_name());
    fp = nvr_fopen(dev->nvram_file, "rb");
    if (fp != NULL) {
        memset(dev->nvram, 0xff, sizeof(dev->nvram));
        (void) !fread(dev->nvram, 1, sizeof(dev->nvram), fp);
        fclose(fp);
    } else {
        /* No saved configuration: the state the system ROM leaves when it
           clears the EISA configuration (switch SW1-6), byte 02h = 01h,
           "configuration invalid" (F000:BF04h). An erased all-FFh x28C64
           would read as "maintenance switch set" to Compaq's System
           Configuration Utility (bit 4 of byte 02h, bit 3 of byte 51h). */
        memset(dev->nvram, 0x00, sizeof(dev->nvram));
        dev->nvram[0x02] = 0x01;
    }

    /* The system board's EISA identifier, CPQ0521, as Compaq's
       !CPQ0521.CFG ("DESKPRO XL System Board", READID=YES) names it. */
    dev->board_id[0] = 0x0e;
    dev->board_id[1] = 0x11;
    dev->board_id[2] = 0x05;
    dev->board_id[3] = 0x21;

    /* EISA DMA and interrupt extensions of the EISA/PCI bridge ASIC. */
    dma_set_params(1, 0xffffffff);
    dma_ext_mode_init();
    dma_high_page_init();
    dma_eisa_init();
    pic_elcr_set_enabled(1);
    pic_elcr_io_handler(1);

    /* Timer 2 at 0048h-004Bh (fail-safe timer and CPU speed control). */
    if (pit_devs[0].set_out_func == pit_fast_intf.set_out_func) {
        pit_devs[1]      = pit_fast_intf;
        pit_devs[1].data = device_add(&i8254_sec_fast_device);
    } else {
        pit_devs[1]      = pit_classic_intf;
        pit_devs[1].data = device_add(&i8254_sec_device);
    }
    pit_devs[1].set_gate(pit_devs[1].data, 0, 1);

    device_add(&port_92_device);

    io_sethandler(0x0461, 0x0002, cpq_xl_read, NULL, NULL, cpq_xl_write, NULL, NULL, dev);
    io_sethandler(0x0800, 0x0020, cpq_xl_nvram_read, NULL, NULL, cpq_xl_nvram_write, NULL, NULL, dev);
    io_sethandler(0x0820, 0x0001, cpq_xl_nvram_read, NULL, NULL, cpq_xl_nvram_write, NULL, NULL, dev);
    io_sethandler(0x0c00, 0x0094, cpq_xl_read, NULL, NULL, cpq_xl_write, NULL, NULL, dev);
    io_sethandler(0x0c9c, 0x005c, cpq_xl_read, NULL, NULL, cpq_xl_write, NULL, NULL, dev);

    pci_add_card(PCI_ADD_SOUTHBRIDGE, cpq_xl_pci_read, cpq_xl_pci_write, dev, &dev->pci_slot);
    /* Compaq 0E11h:0001h, "PCI to EISA Bridge"; an EISA bridge (06h/02h).
       The TRG does not list the header, and the BIOS never reads it. */
    dev->pci_regs[0x00] = 0x11;
    dev->pci_regs[0x01] = 0x0e;
    dev->pci_regs[0x02] = 0x01;
    dev->pci_regs[0x03] = 0x00;
    dev->pci_regs[0x04] = 0x07;
    dev->pci_regs[0x06] = 0x00;
    dev->pci_regs[0x07] = 0x02;
    dev->pci_regs[0x0a] = 0x02;
    dev->pci_regs[0x0b] = 0x06;

    dev->flash_wp = !device_get_config_int("flash_write");
	cpq_xl_sw1_1  = !dev->flash_wp;

    flash_bios_read_gate       = cpq_xl_romcs;
    flash_bios_read_gate_priv  = dev;
    flash_bios_write_gate      = cpq_xl_romcs_write;
    flash_bios_write_gate_priv = dev;

    cpq_xl_reset(dev);

    return dev;
}

static const device_config_t cpq_xl_config[] = {
    {
        .name           = "flash_write",
        .description    = "Flash ROM update (switch SW1-1)",
        .type           = CONFIG_SELECTION,
        .default_string = NULL,
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = {
            { .description = "Off (write protected)", .value = 0 },
            { .description = "On (update allowed)",   .value = 1 },
            { .description = ""                                  }
        },
        .bios           = { { 0 } }
    },
    { .name = "", .description = "", .type = CONFIG_END }
};

const device_t compaq_xl_device = {
    .name          = "Compaq Deskpro XL System Board",
    .internal_name = "compaq_xl",
    .flags         = 0,
    .local         = 0,
    .init          = cpq_xl_init,
    .close         = cpq_xl_close,
    .reset         = cpq_xl_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = cpq_xl_config
};

/* ---- Pentium Pro processor board (port F0h) --------------------------
   On the Pentium Pro processor board, bit 7 of a read of F0h is clear
   after a hardware reset and set once POST has written to F0h (which it
   does, clearing the coprocessor busy latch); the other boards do not
   read back there at all. The system ROM (03/09/96) uses it to tell a
   start after reset from a restart without one (Ctrl+Alt+Del): only in
   the latter it takes the processor signature saved in the shadowed ROM
   (the signature in DX is gone then) and turns the shadowing of F000h
   off before checksumming the ROM. With the bit always set, the Pentium
   Pro path would keep the ROM's placeholder (0003h) as the signature
   and the configuration utility would take the processor for a 486DX2;
   with it always clear, the ROM checksum after Ctrl+Alt+Del runs over
   the patched shadow copy (101-ROM Error). Bits 6-0 are not used by the
   ROM. Writes to F0h still go to the numeric coprocessor as well. */
static uint8_t cpq_xl_pboard_written;

static uint8_t
cpq_xl_pboard_read(UNUSED(uint16_t port), UNUSED(void *priv))
{
    return cpq_xl_pboard_written ? 0xff : 0x7f;
}

static void
cpq_xl_pboard_write(UNUSED(uint16_t port), UNUSED(uint8_t val), UNUSED(void *priv))
{
    cpq_xl_pboard_written = 1;
}

static void
cpq_xl_pboard_reset(UNUSED(void *priv))
{
    cpq_xl_pboard_written = 0;
}

static void *
cpq_xl_pboard_init(UNUSED(const device_t *info))
{
    cpq_xl_pboard_written = 0;
    io_sethandler(0x00f0, 0x0001, cpq_xl_pboard_read, NULL, NULL, cpq_xl_pboard_write, NULL, NULL, NULL);
    return (void *) 1;
}

static void
cpq_xl_pboard_close(UNUSED(void *priv))
{
    io_removehandler(0x00f0, 0x0001, cpq_xl_pboard_read, NULL, NULL, cpq_xl_pboard_write, NULL, NULL, NULL);
}

const device_t compaq_xl_pboard_device = {
    .name          = "Compaq Deskpro XL Processor Board Type",
    .internal_name = "compaq_xl_pboard",
    .flags         = 0,
    .local         = 0,
    .init          = cpq_xl_pboard_init,
    .close         = cpq_xl_pboard_close,
    .reset         = cpq_xl_pboard_reset,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = NULL
};
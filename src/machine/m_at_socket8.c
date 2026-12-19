/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Implementation of Socket 8 machines.
 *
 * Authors: Miran Grca, <mgrca8@gmail.com>
 *
 *          Copyright 2016-2025 Miran Grca.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/mem.h>
#include <86box/io.h>
#include <86box/rom.h>
#include <86box/pci.h>
#include <86box/device.h>
#include <86box/chipset.h>
#include <86box/ioapic_routes.h>
#include <86box/hdc.h>
#include <86box/hdc_ide.h>
#include <86box/keyboard.h>
#include <86box/flash.h>
#include <86box/timer.h>
#include <86box/nvr.h>
#include <86box/sio.h>
#include <86box/sound.h>
#include <86box/hwm.h>
#include <86box/spd.h>
#include <86box/video.h>
#include "cpu.h"
#include <86box/machine.h>
#include <86box/drb_probe.h>
#include <86box/network.h>
#include <86box/scsi.h>
#include <86box/scsi_ncr53c8xx.h>
#include <86box/port_92.h>
#include <86box/hp_xu6_board.h>

/* i450KX */
int
machine_at_ap61_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ap61/ap61r120.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x19, PCI_CARD_NORTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_NORTHBRIDGE_SEC, 0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_IDE,             0xFE, 0xFF, 0, 0);
    pci_register_slot(0x03, PCI_CARD_NORMAL,          1, 2, 3, 4);
    pci_register_slot(0x04, PCI_CARD_NORMAL,          2, 3, 4, 1);
    pci_register_slot(0x05, PCI_CARD_NORMAL,          3, 4, 1, 2);
    pci_register_slot(0x06, PCI_CARD_NORMAL,          4, 1, 2, 3);

    device_add(&i450kx_device);
    device_add(&sio_zb_device);
    device_add(machine_get_ide_device(machine));
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c6xx_device, (void *) FDC37C665);
    device_add(&sst_flash_29ee010_device);

    return ret;
}

static const device_config_t aurora_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "aurora",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "Intel AMIBIOS - Revision 1.00.01.CG0Q (AST Bravo MS-T 6150)",
                .internal_name = "bravomst6150",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/aurora/1001CG0Q.BIO", "roms/machines/aurora/1001CG0Q.BI1",
                                   "roms/machines/aurora/1001CG0Q.BI2", "roms/machines/aurora/1001CG0Q.BI3",
                                   "roms/machines/aurora/1001CG0Q.RCV", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision 1.00.01.CG0P (Compaq ProLinea 6___e)",
                .internal_name = "prolinea6xxxe",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/aurora/1001CG0P.BIO", "roms/machines/aurora/1001CG0P.BI1",
                                   "roms/machines/aurora/1001CG0P.BI2", "roms/machines/aurora/1001CG0P.BI3",
                                   "roms/machines/aurora/1001CG0P.RCV", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision 1.00.05.CG0T (Gateway MBDSAC02_A_WW)",
                .internal_name = "aurora_gateway",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/aurora/1005CG0T.BIO", "roms/machines/aurora/1005CG0T.BI1",
                                   "roms/machines/aurora/1005CG0T.BI2", "roms/machines/aurora/1005CG0T.BI3",
                                   "roms/machines/aurora/1005CG0T.RCV", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision 1.00.06.CG0",
                .internal_name = "aurora_06",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/aurora/1006CG0_.BIO", "roms/machines/aurora/1006CG0_.BI1",
                                   "roms/machines/aurora/1006CG0_.BI2", "roms/machines/aurora/1006CG0_.BI3",
                                   "roms/machines/aurora/1006CG0_.RCV", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision 1.00.09.CG0",
                .internal_name = "aurora",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/aurora/1009CG0_.BIO", "roms/machines/aurora/1009CG0_.BI1",
                                   "roms/machines/aurora/1009CG0_.BI2", "roms/machines/aurora/1009CG0_.BI3",
                                   "roms/machines/aurora/1009CG0_.RCV", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision A01 (Dell Dimension XPS Pro___)",
                .internal_name = "dimensionxpspro",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/aurora/DELL.ROM", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision LTKT16AUS [IBM PC 360 S___ (Type 6598)]",
                .internal_name = "pc360_6598",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/aurora/1B14CG0M.BIO", "roms/machines/aurora/1B14CG0M.BI1",
                                   "roms/machines/aurora/1B14CG0M.BI2", "roms/machines/aurora/1B14CG0M.BI3",
                                   "roms/machines/aurora/1B14CG0M.RCV", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t aurora_device = {
    .name          = "Intel Performance/AU",
    .internal_name = "aurora",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = aurora_config
};

int
machine_at_aurora_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    int is_dell = !strcmp(device_get_config_bios("bios"), "dimensionxpspro");

    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);

    if (is_dell)
        ret = bios_load_linear_inverted(fn, 0x000c0000, 262144, 0);
    else
        ret = bios_load_intel(fn, NULL, 262144, 1);

    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x19, PCI_CARD_NORTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_NORTHBRIDGE_SEC, 0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x06, PCI_CARD_NORMAL,          1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,          4, 1, 2, 3);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,          3, 4, 1, 2);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,          2, 3, 4, 1);

    device_add(&i450kx_device);
    device_add(&piix_device);
    device_add_params(&pc87306_device, (void *) PCX730X_AMI);
    device_add(&intel_flash_bxt_ami_device);

    return ret;
}

/* i450GX */
int
machine_at_p6rp4_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p6rp4/OR6I0106.SMC",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x19, PCI_CARD_NORTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_NORTHBRIDGE_SEC, 0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x08, PCI_CARD_IDE,             0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_NORMAL,          1, 2, 3, 4);
    pci_register_slot(0x06, PCI_CARD_NORMAL,          2, 3, 4, 1);
    pci_register_slot(0x05, PCI_CARD_NORMAL,          3, 4, 1, 2);
    pci_register_slot(0x04, PCI_CARD_NORMAL,          4, 1, 2, 3);

    device_add(&i450gx_device);
    device_add(&sio_zb_device);
    device_add(machine_get_ide_device(machine));
    /* Input port bit 2 must be 1 or CMOS Setup is disabled. */
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c6xx_device, (void *) FDC37C665);
    device_add(&intel_flash_bxt_device);

    return ret;
}

static const device_config_t ficpo6000_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "405F05C",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "PhoenixBIOS 4.05 - Revision 405F03C (CD-ROM Boot support)",
                .internal_name = "405F03C",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/ficpo6000/405F03C.ROM", "" }
            },
            {
                .name          = "PhoenixBIOS 4.05 - Revision 405F05C (No CD-ROM Boot support)",
                .internal_name = "405F05C",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/ficpo6000/405F05C.ROM", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t ficpo6000_device = {
    .name          = "FIC PO-6000",
    .internal_name = "ficpo6000",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = ficpo6000_config
};

int
machine_at_ficpo6000_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000e0000, 131072, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x19, PCI_CARD_NORTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_NORTHBRIDGE_SEC, 0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x03, PCI_CARD_NORMAL,          1, 2, 3, 4);
    pci_register_slot(0x04, PCI_CARD_NORMAL,          2, 3, 4, 1);
    pci_register_slot(0x05, PCI_CARD_NORMAL,          3, 4, 1, 2);
    pci_register_slot(0x06, PCI_CARD_NORMAL,          4, 1, 2, 3);
    pci_register_slot(0x0c, PCI_CARD_IDE,             0, 0, 0, 0);

    device_add(&i450gx_device);
    device_add(&sio_zb_device);
    device_add(machine_get_ide_device(machine));
    /* Input port bit 2 must be 1 or CMOS Setup is disabled. */
    device_add_params(&pc87306_device, (void *) PCX730X_PHOENIX_42);
    device_add(&intel_flash_bxt_device);

    return ret;
}

static void
machine_at_ppro_gpio_init(void)
{
    uint32_t gpio = 0xffffe0cf;
    uint16_t addr;

    /* Return to this after CS4232 PnP is working. */
    /* Register 0x0078 (Undocumented): */
    /* Bit 5,4: Vibra 16S base address: 0 = 220h, 1 = 260h, 2 = 240h, 3 = 280h. */
    /*device_context(machine_get_snd_device(machine));
    addr = device_get_config_hex16("base");
    switch (addr) {
        case 0x0220:
            gpio |= 0xffff00cf;
            break;
        case 0x0240:
            gpio |= 0xffff00ef;
            break;
        case 0x0260:
            gpio |= 0xffff00df;
            break;
        case 0x0280:
            gpio |= 0xffff00ff;
            break;
    }
    device_context_restore();*/

    /* Register 0x0079: */
    /* Bit 7: 0 = Clear password, 1 = Keep password. */
    /* Bit 6: 0 = NVRAM cleared by jumper, 1 = NVRAM normal. */
    /* Bit 5: 0 = CMOS Setup disabled, 1 = CMOS Setup enabled. */
    /* Bit 4: External CPU clock (Switch 8). */
    /* Bit 3: External CPU clock (Switch 7). */
    /*        50 MHz: Switch 7 = Off, Switch 8 = Off. */
    /*        60 MHz: Switch 7 = On, Switch 8 = Off. */
    /*        66 MHz: Switch 7 = Off, Switch 8 = On. */
    /* Bit 2: 0 = On-board audio absent, 1 = On-board audio present. */
    /* Bit 1: 0 = Soft-off capable power supply present, 1 = Soft-off capable power supply absent. */
    /* Bit 0: 0 = 2x multiplier, 1 = 1.5x multiplier (Switch 6). */
    /* NOTE: A bit is read as 1 if switch is off, and as 0 if switch is on. */
    if (cpu_busspeed <= 50000000)
        gpio |= 0xffff0000;
    else if ((cpu_busspeed > 50000000) && (cpu_busspeed <= 60000000))
        gpio |= 0xffff0800;
    else if (cpu_busspeed > 60000000)
        gpio |= 0xffff1000;

    if (sound_card_current[0] == SOUND_INTERNAL)
        gpio |= 0xffff0400;

	if ((cpu_dmulti > 2.5) && (cpu_dmulti <= 3.0))
		gpio |= 0xffffe5df;

    machine_set_gpio_default(gpio);
}

int
machine_at_prolineappro_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/prolineappro/intel.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	machine_at_ppro_gpio_init();

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x19, PCI_CARD_NORTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_NORTHBRIDGE_SEC, 0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x06, PCI_CARD_NORMAL,          1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,          4, 1, 2, 3);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,          3, 4, 1, 2);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,          2, 3, 4, 1);
    device_add(&i450kx_device);
    device_add(&piix_device);
    device_add_params(&pc87306_device, (void *) PCX730X_AMI);
    device_add(&intel_flash_bxt_ami_device);

    return ret;
}

int
machine_at_bravomst6150_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/bravomst6150/intel.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	machine_at_ppro_gpio_init();

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x19, PCI_CARD_NORTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_NORTHBRIDGE_SEC, 0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x06, PCI_CARD_NORMAL,          1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,          4, 1, 2, 3);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,          3, 4, 1, 2);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,          2, 3, 4, 1);
    device_add(&i450kx_device);
    device_add(&piix_device);
    device_add_params(&pc87306_device, (void *) PCX730X_AMI);
    device_add(&intel_flash_bxt_ami_device);

    return ret;
}

int
machine_at_pc360_6598_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pc360_6598/intel.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	machine_at_ppro_gpio_init();

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x19, PCI_CARD_NORTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_NORTHBRIDGE_SEC, 0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x06, PCI_CARD_NORMAL,          1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,          4, 1, 2, 3);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,          3, 4, 1, 2);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,          2, 3, 4, 1);
    device_add(&i450kx_device);
    device_add(&piix_device);
    device_add_params(&pc87306_device, (void *) PCX730X_AMI);
    device_add(&intel_flash_bxt_ami_device);

    return ret;
}

int
machine_at_po6000_init(const machine_t *model)
{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000e0000, 131072, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x19, PCI_CARD_NORTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_NORTHBRIDGE_SEC, 0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x0C, PCI_CARD_IDE,             0, 0, 0, 0);
    pci_register_slot(0x03, PCI_CARD_NORMAL,          1, 2, 3, 4);
    pci_register_slot(0x04, PCI_CARD_NORMAL,          2, 3, 4, 1);
    pci_register_slot(0x05, PCI_CARD_NORMAL,          3, 4, 1, 2);
    pci_register_slot(0x06, PCI_CARD_NORMAL,          4, 1, 2, 3);
    device_add(&i450kx_device); /* 450GX is a superset of the 450KX */
    {
        static const ioapic_legacy_irq_routing_t p6rp4_irq_routing = {
            .irq_to_intin = IOAPIC_LEGACY_IRQ_ROUTE_ISA
        };
        /* An AMI BIOS (AMIBIOS 0106 for SMC): its last POST code before
           booting is 00h (IOAPIC_POST_TRIGGER_AMI). */
        void *ioapic = device_add_params(&ioapic_validated_up_device,
                                         (void *) (IOAPIC_TOPOLOGY_UP_APIC_DEFAULT | IOAPIC_POST_TRIGGER_AMI));

        ioapic_set_legacy_irq_routing(ioapic, &p6rp4_irq_routing);
    }
    device_add(&sio_zb_device);
    device_add(machine_get_ide_device(machine));
    device_add_params(&pc87306_device, (void *) PCX730X_PHOENIX_42);
    device_add(&sst_flash_29ee010_device);

    return ret;
}

static const device_config_t po6000_config[] = {
    // clang-format off
    {
        .name = "bios",
        .description = "BIOS Version",
        .type = CONFIG_BIOS,
        .default_string = "405F03C",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "PhoenixBIOS 4.05 - Revision 405F03C (CD-ROM Boot support)", .internal_name = "405F03C", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/po6000/405F03C.ROM", "" } },
            { .name = "PhoenixBIOS 4.05 - Revision 405F05C (No CD-ROM Boot support)", .internal_name = "405F05C", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/po6000/405F05C.ROM", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};



const device_t po6000_device = {
    .name          = "FIC PO-6000",
    .internal_name = "po6000_device",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = po6000_config
};

int
machine_at_msmt329_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/msmt329/7640e.rom",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x19, PCI_CARD_NORTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_NORTHBRIDGE_SEC, 0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_IDE,             0xFE, 0xFF, 0, 0);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,          4, 1, 2, 3);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,          1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,          1, 2, 3, 4);
	pci_register_slot(0x0D, PCI_CARD_NORMAL,          2, 3, 4, 1);
	pci_register_slot(0x0E, PCI_CARD_NORMAL,          2, 3, 4, 1);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,          3, 4, 1, 2);
	pci_register_slot(0x0F, PCI_CARD_NORMAL,          3, 4, 1, 2);
	pci_register_slot(0x0F, PCI_CARD_NORMAL,          4, 1, 2, 3);
	pci_register_slot(0x05, PCI_CARD_NORMAL,          2, 0, 0, 0);
    device_add(&i450kx_device);
    device_add(&sio_zb_device);
    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_NORMAL));
    device_add(&sst_flash_29ee010_device);

    return ret;
}

int
machine_at_m6pi_init(const machine_t *model)
{
	static const ioapic_legacy_irq_routing_t m6pi_irq_routing = {
        .irq_to_intin = IOAPIC_LEGACY_IRQ_ROUTE_SIOA
    };
    void *sio;
    void *ioapic;
    int ret;

    ret = bios_load_linear("roms/machines/m6pi/M6PI.05",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x19, PCI_CARD_NORTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_NORTHBRIDGE_SEC, 0, 0, 0, 0);
    pci_register_slot(0x03, PCI_CARD_SOUTHBRIDGE,     0, 0, 0, 0);
    pci_register_slot(0x0C, PCI_CARD_IDE,             0, 0, 0, 0);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 3, 2, 4); /* Slot 01 */
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL,      2, 1, 3, 4); /* Slot 03 */
    device_add(&i450kx_device);
     sio = device_add(&sio_a_device);
    /* The SIO.A's I/O APIC: the BIOS gives it ID 2 at FEC00000h and lists
       the ISA IRQs on it in its MP table (Award: its last POST code before
       booting is FFh). */
    ioapic = device_add_params(&ioapic_validated_up_device,
                               (void *) (IOAPIC_TOPOLOGY_UP_APIC_DEFAULT | IOAPIC_VARIANT_ESC));
    ioapic_set_legacy_irq_routing(ioapic, &m6pi_irq_routing);
    sio_a_set_ioapic(sio, ioapic);
    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_NORMAL));
    device_add(&intel_flash_bxt_device);

    return ret;
}

/* i440FX */
int
machine_at_acerv60n_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/acerv60n/V60NE5.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      2, 3, 4, 1);
    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_NORMAL));
    device_add(&sst_flash_29ee010_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 128);

    return ret;
}

int
machine_at_dual6st_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dual6st/10175.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4);
    device_add(&i440fx_device);
    device_add(&piix3_ioapic_device);
    device_add_params(&pc87306_device, (void *) PCX730X_PHOENIX_42);
    device_add(&sst_flash_29ee010_device);

    return ret;
}

int
machine_at_p65up5_cp6nd_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p65up5/ND6I0218.AWD",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    /* Socket 8 CPU-card variant reuses the P65UP5 APIC policy with i440FX. */
    machine_at_p65up5_validated_up_init(model, &i440fx_device);

    return ret;
}

int
machine_at_8600ttc_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/8600ttc/TTC0715B.ROM",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c669_device, (void *) 0);
    device_add(&intel_flash_bxt_device);

    return ret;
}

int
machine_at_deskproppro_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/deskproppro/deskproppro.ROM",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    device_add(&dp_flash_device);
    device_add(&dp_eep_device);

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0F, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x03, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x04, PCI_CARD_NORMAL,      3, 4, 1, 2);
	pci_register_slot(0x0F, PCI_CARD_VIDEO,       1, 0, 0, 0);

    device_add(&i440fx_device);
	device_add(&piix3_device);
    device_add(&port_92_device);
    device_add_params(&pc87306_device, (void *) (PCX730X_AMI));
	
	device_add(&compaq_security_device);

    return ret;
}

extern const device_t dec21152_device;

int
machine_at_profwork5000_init(const machine_t *model)
{
    int ret;
    int bus_index;

    ret = bios_load_linear("roms/machines/profwork5000/rompaq.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x08, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x06, PCI_CARD_BRIDGE,      1, 2, 3, 4);

    device_add(&i440fx_device);
    /* 82093AA I/O APIC and the processor's local APIC: the BIOS reads the
       BSP's APIC ID at FEE00020h for its MP table. */
    {
        static const ioapic_legacy_irq_routing_t irq_routing = {
            .irq_to_intin  = IOAPIC_LEGACY_IRQ_ROUTE_ISA,
            .pirq_to_intin = IOAPIC_PIRQ_ROUTE_82093AA
        };
        void *ioapic = device_add_params(&ioapic_validated_up_device,
                                         (void *) IOAPIC_TOPOLOGY_UP_APIC_DEFAULT);

        ioapic_set_legacy_irq_routing(ioapic, &irq_routing);
    }
    device_add_params(&drb_probe_device, (void *) (uintptr_t) 8);
    device_add(&cpq_osb_pw_device);
    device_add(&port_92_device);
    device_add_params(&pc87306_device, (void *) (PCX730X_AMI | PCX7306_BASE_398));
	device_add(&amd_flash_am29f002t_device);

    /* Secondary PCI bus: Ethernet (device 11) and Ultra SCSI (device 12). */
    bus_index = pci_bridge_get_bus_index(device_add(&dec21152_device));
    pci_register_bus_slot(bus_index, 0x0B, PCI_CARD_NETWORK, 1, 0, 0, 0);
    pci_register_bus_slot(bus_index, 0x0C, PCI_CARD_SCSI,    1, 0, 0, 0);

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    if ((scsi_card_current[0] == SCSI_CARD_INTERNAL) && machine_get_scsi_device(machine))
        device_add(machine_get_scsi_device(machine));

    return ret;
}

static uint8_t profwork5000_ssc_data[4] = { 0x03, 0x34, 0xff, 0xff };
static uint8_t profwork5000_ssc_pos;
static uint8_t profwork5000_gpio78 = 0xff;
static uint8_t profwork5000_gpio79 = 0xff;

static uint8_t
profwork5000_ratio_straps(void)
{
    /* BIOS table, indexed by bits 7:5: 2, 4, 3, 5, 2.5, 4.5, 3.5, 5.5 */
    static const uint8_t half_ratio[8] = { 4, 8, 6, 10, 5, 9, 7, 11 };
    int                  want         = (int) (cpu_dmulti * 2.0 + 0.5);

    for (uint8_t i = 0; i < 8; i++) {
        if (half_ratio[i] == want)
            return i << 5;
    }

    return 0xe0;
}

uint32_t
machine_at_profwork5000_gpio_handler(uint8_t write, uint32_t val)
{
    if (write) {
        uint8_t new78 = val & 0xff;
        uint8_t rise  = new78 & ~profwork5000_gpio78;

        if (rise & 0x40) {
            profwork5000_ssc_pos     = 0;
            profwork5000_ssc_data[3] = profwork5000_ratio_straps() | 0x1f;
        }
        if (rise & 0x80) {
            profwork5000_gpio79 = (profwork5000_ssc_pos < 4) ? profwork5000_ssc_data[profwork5000_ssc_pos] : 0xff;
            if (profwork5000_ssc_pos < 4)
                profwork5000_ssc_pos++;
        }
        profwork5000_gpio78 = new78;
    }

    return 0xffff0000 | (((uint32_t) profwork5000_gpio79) << 8) | profwork5000_gpio78;
}



int
machine_at_686nx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/686nx/6nx.140",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params); // Uses the AMIKEY keyboard controller
    device_add_params(&um8669f_device, (void *) 0);
    device_add(&intel_flash_bxt_device);

    return ret;
}

uint32_t
machine_at_pc365_gpio_handler(uint8_t write, uint32_t val)
{
    uint32_t ret = 0;

    if (write)
        ibm_flash_select_upper(!!(val & 0x10));

    if (!write) {
        /* Jumper fuer den Bustakt an GPIO 78h Bit 1:0 (wie beim PC 300GL): 00 = 50 MHz,
           10 = 60 MHz, 01 = 66 MHz. Das BIOS zeigt Bustakt mal Multiplikator aus diesen
           Jumpern an, es misst nicht. Fuer das PC 365 aus dem BIOS uebernommen, nicht an
           echter Hardware geprueft. */
        if (cpu_busspeed >= 63000000)
            ret |= 0x01;
        else if (cpu_busspeed >= 55000000)
            ret |= 0x02;

        /* Multiplikator an Bit 3:2: 00 = 2,5 / 01 = 3 / 10 = 2 / 11 = 1,5 (wie 300GL). */
        if (cpu_dmulti >= 2.9)
            ret |= 0x04;
        else if (cpu_dmulti >= 2.4)
            ret |= 0x00;
        else if (cpu_dmulti >= 1.9)
            ret |= 0x08;
        else
            ret |= 0x0c;
    }

    return ret;
}

int
machine_at_pc365_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pc365/BIOS.ROM", 0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    soft_reset_pci = 1;

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      4, 1, 2, 3);

    device_add(&i440fx_device);
    device_add(&piix3_device);
    {
        /* Ein-Prozessor-Verdrahtung wie bei der S2DGE (angenommen). */
        static const ioapic_legacy_irq_routing_t pc365_irq_routing = {
            .irq_to_intin  = IOAPIC_LEGACY_IRQ_ROUTE_ISA,
            .pirq_to_intin = IOAPIC_PIRQ_ROUTE_82093AA
        };
        void *ioapic = device_add_params(&ioapic_validated_up_device,
                                         (void *) IOAPIC_TOPOLOGY_UP_APIC_DEFAULT);

        ioapic_set_legacy_irq_routing(ioapic, &pc365_irq_routing);
    }
    device_add_params(&pc87307_device, (void *) (PCX730X_PHOENIX_42 | PCX7307_PC87307));
	device_add(&pc300gl_i2c_device);
    device_add(&ibm_flash_amd_device);

    return ret;
}

uint32_t
machine_ap440fx_vs440fx_gpio_handler(uint8_t write, uint32_t val)
{
    if (!write)
        return 0xff7f;

    return val; /* Writes are ignored. */
}

int
machine_at_ap440fx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_intel("roms/machines/ap440fx/1011CT1_.BIO",
                          "roms/machines/ap440fx/1011CT1_.RCV",
                          262144, 1);


    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x08, PCI_CARD_VIDEO,       3, 0, 0, 0);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      1, 3, 2, 4);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      2, 1, 3, 4);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 2, 1, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);

    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(&pc87307_device, (void *) (PCX730X_AMI | PCX7307_PC87307 | PCX7307_RTC));
    device_add(&intel_flash_bxt_ami_device);

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_bravomst6xx0_init(const machine_t *model)
{
    int ret;

    ret = bios_load_intel("roms/machines/bravomst6xx0/1004CS1Q.BIO",
                          "roms/machines/bravomst6xx0/1004CS1Q.RCV",
                           262144, 1);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(&pc87307_device, (void *) (PCX730X_AMI | PCX7307_PC87307));

    device_add(&intel_flash_bxt_ami_device);

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    return ret;
}

static const device_config_t vs440fx_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "vs440fx",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "Intel AMIBIOS - Revision 1.00.02.CS1K (NEC)",
                .internal_name = "powermate17x0_02",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vs440fx/1002cs1k.bio", "roms/machines/vs440fx/1002cs1k.bi1",
                                   "roms/machines/vs440fx/1002cs1k.bi2", "roms/machines/vs440fx/1002cs1k.bi3",
                                   "roms/machines/vs440fx/1002cs1k.rcv", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision 1.00.03.CS1K (NEC)",
                .internal_name = "powermate17x0",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vs440fx/1003cs1k.bio", "roms/machines/vs440fx/1003cs1k.bi1",
                                   "roms/machines/vs440fx/1003cs1k.bi2", "roms/machines/vs440fx/1003cs1k.bi3",
                                   "roms/machines/vs440fx/1003cs1k.rcv", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision 1.00.05.CS1Q (AST)",
                .internal_name = "bravomst6200",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vs440fx/1005CS1Q.BIO", "roms/machines/vs440fx/1005CS1Q.BI1",
                                   "roms/machines/vs440fx/1005CS1Q.BI2", "roms/machines/vs440fx/1005CS1Q.BI3",
                                   "roms/machines/vs440fx/1005CS1Q.RCV", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision 1.00.06.CS1J (Dell)",
                .internal_name = "dellvenus",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vs440fx/1006CS1J.BIO", "roms/machines/vs440fx/1006CS1J.BI1",
                                   "roms/machines/vs440fx/1006CS1J.BI2", "roms/machines/vs440fx/1006CS1J.BI3",
                                   "roms/machines/vs440fx/1006CS1J.RCV", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision 1.00.07.CS15 (Micron)",
                .internal_name = "millenniapro1",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vs440fx/1007cs15.bio", "roms/machines/vs440fx/1007cs15.bi1",
                                   "roms/machines/vs440fx/1007cs15.bi2", "roms/machines/vs440fx/1007cs15.bi3",
                                   "roms/machines/vs440fx/1007cs15.rcv", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision 1.00.11.CS1T (Gateway 2000)",
                .internal_name = "gw2kvenus",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vs440fx/1011CS1T.BIO", "roms/machines/vs440fx/1011CS1T.BI1",
                                   "roms/machines/vs440fx/1011CS1T.BI2", "roms/machines/vs440fx/1011CS1T.BI3",
                                   "roms/machines/vs440fx/1011CS1T.RCV", "" }
            },
            {
                .name          = "Intel AMIBIOS - Revision 1.00.18.CS1",
                .internal_name = "vs440fx",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vs440fx/1018CS1_.BIO", "roms/machines/vs440fx/1018CS1_.BI1",
                                   "roms/machines/vs440fx/1018CS1_.BI2", "roms/machines/vs440fx/1018CS1_.BI3",
                                   "roms/machines/vs440fx/1018CS1_.RCV", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t vs440fx_device = {
    .name          = "Intel VS440FX",
    .internal_name = "vs440fx",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = vs440fx_config
};

int
machine_at_vs440fx_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn[2];

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    for (uint8_t i = 0; i < 2; i++)
        fn[i] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), i * 4);
    ret = bios_load_intel(fn[0], fn[1], 262144, 1);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);

    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(&pc87307_device, (void *) (PCX730X_AMI | PCX7307_PC87307 | PCX7307_RTC));

    device_add(&intel_flash_bxt_ami_device);

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    return ret;
}

int
machine_at_w6li_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/w6li/W6LNSNH3.ROM",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3);
	pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2);
	pci_register_slot(0x11, PCI_CARD_NORMAL,      2, 3, 4, 1);
	pci_register_slot(0x12, PCI_CARD_NORMAL,      1, 2, 3, 4);
    device_add(&i440fx_device);
    device_add(&piix3_ioapic_device);
	device_add(&ioapic_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_NORMAL));
    device_add(&intel_flash_bxt_device);

    return ret;
}

int
machine_at_d970_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d970/BIOS.ROM",
                           0x00080000, 524288, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x04, PCI_CARD_BRIDGE,      0, 0, 0, 0);
    pci_register_slot(0x0B, PCI_CARD_VIDEO,       1, 2, 3, 4);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      4, 1, 2, 3);

    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(&fdc37c669_device, (void *) (FDC37C6XX_IDE_PRI | FDC37C6XX_IRQ_PLUS2));
    device_add(&d970_fdc_device);
    device_add(&amd_flash_29f040_device);
    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add(&d970_asic_device);

    return ret;
}

int
machine_at_d983_init(const machine_t *model)
{
    int ret;
 
    ret = bios_load_linear("roms/machines/d983/omf.bin",
                           0x000c0000, 262144, 0);
 
    if (bios_only || !ret)
        return ret;
 
    machine_at_common_init(model);
 
    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_BRIDGE,      0, 0, 0, 0);
    pci_register_slot(0x03, PCI_CARD_VIDEO,       4, 0, 0, 0);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      3, 2, 4, 1);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 1, 3, 4);
	pci_register_slot(0x13, PCI_CARD_NORMAL,      1, 3, 2, 4);
 
    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_NORMAL));
    device_add(&amd_flash_29f002nbt_device);
    device_add(&d983_asic_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));
 
    return ret;
}


int
machine_at_d1000_init(const machine_t *model)
{
    int ret;

    ret = bios_load_intel("roms/machines/d1000/1005DI0F.BIO",
                          "roms/machines/d1000/1005DI0F.RCV",
                          262144, 1);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x06, PCI_CARD_NORMAL,      3, 0, 0, 0); /* Slot 88 */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0); /* Slot 85 */
	pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 0, 0, 0); /* Slot 87 */
	pci_register_slot(0x0B, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x11, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x13, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 04 */

    device_add(&i440fx_device);
    device_add(&piix3_ioapic_device);
    device_add_params(&pc87307_device, (void *) (PCX730X_AMI | PCX7307_PC87307));
	device_add(&ioapic_device);
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(&cs4236b_onboard_device);

    device_add(&intel_flash_bxt_ami_device);

    return ret;
}

int
machine_at_lgibmx61_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/lgibmx61/bios.rom",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3);
    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&w83877_device, (void *) (W83877F | W83877_250));
    device_add(&sst_flash_29ee010_device);

    return ret;
}

int
machine_at_m6mi_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/m6mi/M6MI05.ROM",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3);
    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_NORMAL));
    device_add(&intel_flash_bxt_device);

    return ret;
}

int
machine_at_mb600n_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/mb600n/60915cs.rom",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      4, 1, 2, 3);
    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c669_device, (void *) 0);
    device_add(&intel_flash_bxt_device);

    return ret;
}

static const device_config_t zida6dxp_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "6dxp",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.02",
                .internal_name = "6dxp102",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/6dxp/6dxp102e.bin", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.1",
                .internal_name = "6dxp",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/6dxp/6DXP_11.BIN", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t zida6dxp_device = {
    .name          = "Zida 6DXP",
    .internal_name = "6dxp",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = zida6dxp_config
};

int
machine_at_6dxp_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000e0000, 131072, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      4, 1, 2, 3);

    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&um8669f_device, (void *) 0);
    device_add(&intel_flash_bxt_device); /* guess */

    return ret;
}
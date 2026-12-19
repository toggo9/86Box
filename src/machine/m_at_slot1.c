/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Implementation of Slot 1 machines.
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
#include <86box/device.h>
#include <86box/pci.h>
#include <86box/chipset.h>
#include <86box/ioapic_routes.h>
#include <86box/timer.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/fdc_ext.h>
#include <86box/hdc.h>
#include <86box/hdc_ide.h>
#include <86box/keyboard.h>
#include <86box/flash.h>
#include <86box/sio.h>
#include <86box/hwm.h>
#include <86box/spd.h>
#include <86box/video.h>
#include <86box/thread.h>
#include <86box/timer.h>
#include <86box/nvr.h>
#include <86box/network.h>
#include "cpu.h"
#include <86box/machine.h>
#include <86box/thread.h>
#include <86box/network.h>
#include <86box/sound.h>
#include <86box/clock.h>
#include <86box/snd_ac97.h>
#include <86box/scsi.h>
#include <86box/scsi_aic7890.h>
#include <86box/i2c.h>
#include <86box/nvr.h>
#include <86box/acpi.h>
#include <86box/hp_vlboard.h>


/* ALi ALADDiN-PRO II */
int
machine_at_m729_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/m729/M729NEW.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE, 1, 2, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_SOUTHBRIDGE_IDE, 1, 2, 3, 4);
    pci_register_slot(0x03, PCI_CARD_SOUTHBRIDGE_PMU, 1, 2, 3, 4);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE_USB, 1, 2, 3, 4);
    pci_register_slot(0x14, PCI_CARD_NORMAL, 1, 2, 3, 4);
    pci_register_slot(0x12, PCI_CARD_NORMAL, 2, 3, 4, 1);
    pci_register_slot(0x10, PCI_CARD_NORMAL, 3, 4, 1, 2);
    device_add(&ali1621_device);
    device_add(&ali1543c_device); /* +0 */
    device_add(&winbond_flash_w29c010_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 512);

    return ret;
}

/* i440FX */
static const device_config_t acerv62x_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "acerv62x",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "Acer BIOS V2.1 - Release 1.0 C0",
                .internal_name = "acerv62x_c0",
                .bios_type     = BIOS_NORMAL, 
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/acerv62x/v62xc0.bin", "" }
            },
            {
                .name          = "Acer BIOS V2.1 - Release 1.0 C0 S1",
                .internal_name = "acerv62x",
                .bios_type     = BIOS_NORMAL, 
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/acerv62x/v62xc0s1.bin", "" }
            },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t acerv62x_device = {
    .name          = "Acer V62X",
    .internal_name = "acerv62x",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = acerv62x_config
};

int
machine_at_acerv62x_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 5, 0, 0, 4);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      2, 3, 4, 1);

    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_APM));
    device_add_params(&sst_flash_29ee020_device, (void *) SST_FORCE_128);

    /* Without this, the BIOS does not output anything with PCI video cards */
    spd_register(SPD_TYPE_EDO, 0x7, 256);

    return ret;
}

static const device_config_t p6kdi_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "p6kdi",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AMIBIOS 6 (071595) - Revision 1.0Y",
                .internal_name = "p6kdi10y",
                .bios_type     = BIOS_NORMAL, 
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p6kdi/p6kdi10y.rom", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision 2.0Y",
                .internal_name = "p6kdi20y",
                .bios_type     = BIOS_NORMAL, 
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p6kdi/p6kdi20y.rom", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision 3.0",
                .internal_name = "p6kdi",
                .bios_type     = BIOS_NORMAL, 
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p6kdi/P6KDI_~2.BIN", "" }
            },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t p6kdi_device = {
    .name          = "AIR P6KDI",
    .internal_name = "p6kdi",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = p6kdi_config
};

int
machine_at_p6kdi_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    pci_register_slot(0x08, PCI_CARD_SCSI,        4, 0, 0, 0); /* assumed */
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);

    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX2 | FDC37C93X_NORMAL));
    device_add(&winbond_flash_w29c020_device);

    return ret;
}

int
machine_at_p65up5_cpknd_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p65up5/NDKN0218.AWD",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_p65up5_common_init(model, &i440fx_device);

    return ret;
}

int
machine_at_kn97_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/kn97/0116I.001",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      4, 1, 2, 3);
    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&w83877_device, (void *) (W83877F | W83877_3F0));
    device_add(&intel_flash_bxt_device);
    device_add(&lm78_device); /* fans: Chassis, CPU, Power; temperature: MB */
    for (uint8_t i = 0; i < 3; i++)
        hwm_values.fans[i] *= 2; /* BIOS reports fans with the wrong divisor for some reason */

    return ret;
}

int
machine_at_fickn6000_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/fickn6000/626ha14.rom",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);

    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&w83877_device, (void *) (W83877F | W83877_250));
    /* From the very blurry TRW picture, it looks like an SST flash chip.
       And indeed, the Micro House schema lists a jumper that selects between
       Intel and SST flash, which specifically mentions the 29EE010 */
    device_add(&sst_flash_29ee010_device);

    return ret;
}

int
machine_at_dualfortress_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dualfortress/FORTM03.ROM",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4);

    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_NORMAL));
    device_add(&intel_flash_bxt_device);
    device_add(&lm78_device); /* no reporting in BIOS */

    return ret;
}

int
machine_at_dfort_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dfort/FORTM03.ROM",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x11, PCI_CARD_NORMAL,      4, 1, 2, 3);
	pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
	pci_register_slot(0x13, PCI_CARD_NORMAL,      2, 3, 4, 1);
	pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4);
    device_add(&i440fx_device);
    device_add(&piix3_ioapic_device);
    device_add(&integrated_cpu_lapic_device);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_NORMAL));
    device_add(&intel_flash_bxt_device);
	device_add(&lm78_device);
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    return ret;
}

extern int  piix_smi_hold_quirk;
extern void pc87307_set_gpio_hi(void *priv, uint8_t mask);

int
machine_at_pc300xl_init(const machine_t *model)
{
    int   ret;
	void *sio;

    ret = bios_load_intel("roms/machines/pc300xl/1017DU0M.BIO",
                          "roms/machines/pc300xl/1017DU0M.RCV",
                          262144, 1);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      1, 3, 2, 4);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      2, 1, 3, 4);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 2, 1, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      4, 3, 2, 1);

    device_add(&i440fx_device);
    device_add(&piix3_device);
    piix_smi_hold_quirk = 1;
    sio = device_add_params(&pc87307_device, (void *) (PCX730X_AMI | PCX7307_PC87307));
    pc87307_set_gpio_hi(sio, 0x20); /* GPIO 5 wird von der Platine auf 1 gehalten */
    device_add(&intel_flash_bxt_ami_device);

    return ret;
}

int
machine_at_ms6109_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ms6109/W609MS10.BIN",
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
machine_at_d992_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d992/BIOS.ROM",
                           0x00080000, 524288, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
	pci_register_slot(0x02, PCI_CARD_SCSI,        0, 0, 0, 0);
    pci_register_slot(0x04, PCI_CARD_BRIDGE,      0, 0, 0, 0);
    pci_register_slot(0x03, PCI_CARD_VIDEO,       0, 0, 0, 0);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3);

    device_add(&i440fx_device);
    device_add(&piix3_device);
    device_add_params(&fdc37c669_device, (void *) (FDC37C6XX_IRQ_PLUS2));
    device_add(&d963_fdc_device);
    device_add(&amd_flash_29f040_device);
    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	static const ioapic_legacy_irq_routing_t irq_routing = {
            .irq_to_intin  = IOAPIC_LEGACY_IRQ_ROUTE_ISA,
            .pirq_to_intin = IOAPIC_PIRQ_ROUTE_82093AA
        };
        void *ioapic = device_add_params(&ioapic_validated_up_device,
                                         (void *) IOAPIC_TOPOLOGY_UP_APIC_DEFAULT);

        ioapic_set_legacy_irq_routing(ioapic, &irq_routing);

    device_add(&d963_asic_device);

    return ret;
}

int
machine_at_tahoeii_init(const machine_t *model)

{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), 0);
    ret = bios_load_linear(fn, 0x000e0000, 131072, 0);
    device_context_restore();
	
	machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x0A, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 01 */
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 02 */
	pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 03 */
	pci_register_slot(0x0E, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 04 */
    device_add(&i440fx_device);
    device_add(&piix3_ioapic_device);
	device_add(&ioapic_device);
    device_add_params(&fdc37c669_device, (void *) FDC37C6XX_370);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add(ics9xxx_get(ICS9150_08));
    device_add(&sst_flash_29ee010_device);
	device_add(&ioapic_device);

    return ret;
}

static const device_config_t tahoeii_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "tahoe_award",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "AwardBIOS v4.51PG Version Beta (04/22/1997)", .internal_name = "tahoe_award", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/tahoeii/P2AWDP01.BIN", "" } },
            { .name = "AMIBIOS Version 1.00", .internal_name = "ami_100", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/tahoeii/2tynet02.rom", "" } },
            { .name = "AMIBIOS Version 1.04", .internal_name = "ami_104", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/tahoeii/P2AMDP10.rom", "" } },
			{ .name = "AMIBIOS Version 2.00", .internal_name = "ami_200", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/tahoeii/P2AMDP20.rom", "" } },
			{ .name = "AMIBIOS Version 2.02", .internal_name = "ami_202", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/tahoeii/TAHOD202.002", "" } },	
			{ .name = "AMIBIOS Version 2.08", .internal_name = "ami_208", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/tahoeii/p2amdp28.rom", "" } },
            
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};



const device_t tahoeii_device = {
    .name          = "Tyan S1682D (Tahoe II)",
    .internal_name = "tahoeii",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = tahoeii_config
};

/* i440LX */
int
machine_at_sbc775_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/sbc775/775v110-66ce6f0e7ad1e689716485.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

/* i440LX */
static const device_config_t lx6_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "lx6",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v4.51PG - Revision LY",
                .internal_name = "lx6",
                .bios_type     = BIOS_NORMAL, 
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/lx6/LX6C_LY.bin", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision PZ (Beta)",
                .internal_name = "lx6_pz",
                .bios_type     = BIOS_NORMAL, 
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/lx6/LX6C_PZ.B00", "" }
            },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t lx6_device = {
    .name          = "ABIT AB-LX6",
    .internal_name = "lx6",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = lx6_config
};

int
machine_at_lx6_init(const machine_t *model)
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
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440lx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_29ee010_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);

    return ret;
}

static const device_config_t bravomst6233_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "bravomst6233",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision 07C",
                .internal_name = "bravomst6233_07c",
                .bios_type     = BIOS_NORMAL, 
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/bravomst6233/ast440lx.bin", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision 11C",
                .internal_name = "bravomst6233_11c",
                .bios_type     = BIOS_NORMAL, 
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/bravomst6233/NORTONTR.11C", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision 13C",
                .internal_name = "bravomst6233_13c",
                .bios_type     = BIOS_NORMAL, 
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/bravomst6233/NORTONTR.13C", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision 15C",
                .internal_name = "bravomst6233",
                .bios_type     = BIOS_NORMAL, 
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/bravomst6233/NORTONTR.BIN", "" }
            },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t bravomst6233_device = {
    .name          = "AST Bravo MS-T 6233",
    .internal_name = "bravomst6233",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = bravomst6233_config
};

int
machine_at_bravomst6233_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_VIDEO,       3, 0, 0, 0);
    pci_register_slot(0x03, PCI_CARD_NETWORK,     4, 0, 0, 0);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&pc87307_device, (void *) (PCX730X_15C | PCX730X_PHOENIX_42 | PCX7307_PC87307));
    device_add(&intel_flash_bxt_device);
    device_add(&lm78_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    return ret;
}

int
machine_at_amiatlantis_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/amiatlantis/S773P.ROM",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_29ee020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
	device_add(&lm78_device);
	device_add(&w83781d_device);
    hwm_values.voltages[1]     = 1500; /* IN1 (unknown purpose, assumed Vtt) */
    hwm_values.fans[1]         = 3500;    /* unused */
    hwm_values.fans[3]         = 3300;    /* unused */
    hwm_values.temperatures[0] -= 1;  /* unused */
	hwm_values.temperatures[1] -= 2;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */
	hwm_values.temperatures[3] -= 4;  /* unused */
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_andover_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/andover/GW2KBOOT.ROM",
                           0x00080000, 524288, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    pci_register_slot(0x10, PCI_CARD_SOUND,       2, 0, 0, 0);
	pci_register_slot(0x11, PCI_CARD_NORMAL,      1, 2, 3, 4);
	pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 3, 4, 1);
	pci_register_slot(0x13, PCI_CARD_NORMAL,      3, 4, 1, 2);
	pci_register_slot(0x14, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 0, 0, 0);
    device_add(&i440lx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX2));
    device_add(&sst_flash_49lf004_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    return ret;
}

int
machine_at_deskpro4000lx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/deskpro4000lx/rompaq.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   3, 4, 0, 0);
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      2, 0, 0, 0);
	pci_register_slot(0x10, PCI_CARD_NETWORK,     1, 0, 0, 0);
	pci_register_slot(0x12, PCI_CARD_NORMAL,      1, 2, 3, 4);
	pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);

    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&pc87307_device, (void *) (PCX730X_15C | PCX730X_AMI | PCX7307_PC87307 | PCX7307_RTC | PCX730X_NO_SOC));
    device_add(&amd_flash_am29f002t_device);
    device_add(&compaq_security_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 128);
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));
	
	if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    return ret;
}

int
machine_at_pres4834_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pres4834/WARR6X10.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_VIDEO,       1, 0, 0, 0); /* Onboard */
	pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 1, 0, 0, 4); /* Onboard */
	pci_register_slot(0x03, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x04, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 02 */
	pci_register_slot(0x05, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 03 */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&fdc37c67x_fix_device, (void *) (FDC37XXX2 | FDC37XXXX_370));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 128);
	
	video_reset(gfxcard[0]);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	

    return ret;
}

/*
   DEC PC 3500 "Micro controller" am SMBus (7-Bit-Adresse 0x20).
   Das BIOS schreibt/liest dort Register (Selbsttest mit 0x30, danach
   Grenzwerte 0x08..0x21). Hier reicht ein einfacher Registerspeicher:
   Was das BIOS schreibt, liefert er beim Lesen zurueck.
*/
static uint8_t dec3500_mc_regs[256];
static uint8_t dec3500_mc_ptr;
static uint8_t dec3500_mc_state;

static uint8_t
dec3500_mc_start(void *bus, uint8_t addr, uint8_t read, void *priv)
{
    (void) bus;
    (void) addr;
    (void) read;
    (void) priv;
    dec3500_mc_state = 0;
    return 1;
}

static uint8_t
dec3500_mc_read(void *bus, uint8_t addr, void *priv)
{
    (void) bus;
    (void) addr;
    (void) priv;
    return dec3500_mc_regs[dec3500_mc_ptr];
}

static uint8_t
dec3500_mc_write(void *bus, uint8_t addr, uint8_t data, void *priv)
{
    (void) bus;
    (void) addr;
    (void) priv;
    if (dec3500_mc_state == 0) {
        dec3500_mc_ptr   = data;
        dec3500_mc_state = 1;
    } else
        dec3500_mc_regs[dec3500_mc_ptr] = data;
    return 1;
}

int
machine_at_pc3500_init(const machine_t *model)
{
    int ret;

    /* Die 256-KB-Datei ist gegenueber der Adresskarte halbiert vertauscht:
       die ersten 128 KB (normales BIOS, Reset-Vektor bei 1FFF0h) gehoeren
       nach E0000h bzw. FFFE0000h, die zweiten 128 KB darunter. */
    ret = bios_load_linear("roms/machines/pc3500/BIOS.ROM",
                           0x000c0000, 262144, 0);
    if (ret) {
        bios_load_aux_linear("roms/machines/pc3500/BIOS.ROM",
                             0x000e0000, 131072, 0);
        bios_load_aux_linear("roms/machines/pc3500/BIOS.ROM",
                             0x000c0000, 131072, 131072);
    }

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 4, 4, 4, 4); /* PIIX4 */
    pci_register_slot(0x0B, PCI_CARD_VIDEO,       1, 2, 3, 4);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 3, 4, 1);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add(&i440lx_device);
    device_add(&piix4_device);
	memset(dec3500_mc_regs, 0x00, sizeof(dec3500_mc_regs));
    i2c_sethandler(i2c_smbus, 0x20, 1, dec3500_mc_start, dec3500_mc_read, dec3500_mc_write, NULL, NULL);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_APM));
    device_add(&intel_flash_venturisfx2_device);

    return ret;
}

int
machine_at_optiplexgxa_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/optiplexgxa/DELL.ROM",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x11, PCI_CARD_NETWORK,     4, 0, 0, 0);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 2, 1);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 1, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_BRIDGE,      0, 0, 0, 0);

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    device_add(&i440lx_device);
    device_add(&piix4_device);
    machine_at_optiplex_21152_init();
    device_add_params(&pc87307_device, (void *) (PCX730X_PHOENIX_42 | PCX7307_PC87307));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    /* The on-board video; its BIOS is in the system BIOS. */
    if ((gfxcard[0] == VID_INTERNAL) && machine_get_vid_device(machine))
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_vl601sni_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/vl601sni/627ic14.rom",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4);
	pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1);
	pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
	pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440lx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_29ee010_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);

    return ret;
}

uint32_t
machine_at_vectravl6s7_gpio_handler(uint8_t write, uint32_t val)
{
    (void) write;
    (void) val;
 
    /* Die GPIO-Pins des PC87317 sind Eingaenge der Platine. Das BIOS liest u.a.
       Port E4h Bit 0 und erwartet 1 (sonst Ausschalt-/Warteschleife). Alle Pins = 1. */
    return 0xffffffff;
}


int
machine_at_vectravl6s7_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/vectravl6s7/HI0108US.FUL",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x04, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x06, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x07, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      4, 1, 2, 3);

    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&pc87317_device, (void *) (PCX730X_PHOENIX_42 | PCX7317_PC87317));
    device_add(&intel_flash_bxt_device);
    device_add(&hp_vlboard_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
	
	acpi_t *acpi = (acpi_t *) device_get_priv(&acpi_intel_device);
    if (acpi != NULL)
        acpi->suspend_types[0] = SUS_RESTART;


    return ret;
}

static const device_config_t al440lx_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "al440lx",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P04-0014",
                .internal_name = "al440lx_p04",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/al440lx/P04-0014.BIO", "roms/machines/al440lx/P04-0014.BI1",
                                   "roms/machines/al440lx/P04-0014.BI2", "roms/machines/al440lx/P04-0014.BI3",
                                   "roms/machines/al440lx/P04-0014.RCV", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P07-0009 (Packard Bell PB80x)",
                .internal_name = "pb800",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/al440lx/ALP0711A.BIO", "roms/machines/al440lx/ALP0711A.BI1",
                                   "roms/machines/al440lx/ALP0711A.BI2", "roms/machines/al440lx/ALP0711A.BI3",
                                   "roms/machines/al440lx/ALP0711A.RCV", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P07-0016 (Sony Vaio PCV-2xx)",
                .internal_name = "pcv2xx",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/al440lx/P07-0016.BIO", "roms/machines/al440lx/P07-0016.BI1",
                                   "roms/machines/al440lx/P07-0016.BI2", "roms/machines/al440lx/P07-0016.BI3",
                                   "roms/machines/al440lx/P07-0024.RCV", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P07-0024 (HP Pavilion 8190US)",
                .internal_name = "pavilion8190us",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/al440lx/P07-0024.BIO", "roms/machines/al440lx/P07-0024.BI1",
                                   "roms/machines/al440lx/P07-0024.BI2", "roms/machines/al440lx/P07-0024.BI3",
                                   "roms/machines/al440lx/P07-0024.RCV", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P11-0019 (Micron ClientPro 766XI)",
                .internal_name = "clpro766xi",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/al440lx/P11-0019.BIO", "roms/machines/al440lx/P11-0019.BI1",
                                   "roms/machines/al440lx/P11-0019.BI2", "roms/machines/al440lx/P11-0019.BI3",
                                   "roms/machines/al440lx/P11-0019.RCV", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P14-0031",
                .internal_name = "al440lx",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/al440lx/P14-0031.BIO", "roms/machines/al440lx/P14-0031.BI1",
                                   "roms/machines/al440lx/P14-0031.BI2", "roms/machines/al440lx/P14-0031.BI3",
                                   "roms/machines/al440lx/P14-0031.RCV", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P18-0023 (Gateway Astoria)",
                .internal_name = "gwastoria",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 5,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/al440lx/P18-0023.BIO", "roms/machines/al440lx/P18-0023.BI1",
                                   "roms/machines/al440lx/P18-0023.BI2", "roms/machines/al440lx/P18-0023.BI3",
                                   "roms/machines/al440lx/P18-0023.RCV", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t al440lx_device = {
    .name          = "Intel AL440LX",
    .internal_name = "al440lx",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = al440lx_config
};

int
machine_at_al440lx_init(const machine_t *model)
{
    int         ret = 0;
    const char* fn[2];

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    for (int i = 0; i < 2; i++)
        fn[i] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), i * 4);
    ret = bios_load_intel(fn[0], fn[1], 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440lx_device);;
    device_add(&piix4_device);
    device_add_params(&pc87307_device, (void *) (PCX730X_AMI | PCX7307_PC97307));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&lm78_al440lx_device); /* Probably NOT the correct HWM, but it works! */

    if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    return ret;
}

int
machine_at_spitfire_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/spitfire/SPIHM.02",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x08, PCI_CARD_VIDEO,       1, 2, 0, 0);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440lx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_NORMAL | FDC37C93X_NO_NVR));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&lm78_device); /* no reporting in BIOS */

    return ret;
}

static const device_config_t ms6117_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "ms6117a",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AMIBIOS 6 (071595) - Revision 2.0",
                .internal_name = "ms6117a",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/ms6117/A617MS20.ROM", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision 1.10j (Japanese)",
                .internal_name = "ms6117aj",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/ms6117/A617J110.ROM", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision 3.11sc (Simplified Chinese)",
                .internal_name = "ms6117asc",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/ms6117/A617C311.ROM", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision 4.10tc (Traditional Chinese)",
                .internal_name = "ms6117atc",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/ms6117/A617C410.ROM", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 3.2",
                .internal_name = "ms6117w",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6117/W617MS32.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 3.2 [Patched for larger drives]",
                .internal_name = "ms6117wp",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6117/611732x_patched.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.4 (Fujitsu-Siemens OEM)",
                .internal_name = "ms6117wfs",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/ms6117/AWARD 1.04 .BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.02 (LG IBM Multinet x7E)",
                .internal_name = "ms6117wlg",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6117/BIOS.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.5 (Viglen Vig67M)",
                .internal_name = "ms6117wvi",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/ms6117/w617v115.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    {
        .name           = "enable_hwm",
        .description    = "Hardware Monitor",
        .type           = CONFIG_BINARY,
        .default_string = NULL,
        .default_int    = 1,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = { { 0 } }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t ms6117_device = {
    .name          = "MSI MS-6117",
    .internal_name = "ms6117",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = ms6117_config
};

int
machine_at_ms6117_init(const machine_t *model)
{
    int         ret = 0;
    uint8_t     enable_hwm;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    int size = device_get_bios_file_size(machine_get_device(machine), device_get_config_bios("bios"));
    ret = bios_load_linear(fn, 0x00100000 - size, size, 0);
    enable_hwm = machine_get_config_int("enable_hwm");
    device_context_restore();

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440lx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add((size > 131072) ? &winbond_flash_w29c020_device /* assumed */ : &winbond_flash_w29c011a_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);

    /* User manual mentions an optional LM78 hardware monitor. Although, with lm78_device, no CPU temperature
       gets shown; regardless of which values are given to the temperature sensors. Unfortunately, I am unable
       to find any pics of this board that has the hardware monitor populated, so it's probably the best to
       assume they meant LM78-compatible and give it a W83781D, as that shows all sensors properly.
       
       That being said, even with the W83781D, the hardware monitor is only shown in the AMIBIOS versions.
       It is not shown in any of the setup menus in AwardBIOS, possibly indicating MSI only included this
       feature on so few boards that they didn't bother supporting it on all BIOS versions. */
    if (enable_hwm) {
        device_add(&w83781d_device); /* fans: Chassis, Power, CPU; temperatures: System, CPU, unused */
        hwm_values.voltages[1] = 1500; /* VTT */
    }

    return ret;
}

int
machine_at_tigercat_init(const machine_t *model)

{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();
	
	machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 04 */
	pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x11, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x12, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX2 | FDC37XXXX_370));
    device_add(&intel_flash_bxt_device);
	spd_register(SPD_TYPE_SDRAM, 0xF, 256);
	device_add(&lm78_device);
    hwm_values.voltages[1]     = 1500; /* IN1 (unknown purpose, assumed Vtt) */
    hwm_values.fans[1]         = 3500;    /* unused */
    hwm_values.fans[2]         = 3300;    /* unused */
    hwm_values.temperatures[1] += 4; /* CPU offset */

    return ret;
}

static const device_config_t tigercat_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "tigercat_oct97",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "Version 4.0 rel. 6.0 Rev. NS02 (10/29/1997)", .internal_name = "tigercat_oct97", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/tigercat/tigercat_oct97.rom", "" } },
            { .name = "Version 4.0 rel 6.0 Rev. NS03 (01/23/1998)", .internal_name = "tigercat_jan98", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/tigercat/tigercat_jan98.rom", "" } },
            
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};



const device_t tigercat_device = {
    .name          = "Micronics Tigercat",
    .internal_name = "tigercat",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = tigercat_config
};

int
machine_at_titanii_init(const machine_t *model)
{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1 | FLAG_NO_BRIDGES);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x03, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
    pci_register_slot(0x05, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 02 */
    pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX2));
    device_add(&amd_flash_29f020a_device);
    spd_register(SPD_TYPE_SDRAM, 0x3, 256);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    return ret;
}

static const device_config_t titanii_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "titanii_dec97",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "B015Q00B (12/15/1997)", .internal_name = "titanii_dec97", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/titanii/compaq46xx.BIN", "" } },
            { .name = "B015Q00E (03/24/1998)", .internal_name = "titanii_mar98", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/titanii/B015Q00E.ROM", "" } },
            
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};



const device_t titanii_device = {
    .name          = "Compaq Presario 46xx",
    .internal_name = "titanii",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = titanii_config
};

int
machine_at_pres486x_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pres486x/rompaq.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 1, 0, 0, 4);
    pci_register_slot(0x03, PCI_CARD_NORMAL,      1, 2, 3, 4);
	pci_register_slot(0x04, PCI_CARD_NORMAL,      3, 4, 1, 2);
	pci_register_slot(0x05, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&fdc37c67x_fix_device, (void *) (FDC37XXX2 | FDC37XXXX_370));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x3, 128);
	
	video_reset(gfxcard[0]);
	
	if (fdc_current[0] == FDC_INTERNAL) {
        fdd_set_turbo(&drives[0], 1);
        fdd_set_turbo(&drives[1], 1);
    }
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));


    return ret;
}

int
machine_at_ms6111_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ms6111/A611MS11.ROM",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      1, 2, 3, 4);
	pci_register_slot(0x0F, PCI_CARD_NORMAL,      2, 3, 4, 1);
	pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2);
	pci_register_slot(0x12, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&winbond_flash_w29c010_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
	device_add(&lm78_device);
    hwm_values.voltages[1]     = 1500; /* IN1 (unknown purpose, assumed Vtt) */
    hwm_values.fans[1]         = 3500;    /* unused */
    hwm_values.fans[2]         = 3300;    /* unused */
    hwm_values.temperatures[1] += 4; /* CPU offset */

    return ret;
}

int
machine_at_ergoprox364_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ergoprox364/b62_g.ldb",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2);
	pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 3, 4, 1);
	pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 3);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX2));
    device_add(&micron_flash_t_device);
    spd_register(SPD_TYPE_SDRAM, 0x3, 256);

    return ret;
}

int
machine_at_ma30d_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ma30d/BIOS.ROM",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0A, PCI_CARD_SOUND,       2, 3, 4, 1); /* Sound - The NIC is an add-on card! */
    pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   3, 0, 0, 0);

    device_add(&i440lx_device);
    device_add(&piix4e_device);
    device_add(&nec_mate_unk_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX2 | FDC37XXXX_370));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    return ret;
}

/* i440EX */
static const device_config_t acerv65ma_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "acerv65ma",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "Acer BIOS V3.2 - Release 1.0 A4",
                .internal_name = "acerv65ma_r01",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/acerv65ma/acer01a4.bin", "" }
            },
            {
                .name          = "Acer BIOS V3.2 - Release 3.0 A0",
                .internal_name = "acerv65ma",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/acerv65ma/65m3a0s0.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t acerv65ma_device = {
    .name          = "Acer V65MA",
    .internal_name = "acerv65ma",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = acerv65ma_config
};

int
machine_at_acerv65ma_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440ex_device);
    device_add(&piix4e_device);
    device_add(&w83781d_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX7));
    device_add_params(&winbond_flash_w29c020_device, (void *) SST_FORCE_128);
    spd_register(SPD_TYPE_SDRAM, 0x3, 128);

    if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    if ((gfxcard[0] == VID_INTERNAL) && machine_get_vid_device(machine))
        device_add(machine_get_vid_device(machine));

    return ret;
}

static const device_config_t in440ex_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "in440ex",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.00",
                .internal_name = "in440ex_100",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/in440ex/655100.bin", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.00 (Toshiba Equium 3000M)",
                .internal_name = "equium3000m_100",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/in440ex/659100.bin", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.01 (Toshiba Equium 3000M)",
                .internal_name = "equium3000m",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/in440ex/659101.bin", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.02 (Gobi Internet PC)",
                .internal_name = "gobipc",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/in440ex/GOBI.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.03",
                .internal_name = "in440ex",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/in440ex/654103.bin", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 (Sony Vaio PCV-E2xx)",
                .internal_name = "pcve2xx",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/in440ex/B018TV0K.ROM", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t in440ex_device = {
    .name          = "BCM IN440EX",
    .internal_name = "in440ex",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = in440ex_config
};

int
machine_at_in440ex_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    int is_sony = !strcmp(device_get_config_bios("bios"), "pcve2xx");
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_VIDEO,       3, 4, 1, 2);
    pci_register_slot(0x11, PCI_CARD_SOUND,       2, 3, 4, 1);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      1, 2, 3, 4);

    device_add(&i440ex_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));

    /* The Sony variant seems to use a different flash chip as it cannot save ESCD with the 29F020A */
    if (is_sony)
        device_add(&sst_flash_29ee020_device); /* guess */
    else
        device_add(&amd_flash_29f020a_device);

    if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    spd_register(SPD_TYPE_SDRAM, 0x3, 256);

    /* The on-board video; its BIOS is in the system BIOS. */
    if ((gfxcard[0] == VID_INTERNAL) && machine_get_vid_device(machine))
        device_add(machine_get_vid_device(machine));

    return ret;
}

static const device_config_t in440exd_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "in440exd",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.00",
                .internal_name = "in440exd_100",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/in440exd/852100.bin", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.01 (CompUSA PC American Pro)",
                .internal_name = "americanpro",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/in440exd/208529850103377_A03_Award_PCI_PNP_686_138086729_U22_Winbond_W29020P-90.bin", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.02",
                .internal_name = "in440exd",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/in440exd/852102.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t in440exd_device = {
    .name          = "BCM IN440EX-D",
    .internal_name = "in440exd",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = in440exd_config
};

int
machine_at_in440exd_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_VIDEO,       3, 4, 1, 2);
    pci_register_slot(0x11, PCI_CARD_SOUND,       2, 3, 4, 1);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      1, 2, 3, 4);

    device_add(&i440ex_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&amd_flash_29f020a_device);

    spd_register(SPD_TYPE_SDRAM, 0x3, 256);

    if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    /* The on-board video; its BIOS is in the system BIOS. */
    if ((gfxcard[0] == VID_INTERNAL) && machine_get_vid_device(machine))
        device_add(machine_get_vid_device(machine));

    return ret;
}

static const device_config_t optiplexe1_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "optiplexe1",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision A03",
                .internal_name = "optiplexe1_a03",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/optiplexe1/A03.ROM", "" }
            },
            {
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision A04",
                .internal_name = "optiplexe1",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/optiplexe1/DELL.ROM", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t optiplexe1_device = {
    .name          = "Dell OptiPlex E1",
    .internal_name = "optiplexe1",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = optiplexe1_config
};

/*
 * Das IBM-Update-Abbild (IMAGENH, NHKT33A) enthaelt im Boot-Block (FC000h-FFFFFh) nur den
 * Recovery-/Update-Startteil: Er sucht eine Diskette zum Flashen (wartet mit langen
 * Verzoegerungen) und kommt ohne sie nie zum eigentlichen BIOS. Der normale Startteil fehlt in
 * der Datei. Dieser Workaround arbeitet NUR im Speicherabbild beim Laden (die ROM-Datei
 * bleibt unveraendert): Die Diskettensuche wird uebersprungen, das BIOS-Abbild wird aus
 * dem Flash selbst in die Kopierpuffer gelegt und der Boot-Block in den F000-Schatten
 * uebernommen - also genau das, was die Recovery-Routine nach dem Lesen der Diskette
 * tut. Das ist rueckentwickelt, kein Original-Verhalten. (Gleiches Verfahren wie bei der
 * 300GL Typ 6591; die Boot-Block-Adressen sind hier um 0x1FF verschoben.)
 */
static void
pc300gl_ex_boot_workaround(void)
{
    uint8_t *b = &rom[0x3c000];

    static const uint8_t o_entry[3] = { 0x55, 0x8b, 0xec };
    static const uint8_t o_call[3]  = { 0xe8, 0xef, 0xe0 };
    static const uint8_t o_jmp[5]   = { 0xea, 0x02, 0x26, 0x00, 0x08 };
    static const uint8_t o_bda[6]   = { 0x26, 0xc6, 0x06, 0xb4, 0x04, 0x02 };

    /* Kopiert den ganzen Flash (256 KB) in den Abbildpuffer und nach 50000h. */
    static const uint8_t stub_a[54] = {
        0xe8, 0xb5, 0xe1, 0x66, 0x2d, 0x00, 0x00, 0x10, 0x00, 0x66, 0x89, 0xc7,
        0xfc, 0x66, 0xbe, 0x00, 0x00, 0xfc, 0xff, 0x66, 0xb9, 0x00, 0x00, 0x01,
        0x00, 0xf3, 0x66, 0x67, 0xa5, 0x66, 0xbe, 0x00, 0x00, 0xfc, 0xff, 0x66,
        0xbf, 0x00, 0x00, 0x05, 0x00, 0x66, 0xb9, 0x00, 0x00, 0x01, 0x00, 0xf3,
        0x66, 0x67, 0xa5, 0xe9, 0x82, 0xe1,
    };
    /* Boot-Block nach F000:C000 kopieren, dann in die RAM-Kopie springen. */
    static const uint8_t stub_c[28] = {
        0xfc, 0x66, 0xbe, 0x00, 0xc0, 0xff, 0xff, 0x66, 0xbf, 0x00, 0xc0, 0x0f,
        0x00, 0x66, 0xb9, 0xfc, 0x0f, 0x00, 0x00, 0xf3, 0x66, 0x67, 0xa5, 0xea,
        0x02, 0x26, 0x00, 0x08,
    };

    uint32_t sum = 0;

    /* Nur auf die erwartete BIOS-Version (NHKT33A) anwenden. */
    if (memcmp(&b[0x24ef], o_entry, 3) || memcmp(&b[0x25c6], o_call, 3) || memcmp(&b[0x25fd], o_jmp, 5) || memcmp(&b[0x2618], o_bda, 6))
        return;

    /* Recovery-Funktion (POST 2E, lange Wartezeiten): Diskettensuche ueberspringen. */
    b[0x24ef] = 0xe9;
    b[0x24f0] = 0xad;
    b[0x24f1] = 0x00;
    /* Kopierteil: vorher Abbildpuffer aus dem Flash fuellen. */
    b[0x25c6] = 0xe8;
    b[0x25c7] = 0x37;
    b[0x25c8] = 0xff;
    /* Vor dem Sprung in die RAM-Kopie den Boot-Block nach F000:C000 uebernehmen. */
    b[0x25fd] = 0xe9;
    b[0x25fe] = 0x40;
    b[0x25ff] = 0xff;
    b[0x2600] = 0x90;
    b[0x2601] = 0x90;
    /* "Normaler Start" (BDA 0040:00B4 = 0) statt "Recovery-Start" (= 2) melden. */
    b[0x261d] = 0x00;

    memcpy(&b[0x2500], stub_a, sizeof(stub_a));
    memcpy(&b[0x2540], stub_c, sizeof(stub_c));

    /* Pruefsumme des Boot-Blocks (Summe aller 16 KB = 0) wieder herstellen. */
    b[0x2560] = 0x00;
    for (uint32_t i = 0; i < 0x4000; i++)
        sum += b[i];
    b[0x2560] = (uint8_t) (0x100 - (sum & 0xff));
}

int
machine_at_pc300gl_ex_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pc300gl_ex/IMAGENH.USF",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;
	
	cpu_car_enable();

    pc300gl_ex_boot_workaround();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    /* Steckplaetze nach dem Handbuch (PCI Configuration Space Map): 440BX = 0, AGP-Bruecke = 1,
       PIIX4 (82371AB) = 2, Audio ESS1938 = 3. Die drei PCI-Steckplaetze sind geraten (4-6). */
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   0, 0, 0, 0);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x03, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x04, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x05, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x06, PCI_CARD_NORMAL,      3, 4, 1, 2);

    device_add(&i440ex_device);
    device_add(&piix4_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX3 | FDC37XXXX_370));
    device_add(&amd_flash_29f020a_device);
    spd_register(SPD_TYPE_SDRAM, 0x1, 256);

    if ((gfxcard[0] == VID_INTERNAL) && machine_get_vid_device(machine))
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_legendv_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/legendv/L5_V18SL.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Onboard */
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 03 */
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&pc87309_device, (void *) (PCX730X_PHOENIX_42 | PC87309_PC87309));
    device_add(&winbond_flash_w29c020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&lm78_device);     /* fans: CPU, unused, unused; temperatures: unused, CPU, unused */
    hwm_values.temperatures[0] = 0;    /* unused */
    hwm_values.voltages[1]     = 1500; /* CPUVTT */

    return ret;
}

int
machine_at_lightninglx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/lightninglx/161526sw.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
    pci_register_slot(0x06, PCI_CARD_NORMAL,      4, 0, 0, 0); /* Video? */
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x10, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 04 */
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&pc87307_device, (void *) (PCX730X_PHOENIX_42 | PCX730X_15C | PCX7307_PC87307));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&lm78_device);     /* fans: CPU, unused, unused; temperatures: unused, CPU, unused */
    hwm_values.temperatures[0] = 0;    /* unused */
    hwm_values.voltages[1]     = 1500; /* CPUVTT */

    return ret;
}

int
machine_at_kl97a_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/kl97a/bios.rom",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 04 */
	pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x0E, PCI_CARD_VIDEO,       1, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&pc87309_device, (void *) (PCX730X_PHOENIX_42 | PC87309_PC87309));
    device_add(&winbond_flash_w29c020_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&as99127f_device);
    device_add(ics9xxx_get(ICS9250_08));
	hwm_values.temperatures[0] = 0;  /* unused */
    hwm_values.temperatures[1] += 4; /* CPU offset */
    hwm_values.temperatures[2] = 0;  /* unused */
    hwm_values.fans[1]         = 0;  /* unused */
    hwm_values.fans[2]         = 0;  /* unused */

    return ret;
}

int
machine_at_p2l98xv_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p2l98xv/bios.rom",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 04 */
	pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x0E, PCI_CARD_VIDEO,       1, 0, 0, 0); /* Onboard */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&pc87309_device, (void *) (PCX730X_PHOENIX_42 | PC87309_PC87309));
    device_add(&winbond_flash_w29c020_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&as99127f_device);
    device_add(ics9xxx_get(ICS9250_08));
	hwm_values.temperatures[0] = 0;  /* unused */
    hwm_values.temperatures[1] += 4; /* CPU offset */
    hwm_values.temperatures[2] = 0;  /* unused */
    hwm_values.fans[1]         = 0;  /* unused */
    hwm_values.fans[2]         = 0;  /* unused */

    return ret;
}

int
machine_at_kl6011_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/kl6011/627ib13.rom",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x09, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0A, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x0B, PCI_CARD_NORMAL, 	  4, 1, 2, 3); /* Slot 04 */
	pci_register_slot(0x0C, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Slot 05 */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0x03, 256);
    device_add(&w83781d_device);       /* fans: CPU, CHS, PS; temperatures: unused, CPU, System */
    hwm_values.temperatures[0] = 0;    /* unused */
    hwm_values.voltages[1]     = 1500; /* CPUVTT */

    return ret;
}

int
machine_at_brio8xxx440lx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/brio8xxx440lx/QHL0700.rom",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x0F, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x10, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x12, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x14, PCI_CARD_VIDEO, 	  1, 2, 3, 4); /* Onboard */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX2));
    device_add(&winbond_flash_w29c020_device);
    spd_register(SPD_TYPE_SDRAM, 0x03, 256);
    device_add(&w83781d_device);       /* fans: CPU, CHS, PS; temperatures: unused, CPU, System */
    hwm_values.temperatures[0] = 0;    /* unused */
    hwm_values.voltages[1]     = 1500; /* CPUVTT */
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_sea440lx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/sea440lx/SEALX28D.ROM",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0E, PCI_CARD_NETWORK,     3, 4, 1, 2); /* Intel 82558 Ethernet */
	pci_register_slot(0x0F, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x14, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 04 */
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX2));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 128);
	device_add(&lm78_device);
    hwm_values.voltages[1]     = 1500; /* IN1 (unknown purpose, assumed Vtt) */
    hwm_values.fans[0]         = 3000;    /* unused */
    hwm_values.fans[1]         = 3000;    /* unused */
	hwm_values.fans[2]         = 3000;    /* unused */
    hwm_values.temperatures[1] += 4; /* CPU offset */

    return ret;
}

int
machine_at_d981_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d981/omf.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x06, PCI_CARD_SCSI,        3, 0, 0, 0); /* Slot 01 */
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
    pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Onboard */
    pci_register_slot(0x14, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 03 */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&pc87317_device, (void *) (PCX730X_PHOENIX_42 | PCX7317_PC87317));
    device_add(&amd_flash_29f002nbt_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 512);
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    return ret;
}

int
machine_at_d1026_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d1026/omf.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
    pci_register_slot(0x09, PCI_CARD_NETWORK,     2, 0, 0, 0); /* Slot 01 */
    pci_register_slot(0x10, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 02 */
	pci_register_slot(0x11, PCI_CARD_NORMAL,      3, 2, 4, 1); /* Slot 02 */
    pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 1, 3, 4); /* Onboard */
    pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 3, 2, 4); /* Slot 03 */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&pc87317_device, (void *) (PCX730X_PHOENIX_42 | PCX7317_PC87317));
    device_add(&amd_flash_29f002nbt_device);
    spd_register(SPD_TYPE_SDRAM, 0x30, 256);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    return ret;
}

int
machine_at_d1085_init(const machine_t *model)
{
    int ret;
 
    ret = bios_load_linear("roms/machines/d1085/BIOS.ROM",
                           0x000c0000, 262144, 0);
 
    if (bios_only || !ret)
        return ret;
 
    machine_at_common_init(model);
 
    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2);
	pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3);
 
    device_add(&i440lx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37M70X | FDC37XXX5 | FDC37XXXX_370));
    device_add(&amd_flash_29f002nbt_device);
    spd_register(SPD_TYPE_SDRAM, 0x30, 256);
 
    return ret;
}



int
machine_at_p6dlh_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p6dlh/dlhb13.rom",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x0D, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 06 */
	pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 05 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 01 */
	pci_register_slot(0x10, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 02 */
	pci_register_slot(0x12, PCI_CARD_NORMAL,      1, 0, 0, 0); /* Slot 03 */
	pci_register_slot(0x14, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 04 */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    {
        /* Ein-Prozessor-Verdrahtung wie bei der S2DGE (angenommen, nicht fuer dieses Board belegt). */
        static const ioapic_legacy_irq_routing_t irq_routing = {
            .irq_to_intin  = IOAPIC_LEGACY_IRQ_ROUTE_ISA,
            .pirq_to_intin = IOAPIC_PIRQ_ROUTE_82093AA
        };
        void *ioapic = device_add_params(&ioapic_validated_up_device,
                                         (void *) IOAPIC_TOPOLOGY_UP_APIC_DEFAULT);

        ioapic_set_legacy_irq_routing(ioapic, &irq_routing);
    }
    device_add_params(&pc87307_device, (void *) (PCX730X_AMI | PCX7307_PC87307 | PCX730X_15C));
    device_add(&winbond_flash_w29c020_device);
	
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&lm78_device);
    device_add(ics9xxx_get(ICS9250_08));
    return ret;
}

int
machine_at_ti6nlm_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ti6nlm/ti6nlm3.rom",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x09, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0A, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x0B, PCI_CARD_NORMAL, 	  4, 1, 2, 3); /* Slot 04 */
    device_add(&i440lx_device);
    device_add(&piix4_device);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX2 | FDC37C93X_NORMAL | FDC37C93X_NO_NVR));
    device_add(&winbond_flash_w29c010_device);
    spd_register(SPD_TYPE_SDRAM, 0x03, 256);
    device_add(&w83781d_device);       /* fans: CPU, CHS, PS; temperatures: unused, CPU, System */
    hwm_values.temperatures[0] = 0;    /* unused */
    hwm_values.voltages[1]     = 1500; /* CPUVTT */
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    return ret;
}

int
machine_at_p6i440e2_init(const machine_t *model)
{
    int     ret;
    uint8_t enable_hwm;

    ret = bios_load_linear("roms/machines/p6i440e2/E2_v14sl.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    device_context(model->device);
    enable_hwm = machine_get_config_int("enable_hwm");
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440ex_device);
    device_add(&piix4_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_29ee010_device);
    spd_register(SPD_TYPE_SDRAM, 0x03, 256);

    /* The W83781D Hardware Monitor on this board is optional. */
    if (enable_hwm) {
        device_add(&w83781d_device);       /* fans: CPU, CHS, PS; temperatures: unused, CPU, System */
        hwm_values.temperatures[0] = 0;    /* unused */
        hwm_values.voltages[1]     = 1500; /* CPUVTT */
    }

    return ret;
}

/* i440BX */
static const device_config_t be6ii_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "be6ii_70",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v6.00PG - Revision 70",
                .internal_name = "be6ii_70",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii/Beh_70.bin", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision NP",
                .internal_name = "be6ii_np",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii/BEH_NP.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision NY",
                .internal_name = "be6ii_ny",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii/BEH_NY.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision NZ",
                .internal_name = "be6ii_nz",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii/BEH_NZ.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision PO",
                .internal_name = "be6ii_po",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii/BEH_PO.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision QJ",
                .internal_name = "be6ii_qj",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii/BEH_QJ.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision RV",
                .internal_name = "be6ii_rv",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii/BEH_RV.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision SH",
                .internal_name = "be6ii_sh",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii/BEH_SH.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision UH",
                .internal_name = "be6ii_uh",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii/BEH_UH.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision VN",
                .internal_name = "be6ii_vn",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii/beh_vn.Bin", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision XU",
                .internal_name = "be6ii_xu",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii/BEH_XU.BIN", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t be6ii_device = {
    .name          = "ABIT AB-BE6-II",
    .internal_name = "be6ii",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = be6ii_config
};

int
machine_at_be6ii_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x13, PCI_CARD_IDE,         3, 4, 1, 2);    /* Not IDE */
    pci_register_slot(0x11, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);    /* Not IDE */
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);    /* Not IDE */
    pci_register_slot(0x08, PCI_CARD_NORMAL,      3, 4, 1, 2);    /* Not IDE */
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(machine_get_ide_device(machine));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
    device_add(&w83782d_device); /* fans: Chassis, Power, CPU; temperatures: System, CPU, unused */
    hwm_values.temperatures[2] = 0;

    return ret;
}

static const device_config_t be6ii_12_20_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "be6ii_12_71",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v6.00PG - Revision 71 (Rev. 1.2)",
                .internal_name = "be6ii_12_71",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii_12/Bep_71.bin", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision RP (Rev. 1.2)",
                .internal_name = "be6ii_12_rp",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii_12/BEP_RP.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision UJ (Rev. 1.2)",
                .internal_name = "be6ii_12_uj",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii_12/BEP_UJ.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision XV (Rev. 1.2)",
                .internal_name = "be6ii_12_xv",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii_12/BEP_XV.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision ZX (Rev. 1.2)",
                .internal_name = "be6ii_12_zx",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii_12/bep_zx.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision UK (Rev. 2.0)",
                .internal_name = "be6ii_20_uk",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii_20/BER_UK.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision VI (Rev. 2.0)",
                .internal_name = "be6ii_20_vi",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii_20/BER_VI.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision XK (Rev. 2.0)",
                .internal_name = "be6ii_20_xk",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/be6ii_20/BER_XK.BIN", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t be6ii_12_20_device = {
    .name          = "ABIT AB-BE6-II (Rev. 1.2/2.0)",
    .internal_name = "be6ii_12_20",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = be6ii_12_20_config
};

int
machine_at_be6ii_12_20_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x13, PCI_CARD_IDE,         3, 4, 1, 2);    /* Not IDE */
    pci_register_slot(0x11, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);    /* Not IDE */
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);    /* Not IDE */
    pci_register_slot(0x08, PCI_CARD_NORMAL,      3, 4, 1, 2);    /* Not IDE */
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(machine_get_ide_device(machine));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
    device_add(&w83782d_device); /* fans: Chassis, Power, CPU; temperatures: System, CPU, unused */
    hwm_values.temperatures[2] = 0;

    return ret;
}

int
machine_at_garry_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/garry/rom.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   3, 4, 0, 0); /* Onboard */
	pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x0E, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
    device_add(&i440ex_device);
    device_add(&piix4e_device);
	device_add(ics9xxx_get(ICS9150_08));
	device_add_params(&pc87309_device, (void *) (PCX730X_15C | PCX730X_AMI | PC87309_PC87309));
    device_add(&amd_flash_am29f002t_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
    return ret;
}

int
machine_at_optiplexe1_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/optiplexe1/DELL.ROM",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 1, 3, 4); /* Slot 01 */
	pci_register_slot(0x0E, PCI_CARD_NORMAL, 	  3, 4, 2, 1); /* Slot 02 */
	pci_register_slot(0x11, PCI_CARD_NORMAL, 	  4, 0, 0, 0); /* Onboard ATi Rage IIc AGP */
	pci_register_slot(0x10, PCI_CARD_NETWORK,     4, 0, 0, 0); /* Onboard 3C905B */

    if ((gfxcard[0] == VID_INTERNAL) && machine_get_vid_device(machine))
        device_add(machine_get_vid_device(machine));

    if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    device_add(&i440ex_device);
    device_add(&piix4_device);
	device_add(ics9xxx_get(ICS9150_08));
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));
	
    device_add_params(&pc87309_device, (void *) (PCX730X_PHOENIX_42 | PC87309_PC87309));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x03, 256);
    return ret;
}

int
machine_at_brio83xx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/brio83xx/QHL0700.rom",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    // Actual settings!
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4); /* Onboard */
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
    pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 03 */
    pci_register_slot(0x14, PCI_CARD_VIDEO,       1, 2, 3, 4); /* Onboard */

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add(&i440ex_device);
    device_add(&piix4_device);

    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX5));

    /* Chip not quite confirmed, but this does operate fine. */
    device_add(&sst_flash_29ee020_device);

    spd_register(SPD_TYPE_SDRAM, 0x3, 256);

    return ret;
}

static const device_config_t como_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "como",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AMIBIOS 6 (071595) - Revision 1.08 (Olivetti OEM)",
                .internal_name = "como_olivetti",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/como/COMO_Olivetti_OEM.ROM", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision 1.12 (eMachines OEM)",
                .internal_name = "como",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/como/COMO.ROM", "" }
            },
            { .files_no = 0 }
        }
    },
    {
        .name           = "enable_hwm",
        .description    = "Hardware Monitor",
        .type           = CONFIG_BINARY,
        .default_string = NULL,
        .default_int    = 1,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = { { 0 } }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t como_device = {
    .name          = "TriGem Como",
    .internal_name = "como",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = como_config
};

int
machine_at_vl603sni_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/vl603sni/114iq126.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
	pci_register_slot(0x08, PCI_CARD_NORMAL, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL, 2, 3, 4, 1);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE, 1, 2, 3, 4);
    device_add(&i440ex_device);
    device_add(&piix4_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&it8671f_device);
    device_add(&sst_flash_29ee010_device);
    spd_register(SPD_TYPE_SDRAM, 0x03, 256);
    device_add(&w83781d_device);       /* fans: CPU, CHS, PS; temperatures: unused, CPU, System */
    hwm_values.temperatures[0] = 0;    /* unused */
    hwm_values.voltages[1]     = 1500; /* CPUVTT */

    return ret;
}

int
machine_at_ergoproe366_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ergoproe366/6EMMP_J1.123",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
	pci_register_slot(0x08, PCI_CARD_NORMAL, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL, 2, 3, 4, 1);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE, 1, 2, 3, 4);
    device_add(&i440ex_device);
    device_add(&piix4e_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&it8671f_device);
    device_add(&sst_flash_29ee020_device);
    spd_register(SPD_TYPE_SDRAM, 0x03, 256);
    device_add(&w83781d_device);       /* fans: CPU, CHS, PS; temperatures: unused, CPU, System */
    hwm_values.temperatures[0] = 0;    /* unused */
    hwm_values.voltages[1]     = 1500; /* CPUVTT */

    return ret;
}

static const device_config_t sahara2_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "smallpc20",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "HP Small PC 20",
                .internal_name = "smallpc20",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/sahara2/115RW149.BIN", "" }
            },
            {
                .name          = "HP Net PC 20",
                .internal_name = "netpc20",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/sahara2/115RW14N.BIN", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t sahara2_device = {
    .name          = "FIC SAHARA-II",
    .internal_name = "sahara2_device",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = sahara2_config
};

int
machine_at_sahara2_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0A, PCI_CARD_NETWORK,     3, 4, 1, 2);
    device_add(&i440ex_device);
    device_add(&piix4e_device);
    device_add(&it8671f_device);
    device_add(&winbond_flash_w29c020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
	
	if ((gfxcard[0] == VID_INTERNAL) && machine_get_vid_device(machine))
        device_add(machine_get_vid_device(machine));

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));
	
	if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    return ret;
}

int
machine_at_vl609_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/vl609/HS0105.ROM",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x09, PCI_CARD_NORMAL, 2, 3, 4, 1);
    pci_register_slot(0x0A, PCI_CARD_NORMAL, 3, 4, 1, 2);
	pci_register_slot(0x0B, PCI_CARD_NORMAL, 4, 1, 2, 3);
    device_add(&i440ex_device);
    device_add(&piix4e_device);
    device_add_params(&pc87309_device, (void *) (PCX730X_AMI | PC87309_PC87309));
    device_add(ics9xxx_get(ICS9150_08));
    device_add(&sst_flash_29ee020_device);
    spd_register(SPD_TYPE_SDRAM, 0x03, 128);
    device_add(&lm78_device);       /* fans: CPU, CHS, PS; temperatures: unused, CPU, System */
    hwm_values.temperatures[0] = 0;    /* unused */
    hwm_values.voltages[1]     = 1500; /* CPUVTT */
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    return ret;
}

int
machine_at_como_init(const machine_t *model)
{
    int     ret;
    uint8_t enable_hwm;

    ret = bios_load_linear("roms/machines/como/Como.rom",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    device_context(model->device);
    enable_hwm = machine_get_config_int("enable_hwm");
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
	pci_register_slot(0x08, PCI_CARD_NORMAL, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL, 2, 3, 4, 1);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE, 1, 2, 3, 4);
    device_add(&i440ex_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37M60X | FDC37XXX2 | FDC37C93X_NO_NVR | FDC37XXXX_370));
    device_add(ics9xxx_get(ICS9150_08));
    device_add(&sst_flash_29ee020_device);
    spd_register(SPD_TYPE_SDRAM, 0x03, 128);

    /* The LM78 Hardware Monitor on this board is optional. */
    if (enable_hwm) {
        device_add(&lm78_device);       /* fans: CPU, CHS, PS; temperatures: unused, CPU, System */
        hwm_values.temperatures[0] = 0;    /* unused */
        hwm_values.voltages[1]     = 1500; /* CPUVTT */
    }

    if ((gfxcard[0] == VID_INTERNAL) && machine_get_vid_device(machine))
        device_add(machine_get_vid_device(machine));

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    return ret;
}

static const device_config_t p6i440e2_config[] = {
    // clang-format off
    {
        .name           = "enable_hwm",
        .description    = "Hardware Monitor",
        .type           = CONFIG_BINARY,
        .default_string = NULL,
        .default_int    = 1,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = { { 0 } }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t p6i440e2_device = {
    .name          = "QDI EXCELLENT II",
    .internal_name = "p6i440e2",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = p6i440e2_config
};

/* i440BX */
int
machine_at_sbc770_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/sbc770/770r1.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      2, 3, 4, 1);
	pci_register_slot(0x0B, PCI_CARD_VIDEO,       0, 0, 0, 0); /* Video */
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&w83781d_device);     /* fans: Chassis, CPU, Power; temperatures: MB, unused, CPU */
    hwm_values.temperatures[1] = 0;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_bf6_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/bf6/Beh_70.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x08, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 1, 4, 3);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      3, 3, 1, 2);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    return ret;
}

static const device_config_t bx6_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "bx6",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v4.51PG - Revision EG",
                .internal_name = "bx6",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/bx6/BX6_EG.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision CW",
                .internal_name = "bx6_CW",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/bx6/BX6_CW.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision GQ",
                .internal_name = "bx6_GQ",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/bx6/BX6_GQ.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision JL",
                .internal_name = "bx6_JL",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/bx6/BX6_JL.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision QS",
                .internal_name = "bx6_qs",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/bx6/BX6_QS.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t bx6_device = {
    .name          = "ABIT AB-BX6",
    .internal_name = "bx6",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = bx6_config
};

int
machine_at_bx6_init(const machine_t *model)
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
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_29ee010_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);

    return ret;
}

static const device_config_t p2bls_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "p2bls",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v4.51PG - Revision 1014 Beta 003",
                .internal_name = "p2bls",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p2bls/1014ls.003", "" }
            },
            {
                .name          = "coreboot 26.09",
                .internal_name = "p2bls_coreboot",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p2bls/coreboot.rom", "" }
            },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t p2bls_device = {
    .name          = "ASUS P2B-LS",
    .internal_name = "p2bls",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = p2bls_config
};

/* Board logic of the V66XA at ports 0EAh/0EBh (index/data). Only register 1
   bit 6 is known: it inverts flash address line A17, so E0000 shows the
   first 64K of the flash (the packed video BIOS, which the system BIOS
   unpacks to C0000) and F0000 the second 64K (its INT 10h code). The rest
   is storage only. Reverse-engineered from the BIOS, not from a datasheet. */
static uint8_t v66xa_logic_idx;
static uint8_t v66xa_logic_reg[256];

static uint8_t
v66xa_logic_read(uint16_t port, void *priv)
{
    (void) priv;
    return (port & 1) ? v66xa_logic_reg[v66xa_logic_idx] : v66xa_logic_idx;
}

static void
v66xa_logic_write(uint16_t port, uint8_t val, void *priv)
{
    (void) priv;
    if (!(port & 1)) {
        v66xa_logic_idx = val;
        return;
    }
    v66xa_logic_reg[v66xa_logic_idx] = val;
    if (v66xa_logic_idx == 0x01)
        sst_set_xor(!!(val & 0x40));
}

/* Acer V66XA: Intel 440BX + PIIX4E, SMSC FDC37C935APM, ATI 3D Rage Pro AGP on board,
   AcerBIOS 03/30/98 (256 KB). */
int
machine_at_v66xa_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/v66xa/BIOS.ROM",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37c93x_device, (void *) (FDC37XXX5 | FDC37C93X_APM));
    device_add_params(&winbond_flash_w29c020_device, (void *) SST_FORCE_128);
    memset(v66xa_logic_reg, 0x00, sizeof(v66xa_logic_reg));
    v66xa_logic_reg[0x01] = 0x3f;
    io_sethandler(0x00ea, 0x0002, v66xa_logic_read, NULL, NULL, v66xa_logic_write, NULL, NULL, NULL);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
	
    if (gfxcard[0] == VID_INTERNAL) {
        device_add(machine_get_vid_device(machine));
    }

    return ret;
}

/* IBM Aptiva 2163 (Acer-Platine "V66M"): Intel 440ZX + PIIX4E, SMSC FDC37M707
   (Konfig-Port 3F0h), AcerBIOS V3.2 vom 07.07.1999 (256 KB). Das gepackte Modul
   im zweiten 64K-Flashblock wird ueber PIIX4-GPO (PM-Register 37h, Bit 5)
   per A17-Umschaltung eingeblendet - siehe acpi.c-Zeile. Per Reverse-
   Engineering aus dem BIOS erschlossen, kein Datenblatt. */
int
machine_at_aptiva2163_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/aptiva2163/BIOS.ROM",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      1, 2, 3, 4);

    device_add(&i440zx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37M70X | FDC37XXX7 | FDC37C93X_NO_NVR));
    device_add_params(&winbond_flash_w29c020_device, (void *) SST_FORCE_128);
    spd_register(SPD_TYPE_SDRAM, 0x3, 256);

    return ret;
}

int
machine_at_p2bae_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p2bae/3005u.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x04, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x05, PCI_CARD_SOUND,       4, 1, 2, 3);
    pci_register_slot(0x06, PCI_CARD_NETWORK,     3, 4, 1, 2);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(ics9xxx_get(ICS9150_08)); /* setting proper speeds requires some interaction with the AS97127F ASIC */
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&w83781d_device);     /* fans: Chassis, CPU, Power; temperatures: MB, unused, CPU */
    hwm_values.temperatures[1] = 0;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */

    return ret;
}

static const device_config_t p3bf_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "p3bf",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "Award Medallion BIOS v6.0 - Revision 1004",
                .internal_name = "p3bf_1004",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p3bf/bx3f1004.awd", "" }
            },
            {
                .name          = "Award Medallion BIOS v6.0 - Revision 1006",
                .internal_name = "p3bf_1006",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p3bf/BX3F1006.AWD", "" }
            },
            {
                .name          = "Award Medallion BIOS v6.0 - Revision 1008 Beta 004",
                .internal_name = "p3bf",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p3bf/1008f.004", "" }
            },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};


const device_t p3bf_device = {
    .name          = "ASUS P3B-F",
    .internal_name = "p3bf",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = p3bf_config
};

int
machine_at_p2bls_init(const machine_t *model)
{
    int         ret = 0;
    const char *bios;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    bios = device_get_config_bios("bios");
    fn   = device_get_bios_file(machine_get_device(machine), bios, 0);
    ret  = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    if (bios_only || !ret)
        return ret;

    /* coreboot keeps its stack and data in the cache before DRAM is up. */
    if (!strcmp(bios, "p2bls_coreboot"))
        cpu_car_enable();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x04, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x06, PCI_CARD_SCSI,        4, 1, 2, 3);
    pci_register_slot(0x07, PCI_CARD_NETWORK,     3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    /* PANSWOUT# goes to the south bridge's PWRBTN# input. */
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR | W83977_PANSWOUT_PWRBTN));
    if ((scsi_card_current[0] == SCSI_CARD_INTERNAL) && machine_get_scsi_device(machine))
        device_add(machine_get_scsi_device(machine));
#if 0
    device_add(ics9xxx_get(ICS9150_08)); /* setting proper speeds requires some interaction with the AS97127F ASIC */
#endif
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&w83781d_device);     /* fans: Chassis, CPU, Power; temperatures: MB, unused, CPU */
    hwm_values.temperatures[1] = 0;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */

    if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    return ret;
}

/* Sony VAIO PCV-R / ASUS P2B-AE (P3B-1394 OEM variant). */
static const device_config_t p2bae_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "p2bae",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v4.51PG - Sony Revision 3005U",
                .internal_name = "p2bae",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p2bae/3005u.bin", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Sony Revision 3005U (ROM.by 4.23 patched)",
                .internal_name = "p2bae_romby",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p2bae/3005u_romby.bin", "" }
            },
            { .files_no = 0 }
        },
    },
    {
        .name           = "enable_hwm",
        .description    = "AS99127F hardware monitor (experimental)",
        .type           = CONFIG_BINARY,
        .default_string = NULL,
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = { { 0 } }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t p2bae_device = {
    .name          = "Sony VAIO / ASUS P2B-AE",
    .internal_name = "p2bae",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = p2bae_config
};

int
machine_at_p3bf_init(const machine_t *model)
{
    int         ret;
    const char *bios;
    const char *fn;

    device_context(model->device);
    bios = device_get_config_bios("bios");
    fn   = device_get_bios_file(machine_get_device(machine), bios, 0);
    ret  = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x04, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    /* PANSWOUT# goes to the PIIX4 LID input as on the CUBX: the DSDT has the
       keyboard and mouse wake on GPE 0Bh, and the BIOS sets LID_POL for the
       active low pulse. */
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR | W83977_PANSWOUT_LID));
    device_add(ics9xxx_get(ICS9250_08));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&as99127f_device);                    /* fans: Chassis, CPU, Power; temperatures: MB, JTPWR, CPU */
    hwm_values.voltages[4] = hwm_values.voltages[5]; /* +12V reading not in line with other boards; appears to be close to the -12V reading */

    return ret;
}

static const device_config_t ax6bc_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "ax6bc",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v4.51PGM - Revision R1.10",
                .internal_name = "ax6bc_451pg",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ax6bc/ax6bc110.bin", "" }
            },
            {
                .name          = "AwardBIOS v4.60PGMA - Revision R2.20 (RM Accelerator 350P2XB/450P3XB)",
                .internal_name = "ax6bc_rm",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ax6bc/ax6bc220.bin", "" }
            },
            {
                .name          = "AwardBIOS v4.60PGMA - Revision R2.59",
                .internal_name = "ax6bc",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ax6bc/AX6BC_R2.59.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t ax6bc_device = {
    .name          = "AOpen AX6BC",
    .internal_name = "ax6bc",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = ax6bc_config
};

int
machine_at_ax6bc_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_29ee020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
    device_add(&gl518sm_2d_device); /* fans: System, CPU; temperature: CPU; no reporting in BIOS */

    return ret;
}

int
machine_at_deskproen_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/deskproen/rompaq.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    /* Slots as the BIOS's $PIR table lists them; router PIIX4 at 00:14.0,
       links 60h..63h = PIRQA..PIRQD. */
    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   3, 4, 0, 0);
    pci_register_slot(0x0B, PCI_CARD_NETWORK,     2, 0, 0, 0);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add(ics9xxx_get(ICS9150_08));
    device_add_params(&pc87307_device, (void *) (PCX730X_15C | PCX730X_AMI | PCX7307_PC87307 | PCX730X_RTC | PCX730X_NO_SOC));
    device_add(&amd_flash_am29f002t_device);
	device_add(&compaq_security_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
	
    return ret;
}

int
machine_at_deskproensff_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/deskproensff/rompaq.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    /* Slots as the BIOS's $PIR table lists them; router PIIX4 at 00:14.0,
       links 60h..63h = PIRQA..PIRQD. */
    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   3, 0, 0, 0); /* on-board ATI Rage Pro behind it */
    pci_register_slot(0x0A, PCI_CARD_NETWORK,     4, 0, 0, 0); /* on-board Intel 82558B */
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4); /* riser slot 1 */
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      2, 3, 4, 1); /* riser slot 2 */
    pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add(ics9xxx_get(ICS9150_08));
    device_add_params(&pc87307_device, (void *) (PCX730X_15C | PCX730X_AMI | PCX7307_PC87307 | PCX730X_RTC | PCX730X_NO_SOC));
    device_add(&amd_flash_am29f002t_device);
    device_add(&compaq_security_device); /* password latches at 0C06h/0C07h */
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    return ret;
}



int
machine_at_deskpro440bx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/deskpro440bx/rom.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   3, 4, 0, 0); /* Onboard */
	pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x0E, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
    device_add(&i440bx_device);
    device_add(&piix4e_device);
	device_add(ics9xxx_get(ICS9150_08));
	device_add_params(&pc87309_device, (void *) (PCX730X_AMI | PC87309_PC87309 | PCX730X_15C));
    device_add(&amd_flash_am29f002t_device);
	device_add(&compaq_security_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
    return ret;
}

int
machine_at_ap200_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ap200/rom.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   3, 4, 0, 0); /* Onboard */
	pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x0E, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
    device_add(&i440bx_device);
    device_add(&piix4e_device);
	device_add(ics9xxx_get(ICS9150_08));
	device_add_params(&pc87309_device, (void *) (PCX730X_AMI | PC87309_PC87309 | PCX730X_15C));
    device_add(&amd_flash_am29f002t_device);
	device_add(&compaq_security_device);
    spd_register(SPD_TYPE_SDRAM, 0x3, 256);
    return ret;
}

int
machine_at_prosignia310_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/prosignia310/rom.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   3, 4, 0, 0); /* Onboard */
	pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x0E, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
    device_add(&i440bx_device);
    device_add(&piix4e_device);
	device_add(ics9xxx_get(ICS9150_08));
	device_add_params(&pc87309_device, (void *) (PCX730X_AMI | PC87309_PC87309 | PCX730X_15C));
    device_add(&amd_flash_am29f002t_device);
	device_add(&compaq_security_device);
    spd_register(SPD_TYPE_SDRAM, 0x03, 256);
    return ret;
}

int
machine_at_prosignia720_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/prosignia720/rom.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   3, 4, 0, 0); /* Onboard */
	pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x0E, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x10, PCI_CARD_NORMAL, 	  4, 1, 2, 3); /* Slot 04 */
    device_add(&i440bx_device);
    device_add(&piix4e_device);
	device_add(ics9xxx_get(ICS9150_08));
	device_add_params(&pc87309_device, (void *) (PCX730X_AMI | PC87309_PC87309 | PCX730X_15C));
    device_add(&amd_flash_am29f002t_device);
	device_add(&compaq_security_device);
    spd_register(SPD_TYPE_SDRAM, 0x03, 256);
    return ret;
}


static const device_config_t pres5600_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "pres5600_mar99",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "BIOS (03/19/99)",
                .internal_name = "pres5600_mar99",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/pres5600/pres5600_mar99.bin", "" }
            },
            {
                .name          = "BIOS (05/28/99)",
                .internal_name = "pres5600_may99",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/pres5600/pres5600_may99.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t pres5600_device = {
    .name          = "Compaq Presario 5600 series",
    .internal_name = "pres5600_device",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = pres5600_config
};

int
machine_at_pres5600_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 0, 0, 0); /* Onboard */
	pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 1, 0, 0, 4); /* Onboard */
	pci_register_slot(0x03, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 01 */
	pci_register_slot(0x04, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 02 */
	pci_register_slot(0x05, PCI_CARD_NORMAL,      4, 3, 2, 1); /* Slot 03 */
	pci_register_slot(0x06, PCI_CARD_NORMAL,      4, 3, 2, 1); /* Slot 04 */
	pci_register_slot(0x12, PCI_CARD_SOUND,       4, 0, 0, 0); /* on-board ESS Maestro-2 */
	pci_register_slot(0x13, PCI_CARD_NETWORK,     1, 0, 0, 0); /* Intel 21143 NIC */
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37c67x_fix_device, (void *) (FDC37XXX2 | FDC37XXXX_370));
    device_add(&amd_flash_29f020a_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
	
	video_reset(gfxcard[0]);
	
	if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    return ret;
}

int
machine_at_m003_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/m003/M003BP43.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      4, 1, 2, 3);
	pci_register_slot(0x0D, PCI_CARD_NORMAL,      3, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add(ics9xxx_get(ICS9150_08));
    device_add(&it8671f_device);
    device_add(&sst_flash_29ee020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);

    return ret;
}

int
machine_at_msmt3_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/msmt3/MSMT3SEG.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x09, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x0A, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0B, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 04 */
	pci_register_slot(0x11, PCI_CARD_NORMAL, 	  3, 4, 0, 0); /* Slot 04 */
	pci_register_slot(0x12, PCI_CARD_NORMAL, 	  2, 0, 0, 0); /* Slot 04 */
	pci_register_slot(0x13, PCI_CARD_NORMAL, 	  2, 0, 0, 0); /* Slot 04 */
	pci_register_slot(0x14, PCI_CARD_NORMAL, 	  0, 0, 0, 0); /* Slot 04 */
	device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX2));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
	
    device_add(&lm78_device);      /* fans: Thermal, CPU, Chassis; temperature: unused */
    device_add(&lm75_1_4a_device); /* temperature: CPU */

    return ret;
}

static const device_config_t optiplexgx1_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "optiplexgx1",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
			{
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision A02",
                .internal_name = "optiplexgx1_a02",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/optiplexgx1/A02.ROM", "" }
            },
			{
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision A03",
                .internal_name = "optiplexgx1_a03",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/optiplexgx1/A03.ROM", "" }
            },
			{
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision A04",
                .internal_name = "optiplexgx1_a04",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/optiplexgx1/A04.ROM", "" }
            },
			{
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision A06",
                .internal_name = "optiplexgx1_a06",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/optiplexgx1/A06.ROM", "" }
            },
			{
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision A07",
                .internal_name = "optiplexgx1_a07",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/optiplexgx1/A07.ROM", "" }
            },
			{
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision A08",
                .internal_name = "optiplexgx1_a08",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/optiplexgx1/A08.ROM", "" }
            },
            {
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision A09",
                .internal_name = "optiplexgx1_a09",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/optiplexgx1/A09.ROM", "" }
            },
            {
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision A10",
                .internal_name = "optiplexgx1",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/optiplexgx1/DELL.ROM", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t optiplexgx1_device = {
    .name          = "Dell OptiPlex GX1",
    .internal_name = "optiplexgx1",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = optiplexgx1_config
};

int
machine_at_optiplexgx1_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x11, PCI_CARD_NETWORK,     4, 0, 0, 0); /* 3C905B */
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 2, 1);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 1, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_BRIDGE,      0, 0, 0, 0);

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    machine_at_optiplex_21152_init();
    device_add_params(&pc87309_device, (void *) (PCX730X_PHOENIX_42 | PC87309_PC87309));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    /* The on-board video; its BIOS is in the system BIOS. */
    if ((gfxcard[0] == VID_INTERNAL) && machine_get_vid_device(machine))
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_ergox365_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ergox365/M63v115.rom",
                           0x00080000, 524288, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x08, PCI_CARD_NETWORK,     3, 0, 0, 0);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX5 | FDC37XXXX_370));
    device_add(&sst_flash_39sf040_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    return ret;
}

int
machine_at_ergoprox365_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ergoprox365/ergoprox365.rom",
                           0x00080000, 524288, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x08, PCI_CARD_NETWORK,     3, 0, 0, 0);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX5 | FDC37XXXX_370));
    device_add(&sst_flash_39sf040_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    return ret;
}

int
machine_at_ergoproxd_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ergoproxd/M65V121.ROM",
                           0x00080000, 524288, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x08, PCI_CARD_VIDEO,       3, 0, 0, 0); /* Onboard */
	pci_register_slot(0x09, PCI_CARD_NETWORK,     4, 0, 0, 0); /* Onboard */
	pci_register_slot(0x0E, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 04 */
	pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37M70X | FDC37XXX7 | FDC37C93X_NO_NVR));
    device_add(&micron_flash_x00_t_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&w83781d_device);     /* fans: CPU, unused, unused; temperatures: unused, CPU, unused */
    hwm_values.temperatures[0] = 0;  /* unused */
    hwm_values.temperatures[1] += 4; /* CPU offset */
    hwm_values.temperatures[2] = 0;  /* unused */
    hwm_values.fans[1]         = 0;  /* unused */
    hwm_values.fans[2]         = 0;  /* unused */

    return ret;
}

int
machine_at_kbi6130compaq_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/kbi6130compaq/mz4225.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x08, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x09, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0A, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x0B, PCI_CARD_SOUND, 	  4, 1, 2, 3); /* Slot 04 */
	device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(&es1371_onboard_device);
	
    device_add(&w83782d_device);     /* fans: CPU, unused, unused; temperatures: unused, CPU, unused */

    return ret;
}

static const device_config_t ga686_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "686bx",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v4.51PG - Revision 5/11/1998 (Amptron PII-3100)",
                .internal_name = "pii3100",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/686bx/31nologo.bin", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision F1",
                .internal_name = "686bx_f1",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/686bx/6BX.F1", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision F2a (Beta)",
                .internal_name = "686bx",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/686bx/6BX.F2a", "" }
            },
            { .files_no = 0 }
        }
    },
    {
        .name           = "enable_hwm",
        .description    = "Hardware Monitor",
        .type           = CONFIG_BINARY,
        .default_string = NULL,
        .default_int    = 1,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = { { 0 } }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t ga686_device = {
    .name          = "Gigabyte GA-686BX",
    .internal_name = "686bx",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = ga686_config
};

int
machine_at_ga686_init(const machine_t *model)
{
    int         ret = 0;
    uint8_t     enable_hwm;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    enable_hwm = machine_get_config_int("enable_hwm");
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);

    /* The W83781D Hardware Monitor on this board is optional. */
    if (enable_hwm) {
        device_add(&w83781d_device);     /* fans: CPU, unused, unused; temperatures: unused, CPU, unused */
        hwm_values.temperatures[0] = 0;  /* unused */
        hwm_values.temperatures[1] += 4; /* CPU offset */
        hwm_values.temperatures[2] = 0;  /* unused */
        hwm_values.fans[1]         = 0;  /* unused */
        hwm_values.fans[2]         = 0;  /* unused */
    }

    return ret;
}

static const device_config_t pavilion85xx_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "pavilion85xx",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision 1.01",
                .internal_name = "pavilion85xx_101",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/pavilion85xx/HP BIOS 1.01.bin", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision 1.07",
                .internal_name = "pavilion85xx",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/pavilion85xx/BIOS.rom", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t pavilion85xx_device = {
    .name          = "HP Pavilion 85xx",
    .internal_name = "pavilion85xx",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = pavilion85xx_config
};

int
machine_at_pavilion85xx_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x06, PCI_CARD_VIDEO,       3, 0, 0, 0);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37B80X | FDC37XXX2 | FDC37C93X_NO_NVR));
    device_add(ics9xxx_get(ICS9248_39));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&w83781d_device);     /* fans: Chassis, CPU, Power; temperatures: MB, unused, CPU */
    hwm_values.temperatures[1] = 0;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */

    return ret;
}

static const device_config_t vb609_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "ve6se8",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "HP Vectra VE 6/xxx Series 8",
                .internal_name = "ve6se8",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vb609/HT0108.ROM", "" }
            },
            {
                .name          = "HP NetVectra N30",
                .internal_name = "netvectra_n30",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vb609/IB3205.ROM", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t vb609_device = {
    .name          = "FIC VB-609",
    .internal_name = "vb609_device",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = vb609_config
};

int
machine_at_vb609_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 0, 0);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&pc87309_device, (void *) (PCX730X_PHOENIX_42 | PC87309_PC87309));
    device_add(&sst_flash_29ee020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&w83781d_device);     /* fans: CPU, unused, unused; temperatures: unused, CPU, unused */
    hwm_values.temperatures[0] = 0;  /* unused */
    hwm_values.temperatures[1] += 4; /* CPU offset */
    hwm_values.temperatures[2] = 0;  /* unused */
    hwm_values.fans[1]         = 0;  /* unused */
    hwm_values.fans[2]         = 0;  /* unused */

    return ret;
}

static const device_config_t rc440bx_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "rc440bx",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AMIBIOS 6 (071595) - Revision P08-0018 (Gateway)",
                .internal_name = "rc440bx_p08gw",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 6,
                .local         = 0,
                .size          = 524288,
                .files         = { "roms/machines/rc440bx/P08-0018.BIO", "roms/machines/rc440bx/P08-0018.BI1",
                                   "roms/machines/rc440bx/P08-0018.BI2", "roms/machines/rc440bx/P08-0018.BI3",
                                   "roms/machines/rc440bx/P08-0018.BI4", "roms/machines/rc440bx/P08-0018.BBO", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision P12-0018",
                .internal_name = "rc440bx_p12",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 6,
                .local         = 0,
                .size          = 524288,
                .files         = { "roms/machines/rc440bx/P12-0018.BIO", "roms/machines/rc440bx/P12-0018.BI1",
                                   "roms/machines/rc440bx/P12-0018.BI2", "roms/machines/rc440bx/P12-0018.BI3",
                                   "roms/machines/rc440bx/P12-0018.BI4", "roms/machines/rc440bx/P12-0018.BBO", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision P13-0019",
                .internal_name = "rc440bx_p13",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 6,
                .local         = 0,
                .size          = 524288,
                .files         = { "roms/machines/rc440bx/P13-0019.BIO", "roms/machines/rc440bx/P13-0019.BI1",
                                   "roms/machines/rc440bx/P13-0019.BI2", "roms/machines/rc440bx/P13-0019.BI3",
                                   "roms/machines/rc440bx/P13-0019.BI4", "roms/machines/rc440bx/P13-0019.BBO", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision P14-0020",
                .internal_name = "rc440bx",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 6,
                .local         = 0,
                .size          = 524288,
                .files         = { "roms/machines/rc440bx/P14-0020.BIO", "roms/machines/rc440bx/P14-0020.BI1",
                                   "roms/machines/rc440bx/P14-0020.BI2", "roms/machines/rc440bx/P14-0020.BI3",
                                   "roms/machines/rc440bx/P14-0020.BI4", "roms/machines/rc440bx/P14-0020.BBO", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t rc440bx_device = {
    .name          = "Intel RC440BX (microATX)",
    .internal_name = "rc440bx",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = rc440bx_config
};

int
machine_at_rc440bx_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn[2];

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn[0] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    fn[1] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 5);
    ret   = bios_load_intel(fn[0], fn[1], 524288, 0);
    device_context_restore();

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0C, PCI_CARD_SOUND,       2, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37M70X | FDC37XXX7 | FDC37C93X_NO_NVR | FDC37XXXX_370));
    device_add(&intel_flash_e28f0xx_device);
    spd_register(SPD_TYPE_SDRAM, 0x3, 256);
    device_add(&lm78_al440lx_device); /* Probably NOT the correct HWM, but it works! */

    if (sound_card_current[0] == SOUND_INTERNAL) {
        machine_snd = device_add(machine_get_snd_device(machine));
        device_add(&cs4297a_device);
    }

    return ret;
}

static const device_config_t se440bx2_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "se440bx2",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P04-0005 (Micron)",
                .internal_name = "se440bx2_p04mr",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 6,
                .local         = 0,
                .size          = 524288,
                .files         = { "roms/machines/se440bx2/P04-0005.BIO", "roms/machines/se440bx2/P04-0005.BI1",
                                   "roms/machines/se440bx2/P04-0005.BI2", "roms/machines/se440bx2/P04-0005.BI3",
                                   "roms/machines/se440bx2/P04-0005.BI4", "roms/machines/se440bx2/P04-0005.RCV", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P05-0006 (Packard Bell)",
                .internal_name = "se440bx2_p05pb",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 6,
                .local         = 0,
                .size          = 524288,
                .files         = { "roms/machines/se440bx2/S21AP05.BIO", "roms/machines/se440bx2/S21AP05.BI1",
                                   "roms/machines/se440bx2/S21AP05.BI2", "roms/machines/se440bx2/S21AP05.BI3",
                                   "roms/machines/se440bx2/S21AP05.BI4", "roms/machines/se440bx2/S21AP05.RCV", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P05-0012",
                .internal_name = "se440bx2_p05",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 6,
                .local         = 0,
                .size          = 524288,
                .files         = { "roms/machines/se440bx2/P05-0012.BIO", "roms/machines/se440bx2/P05-0012.BI1",
                                   "roms/machines/se440bx2/P05-0012.BI2", "roms/machines/se440bx2/P05-0012.BI3",
                                   "roms/machines/se440bx2/P05-0012.BI4", "roms/machines/se440bx2/P05-0012.RCV", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P15-0016 (Micron)",
                .internal_name = "se440bx2_p15mr",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 6,
                .local         = 0,
                .size          = 524288,
                .files         = { "roms/machines/se440bx2/P15-0016.BIO", "roms/machines/se440bx2/P15-0016.BI1",
                                   "roms/machines/se440bx2/P15-0016.BI2", "roms/machines/se440bx2/P15-0016.BI3",
                                   "roms/machines/se440bx2/P15-0016.BI4", "roms/machines/se440bx2/P15-0016.RCV", "" }
            },
            {
                .name          = "PhoenixBIOS 4.0 Release 6.0 - Revision P17-0024",
                .internal_name = "se440bx2",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 6,
                .local         = 0,
                .size          = 524288,
                .files         = { "roms/machines/se440bx2/P17-0024.BIO", "roms/machines/se440bx2/P17-0024.BI1",
                                   "roms/machines/se440bx2/P17-0024.BI2", "roms/machines/se440bx2/P17-0024.BI3",
                                   "roms/machines/se440bx2/P17-0024.BI4", "roms/machines/se440bx2/P17-0024.RCV", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t se440bx2_device = {
    .name          = "Intel SE440BX-2",
    .internal_name = "se440bx2",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = se440bx2_config
};

int
machine_at_se440bx2_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn[2];

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn[0] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    fn[1] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 5);
    ret   = bios_load_intel(fn[0], fn[1], 524288, 0);
    device_context_restore();

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0C, PCI_CARD_SOUND,       3, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37M70X | FDC37XXX7 | FDC37C93X_NO_NVR | FDC37XXXX_370));
    device_add(&intel_flash_e28f0xx_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
    device_add(&lm78_al440lx_device); /* Probably NOT the correct HWM, but it works! */

    if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    return ret;
}

static const device_config_t ms6119_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "ms6119",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AMIBIOS 6 (071595) - Revision 1.72 (Packard Bell Tacoma with logo)",
                .internal_name = "tacoma_172",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6119/A19P2172.ROM", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision 1.90 (Packard Bell Tacoma)",
                .internal_name = "tacoma",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6119/A19P2190.ROM", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 2.10",
                .internal_name = "ms6119",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6119/w6119ims.2a0", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 2.12 (Viglen Vig69M)",
                .internal_name = "vig69m",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6119/vig69m.212", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 3.30b1 (LG IBM Multinet x7G)",
                .internal_name = "lgibmx7g",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6119/ms6119.331", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t ms6119_device = {
    .name          = "MSI MS-6119",
    .internal_name = "ms6119",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = ms6119_config
};

int
machine_at_ms6119_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&winbond_flash_w29c020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    return ret;
}

static const device_config_t ms6147_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "ms6147",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.2 (Fujitsu ErgoPro e368)",
                .internal_name = "ergoproe368",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6147/W647F412.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 1.8",
                .internal_name = "ms6147",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6147/W647MS18.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 2.1 (Packard Bell Tempest)",
                .internal_name = "pbtempest",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6147/w647p221.pbc", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t ms6147_device = {
    .name          = "MSI MS-6147",
    .internal_name = "ms6147",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = ms6147_config
};

int
machine_at_ms6147_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_SOUND,       3, 4, 1, 2);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&winbond_flash_w29c020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    if (sound_card_current[0] == SOUND_INTERNAL) {
        device_add(machine_get_snd_device(machine));
        device_add(&ct1297_device);
    }

    /* The on-board video; its BIOS is in the system BIOS. */
    if ((gfxcard[0] == VID_INTERNAL) && machine_get_vid_device(machine))
        device_add(machine_get_vid_device(machine));

    return ret;
}

static const device_config_t p6sba_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "p6sba",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AMIBIOS 6 (071595) - Revision R3.1",
                .internal_name = "p6sba",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p6sba/SBAB21.ROM", "" }
            },
            {
                .name          = "AwardBIOS v4.60PGA - Revision 05/07/1999 (Leadtek WinFast 8000BX)",
                .internal_name = "8000bx",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p6sba/leadtek-8000bx-80000507.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    {
        .name           = "disable_apic",
        .description    = "Disable APIC",
        .type           = CONFIG_BINARY,
        .default_int    = 0,
        .default_string = NULL,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = { { 0 } }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t p6sba_device = {
    .name          = "Supermicro P6SBA",
    .internal_name = "p6sba",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = p6sba_config
};

int
machine_at_fscreferenz_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/fscreferenz/referenz.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    return ret;
}

int
machine_at_hpbrio845xx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/hpbrio845xx/qhv0501.rom",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x09, PCI_CARD_NORMAL, 	  4, 1, 2, 3); /* Slot 01 */
	pci_register_slot(0x0A, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 02 */
	pci_register_slot(0x0B, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 03 */
	pci_register_slot(0x0C, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Slot 04 */
	device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&pc87309_device, (void *) (PCX730X_PHOENIX_42 | PC87309_PC87309));
    device_add(&winbond_flash_w29c020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
	
    device_add(&lm78_al440lx_device); /* Probably NOT the correct HWM, but it works! */
    device_add(ics9xxx_get(ICS9250_08));

    return ret;
}

int
machine_at_idotexplora_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/idotexplora/65005E.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x09, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Slot 02 */
	pci_register_slot(0x10, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 03 */
	pci_register_slot(0x12, PCI_CARD_SOUND, 	  3, 4, 1, 2); /* Slot 04 */
	device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&it8671f_device);
    device_add(&winbond_flash_w29c020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
	
    device_add(&lm78_device);
    hwm_values.voltages[1]     = 1500; /* IN1 (unknown purpose, assumed Vtt) */
    hwm_values.fans[1]         = 3500;    /* unused */
    hwm_values.fans[2]         = 3300;    /* unused */
    hwm_values.temperatures[1] += 4; /* CPU offset */

    return ret;
}

int
machine_at_p6sba_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 0, 0);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      3, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&integrated_cpu_lapic_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
    device_add(&w83781d_device);   /* fans: CPU1, CPU2, Thermal Control; temperatures: unused, CPU1, CPU2 */
    hwm_values.voltages[1] = 1500; /* potentially Vtt; Leadtek BIOS calls it CPUi/o; Supermicro BIOS calls it CPU2 and reads a voltage this low as N/A */

    return ret;
}

static const device_config_t s1846_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "s1846",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AMIBIOS 6 (071595) - Revision 2.00.04",
                .internal_name = "s1846",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/s1846/bx46200f.rom", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision 2.00.0x (Tulip Vision Line TP90)",
                .internal_name = "tp90",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/s1846/1846TP90.BIN", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t s1846_device = {
    .name          = "Tyan Tsunami ATX",
    .internal_name = "s1846",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = s1846_config
};

int
machine_at_d1064_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d1064/omf.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Onboard */
	pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 04 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 03 */
	pci_register_slot(0x10, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 02 */
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37B80X | FDC37XXX7 | FDC37C93X_NO_NVR | FDC37XXXX_370));
    device_add(&amd_flash_29f002nbt_device);
    spd_register(SPD_TYPE_SDRAM, 0x70, 256);
    device_add(&w83781d_device);     /* fans: CPU, unused, unused; temperatures: unused, CPU, unused */
    hwm_values.temperatures[0] = 0;  /* unused */
    hwm_values.temperatures[1] += 4; /* CPU offset */
    hwm_values.temperatures[2] = 0;  /* unused */
    hwm_values.fans[1]         = 0;  /* unused */
    hwm_values.fans[2]         = 0;  /* unused */

    return ret;
}

int
machine_at_d1161_init(const machine_t *model)

{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();
	
	machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 0, 0); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x10, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x11, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x13, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 04 */
	pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 05 */
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&pc87309_device, (void *) (PCX730X_AMI | PC87309_PC87309));
	device_add(ics9xxx_get(ICS9248_39));
    device_add(&sst_flash_29ee020_device);
    {
        /* Ein-Prozessor-Verdrahtung wie bei der S2DGE (angenommen, nicht fuer dieses Board belegt). */
        static const ioapic_legacy_irq_routing_t irq_routing = {
            .irq_to_intin  = IOAPIC_LEGACY_IRQ_ROUTE_ISA,
            .pirq_to_intin = IOAPIC_PIRQ_ROUTE_82093AA
        };
        void *ioapic = device_add_params(&ioapic_validated_up_device,
                                         (void *) IOAPIC_TOPOLOGY_UP_APIC_DEFAULT);

        ioapic_set_legacy_irq_routing(ioapic, &irq_routing);
    }
	spd_register(SPD_TYPE_SDRAM, 0xF, 256);
	device_add(&lm78_device);
	device_add(&w83781d_device);
    hwm_values.voltages[1]     = 1500; /* IN1 (unknown purpose, assumed Vtt) */
    hwm_values.fans[1]         = 3500;    /* unused */
    hwm_values.fans[3]         = 3300;    /* unused */
    hwm_values.temperatures[0] -= 1;  /* unused */
	hwm_values.temperatures[1] -= 2;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */
	hwm_values.temperatures[3] -= 4;  /* unused */

    return ret;
}


static const device_config_t d1161_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "d1161",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "Version 1.16a Rev. 1.01.1161 (05/04/1999)", .internal_name = "d1161", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/d1161/amiboot.rom", "" } },
            { .name = "Version 2.00.00 Rev. 2.10.1161 (12/23/1999)", .internal_name = "d1161_dec99", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/d1161/amiboot_dec99.rom", "" } },
            { .name = "Version 2.00.01 Rev. 2.20.1161 (03/24/2000)", .internal_name = "d1161_mar00", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/d1161/amiboot_mar00.rom", "" } },
			{ .name = "Version 2.00.03 Rev. 2.30.1161 (08/11/2000)", .internal_name = "d1161_aug00", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/d1161/amiboot_aug00.rom", "" } },		  
            
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};



const device_t d1161_device = {
    .name          = "Siemens Celsius 620 (Tyan S1832DL OEM)",
    .internal_name = "d1161",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = d1161_config
};

int
machine_at_pcvl_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pcvl/bios.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
	pci_register_slot(0x03, PCI_CARD_NORMAL,      2, 3, 4, 1);
	pci_register_slot(0x05, PCI_CARD_NORMAL,      4, 1, 2, 3);
	pci_register_slot(0x06, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4);
	pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
	pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977TF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 256);
    device_add(&w83782d_device);     /* fans: CPU, unused, unused; temperatures: unused, CPU, unused */

    return ret;
}

int
machine_at_phantom_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/phantom/164309SW.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    pci_register_slot(0x06, PCI_CARD_NORMAL,      3, 0, 0, 0); /* Video? */
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 04 */
    pci_register_slot(0x10, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 03 */
    pci_register_slot(0x12, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   0, 0, 0, 0);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
	device_add_params(&fdc37c67x_device, (void *) (FDC37XXX2 | FDC37XXXX_370));
	device_add(ics9xxx_get(ICS9248_39));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
	device_add(&lm78_device);
    hwm_values.voltages[1]     = 1500; /* IN1 (unknown purpose, assumed Vtt) */
    hwm_values.fans[1]         = 3500;    /* unused */
    hwm_values.fans[2]         = 3300;    /* unused */
    hwm_values.temperatures[1] += 4; /* CPU offset */
    return ret;
}

int
machine_at_s1833d_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/s1833d/0AANG025.ROM",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 0, 0);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&pc87309_device, (void *) (PCX730X_AMI | PC87309_PC87309));
	device_add(ics9xxx_get(ICS9248_39));
    device_add(&sst_flash_29ee020_device);
	device_add(&ioapic_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
	device_add(&lm75_1_4a_device);
	device_add(&lm75_1_4a_device);
	device_add(&lm78_device);
    hwm_values.voltages[1]     = 1500; /* IN1 (unknown purpose, assumed Vtt) */
    hwm_values.fans[1]         = 3500;    /* unused */
    hwm_values.fans[2]         = 3300;    /* unused */
    hwm_values.temperatures[1] += 4; /* CPU offset */
    return ret;
}

int
machine_at_s1846_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_SOUND,       1, 0, 0, 0);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&pc87309_device, (void *) (PCX730X_AMI | PC87309_PC87309));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    if (sound_card_current[0] == SOUND_INTERNAL) {
        device_add(machine_get_snd_device(machine));
        device_add(&ct1297_device); /* no good pictures, but the marking looks like CT1297 from a distance */
    }

    return ret;
}

static const device_config_t vei8_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "6110zu",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v6.00PG - Revision 61100003 (beta)",
                .internal_name = "6110zu0003",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vei8/61100003.BIN", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision R804",
                .internal_name = "6110zu",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vei8/r804.bin", "" }
            },
            {
                .name          = "AwardBIOS v6.00PG - Revision QHW.10.01 (HP Sherwood-B)",
                .internal_name = "vei8",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/vei8/QHW1001.BIN", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t vei8_device = {
    .name          = "MiTAC/Trigon 6110Zu",
    .internal_name = "vei8",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = vei8_config
};

int
machine_at_tp90_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/tp90/1846TP90.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_SOUND,       1, 0, 0, 0);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&pc87309_device, (void *) (PCX730X_AMI | PC87309_PC87309));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    if (sound_card_current[0] == SOUND_INTERNAL) {
        device_add(machine_get_snd_device(machine));
        device_add(&ct1297_device); /* no good pictures, but the marking looks like CT1297 from a distance */
    }

    return ret;
}

/* i440ZX */
int
machine_at_vei8_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440zx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37M60X | FDC37XXX2 | FDC37XXXX_370));
    device_add(&sst_flash_29ee020_device); /* assumed */
    spd_register(SPD_TYPE_SDRAM, 0x3, 256);

    return ret;
}

int
machine_at_ergoproet_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ergoproet/6zma_13m.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
	pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,	  1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x0E, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x10, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x12, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x14, PCI_CARD_SOUND,       3, 4, 1, 2); /* Slot 04 */
    device_add(&i440zx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_29ee020_device);
    spd_register(SPD_TYPE_SDRAM, 0x3, 512);
	
	
    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(&es1373_onboard_device);
	
    return ret;
}

int
machine_at_med9901_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/med9901/med9901.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
	pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,	  1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x0E, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x10, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x12, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x14, PCI_CARD_SOUND,       3, 4, 1, 2); /* Slot 04 */
    device_add(&i440zx_device);
    device_add(&piix4e_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x3, 512);
	
	
    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(&es1373_onboard_device);
	
    return ret;
}

int
machine_at_d1115_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d1115/omf.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x0A, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Onboard */
	pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 04 */
    device_add(&i440zx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37B80X | FDC37XXX7 | FDC37C93X_NO_NVR | FDC37XXXX_370));
    device_add(&amd_flash_29f002nbt_device);
    spd_register(SPD_TYPE_SDRAM, 0x70, 256);
    return ret;
}

int
machine_at_d1156_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d1156/omf.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x0D, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Onboard */
	pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 04 */
	pci_register_slot(0x0F, PCI_CARD_NORMAL,      4, 1, 2, 3); /* Slot 03 */
	pci_register_slot(0x10, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 02 */
    device_add(&i440zx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37B80X | FDC37XXX7 | FDC37C93X_NO_NVR | FDC37XXXX_370));
    device_add(&amd_flash_29f002nbt_device);
    spd_register(SPD_TYPE_SDRAM, 0x70, 256);
    return ret;
}

int
machine_at_hn440zx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/hn440zx/164845sw.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
	pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,	  1, 2, 3, 4);
	pci_register_slot(0x06, PCI_CARD_NORMAL, 	  3, 0, 0, 0); /* probably ESS Solo-1 */
	pci_register_slot(0x0E, PCI_CARD_NORMAL, 	  4, 1, 2, 3); /* Slot 01 */
	pci_register_slot(0x10, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 02 */
	pci_register_slot(0x12, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 03 */
	pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 04 */
    device_add(&i440zx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX7 | FDC37XXXX_370));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
	device_add(&w83781d_device);
    hwm_values.voltages[1]     = 1500; /* IN1 (unknown purpose, assumed Vtt) */
    hwm_values.fans[1]         = 3500;    /* unused */
    hwm_values.fans[3]         = 3300;    /* unused */
    hwm_values.temperatures[0] -= 0;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */
	
	
    return ret;
}

int
machine_at_in440_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/in440/164845sw.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
	pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,	  1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x06, PCI_CARD_NORMAL, 	  3, 0, 0, 0); /* probably ESS Solo-1 */
	pci_register_slot(0x0E, PCI_CARD_NORMAL, 	  4, 1, 2, 3); /* Slot 01 */
	pci_register_slot(0x10, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 02 */
	pci_register_slot(0x12, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 03 */
	pci_register_slot(0x14, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 04 */
    device_add(&i440zx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37c67x_device, (void *) (FDC37XXX7));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
	device_add(&w83781d_device);
    hwm_values.voltages[1]     = 1500; /* IN1 (unknown purpose, assumed Vtt) */
    hwm_values.fans[1]         = 3500;    /* unused */
    hwm_values.fans[3]         = 3300;    /* unused */
    hwm_values.temperatures[0] -= 0;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */
	
	
    return ret;
}

static void
machine_at_ms6168_common_init(const machine_t *model)
{
    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_SOUND,       3, 4, 1, 2);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440zx_device);
    device_add(&piix4e_device);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(&voodoo_3_2000_agp_onboard_8m_device);

    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x3, 256);

    if (sound_card_current[0] == SOUND_INTERNAL) {
        device_add(machine_get_snd_device(machine));
        device_add(&cs4297_device);
    }
}

int
machine_at_ms6168_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ms6168/w6168ims.130",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ms6168_common_init(model);

    return ret;
}

int
machine_at_borapro_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/borapro/MS6168V2.50",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ms6168_common_init(model);

    return ret;
}

/* SMSC VictoryBX-66 */
int
machine_at_atc6310bxii_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/atc6310bxii/6310s102.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&i440bx_device);
    device_add(&slc90e66_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    return ret;
}

/* VIA Apollo Pro */
int
machine_at_ficka6130_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ficka6130/qa4163.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4);
    pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&via_apro_device);
    device_add(&via_vt82c596a_device);
    device_add_params(&w83877_device, (void *) (W83877TF | W83877_3F0));
    device_add(&sst_flash_29ee020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    return ret;
}

/* VIA Apollo Pro 133 */
static const device_config_t p3v133_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "p3v133",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "Award Medallion BIOS v6.0 - Revision 1001a",
                .internal_name = "p3v133_1001a",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p3v133/p3v133a1.awd", "" }
            },
            {
                .name          = "Award Medallion BIOS v6.0 - Revision 1002",
                .internal_name = "p3v133",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p3v133/p3v13302.awd", "" }
            },
            {
                .name          = "Award Medallion BIOS v6.0 - Revision 1003 Beta 002",
                .internal_name = "p3v133_1003b002",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p3v133/1003.002", "" }
            },
            {
                .name          = "Award Medallion BIOS v6.0 - Revision 0.18 (HP NetServer E200)",
                .internal_name = "p3v133_hp018",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/p3v133/SST39SF020A-01.BIN", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t p3v133_device = {
    .name          = "ASUS P3V133",
    .internal_name = "p3v133",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = p3v133_config
};

/* VIA Apollo Pro 133 */
int
machine_at_m6vbe_init(const machine_t *model)

{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();
	
	machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 4); /* Onboard */
	pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x09, PCI_CARD_NORMAL,      2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2); /* Slot 03 */
	/*pci_register_slot(0x0B, PCI_CARD_NORMAL,    4, 1, 2, 3); Assumed Slot for the ESS Solo-1 Onboard Sound Card. Board only has 3 PCI Slots */
    device_add(&via_apro133_device);
    device_add(&via_vt82c596a_device);
    device_add_params(&fdc37mx0x_nokbc_device, (void *) (FDC37M60X | FDC37XXX2 | FDC37C93X_NO_NVR));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256); 

    return ret;
}

static const device_config_t m6vbe_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "tbird_apr00",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
			{ .name = "Version 4.51PG Rev. VBE0226B (02/23/1999)", .internal_name = "m6vbe_feb99", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/m6vbe/m6vbe_feb99.bin", "" } },
			{ .name = "Version 4.51PG Rev. VBE0706A (07/06/1999)", .internal_name = "m6vbe_jul99", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/m6vbe/m6vbe_jul99.bin", "" } },
			{ .name = "Version 4.51PG Rev. VBE-A 1206A (11/18/1999, released 12/06/1999)", .internal_name = "m6vbe_dec99", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/m6vbe/m6vbe_dec99.bin", "" } },
			{ .name = "Version 4.51PG Rev. VBE-A 0323B (03/23/2000)", .internal_name = "m6vbe_mar00", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/m6vbe/m6vbe_mar00.bin", "" } },  			  
            { .name = "Version 4.51PG Rev. VBE-A 0407A (11/29/1999, released 04/07/2000)", .internal_name = "tbird_apr00", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/m6vbe/tbird_apr00.bin", "" } },
            { .name = "Version 4.51PG Rev. VBE0727 FSC (07/27/2000)", .internal_name = "tbird_jul00", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/m6vbe/tbird_jul00.bin", "" } },	  
            
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};



const device_t m6vbe_device = {
    .name          = "Biostar M6VBE",
    .internal_name = "m6vbe",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = m6vbe_config
};

int
machine_at_ficvb601v_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ficvb601v/Qf6132s.rom",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
	pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 3, 4); /* Onboard */
	pci_register_slot(0x08, PCI_CARD_NORMAL,      1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x09, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0A, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x0B, PCI_CARD_NORMAL, 	  4, 1, 2, 3); /* Slot 04 */
	pci_register_slot(0x0C, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Slot 05 */
    device_add(&via_apro_device);
    device_add(&via_vt82c596a_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
	device_add(&w83782d_device);     /* fans: Chassis, CPU, Power; temperatures: MB, unused, CPU */
    hwm_values.temperatures[1] = 0;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */

    return ret;
}

int
machine_at_med9901via_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/med9901via/med9901via.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
	pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,	  1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x0E, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x10, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x12, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
	pci_register_slot(0x14, PCI_CARD_SOUND,       3, 4, 1, 2);  /* Slot 04 */
    device_add(&via_apro_device);
    device_add(&via_vt82c596a_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(&intel_flash_bxt_device);
    spd_register(SPD_TYPE_SDRAM, 0x3, 512);
	
	
    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(&es1373_onboard_device);
	
    return ret;
}

int
machine_at_p3v133_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x04, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&via_apro133_device);
    device_add_params(&via_vt82c596b_device, (void *) VIA_PIPC_NO_KBC);
    /* PANSWOUT# goes to the south bridge's PWRBTN# input. */
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR | W83977_PANSWOUT_PWRBTN));
    device_add(ics9xxx_get(ICS9248_39));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 512);
    device_add(&w83781d_device);     /* fans: Chassis, CPU, Power; temperatures: MB, unused, CPU */
    hwm_values.temperatures[1] = 0;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */

    return ret;
}

int
machine_at_pwaavnv_init(const machine_t *model)
{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x14, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x03, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x04, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x05, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x06, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0A, PCI_CARD_VIDEO,       4, 0, 0, 0);
	pci_register_slot(0x0C, PCI_CARD_SOUND,       1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 0, 0);

    device_add(&via_apro133_device);
    device_add(&via_vt82c686a_device); /* fans: CPU1, CPU2; temperatures: CPU, System, unused */
    device_add(ics9xxx_get(ICS9250_18));
    device_add(&amd_flash_29f020a_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 384);
    hwm_values.temperatures[0] += 2; /* CPU offset */
    hwm_values.temperatures[1] += 2; /* System offset */
    hwm_values.temperatures[2] = 0;  /* unused */
	
	video_reset(gfxcard[0]);
	
	if (fdc_current[0] == FDC_INTERNAL) {
        fdd_set_turbo(&drives[0], 1);
        fdd_set_turbo(&drives[1], 1);
    }

    return ret;
}

static const device_config_t pwaavnv_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "pwaavnv_jul99",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "BIOS (07/30/1999)", .internal_name = "pwaavnv_jul99", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/pwaavnv/rompaq.bin", "" } },
            { .name = "BIOS (10/13/1999)", .internal_name = "pwaavnv_oct99", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/pwaavnv/rompaq1.bin", "" } },
            
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};



const device_t pwaavnv_device = {
    .name          = "Compaq Presario 5700 Series",
    .internal_name = "pwaanv",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = pwaavnv_config
};

int
machine_at_ficka31_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ficka31/Ka31-411.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0); /* Onboard */
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4); /* Onboard */
	pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 3, 4); /* Onboard */
	pci_register_slot(0x08, PCI_CARD_NORMAL, 	  1, 2, 3, 4); /* Slot 01 */
	pci_register_slot(0x09, PCI_CARD_NORMAL, 	  2, 3, 4, 1); /* Slot 02 */
	pci_register_slot(0x0A, PCI_CARD_NORMAL, 	  3, 4, 1, 2); /* Slot 03 */
    device_add(&via_apro133_device);
    device_add(&via_vt82c686a_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(ics9xxx_get(ICS9248_39));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 512);
    device_add(&w83781d_device);     /* fans: Chassis, CPU, Power; temperatures: MB, unused, CPU */
    hwm_values.temperatures[1] = 0;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */

    return ret;
}

int
machine_at_e200_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/e200/SST39SF020A-01.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x04, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&via_apro133_device);
    device_add(&via_vt82c596b_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(ics9xxx_get(ICS9248_39));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 512);
    device_add(&w83781d_device);     /* fans: Chassis, CPU, Power; temperatures: MB, unused, CPU */
    hwm_values.temperatures[1] = 0;  /* unused */
    hwm_values.temperatures[2] -= 3; /* CPU offset */

    return ret;
}

int
machine_at_aptiva2178_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/aptiva2178/BIOS.ROM",
                           0x00080000, 524288, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x02, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      3, 4, 1, 2);

    device_add(&via_apro133_device);
    device_add(&via_vt82c596b_device);
    device_add(&sst_flash_39sf040_device);
	device_add_params(&fdc37mx0x_nokbc_device, (void *) (FDC37M70X | FDC37XXX3 | FDC37C93X_NO_NVR | FDC37XXXX_370));
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);

    return ret;
}

static const device_config_t ms6199va_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "ms6199va",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AwardBIOS v4.51PG - Revision 3.5",
                .internal_name = "ms6199va",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6199va/w6199vms.350", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 2.0 (Compaq)",
                .internal_name = "ms6199va_200",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6199va/W6199VC8.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 2.0 (Compaq, patched for large drives)",
                .internal_name = "ms6199va_200p",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6199va/W6199VC8.PCD", "" }
            },
            {
                .name          = "AwardBIOS v4.51PG - Revision 3.7 (Packard Bell)",
                .internal_name = "ms6199va_370",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/ms6199va/w6199VP2.370", "" }
            },
            { .files_no = 0 }
        }
    },
    {
        .name           = "enable_hwm",
        .description    = "Hardware Monitor",
        .type           = CONFIG_BINARY,
        .default_string = NULL,
        .default_int    = 1,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = { { 0 } }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t ms6199va_device = {
    .name          = "MSI MS-6199VA",
    .internal_name = "ms6199va",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = ms6199va_config
};

int
machine_at_ms6199va_init(const machine_t *model)
{
    int         ret = 0;
    uint8_t     enable_hwm;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    enable_hwm = machine_get_config_int("enable_hwm");
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 3, 4);
    pci_register_slot(0x0C, PCI_CARD_SOUND,       3, 4, 1, 2);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x12, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      2, 1, 4, 3);
    pci_register_slot(0x14, PCI_CARD_NORMAL,      2, 1, 4, 3);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&via_apro133a_device);
    device_add_params(&via_vt82c596b_device, (void *) VIA_PIPC_NO_KBC);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(&winbond_flash_w29c020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 512);

    /* The W83782D Hardware Monitor on this board is optional. */
    if (enable_hwm) {
        device_add(&w83782d_device); /* fans: Chassis, Power, CPU; temperatures: System, CPU, unused */
        hwm_values.temperatures[2] = 0; /* unused */
    }

    if (sound_card_current[0] == SOUND_INTERNAL) {
        device_add(machine_get_snd_device(machine));
        device_add(&w83971d_device);
    }

    return ret;
}

/* VIA Apollo Pro 133A */
int
machine_at_s61_init(const machine_t *model)
{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("vendor"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 1, 2, 3, 4);
	pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 3, 4);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    
    device_add(&via_apro133a_device);
    device_add(&via_vt82c686a_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(ics9xxx_get(ICS9250_18));
    device_add(&winbond_flash_w29c020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 256);
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(&ad1881_device);

    return ret;
}

static const device_config_t s61_config[] = {
    // clang-format off
    {
        .name = "vendor",
        .description = "Vendor",
        .type = CONFIG_BIOS,
        .default_string = "apower",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "AcerPower", .internal_name = "apower", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/s61/S6101F0.bin", "" } },
            { .name = "Aspire", .internal_name = "aspire", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/s61/S6103F2C.bin", "" } },
			{ .name = "AOpen", .internal_name = "aopen", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/s61/mx64100.bin", "" } },		  			  
            
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};



const device_t s61_device = {
    .name          = "Acer S61",
    .internal_name = "s61",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = s61_config
};

/* VIA Apollo Pro 133A */
int
machine_at_p3v4x_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p3v4x/1006.004",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x04, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0A, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0C, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&via_apro133a_device);
    device_add_params(&via_vt82c596b_device, (void *) VIA_PIPC_NO_KBC);
    /* PANSWOUT# goes to the south bridge's PWRBTN# input. */
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR | W83977_PANSWOUT_PWRBTN));
    device_add(ics9xxx_get(ICS9250_18));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0xF, 1024);
    device_add(&as99127f_device); /* fans: Chassis, CPU, Power; temperatures: MB, JTPWR, CPU */

    return ret;
}

int
machine_at_gt694va_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/gt694va/21071100.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 0, 0, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_SOUND,       4, 1, 2, 3); /* assumed */
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x11, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x13, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);
    device_add(&via_apro133a_device);
    device_add(&via_vt82c596b_device);
    device_add_params(&w83977_device, (void *) (W83977EF | W83977_AMI | W83977_NO_NVR));
    device_add(&sst_flash_39sf020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 1024);
    device_add(&w83782d_device);       /* fans: CPU, unused, unused; temperatures: System, CPU1, unused */
    hwm_values.voltages[1]     = 1500; /* IN1 (unknown purpose, assumed Vtt) */
    hwm_values.fans[0]         = 4500; /* BIOS does not display <4411 RPM */
    hwm_values.fans[1]         = 0;    /* unused */
    hwm_values.fans[2]         = 0;    /* unused */
    hwm_values.temperatures[2] = 0;    /* unused */

    if (sound_card_current[0] == SOUND_INTERNAL) {
        device_add(machine_get_snd_device(machine));
        device_add(&cs4297_device); /* no good pictures, but the marking looks like CS4297 from a distance */
    }

    return ret;
}

/* SiS 5600 */
int
machine_at_p6f99_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p6f99/99-8.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1 | FLAG_TRC_CONTROLS_CPURST);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0C, PCI_CARD_SOUND,       2, 3, 4, 1);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x02, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&sis_5600_device);
    device_add(&it8661f_device);
    device_add(&winbond_flash_w29c020_device);

    if (sound_card_current[0] == SOUND_INTERNAL) {
        device_add(machine_get_snd_device(machine));
        device_add(&ct1297_device);
    }

    return ret;
}

int
machine_at_m747_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/m747/990521.rom",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1 | FLAG_TRC_CONTROLS_CPURST);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x02, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&sis_5600_device);
    device_add(&it8661f_device);
    device_add(&winbond_flash_w29c020_device);

    return ret;
}

/* SiS 620 */
static const device_config_t m748mr_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "m748mr",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AMIBIOS 6 (071595) - Revision 01/25/1999S",
                .internal_name = "m748mr_0125",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/m748mr/01251999s.bin", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision 02/23/1999S",
                .internal_name = "m748mr_0223",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/m748mr/990223s.rom", "" }
            },
            {
                .name          = "AMIBIOS 6 (071595) - Revision 07/02/1999S",
                .internal_name = "m748mr",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/m748mr/990702s.rom", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t m748mr_device = {
    .name          = "PC Chips M748MR",
    .internal_name = "m748mr",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = m748mr_config
};

int
machine_at_m748mr_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1 | FLAG_TRC_CONTROLS_CPURST);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x01, PCI_CARD_SOUTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x0F, PCI_CARD_SOUND,       2, 0, 0, 0);
    pci_register_slot(0x10, PCI_CARD_MODEM,       3, 0, 0, 0);
    pci_register_slot(0x09, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0B, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x02, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&sis_620_device);
    device_add(&it8661f_device); /* functionally identical to the IT8670F */
    device_add(&winbond_flash_w29c020_device);

    /* Voltage values for the SiS 5595 DAM */
    hwm_values.voltages[0]  = 2800; /* 5V */
    hwm_values.voltages[1]  = 3300; /* 3.3V */
    hwm_values.voltages[2]  = 2450; /* 2.5V */
    hwm_values.voltages[3] -= 1000; /* Vcore */
    hwm_values.voltages[4]  = -835; /* CPU temperature */

    if ((gfxcard[0] == VID_INTERNAL) && machine_get_vid_device(machine))
        device_add(machine_get_vid_device(machine));

    if (sound_card_current[0] == SOUND_INTERNAL)
        device_add(machine_get_snd_device(machine));

    return ret;
}

/* Siemens/Fujitsu Siemens D1107: Intel 440BX + PIIX4E, SMSC FDC37M70x,
   PhoenixBIOS 4.06 (256 KB). Systemmanagement ueber den FSC-Controller
   "Hermes" am SMBus (Adresse 0x73). */
static const device_config_t d1107_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "d1107",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "PhoenixBIOS 4.06 Rev. 1.15.1107",
                .internal_name = "d1107",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 262144,
                .files         = { "roms/machines/d1107/omf.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t d1107_device = {
    .name          = "Siemens D1107",
    .internal_name = "d1107",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = d1107_config
};

int
machine_at_d1107_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000c0000, 262144, 0);
    device_context_restore();

    machine_at_common_init(model);

    pci_init(PCI_CONFIG_TYPE_1);
    pci_register_slot(0x00, PCI_CARD_NORTHBRIDGE, 0, 0, 0, 0);
    pci_register_slot(0x07, PCI_CARD_SOUTHBRIDGE, 1, 2, 3, 4);
    pci_register_slot(0x0D, PCI_CARD_NORMAL,      1, 2, 3, 4);
    pci_register_slot(0x0E, PCI_CARD_NORMAL,      2, 3, 4, 1);
    pci_register_slot(0x0F, PCI_CARD_NORMAL,      3, 4, 1, 2);
    pci_register_slot(0x10, PCI_CARD_NORMAL,      4, 1, 2, 3);
    pci_register_slot(0x01, PCI_CARD_AGPBRIDGE,   1, 2, 3, 4);

    device_add(&i440bx_device);
    device_add(&piix4e_device);
    device_add_params(&fdc37mx0x_device, (void *) (FDC37M70X | FDC37XXX7 | FDC37C93X_NO_NVR | FDC37XXXX_370));
    device_add(&sst_flash_29ee020_device);
    spd_register(SPD_TYPE_SDRAM, 0x7, 384);
    device_add(&fsc_hermes_device);

    return ret;
}

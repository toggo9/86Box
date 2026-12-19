/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Implementation of Socket 3 machines.
 *
 * Authors: Miran Grca, <mgrca8@gmail.com>
 *
 *          Copyright 2016-2025 Miran Grca.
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
#include <86box/timer.h>
#include <86box/io.h>
#include <86box/device.h>
#include <86box/chipset.h>
#include <86box/keyboard.h>
#include <86box/mem.h>
#include <86box/nvr.h>
#include <86box/pci.h>
#include <86box/dma.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/fdc_ext.h>
#include <86box/gameport.h>
#include <86box/pic.h>
#include <86box/pit.h>
#include <86box/rom.h>
#include <86box/sio.h>
#include <86box/spd.h>
#include <86box/hdc.h>
#include <86box/port_6x.h>
#include <86box/port_92.h>
#include <86box/video.h>
#include <86box/flash.h>
#include <86box/scsi.h>
#include <86box/scsi_ncr53c8xx.h>
#include <86box/hwm.h>
#include <86box/machine.h>
#include <86box/plat_unused.h>
#include <86box/sound.h>

/* ACC 2168 */
int
machine_at_pb430_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pb430/PB430-Dump-2.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add(&acc3221_device);
    device_add(&acc2168_device);

    device_add(&phoenix_486_jumper_pb430_device);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

/* ALi M1429G */
int
machine_at_atc1762_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/atc1762/atc1762.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&ali1429g_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_acera1_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/acera1/a1-r26-649899719899b635096390.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&ali1429_device);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add_params(&pc87310_device, (void *) (PC87310_ALI));

    return ret;
}


int
machine_at_acera2_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/acera2/p28f010-acer-a2-v20-r03-g2-68c3b5cc94650020760877.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&ali1429_device);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add_params(&fdc37c6xx_device, (void *) FDC37C665);
    device_add(&ide_ali5213_device);

    return ret;
}

static const device_config_t acera1g_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "acera1g_mar94",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "Core Version V1.2 Version R4.0 (03/15/1994)", .internal_name = "acera1g_mar94", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/acera1g/acera1g_mar94.bin", "" } },
            { .name = "Core Version V2.0 Version R01-E0 (07/20/1994)", .internal_name = "acera1g_jul94", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/acera1g/acera1g_jul94.bin", "" } },
			  { .name = "Core Version V2.0 Version R02-F0 (10/05/1994)", .internal_name = "acera1g_oct94", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/acera1g/4alo001.bin", "" } },  	
			{ .name = "Core Version V2.0 Version R02-A3 (12/12/1994)", .internal_name = "acera1g_dec94", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/acera1g/acera1g_dec94.bin", "" } },
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};

const device_t acera1g_device = {
    .name          = "Acer A1G",
    .internal_name = "acera1g",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = acera1g_config
};

int
machine_at_acera1gx_init(const machine_t *model)
{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("vendor"), 0);
    ret = bios_load_linear(fn, 0x000e0000, 131072, 0);
    device_context_restore();

    machine_at_common_init(model);
    device_add(&ali1429_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add_params(&fdc37c6xx_device, (void *) FDC37C665);
    device_add(&ide_ali5213_device);

    return ret;
}

static const device_config_t acera1gx_config[] = {
    // clang-format off
    {
        .name = "vendor",
        .description = "Vendor",
        .type = CONFIG_BIOS,
        .default_string = "acer",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "Acer", .internal_name = "acer", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/acera1gx/Acer A1Gx 2.0 BIOS.bin", "" } },
            { .name = "ICL", .internal_name = "icl", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/acera1gx/a1gx-r02-68428b0a2cd00654965599.bin", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};

const device_t acera1gx_device = {
    .name          = "Acer A1GX",
    .internal_name = "acera1gx",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = acera1gx_config
};

int
machine_at_acera1gx2_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/acera1gx2/Acer.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&ali1429_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add_params(&fdc37c6xx_device, (void *) FDC37C665);
    device_add(&ide_ali5213_device);

    return ret;
}

int
machine_at_alrexpressvl_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/alrexpressvl/ALR-R2A3.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&ali1429g_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add_params(&pc87310_device, (void *) (PC87310_ALI));

    return ret;
}

int
machine_at_acerv20486aio_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/acerv20486aio/ACERV20.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&ali1429g_device);

    device_add(&sst_flash_29ee010_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add_params(&pc87310_device, (void *) (PC87310_ALI));
	device_add(&ide_ali5213_device);

    return ret;
}

int
machine_at_magiabl2463_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/magiabl2463/Magitronics_BL-2463-DragonBIOS.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&ali1429_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_ecsal486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ecsal486/ECS_AL486.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&ali1429g_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_ap4100aa_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ap4100aa/M27C512DIP28.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&ali1429g_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add(&ide_vlb_device);
    device_add_params(&um866x_device, (void *) (uintptr_t) UM8663BF);

    return ret;
}

/* Contaq 82C596A */
int
machine_at_4gpv5_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/4gpv5/4GPV5.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&contaq_82c596a_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

/* Contaq 82C597 */
int
machine_at_greenb_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/greenb/4gpv31-ami-1993-8273517.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&contaq_82c597_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

/* OPTi 499 */
int
machine_at_xenon_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/xenon/addx-bios-7-71-i28f001-697f985a28c63172597150.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti499_device);
	
	device_add_params(&fdc37c6xx_device, (void *) FDC37C661);
	
	device_add(machine_get_ide_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
    return ret;
}

int
machine_at_cobalt_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/cobalt/Cobalt_2.3.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti499_device);
    device_add(machine_get_ide_device(machine));
    device_add(&ide_isa_sec_device);
    device_add_params(&fdc37c6xx_device, (void *) FDC37C665);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

/* OPTi 496 */

int
machine_at_decpclp_init(const machine_t *model)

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

    device_add(&opti498_device);
	device_add(&opti602_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&pc873xx_device, (void *) (PCX730X_26E));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}


static const device_config_t decpclp_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "decpclp_v108",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "PhoenixBIOS A486 Revision 1.08", .internal_name = "decpclp_v108", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/decpclp/decpclp_v108.bin", "" } },
			{ .name = "PhoenixBIOS A486 Revision 1.20", .internal_name = "decpclp_v120", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/decpclp/decpclp_v120.bin", "" } },
			{ .name = "PhoenixBIOS A486 Revision 1.22", .internal_name = "decpclp_v122", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/decpclp/decpclp_v122.bin", "" } },
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};


const device_t decpclp_device = {
    .name          = "DEC DECpc LP",
    .internal_name = "decpc_lp",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = decpclp_config
};

/* OPTi 802(G) */
int
machine_at_globalyst525_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/globalyst525/bios.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add(machine_get_ide_device(machine));
    
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add(&opti802g_device);
    device_add(&opti602_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C665 | FDC37C6XX_IDE_PRI));
	device_add(machine_get_ide_device(machine));

    return ret;
}

int
machine_at_ibmaptiva486c2_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ibmaptiva486c2/CSI_CAT28F010_2168C2_11H2337_CS8700.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add(machine_get_ide_device(machine));
    
	if (gfxcard[0] == VID_INTERNAL)
        device_add(&gd5430_onboard_vlb_device);

    device_add(&opti802g_device);
    device_add(&opti602_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C665));

    return ret;
}

int
machine_at_ibmpc330_type6571_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ibmpc330_type6571/11h2236-1994-ibm-corp-m28f101-6798054e7382c844008182.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add(machine_get_ide_device(machine));
    
	if (gfxcard[0] == VID_INTERNAL)
        device_add(&gd5430_onboard_vlb_device);

    device_add(&opti802g_device);
    device_add(&opti602_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C665 | FDC37C6XX_IDE_PRI));
	device_add(machine_get_ide_device(machine));
	device_add(&intel_flash_bxt_device);

    return ret;
}

int
machine_at_hippodcaii486_init(const machine_t *model)

{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), 0);
    ret = bios_load_linear(fn, 0x000f0000, 65536, 0);
    device_context_restore();
	
	machine_at_common_init(model);

    device_add(&opti802g_device);
	device_add(&opti602_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}


static const device_config_t hippodcaii486_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "hippodcaii486_ami",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "AMIBIOS (09/28/94)", .internal_name = "hippodcaii486_ami", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/hippodcaii486/H2433.AMI", "" } },
			{ .name = "AwardBIOS (10/27/94)", .internal_name = "hippodcaii486_award", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/hippodcaii486/HV2433.AWA", "" } },
			{ .name = "Mr BIOS (01/16/95)", .internal_name = "hippodcaii486_mrjan95", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/hippodcaii486/OPTI4C1.BIN", "" } },
			{ .name = "Mr BIOS (06/20/95)", .internal_name = "hippodcaii486_mrjun95", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/hippodcaii486/DCA2MR31.ROM", "" } },
			{ .name = "Mr BIOS (11/28/95)", .internal_name = "hippodcaii486_mrnov95", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/hippodcaii486/DCA2321.BIN", "" } },
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};


const device_t hippodcaii486_device = {
    .name          = "Octek Hippo DCA II 486",
    .internal_name = "hippodcaii486",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = hippodcaii486_config
};

/* OPTi 895 */
static const device_config_t j403tg_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "403tg",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AMI WinBIOS (121593)",
                .internal_name = "403tg",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/403tg/J403TGRevD.BIN", "" }
            },
            {
                .name          = "AwardBIOS v4.50G",
                .internal_name = "403tg_award",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/403tg/403TG.BIN", "" }
            },
            {
                .name          = "MR BIOS V2.02",
                .internal_name = "403tg_mr",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/403tg/MRBiosOPT895.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t j403tg_device = {
    .name          = "Jetway J-403TG",
    .internal_name = "403tg",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = j403tg_config
};

int
machine_at_403tg_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    int nvr_hack = !strcmp(device_get_config_bios("bios"), "403tg");
    fn           = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret          = bios_load_linear(fn, 0x000f0000, 65536, 0);

    machine_at_common_init(model);
    device_add_params(&nvr_at_device, (void *) (uintptr_t) (nvr_hack ? (NVR_AMI_1994) : (NVR_AT)));

    device_add(&opti895_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_hyundaisolomon486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/hyundaisolomon486/AMIBIOS_Hyundai_Solomon_486SX33HMz_ORG.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;
	
	memcpy(&rom[0x00020000], rom, 131072);

    machine_at_common_init(model);
    device_add(machine_get_ide_device(machine));

    device_add(&opti895_device);
    device_add(&opti601_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&w837x7_device, (void *) (W83777F | W837X7_KEY_89));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	if (gfxcard[0] != VID_INTERNAL) {
        for (uint16_t i = 0; i < 32768; i++)
            rom[i] = mem_readb_phys(0x000c0000 + i);
    }
    mem_mapping_set_addr(&bios_mapping, 0x0c0000, 0x40000);
    mem_mapping_set_exec(&bios_mapping, rom);

    return ret;
}

int
machine_at_ergoproe240_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ergoproe240/B48_H.LDB",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&ide_vlb_2ch_device);

    device_add(&opti895_device);
    device_add(&opti602_ergopro_device);
	
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C663 | FDC37C6XX_IDE_PRI));
    device_add(&intel_flash_bxt_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_ih4077d_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ih4077d/r1-01-mx27c512-at-dip28-66ddfed8cf07c059580779.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(machine_get_ide_device(machine));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(&gd5428_onboard_device);

    device_add(&opti895_device);
    device_add(&opti602_device);
    device_add(&opti822_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c6xx_device, (void *) FDC37C665);

    return ret;
}

/* SiS 461 */
int
machine_at_acerv10_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/acerv10/ALL.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&acerv10_device);

    device_add(&sis_85c461_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add(&ide_isa_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    if ((scsi_card_current[0] == SCSI_CARD_INTERNAL) && machine_get_scsi_device(machine))
        device_add(machine_get_scsi_device(machine));

    return ret;
}

/* SiS 471 */
static const device_config_t win471t_config[] = {
    // clang-format off
    {
        .name        = "cache_size",
        .description = "External cache",
        .type        = CONFIG_SELECTION,
        .default_int = 3,
        .selection   = {
            { .description = "128 KB",  .value = 2 },
            { .description = "256 KB",  .value = 3 },
            { .description = "512 KB",  .value = 4 },
            { .description = "1 MB",    .value = 5 },
            { .description = "" }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t win471t_device = {
    .name          = "ABIT AB-AH4T",
    .internal_name = "win471t",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = win471t_config
};

int
machine_at_decpclpxplus_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/decpclpxplus/BGLPXG04.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;
	
	machine_at_common_init(model);
    device_add(&sis_85c461_device);
    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C665 | FDC37C6XX_IDE_PRI));
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_xps486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/xps486/xps486.rom",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add(&sis_85c461_device);
	device_add_params(&fdc37c6xx_device, (void *) (FDC37C665 | FDC37C6XX_IDE_PRI));
    device_add(&sst_flash_29ee010_device);
	device_add(machine_get_ide_device(machine));
	return ret;
}

int
machine_at_jx30g04p_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/jx30g04p/Gjx30.bin",
							0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add(&sis_85c461_device);
	device_add_params(&fdc37c6xx_device, (void *) FDC37C665);
	device_add(machine_get_ide_device(machine));
	device_add(&intel_flash_bxt_device);
	return ret;
}

int
machine_at_jx30vlbus_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/jx30vlbus/JX30-6.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add(&sis_85c461_device);
	device_add_params(&fdc37c6xx_device, (void *) (FDC37C665 | FDC37C6XX_IDE_PRI));
	device_add(machine_get_ide_device(machine));
	return ret;
}

int
machine_at_jx30gcvlbus_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/jx30gcvlbus/GC-02.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add(&sis_85c461_device);
	device_add_params(&fdc37c6xx_device, (void *) (FDC37C665 | FDC37C6XX_IDE_PRI));
	device_add(machine_get_ide_device(machine));
	return ret;
}

int
machine_at_lpx30wb_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear_inverted("roms/machines/lpx30wb/LPX-03.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add(&sis_85c461_device);
	device_add_params(&fdc37c6xx_device, (void *) (FDC37C665 | FDC37C6XX_IDE_PRI));
	device_add(machine_get_ide_device(machine));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	return ret;
}

int
machine_at_mpower4_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear_inverted("roms/machines/mpower4/MPW4-09.bin",
									0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add(&sis_85c461_device);
	device_add_params(&fdc37c6xx_device, (void *) FDC37C665);
	device_add(machine_get_ide_device(machine));
	device_add(&intel_flash_bxt_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	return ret;
}

int
machine_at_amadeus_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/amadeus/Trigem 486P BIOS.BIN",
							0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add(&sis_85c461_device);
	device_add_params(&fdc37c6xx_device, (void *) (FDC37C651 | FDC37C6XX_IDE_PRI));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	return ret;
}

static void
machine_at_sis_85c471_common_init(const machine_t *model)
{
    machine_at_common_init(model);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&sis_85c471_device);
}

int
machine_at_win471_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/win471/486-SiS_AC0360136.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_sis_85c471_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_win471t_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/win471t/486-SiS_AB6680759.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    /* SiS 85C471 register 51h bits 6:4 are the external cache size.
     * Store the selected code in bits 18:16 of the device local value and
     * set bit 24 to indicate that this board should force those bits. */
    uint8_t cache_size_code = machine_get_config_int("cache_size");
    uintptr_t sis_params = ((uintptr_t) 1 << 24) | ((uintptr_t) cache_size_code << 16);
    device_add_params(&sis_85c471_device, (void *) sis_params);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_lpm30_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/lpm30/n28f001bx-t-at-plcc32-miconics-lpm30-672d0f4956595929959378.bin",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add(&sis_85c471_device);
	device_add_params(&fdc37c6xx_device, (void *) FDC37C665);
	device_add(machine_get_ide_device(machine));
	device_add(&intel_flash_bxt_device);
	return ret;
}

int
machine_at_micronicsjx30wb_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/micronicsjx30wb/JX30WB-2.BIN",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&sis_85c471_device);
    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C665));
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add(&intel_flash_bxt_device);

    return ret;
}

int
machine_at_vi15g_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/vi15g/vi15gr23.rom",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_sis_85c471_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_vli486sv2g_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/vli486sv2g/0402.001",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_sis_85c471_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_dvent4xx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dvent4xx/Venturis466_BIOS.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&sis_85c471_device);
    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C665 | FDC37C6XX_IDE_SEC));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_dtk486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dtk486/4siw005.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_sis_85c471_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_ami471_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ami471/SIS471BE.AMI",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_sis_85c471_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_px471_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/px471/SIS471A1.PHO",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_sis_85c471_common_init(model);

    device_add(&ide_vlb_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_tg486g_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/tg486g/tg486g.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&sis_85c471_device);
    device_add(&ide_isa_device);
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C651 | FDC37C6XX_IDE_PRI));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    video_reset(gfxcard[0]);

    /* The first 32 KB of the BIOS image are the on-board WD90C33's video
       BIOS; an add-on card's own BIOS replaces them. */
    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
    else {
        for (uint16_t i = 0; i < 32768; i++)
            rom[i] = mem_readb_phys(0x000c0000 + i);
    }
    mem_mapping_set_addr(&bios_mapping, 0x0c0000, 0x40000);
    mem_mapping_set_exec(&bios_mapping, rom);

    return ret;
}

int
machine_at_vs486f3vl_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/vs486f3vl/vega-vs486f-3vl-060692-664f963dd8eb3622268160.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&sl82c461_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);


    return ret;
}

/* VIA 82C49x */
int
machine_at_fic486gac2_init(const machine_t *model)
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
    device_add(machine_get_ide_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C661 | FDC37C6XX_IDE_PRI));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

static const device_config_t fic486gac2_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "fic486gac2_may95",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "BIOS 2.02.00 (09/19/94)", .internal_name = "fic486gac2_sep94", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/fic486gac2/fic486gac2_sep94.bin", "" } },
            { .name = "BIOS 2.08.00 (05/11/95)", .internal_name = "fic486gac2_may95", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/fic486gac2/fic486gac2_may95.bin", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t fic486gac2_device = {
    .name          = "FIC 486-GAC-2",
    .internal_name = "fic486gac2",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = fic486gac2_config
};

int
machine_at_fic486giovt2_init(const machine_t *model)

{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), 0);
    ret = bios_load_linear(fn, 0x000f0000, 65536, 0);
    device_context_restore();
	
	machine_at_common_init(model);

    device_add(machine_get_ide_device(machine));
    device_add(&via_vt82c49x_device); /* actually uses a VT82C486, but not implemented yet. */
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
    device_add(&pc87310_device);

    return ret;
}

static const device_config_t fic486giovt2_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "fic486giovt2_jul94",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "Version 4.50G Revision 3.26G (07/06/1994)", .internal_name = "fic486giovt2_jul94", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/fic486giovt2/fic486giovt2_jul94.bin", "" } },
            { .name = "Version 1.03 Revision VBS1.04 (08/30/1994, Highscreen OEM)", .internal_name = "fic486giovt2_aug94", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/fic486giovt2/fic486giovt2_aug94.bin", "" } },
			{ .name = "Version 1.03 Revision 3.07G (11/02/1994)", .internal_name = "fic486giovt2_nov94", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/fic486giovt2/fic486giovt2_nov94.bin", "" } },
			{ .name = "Version 1.03 Revision VBS1.061h (01/20/1995, Highscreen OEM)", .internal_name = "fic486giovt2_jan95", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/fic486giovt2/fic486giovt2_jan95.bin", "" } },
			{ .name = "Version 1.03 Revision 3.274 (01/08/1997, text corruption bug)", .internal_name = "fic486giovt2_jan97", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/fic486giovt2/fic486giovt2_jan97.bin", "" } },  
            { .name = "Version 1.03 Revision 3.276 (07/17/1997, Beta)", .internal_name = "fic486giovt2_jul97", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/fic486giovt2/fic486giovt2_jul97.bin", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t fic486giovt2_device = {
    .name          = "FIC 486-GIO-VT2",
    .internal_name = "fic486giovt2",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = fic486giovt2_config
};

/* VLSI 82C481 */
int
machine_at_d819_init(const machine_t *model)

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
	
	memcpy(&rom[0x00020000], rom, 131072);

    machine_at_common_init(model);

    device_add(&vl82c480_device);
	device_add(&vl82c113_device);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
 
    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C651));
	device_add(&intel_flash_bxt_device);
	
	video_reset(gfxcard[0]);
	
	if (gfxcard[0] != VID_INTERNAL) {
        for (uint16_t i = 0; i < 32768; i++)
            rom[i] = mem_readb_phys(0x000c0000 + i);
    }
    mem_mapping_set_addr(&bios_mapping, 0x0c0000, 0x40000);
    mem_mapping_set_exec(&bios_mapping, rom);

    return ret;
}

static const device_config_t d819_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "v325819",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "Version 3.25.819 (08/19/1994)", .internal_name = "v325819", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/d819/d819.bin", "" } },
			{ .name = "Version 3.31.819 (01/11/1995)", .internal_name = "v331819", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/d819/d819jan95.bin", "" } },
            { .name = "Version 3.32.819 (08/09/1996)", .internal_name = "v332819", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/d819/d819aug96.bin", "" } },
            { .name = "Version 3.34.819 (02/06/1998)", .internal_name = "v334819", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 262144, .files = { "roms/machines/d819/lastest.bin", "" } },
            
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};


// Device instance for D819
const device_t d819_device = {
    .name          = "Siemens-Nixdorf PCD-4H/VL",
    .internal_name = "pcd4h_vl",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = d819_config
};

int
machine_at_d802a_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d802a/fts-biosupdated802noflashbiosepromv320-320334-152.bin-5f63d7470ef38003821803.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;
	
	memcpy(&rom[0x00020000], rom, 131072);

    machine_at_common_init(model);

    device_add(&vl82c480_device);
	device_add(&vl82c113_device);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
 
    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C651 | FDC37C6XX_IDE_PRI));
	device_add(&intel_flash_bxt_device);
	
	video_reset(gfxcard[0]);
	
	if (gfxcard[0] != VID_INTERNAL) {
        for (uint16_t i = 0; i < 32768; i++)
            rom[i] = mem_readb_phys(0x000c0000 + i);
    }
    mem_mapping_set_addr(&bios_mapping, 0x0c0000, 0x40000);
    mem_mapping_set_exec(&bios_mapping, rom);
    
    return ret;
}

int
machine_at_dim486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dim486/DELL.ROM",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
    device_add(&vl82c483_device);
	device_add(machine_get_ide_device(machine));
	device_add(&vl82c113_device);
	device_add(&dell_jumper_opti4xxl_device);

    device_add_params(&pc873xx_device, (void *) (PCX73XX_IDE_PRI | PCX730X_398));
    device_add(&intel_flash_bxt_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
    
    return ret;
}
/* imperfect */
int
machine_at_pres486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pres486/FFF80000.DMP",
                           0x00080000, 524288, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
    device_add(&vl82c483_device);
	device_add(machine_get_ide_device(machine));
	device_add(&vl82c113_device);

    device_add_params(&pc873xx_device, (void *) (PC87332 | PCX730X_398));
    device_add(&amd_flash_29f010a_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	if (fdc_current[0] == FDC_INTERNAL) {
        fdd_set_turbo(&drives[0], 1);
        fdd_set_turbo(&drives[1], 1);
    }

	
    
    return ret;
}

/* VLSI 82C486 */
int
machine_at_pres425_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pres425/FFF80000.DMP",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&vl82c486_device);
    device_add(&vl82c113_device);
	device_add(machine_get_ide_device(machine));
	device_add_params(&fdc37c6xx_device, (void *) (FDC37C661 | FDC37C6XX_IDE_PRI));
	spd_register(SPD_TYPE_FPM, 0x3, 20);
	
	memcpy(&rom[0x00020000], rom, 131072);
	
	video_reset(gfxcard[0]);

    if (gfxcard[0] != VID_INTERNAL) {
        for (uint16_t i = 0; i < 32768; i++)
            rom[i] = mem_readb_phys(0x000c0000 + i);
    }
    mem_mapping_set_addr(&bios_mapping, 0x0c0000, 0x40000);
    mem_mapping_set_exec(&bios_mapping, rom);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	if (fdc_current[0] == FDC_INTERNAL) {
        fdd_set_turbo(&drives[0], 1);
        fdd_set_turbo(&drives[1], 1);
    }
    
    return ret;
}

int
machine_at_tekat4_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/tekat4/b703-eb-61e09ec51e0b6814876356.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&vl82c486_device);
	device_add(&vl82c113_device);

    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) FDC37C651);
    
    return ret;
}

int
machine_at_sensation_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/sensation/P1033PCD_01.10.01_11-11-92_E687_Sensation_1_BIOS.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&vl82c486_device);
	device_add(&vl82c113_device);
	
	device_add(&pssj_1e0_device);
	
	device_add_params(&fdc37c6xx_device, (void *) FDC37C651);
	
	if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));


    device_add(machine_get_ide_device(machine));
    

    
    return ret;
}

int
machine_at_sensationii_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/sensationii/TANDY_SENSATION_2_011004_10051993.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&vl82c486_device);
	device_add(&vl82c113_device);
	device_add_params(&fdc37c6xx_device, (void *) (FDC37C651));

    device_add(machine_get_ide_device(machine));

	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    
    return ret;
}

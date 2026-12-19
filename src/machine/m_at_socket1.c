/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Implementation of Socket 168 and 1 machines.
 *
 * Authors: Miran Grca, <mgrca8@gmail.com>
 *
 *          Copyright 2016-2025 Miran Grca.
 */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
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
#include <86box/eisa.h>
#include <86box/dma.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/fdc_ext.h>
#include <86box/gameport.h>
#include <86box/pic.h>
#include <86box/pit.h>
#include <86box/rom.h>
#include <86box/sio.h>
#include <86box/hdc.h>
#include <86box/port_6x.h>
#include <86box/port_92.h>
#include <86box/video.h>
#include <86box/flash.h>
#include <86box/scsi_ncr53c8xx.h>
#include <86box/hwm.h>
#include <86box/machine.h>
#include <86box/plat_unused.h>
#include <86box/thread.h>
#include <86box/network.h>
#include <86box/sound.h>

/* Contaq 82C596 */
int
machine_at_b860b_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/b860b/for-f860-rev-e-mustek-m27c512-69ab4e2224ff1382147730.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&contaq_82c596a_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* C&T 386/AT */
int
machine_at_dt486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/dt486/cbm-dt486-25c-bios-lo-391069-01.bin",
                                "roms/machines/dt486/cbm-dt486-25c-bios-hi-391070-01.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);
	device_add(&cbm_io_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_pc70iii_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pc70iii/cbm-pc70-bios--lo--.bin",
                                "roms/machines/pc70iii/cbm-pc70-bios--hi--.bin",
								0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);
	device_add(&cbm_io_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_t486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/t486/twinhead_486_ver_11022c_low_20_11_90_df80.bin",
                                "roms/machines/t486/cbm-t486-bios-hi-v1.1022c-xxxxxx-xx-c770.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);
	device_add(&cbm_io_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* CS4031 */
int
machine_at_cs4031_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/cs4031/CHIPS_1.AMI",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs4031_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_advantage486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/advantage486/ast6000_am27c010.bin",
						   0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs4031_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add(machine_get_ide_device(machine));
	device_add_params(&fdc37c6xx_device, (void *) FDC37C651);
	device_add(&intel_flash_bxt_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

/* ETEQ ET6000 */

int
machine_at_l486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/l486/L486.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&et6000_device);
	
	device_add(machine_get_ide_device(machine));
	
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add_params(&fdc37c6xx_device, (void *) (FDC37C651 | FDC37C6XX_IDE_PRI));

    return ret;
}

/* Headland HTK340 (Shasta) */
int
machine_at_d674_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d674/d674_27c1024_3.20.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&headland_ht340c_device);
	
	device_add(machine_get_ide_device(machine));
	
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add_params(&pc873xx_device, (void *) (PCX730X_398));

    return ret;
}

/* OPTi 481 */
int
machine_at_ga486l_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ga486l/ga-486l_bios.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti481_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_vantage4865c_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/vantage4865c/nmc27c512-69cc9b5ad7639879340132.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti481_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* OPTi 493 */
static const device_config_t precisionv486_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "precisionv486",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "AMIBIOS 070791 (stock)",
                .internal_name = "precisionv486",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/precisionv486/dell-486sx.bin", "" }
            },
            {
                .name          = "AMIBIOS 070791 (modded, all setup options unhidden)",
                .internal_name = "precisionv486_modded",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/precisionv486/dellmod.rom", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t precisionv486_device = {
    .name          = "Dell Precision V486/xx",
    .internal_name = "precisionv486",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = precisionv486_config
};

int
machine_at_c486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/c486/C486.BIN",
							0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add(&opti381_device);
	device_add(&p82c604_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* OPTi 491 */
int
machine_at_mst486a_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/mst486a/ROM_LO",
								"roms/machines/mst486a/ROM_HI",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&opti391_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* OPTi 493 */

int
machine_at_ch486s_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ch486s/CH-3486-33G_AMI_060691.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&opti493_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_cpc2000_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/cpc2000/cpc-2000le-67b2074c2ec45690670918.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&opti493_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_precisionv486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/precisionv486/dell-486sx-65590549071bc198028914.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&opti493_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_cpc2000le_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/cpc2000le/cpc-2000le.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti493_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_svc486wb_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/svc486wb/svc486wb-AM27C512DIP28.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti493_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_decpc400mt_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/decpc400mt/dec-pc400mt-614f234526b8a424179434.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add(&opti495sx_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&pc873xx_device, (void *) (PCX730X_26E));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));


    return ret;
}

int
machine_at_pwrmate486opti_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pwrmate486opti/01_02_18.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&opti495sx_device);
	device_add(machine_get_ide_device(machine));
	device_add_params(&fdc37c6xx_device, (void *) FDC37C651);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_geminivlbus_init(const machine_t *model)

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

    device_add(&opti495sx_device);
    device_add_params(&pc87310_device, (void *) (PCX73XX_IDE));
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params); 

    return ret;
}

static const device_config_t geminivlbus_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "geminivlbus_aug92",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "Version 486 PLUS 0.10 Revision G22-2LB (08/19/1992)", .internal_name = "geminivlbus_aug92", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/geminivlbus/geminivlbus_aug92.bin", "" } },
            { .name = "Version 486 PLUS 0.10 Revision GLB01 (11/04/1992, Gateway 2000 OEM)", .internal_name = "geminivlbus_nov92", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/geminivlbus/geminivlbus_nov92.bin", "" } },
			{ .name = "Version 486 PLUS 0.10 Revision GLB05 (02/08/1993, Gateway 2000 OEM)", .internal_name = "geminivlbus_feb93", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/geminivlbus/geminivlbus_feb93.bin", "" } },
			{ .name = "Version 486 PLUS 0.10 Revision G26-2LB (05/26/1993)", .internal_name = "geminivlbus_may93", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/geminivlbus/geminivlbus_may93.bin", "" } },
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};

const device_t geminivlbus_device = {
    .name          = "Micronics Gemini VL-BUS",
    .internal_name = "geminivlbus",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = geminivlbus_config
};

/* OPTi 495 (TEST) */

int
machine_at_gemini33_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/gemini33/U23 - G4 LO -- V.0.10 -- G17-2.bin",
								"roms/machines/gemini33/U21 - G4 HI -- V.0.10 -- G17-2.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti495sx_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add(&intel_flash_bxt_device);
	
	 if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);


    return ret;
}

int
machine_at_classic_e_series_init(const machine_t *model)
{
    int ret;

    ret = bios_load_intel("roms/machines/classic_e_series/1004AB0_.BIO", NULL,
                          131072, 1);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti495sx_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&pc873xx_device, (void *) (PC87332 | PCX730X_26E));
	device_add(&intel_flash_bxt_device);
	device_add(&phoenix_486_jumper_monsoon_device);
    
    return ret;
}

int
machine_at_pb400_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pb400/PB_400_SYSTEM_VGA_BIOS.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti495sx_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(machine_get_ide_device(machine));
	
	device_add(&phoenix_486_jumper_pb400_device);
	device_add_params(&um866x_device, (void *) (UM82C862F | UM866X_IDE_PRI));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_svc486bb_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/svc486bb/486-Azza_4SGS-3VL-AM27C512DIP28.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti495sx_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(machine_get_ide_device(machine));
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_tandyopti_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear_inverted("roms/machines/tandyopti/Tandy_425SX_PhoenixBIOS.bin",
									0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti495sx_device);
	device_add(&opti601_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add(&intel_flash_bxt_ami_device);
	
	device_add_params(&pc87310_device, (void *) (PCX73XX_IDE));

    return ret;
}


/* OPTi 498 */

int
machine_at_d756_init(const machine_t *model)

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

     if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	if ((net_cards_conf[0].device_num == NET_INTERNAL) && machine_get_net_device(machine))
        device_add(machine_get_net_device(machine));
	
	device_add(machine_get_ide_device(machine));
    device_add(&opti495sx_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c6xx_device, (void *) FDC37C651);
    return ret;
}

static const device_config_t d756_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "d756_nov93",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
			{ .name = "Version 3.20 Revision 3.10 (09/20/1993)", .internal_name = "d756_sep93", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/d756/d756_sep93.bin", "" } },
            { .name = "Version 3.20 Revision 3.12 (11/25/1993)", .internal_name = "d756_nov93", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/d756/d756_nov93.bin", "" } },
			{ .name = "Version 3.16.756 (01/22/1998)", .internal_name = "d756_jan98", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/d756/d756_jan98.bin", "" } },    
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};


const device_t d756_device = {
    .name          = "Siemens Nixdorf PCD-4Lsx/Ldx/PCD-4H (D756)",
    .internal_name = "d756",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = d756_config
};

int
machine_at_mvi486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/mvi486/MVI627.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti498_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add(machine_get_ide_device(machine));
    device_add_params(&pc873xx_device, (void *) (PCX73XX_IDE_PRI | PCX730X_398));

    return ret;
}

/* SiS 401 */
static void
machine_at_sis401_common_init(const machine_t *model)
{
    machine_at_common_init(model);
    device_add(&sis_85c401_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
}

int
machine_at_isa486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/isa486/ISA-486.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_sis401_common_init(model);

    return ret;
}

int
machine_at_sis401_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/sis401/SIS401-2.AMI",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_sis401_common_init(model);

    return ret;
}

/* SiS 411 */

int
machine_at_486sv1_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/486sv1/Asus_VL-EISA-486SV1_401A0-271192.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    /* Eight slots. The board's own configuration file calls the last
       two ISA, which is about bus mastering rather than the connector:
       all eight are the long kind. */
    eisa_init(8);

    device_add(&sis_85c411_device);
   
    sis_85c411_set_board_id("ASU", 0x4901, 0);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_enterpriseiii_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear_inverted("roms/machines/enterpriseiii/S68P.ROM",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    /* Eight slots. The board's own configuration file calls the last
       two ISA, which is about bus mastering rather than the connector:
       all eight are the long kind. */
    eisa_init(8);

    device_add(&sis_85c411_device);
    /* "TYN0001", from the configuration file the board shipped with. */
    sis_85c411_set_board_id("AMI", 0x68B1, 0);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* SiS 460 */
int
machine_at_av4_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/av4/amibios_486dx_isa_bios_aa4025963.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&sis_85c460_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* SiS 461 */
int
machine_at_jx30g_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear_inverted("roms/machines/jx30g/Micronics_GJX30G-04P_09-24-93.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&sis_85c461_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add(&intel_flash_bxt_device);
	
	 if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);


    return ret;
}

/* SiS 471 */
int
machine_at_advantage40xxd_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/advantage40xxd/AST101.09A",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&sis_85c471_device);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&um866x_device, (void *) (UM82C863F | UM866X_IDE_PRI));

    device_add(&intel_flash_bxt_device);

    return ret;
}

/* Symphony SL42C460 */
int
machine_at_apcpredatoriplus_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/apcpredatoriplus/PRED1PLUS.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&sl82c461_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add(machine_get_ide_device(machine));
	device_add_params(&fdc37c6xx_device, (void *) (FDC37C651 | FDC37C6XX_IDE_PRI));

    return ret;
}

int
machine_at_c486dx50_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/c486dx50/cbm-486dx-50-bios-v1.01-391522-02.bin",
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

/* Symphony SL82C460 */
int
machine_at_dtk461_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dtk461/DTK.BIO",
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

int
machine_at_dt423s4l_init(const machine_t *model)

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
	
	device_add(&sl82c461_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
    return ret;
}

static const device_config_t dt423s4l_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "dt423s4l_ami",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "AMIBIOS (07/07/1991)", .internal_name = "dt423s4l_ami", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/dt423s4l/dt423s4l_ami.bin", "" } },
            { .name = "Mr. BIOS 1.45 (04/18/1994)", .internal_name = "dt423s4l_mrbios", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/dt423s4l/dt423s4l_mrbios.bin", "" } },
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};

const device_t dt423s4l_device = {
    .name          = "DD & TT Enterprise DT-423S4L",
    .internal_name = "dt423s4l",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = dt423s4l_config
};

int
machine_at_cx486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/cx486/B30_161.LDB",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	video_reset(gfxcard[0]);
	
    device_add(&sl82c461_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_pck486dx_init(const machine_t *model)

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

    device_add(&sl82c461_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add_params(&fdc37c6xx_device, (void *) (FDC37C651 | FDC37C6XX_IDE_PRI));
	device_add(machine_get_ide_device(machine));
    

    return ret;
}

static const device_config_t pck486dx_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "pck486dx_13",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "AMIBIOS Core Version 121291 BIOS Version 1.3 (10/01/1992)", .internal_name = "pck486dx_13", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/pck486dx/PCK_P486DX_1.3.bin", "" } },
            { .name = "AMIBIOS Core Version 060692 BIOS Version 2.0 (11/30/1992)", .internal_name = "pck486dx_20", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/pck486dx/PCK486DX.bin", "" } },
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};

const device_t pck486dx_device = {
    .name          = "Peacock PCK486 DX",
    .internal_name = "pck486dx",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = pck486dx_config
};

/* VIA VT82C495 */
int
machine_at_486vchd_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/486vchd/486-4386-VC-HD.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&via_vt82c49x_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_valueplusdl_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/valueplusdl/ICL_Valueplus_BIOS_1.05JA.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;
	
	memcpy(&rom[0x00020000], rom, 131072);
	
    machine_at_common_init(model);

    device_add(&via_vt82c49x_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add_params(&fdc37c6xx_device, (void *) FDC37C651);
	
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
machine_at_gdc425g_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/gdc425g/gdc425g.bio",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(&gd5428_onboard_device);

    device_add(&via_vt82c49x_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&fdc37c6xx_device, (void *) FDC37C651);
	device_add(machine_get_ide_device(machine));

    return ret;
}

/* VLSI 82C480 */
int
machine_at_vect486vl_init(const machine_t *model) // has HDC problems
{
    int ret;

    ret = bios_load_linear("roms/machines/vect486vl/aa0500.ami",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    memcpy(&rom[0x00020000], rom, 131072);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    machine_at_common_init(model);

    device_add(&vl82c480_device);

    device_add(&vl82c113_device);

    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C651 | FDC37C6XX_IDE_PRI));

    video_reset(gfxcard[0]);

    if (gfxcard[0] != VID_INTERNAL) {
        for (uint16_t i = 0; i < 32768; i++)
            rom[i] = mem_readb_phys(0x000c0000 + i);
    }
    mem_mapping_set_addr(&bios_mapping, 0x0c0000, 0x40000);
    mem_mapping_set_exec(&bios_mapping, rom);

    return ret;
}

/* VLSI 82C481 */
int
machine_at_d824_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d824/fts-biosupdated824noflashbiosepromv320-320334-160.bin",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    memcpy(&rom[0x00020000], rom, 131072);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    machine_at_common_init(model);

    device_add(&vl82c480_device);

    /*
       Technically, it should be the VL82C114 but we do not have
       a proper datasheet of it that tells us the registers.
     */
    device_add(&vl82c113_device);

    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) FDC37C651);

    video_reset(gfxcard[0]);

    if (gfxcard[0] != VID_INTERNAL) {
        for (uint16_t i = 0; i < 32768; i++)
            rom[i] = mem_readb_phys(0x000c0000 + i);
    }
    mem_mapping_set_addr(&bios_mapping, 0x0c0000, 0x40000);
    mem_mapping_set_exec(&bios_mapping, rom);

    return ret;
}

/* VLSI 82C483 */
int
machine_at_vect486vl2_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/vect486vl2/hp-vectra-vl2-425e-sge-04-02.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    memcpy(&rom[0x00020000], rom, 131072);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    machine_at_common_init(model);

    device_add(&vl82c483_device);

    /*
       Technically, it should be the VL82C114 but we do not have
       a proper datasheet of it that tells us the registers.
     */
    device_add(&vl82c113_device);

    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C651 | FDC37C6XX_IDE_PRI));

    video_reset(gfxcard[0]);

    if (gfxcard[0] != VID_INTERNAL) {
        for (uint16_t i = 0; i < 32768; i++)
            rom[i] = mem_readb_phys(0x000c0000 + i);
    }
    mem_mapping_set_addr(&bios_mapping, 0x0c0000, 0x40000);
    mem_mapping_set_exec(&bios_mapping, rom);

    return ret;
}

/* VLSI 82C486 */
int
machine_at_tuliptc38_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/tuliptc38/TULIP1.BIN",
                           0x000f0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&vl82c486_device);
    device_add(&tulip_jumper_device);

    device_add(&vl82c113_device);

    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C651 | FDC37C6XX_IDE_PRI));

    if (gfxcard[0] == VID_INTERNAL) {
        bios_load_aux_linear("roms/machines/tuliptc38/VBIOS.BIN",
                             0x000c0000, 32768, 0);

        device_add(machine_get_vid_device(machine));
    } else  for (uint16_t i = 0; i < 32768; i++)
        rom[i] = mem_readb_phys(0x000c0000 + i);

    mem_mapping_set_addr(&bios_mapping, 0x0c0000, 0x40000);
    mem_mapping_set_exec(&bios_mapping, rom);

    return ret;
}

/* ZyMOS Poach */
int
machine_at_asus48625_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/asus48625/Mainboard_Asus_486-25_Rev211_LOW_EVEN_AM27C256-DIP28.bin",
	                            "roms/machines/asus48625/Mainboard_Asus_486-25_Rev211_HIGH_ODD_AM27C256-DIP28.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
    device_add(&asus48625_device);
    device_add(&port_92_key_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_pcs44c_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/olivetti_m300_28/V032004G.25",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    machine_at_common_init(model);

    device_add(&vl82c480_device);
	device_add(&tulip_jumper_device);
	
	device_add(&port_6x_olivetti_device);

    /*
       Technically, it should be the VL82C114 but we do not have
       a proper datasheet of it that tells us the registers.
     */
    device_add(&vl82c113_device);

    device_add(machine_get_ide_device(machine));
    device_add_params(&pc873xx_device, (void *) (PCX73XX_IDE_PRI | PCX730X_398));
    
    return ret;
}

int
machine_at_sensation1_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/sensation1/P1033PCD_01.10.01_11-11-92_E687_Sensation_1_BIOS.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);

    device_add(&vl82c486_device);
    device_add(&vl82c113_device);

    device_add(&pssj_1e0_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_nsc_dp8473_device);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    return ret;
}
int
machine_at_isa486c_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/isa486c/asus-isa-486c-401a0-040591-657e2c17a0218417632602.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&isa486c_device);
    device_add(&port_92_key_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_genoa486_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/genoa486/AMI486.BIO",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&compaq_genoa_device);
    device_add(&port_92_key_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_air486lc_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/air486lc/out.bin",
							0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	mem_remap_top(384);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_pkm3300_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pkm3300/U72_27256_DTK-PKM-3300.bin",
								"roms/machines/pkm3300/U71_27256_DTK-PKM-3300.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
    device_add(&port_92_key_device);
	
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	mem_remap_top(384);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_d620_init(const machine_t *model)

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
	
	device_add(&compaq_genoa_device);
    device_add(&port_92_key_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	mem_remap_top(384);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

static const device_config_t d620_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "d620_nov90",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "Version 3.10 Revision 2.02 (11/29/1990)", .internal_name = "d620_nov90", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/d620/d620_nov90.bin", "" } },
			{ .name = "Version 3.10 Revision 2.06 (05/28/1992)", .internal_name = "d620_may92", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/d620/d620_may92.bin", "" } },    
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};


const device_t d620_device = {
    .name          = "Siemens D620",
    .internal_name = "d620",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = d620_config
};

int
machine_at_eisa486e_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/eisa486e/EISA-486E.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    eisa_init(8);

    device_add(&i82350_cram_device);
    device_add(&asus_eisa486e_device);
	
	i82350_set_board_id("ASU", 0x4101, 0);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_intel403e_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/intel403e/SMJ27C512@DIP28_even.bin",
                                "roms/machines/intel403e/SMJ27C512@DIP28_odd.bin",
                                0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    eisa_init(10);

    device_add(&i82350_cram_device);
    i82350_set_board_id("INT", 0x3011, 0);
    device_add(&intel403e_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}


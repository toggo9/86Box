/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Implementation of 286 machines.
 *
 * Authors: Miran Grca, <mgrca8@gmail.com>
 *          EngiNerd <webmaster.crrc@yahoo.it>
 *
 *          Copyright 2016-2025 Miran Grca.
 *          Copyright 2020-2025 EngiNerd.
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
#include <86box/rom.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/fdc_ext.h>
#include <86box/hdc.h>
#include <86box/ibm_5161.h>
#include <86box/nvr.h>
#include <86box/port_6x.h>
#define USE_SIO_DETECT
#include <86box/sio.h>
#include <86box/serial.h>
#include <86box/video.h>
#include <86box/vid_cga.h>
#include <86box/vid_cga_comp.h>
#include <86box/flash.h>
#include <86box/machine.h>

/* ISA */
static const device_config_t ibmat_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "ibm5170_111585_alt",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "IBM BIOS - Revision 61X926x (11/15/85, EPROM)",
                .internal_name = "ibm5170_111585_alt",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 2,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/ibmat/BIOS_5170_15NOV85_U27_61X9266.BIN", "roms/machines/ibmat/BIOS_5170_15NOV85_U47_61X9265.BIN", "" }
            },
            {
                .name          = "IBM BIOS - Revision 62X082x (11/15/85, masked)",
                .internal_name = "ibm5170_111585",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 2,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/ibmat/BIOS_5170_15NOV85_U27.BIN", "roms/machines/ibmat/BIOS_5170_15NOV85_U47.BIN", "" }
            },
            {
                .name          = "IBM BIOS - Revision 648009x (06/10/85, masked)",
                .internal_name = "ibm5170_061085",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 2,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/ibmat/BIOS_5170_10JUN85_U27.BIN", "roms/machines/ibmat/BIOS_5170_10JUN85_U47.BIN", "" }
            },
            {
                .name          = "IBM BIOS - Revision 618102x (01/10/84, masked)",
                .internal_name = "ibm5170_011084",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 2,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/ibmat/BIOS_5170_10JAN84_U27.BIN", "roms/machines/ibmat/BIOS_5170_10JAN84_U47.BIN", "" }
            },
            // The following are Diagnostic ROMs.
            {
                .name          = "Supersoft Diagnostics",
                .internal_name = "diag_supersoft",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 2,
                .local         = 2,
                .size          = 65536,
                .files         = { "roms/machines/diagnostic/5170_EVEN_LOW_U27_27256.bin", "roms/machines/diagnostic/5170_ODD_HIGH_U47_27256.bin", "" }
            },

            { .files_no = 0 }
        },
    },
    {
        .name           = "enable_5161",
        .description    = "IBM 5161 Expansion Unit",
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

const device_t ibmat_device = {
    .name          = "IBM AT",
    .internal_name = "ibmat",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = ibmat_config
};

static void
machine_at_ibm_common_init(const machine_t *model)
{
    machine_at_common_init(model);

    machine_at_add_kbc(model);

    mem_remap_top(384);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
}

int
machine_at_ibmat_init(const machine_t *model)
{
    int         ret = 0;
    uint8_t     enable_5161;
    const char *fn[2];

    /* No ROMs available. */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    enable_5161  = machine_get_config_int("enable_5161");
    fn[0]        = device_get_bios_file(model->device, device_get_config_bios("bios"), 0);
    fn[1]        = device_get_bios_file(model->device, device_get_config_bios("bios"), 1);
    ret          = bios_load_interleaved(fn[0], fn[1], 0x000f0000, 65536, 0);
    device_context_restore();

    if (bios_only || !ret)
        return ret;

    machine_at_ibm_common_init(model);

    if (enable_5161)
        device_add(&ibm_5161_device);

    return ret;
}

static const device_config_t ibmxt286_config[] = {
    // clang-format off
    {
        .name           = "enable_5161",
        .description    = "IBM 5161 Expansion Unit",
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

const device_t ibmxt286_device = {
    .name          = "IBM XT model 286",
    .internal_name = "ibmxt286",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = ibmxt286_config
};

int
machine_at_ibmxt286_init(const machine_t *model)
{
    int     ret;
    uint8_t enable_5161;

    device_context(model->device);
    enable_5161  = machine_get_config_int("enable_5161");
    device_context_restore();

    ret = bios_load_interleaved("roms/machines/ibmxt286/bios_5162_21apr86_u34_78x7460_27256.bin",
                                "roms/machines/ibmxt286/bios_5162_21apr86_u35_78x7461_27256.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ibm_common_init(model);

    if (enable_5161)
        device_add(&ibm_5161_device);

    return ret;
}

int
machine_at_tbunk286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ibmatami/BIOS_5170_30APR89_U27_AMI_27256.BIN",
                                "roms/machines/ibmatami/BIOS_5170_30APR89_U47_AMI_27256.BIN",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ibm_common_init(model);

    return ret;
}

int
machine_at_cmdpc_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/cmdpc30/commodore pc 30 iii even.bin",
                                "roms/machines/cmdpc30/commodore pc 30 iii odd.bin",
                                0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_init(model);

    mem_remap_top(384);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&cbm_io_device);

    return ret;
}

int
machine_at_pc40iii_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pc40iii/cbm-pc45c-bios-lo-v2.04-390339-05.bin",
								"roms/machines/pc40iii/cbm-pc45c-bios-hi-v2.04-390340-05.bin",
								0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

	machine_at_init(model);

    mem_remap_top(384);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&cbm_io_device);

    return ret;
}

int
machine_at_portableii_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleavedr("roms/machines/portableii/109740-001.rom",
                                 "roms/machines/portableii/109739-001.rom",
                                 0x000f8000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    video_reset(gfxcard[0]);

    device_add(&compaq_device);

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_portableiii_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linearr("roms/machines/portableiii/K Combined.bin",
                                0x000f8000, 65536, 0);


    if (bios_only || !ret)
        return ret;

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    video_reset(gfxcard[0]);

    if (hdc_current[0] == HDC_INTERNAL)
        device_add(machine_get_ide_device(machine));
  
    if (gfxcard[0] == VID_INTERNAL)
        device_add(&compaq_plasma_device);

    device_add(&compaq_device);

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_ft286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ft286/286-Access methods-ROM2.BIN",
                                "roms/machines/ft286/286-Access methods-ROM4.BIN",
                                0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ibm_common_init(model);

    return ret;
}

int
machine_at_decstation220_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/decstation220/PDSG 1-07",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&olivetti_eva_device);
    device_add(&port_6x_olivetti_device);
	
	device_add(machine_get_ide_device(machine));

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_grid1520_init(const machine_t *model)
{
    int ret = 0;

    ret = bios_load_linear("roms/machines/grid1520/grid1520_891025.rom",
                           0x000f8000, 0x8000, 0);
    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);
    mem_remap_top(384);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    // for now just select CGA with amber monitor
    // device_add(&cga_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&grid1520_device);

    return ret;
}

static const device_config_t pc900_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "pc900",
        .default_int    = 0,
        .file_filter    = "",
        .spinner        = { 0 },
        .bios           = {
            {
                .name           = "AwardBIOS - Revision V2.07A (Commodore)",
                .internal_name  = "pc900",
                .bios_type      = BIOS_NORMAL,
                .files_no       = 1,
                .local          = 0,
                .size           = 32768,
                .files          = { "roms/machines/pc900/mpf_pc900_v207a.bin", "" }
            },
            {
                .name           = "AwardBIOS - Revision V2.07A.XC (Commodore)",
                .internal_name  = "pc900_v207a_xc",
                .bios_type      = BIOS_NORMAL,
                .files_no       = 1,
                .local          = 0,
                .size           = 32768,
                .files          = { "roms/machines/pc900/cbm_pc40_v207a_xc.bin", "" }
            },
            {
                .name           = "AwardBIOS - Revision V2.07B",
                .internal_name  = "pc900_v207b",
                .bios_type      = BIOS_NORMAL,
                .files_no       = 1,
                .local          = 0,
                .size           = 32768,
                .files          = { "roms/machines/pc900/mpf_pc900_v207b.bin", "" }
            },
            {
                .name           = "AwardBIOS - Revision V3.01B",
                .internal_name  = "pc900_v301b",
                .bios_type      = BIOS_NORMAL,
                .files_no       = 1,
                .local          = 0,
                .size           = 32768,
                .files          = { "roms/machines/pc900/cbm_pc40_v301b.bin", "" }
            },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t pc900_device = {
    .name           = "Multitech PC-900",
    .internal_name  = "pc900",
    .flags          = 0,
    .local          = 0,
    .init           = NULL,
    .close          = NULL,
    .reset          = NULL,
    .available      = NULL,
    .speed_changed  = NULL,
    .force_redraw   = NULL,
    .config         = pc900_config
};

int
machine_at_pc900_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available. */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(model->device, device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000f8000, 32768, 0);
    device_context_restore();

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
machine_at_mr286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/mr286/V000B200-1",
                                "roms/machines/mr286/V000B200-2",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

uint8_t
machine_ncr_p1_handler(void)
{
    /* switch settings
     * bit 7: keyboard disable
     * bit 6: display type (0 color, 1 mono)
     * bit 5: power-on default speed (0 high, 1 low)
     * bit 4: sense RAM size (0 unsupported, 1 512k on system board)
     * bit 3: coprocessor detect
     * bit 2: unused
     * bit 1: high/auto speed
     * bit 0: dma mode
     */
    /* (B0 or F0) | 0x04 | (display on bit 6) | (fpu on bit 3) */
    return (video_is_mda() ? 0x40 : 0x00) | (hasfpu ? 0x08 : 0x00) | 0x90;
}

/*
 * Current bugs:
 * - ctrl-alt-del produces an 8042 error
 */
int
machine_at_pc8_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pc8/ncr_35117_u127_vers.4-2.bin",
                                "roms/machines/pc8/ncr_35116_u113_vers.4-2.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_m203_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/m203/286-Olivetti-M203-LOW.BIN",
							    "roms/machines/m203/286-Olivetti-M203-HIGH.BIN",
								0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
    device_add(&port_6x_olivetti_device);
	device_add(&olivetti_ioc02_device);
	
	mem_remap_top(384);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_m250_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/m250/Olivetti-M250-BIOS-PERB-1_03.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&olivetti_eva_device);
    device_add(&port_6x_olivetti_device);
	
	device_add(machine_get_ide_device(machine));

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_m250e_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/m250e/OlivettiM250E-PDSF-1_06.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&olivetti_eva_device);
    device_add(&port_6x_olivetti_device);
	
	device_add(machine_get_ide_device(machine));

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_m280_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/m280/Olivetti-M280-PBVT-M27256@DIP28.BIN",
								"roms/machines/m280/Olivetti-M280-PBVS-M27256@DIP28.BIN",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	mem_remap_top(384);
	
    device_add(&port_6x_olivetti_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_m290_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/m290/m290_pep3_1.25.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&olivetti_eva_device);
    device_add(&port_6x_olivetti_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_pxat_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ibmatpx/BIOS ROM - PhoenixBIOS A286 - Version 1.01 - Even.bin",
                                "roms/machines/ibmatpx/BIOS ROM - PhoenixBIOS A286 - Version 1.01 - Odd.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ibm_common_init(model);

    return ret;
}

int
machine_at_ibmatquadtel_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ibmatquadtel/BIOS_30MAR90_U27_QUADTEL_ENH_286_BIOS_3.05.01_27256.BIN",
                                "roms/machines/ibmatquadtel/BIOS_30MAR90_U47_QUADTEL_ENH_286_BIOS_3.05.01_27256.BIN",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ibm_common_init(model);

    return ret;
}

int
machine_at_dart125_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/dart125/alr286dart-012788-u111-27c128-even.bin",
								"roms/machines/dart125/alr286dart-012788-u130-27c128-odd.bin",
								0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

	machine_at_common_init(model);
	mem_remap_top(384);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

int
machine_at_wl286_init(const machine_t *model)
{
    int ret = 0;
	const char *fn[2];

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
	int is_award = !strcmp(device_get_config_bios("bios"), "award");
    for (uint8_t i = 0; i < 2; i++)
            fn[i] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_vendor"), i);
        ret = bios_load_interleaved(fn[0], fn[1], 0x000f0000, 65536, 0);
	if (is_award)
		ret = bios_load_interleaved(fn[0], fn[1], 0x000e0000, 131072, 0);
    device_context_restore();

	machine_at_common_init(model);
	mem_remap_top(384);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

static const device_config_t wl286_config[] = {
    // clang-format off
    {
        .name = "bios_vendor",
        .description = "BIOS Vendor",
        .type = CONFIG_BIOS,
        .default_string = "phoenix",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "Phoenix", .internal_name = "phoenix", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 32768, .files = { "roms/machines/wl286/bios64-637cc0ca8cddb318970569_LO.bin", "roms/machines/wl286/bios64-637cc0ca8cddb318970569_HI.bin", "" } },
			{ .name = "Award", .internal_name = "award", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 32768, .files = { "roms/machines/wl286/286-AT System 6M8M10M-L.bin", "roms/machines/wl286/286-AT System 6M8M10M-R.bin", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t wl286_device = {
    .name          = "Beltron WL286-5A",
    .internal_name = "wl286",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = wl286_config
};


int
machine_at_pc40_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pc40/out-2-67cda3f4dcd63538202935.bin",
						   0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

	machine_at_common_init(model);
	
	mem_remap_top(384);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);


    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

int
machine_at_b1200d_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/b1200d/u53.bin",
								"roms/machines/b1200d/u54.bin",
								0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

	machine_at_common_init(model);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

int
machine_at_agi286_init(const machine_t *model)
{
    int ret = 0;
	const char *fn[2];

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
	int is_award = !strcmp(device_get_config_bios("bios"), "award303gs");
    for (uint8_t i = 0; i < 2; i++)
            fn[i] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), i);
        ret = bios_load_interleaved(fn[0], fn[1], 0x000f8000, 32768, 0);
	if (is_award)
		ret = bios_load_interleaved(fn[0], fn[1], 0x000f0000, 65536, 0);
    device_context_restore();

	machine_at_common_init(model);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

static const device_config_t agi286_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "amibios",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "AMIBIOS", .internal_name = "amibios", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 32768, .files ={ "roms/machines/agi286/16K_EVEN-REV-F1A-21.bin", "roms/machines/agi286/16K_ODD-REV-F1A-21.bin", "" } },
			{ .name = "Award 3.03", .internal_name = "award303", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 32768, .files = { "roms/machines/agi286/Award 286 Modular BIOS Version 3.03 - BIOS ROM - EVEN.bin", "roms/machines/agi286/Award 286 Modular BIOS Version 3.03 - BIOS ROM - ODD.bin", "" } },
			{ .name = "Award 3.03GS", .internal_name = "award303gs", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 65536, .files = { "roms/machines/agi286/Award 286 Modular BIOS Version 3.03GS - BIOS ROM - EVEN.bin", "roms/machines/agi286/Award 286 Modular BIOS Version 3.03GS - BIOS ROM - ODD.bin", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t agi286_device = {
    .name          = "Everex AGI 286-12",
    .internal_name = "agi286",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = agi286_config
};

int
machine_at_pb286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pb286/LB_V332P.bin",
								"roms/machines/pb286/HB_V332P.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ibm_common_init(model);

  
    return ret;
}

int
machine_at_mbc17_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/mbc17/SAT200C_U45EVEN_FB3H2.bin",
                                "roms/machines/mbc17/SAT200C_U44ODD_FB3J2.bin",
                                0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);
    device_add(&sanyo_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_atturbo286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/atturbo286/U87-ROM2.bin",
								"roms/machines/atturbo286/U89-ROM4.bin",
								0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	mem_remap_top(384);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);


    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

int
machine_at_pcax_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pcax/EVAX",
								"roms/machines/pcax/ODAX",
								0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&epson_e01161na_device);
	
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

int
machine_at_pcax2e_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pcax2e/EVAXE",
								"roms/machines/pcax2e/ODAXE",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&epson_e01161na_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

int
machine_at_epson_axport_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/epson_axport/AXPEV",
				                "roms/machines/epson_axport/AXPOD",
				                 0x000f0000, 65536, 0);

    if (bios_only || !ret)
	    return ret;

    machine_at_common_init(model);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    
    return ret;
}

int
machine_at_ws286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ws286/rys_103_1002_r8a_3c00_ic-pos_71.bin",
								"roms/machines/ws286/rys_103_1003_r8a_8600_ic-pos_69.bin",
								0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&port_6x_device);
	
	device_add(&sanyo_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

int
machine_at_kat286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/kat286/Kontron-BIOS-V2_01-EVEN-1B49.bin",
								"roms/machines/kat286/Kontron-BIOS-V2_01-ODD-AB02.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

	machine_at_common_init(model);
	mem_remap_top(384);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

int
machine_at_mbc17plus_init(const machine_t *model)
{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), 0);
    ret = bios_load_linear(fn, 0x000f8000, 32768, 0);
    device_context_restore();

	machine_at_common_ide_init(model);
	
	device_add(&sanyo_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

static const device_config_t mbc17plus_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "bios_203se",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "ROM BIOS Version 1.04 (No Setup)", .internal_name = "bios_104", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 32768, .files = { "roms/machines/mbc17plus/bios_104.bin", "" } },
			{ .name = "ROM BIOS Version 2.03SE (w/ Setup)", .internal_name = "bios_203se", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 32768, .files = { "roms/machines/mbc17plus/bios_203se.bin", "" } },  
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t mbc17plus_device = {
    .name          = "Sanyo MBC17-PLUS",
    .internal_name = "mbc17plus",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = mbc17plus_config
};

int
machine_at_ax286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ax286/AM27C512@DIP28_even.BIN",
                                "roms/machines/ax286/AM27C512@DIP28_odd.BIN",
                                0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_pcd2_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pcd2/TMS27PC256@DIP28_tandon_1985_ver18lo.bin",
								"roms/machines/pcd2/TMS27PC256@DIP28_tandon_1985_ver18hi.bin",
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
machine_at_pcd2m_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pcd2m/tandon188782-032a_rev_5.23_low.bin",
								"roms/machines/pcd2m/tandon188782-031a_rev_5.23_high.bin",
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
machine_at_siemens_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/siemens/286BIOS.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    machine_at_add_kbc(model);

    mem_remap_top(384);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_tm7002_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/tm7002/tm7002.bin",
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
machine_at_mic800_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/mic800/Andy_Low.bin",
								"roms/machines/mic800/Andy_High.bin",
								0x000f8000, 32768, 0);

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
machine_at_ms00102_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ms00102/286-MS0010-2-LO.bin",
								"roms/machines/ms00102/286-MS0010-2-HI.bin",
								0x000e0000, 131072, 0);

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
machine_at_laserl286_2_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/laserl286_2/Vtech_L286_2_CIJB-U31L-low.bin",
								"roms/machines/laserl286_2/Vtech_L286_2_CIJB-U30H-high.bin",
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
machine_at_wy2108_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/wy2108/HX0 V2.74 250389-01 EVEN.bin",
								"roms/machines/wy2108/HX1 V2.74 250390-01 ODD.bin",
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
machine_at_al6410_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/al6410/AL-6410_AMI_BIOS_LOW.bin",
								"roms/machines/al6410/AL-6410_AMI_BIOS_HIGH.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	mem_remap_top(384);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_p3202_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/p3202/philips70895.bin",
								"roms/machines/p3202/philips70885.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	mem_remap_top(384);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_p3204_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/p3204/BIOS U46 EVEN.bin",
								"roms/machines/p3204/BIOS U40 ODD.bin",
								0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	mem_remap_top(384);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* C&T PC/AT */
static void
machine_at_ctat_common_init(const machine_t *model)
{
    machine_at_common_init(model);

    device_add(&cs8220_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
}

int
machine_at_xformer286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/xformer286/tms28c128 even bios rom.bin",
                                "roms/machines/xformer286/tms28c128 odd bios rom.bin",
                                0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ctat_common_init(model);

    return ret;
}

int
machine_at_dells200_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/dells200/dellL200256_LO_@DIP28.BIN",
                                "roms/machines/dells200/Dell200256_HI_@DIP28.BIN",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ctat_common_init(model);

    return ret;
}

int
machine_at_ftbaby286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ftbaby286/AMI286_u17.bin",
                                "roms/machines/ftbaby286/AMI286_u18.bin",
                                0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ctat_common_init(model);

    return ret;
}

int
machine_at_ftcbaby286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ftcbaby286/AMI286_u17.bin",
								"roms/machines/ftcbaby286/AMI286_u18.bin",
								0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    return ret;
}

int
machine_at_pc286_1_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pc286_1/27C128@DIP28_286_LO.bin",
								"roms/machines/pc286_1/27C128@DIP28_286_HI.bin",
								0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;
	
	machine_at_ctat_common_init(model);

    return ret;
}

int
machine_at_powerat_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/powerat/286-TACT-320548-1.bin",
								"roms/machines/powerat/286-TACT-320548-2.bin",
								0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&cs8220_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_pwa286c_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pwa286c/1.04B(U72).bin",
								"roms/machines/pwa286c/1.04A(U70).bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ctat_common_init(model);

    return ret;
}

int
machine_at_pwrmate2_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pwrmate2/pwrmate2.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&cs8220_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_pb286b_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pb286b/EVEN256.bin",
								"roms/machines/pb286b/ODD256.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&cs8220_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_smc_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_s286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/s286/286-S-286-Peacock-LO.BIN",
						        "roms/machines/s286/286-S-286-Peacock-HI.BIN",
							     0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&cs8220_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_4l1024k_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/4l1024k/286-lo.bin",
								"roms/machines/4l1024k/286-hi.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ctat_common_init(model);

    return ret;
}

int
machine_at_super286c_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/super286c/hyundai_award286.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    machine_at_add_kbc(model);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&cs8220_device);

    return ret;
}

int
machine_at_at122_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/at122/FINAL.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ctat_common_init(model);

    return ret;
}

int
machine_at_dell286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dell286/final.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ctat_common_init(model);

    return ret;
}

int
machine_at_tuliptc7_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleavedr("roms/machines/tuliptc7/tc7be.bin",
                                 "roms/machines/tuliptc7/tc7bo.bin",
                                 0x000f8000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ctat_common_init(model);

    return ret;
}

int
machine_at_tuliptc9_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleavedr("roms/machines/tuliptc9/atcompact2-BIOS-EVEN.BIN",
                                 "roms/machines/tuliptc9/atcompact2-BIOS-ODD-27128.bin",
                                 0x000f8000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ctat_common_init(model);

    return ret;
}

int
machine_at_wellamerastar_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/wellamerastar/W_3.031_L.BIN",
                                "roms/machines/wellamerastar/W_3.031_H.BIN",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ctat_common_init(model);

    return ret;
}

/* GC103 */
int
machine_at_quadt286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/quadt286/QUADT89L.ROM",
                                "roms/machines/quadt286/QUADT89H.ROM",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&headland_gc10x_device);

    return ret;
}

int
machine_at_quadtat_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ibmatquadtel/BIOS_30MAR90_U27_QUADTEL_ENH_286_BIOS_3.05.01_27256.BIN",
                                "roms/machines/ibmatquadtel/BIOS_30MAR90_U47_QUADTEL_ENH_286_BIOS_3.05.01_27256.BIN",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ibm_common_init(model);

    return ret;
}

void
machine_at_headland_common_init(const machine_t *model, int type)
{
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if ((type != 2) && (fdc_current[0] == FDC_INTERNAL))
        device_add(&fdc_at_device);

    if (type == 2)
        device_add(&headland_ht18b_device);
    else if (type == 1)
        device_add(&headland_gc113_device);
    else
        device_add(&headland_gc10x_device);
}

int
machine_at_tg286m_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/tg286m/ami.bin",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);

    machine_at_headland_common_init(model, 1);

    return ret;
}

int
machine_at_emerson4412_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/emerson4412/EMERSON_4412_EVEN.bin",
								"roms/machines/emerson4412/EMERSON_4412_ODD.bin",
								0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);

    device_add(&headland_gc10x_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_octekg2_init(const machine_t *model)
{
    int ret = 0;
	const char *fn[2];

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
	int is_award = !strcmp(device_get_config_bios("bios"), "award");
    for (uint8_t i = 0; i < 2; i++)
            fn[i] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_vendor"), i);
        ret = bios_load_interleaved(fn[0], fn[1], 0x000f0000, 65536, 0);
	if (is_award)
		ret = bios_load_interleaved(fn[0], fn[1], 0x000e0000, 131072, 0);
    device_context_restore();

	machine_at_common_init(model);
	device_add(&headland_gc10x_device);
	mem_remap_top(384);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

  
    return ret;
}

static const device_config_t octekg2_config[] = {
    // clang-format off
    {
        .name = "bios_vendor",
        .description = "BIOS Vendor",
        .type = CONFIG_BIOS,
        .default_string = "ami",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "AMI", .internal_name = "ami", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 32768, .files = { "roms/machines/octekg2/AMI036313.bin", "roms/machines/octekg2/AMI044827.bin", "" } },
			{ .name = "Award", .internal_name = "award", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 65536, .files = { "roms/machines/octekg2/286-Octek-G2_U44.bin", "roms/machines/octekg2/286-Octek-G2_U45.bin", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t octekg2_device = {
    .name          = "Octek G2",
    .internal_name = "octekg2",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = octekg2_config
};

int
machine_at_pcs286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pcs286/pcs286_headland_1.42_LOW.bin",
								"roms/machines/pcs286/pcs286_headland_1.42_HIGH.bin",
								0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&headland_gc113_device);
	
	mem_remap_top(384);
	
	device_add(&olivetti_ioc02_device);
	
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_p3230_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p3230/p3230.bin",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);
	mem_remap_top(384);

    device_add(&headland_gc10x_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_schsys240_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/schsys240/BIOS_LOW_09-22-89-Id Nr50445 v1-07 pheonix technologies.BIN",
                                "roms/machines/schsys240/BIOS_HIGH_09-22-89-Id Nr50445 v1-07 pheonix technologies.BIN",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;
	
	machine_at_common_init(model);

    device_add(&headland_gc10x_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&bigjim_device);

    return ret;
}

int
machine_at_mkj17801_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/mkj17801/U5 24128AP - 286 EVEN.bin",
								"roms/machines/mkj17801/U6 24128AP - 286 ODD.bin",
								0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&headland_gc10x_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_s286_mfp_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/s286_mfp/Original 3.10.00 EVEN.bin",
								"roms/machines/s286_mfp/Original 3.10.00 ODD.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);
	
	device_add(&headland_gc113_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_p3238_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p3238/p3238.bin",
						   0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);
	
	device_add(&headland_gc113_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_ecsg2_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ecsg2/286_Plantron-L.BIN",
								"roms/machines/ecsg2/286_Plantron-H.BIN",
								0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&headland_gc113_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_super286eplus_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/super286eplus/EVEN_Hyundai_super-286E_M27256@DIP28.BIN",
								"roms/machines/super286eplus/ODD_Hyundai_super-286E_M27256@DIP28.BIN",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&headland_gc113_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add(&ide_isa_2ch_device);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_ptm1630_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ptm1630/PTM-1630 (L).bin",
								"roms/machines/ptm1630/PTM-1630 (H).bin",
								0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
    

    return ret;
}


int
machine_at_m216_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/m216/2pcm001.bin",
						   0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&headland_ht21c_d_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
    

    return ret;
}

// TODO
// Onboard Paradise PVGA1A-JK VGA Graphics
// Data Technology Corporation DTC7187 RLL Controller (Optional)
int
machine_at_ataripc4_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ataripc4/AMI_PC4X_1.7_EVEN.BIN",
                                "roms/machines/ataripc4/AMI_PC4X_1.7_ODD.BIN",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_elt286b_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/elt286b/286-ELT-286B-160B L.BIN",
								"roms/machines/elt286b/286-ELT-286B-160B H.BIN",
								0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}


int
machine_at_elt286b_160eb_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/elt286b_160eb/286-2061618 L.BIN",
								"roms/machines/elt286b_160eb/286-2061618 H.BIN",
								0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_m40_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/m40/AM27C256@DIP28 - ROM1 - U55 V3.03B.BIN",
								"roms/machines/m40/AM27C256@DIP28 - ROM2 - U56 V3.03B.BIN",
								0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_tc16_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/tc16/phoenix-286-plus-310-tulip-tc16-665cae0d7bddc223032572.BIN",
                           0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&neat_device);
	
	device_add_inst(&ns16450_device, 1);
    device_add_inst(&ns16450_device, 2);
    
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_nsc_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_netps286v_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/netps286v/lo.BIN",
                                "roms/machines/netps286v/hi.BIN",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_n8810m30_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/n8810m30/at286bios_53889.00.0.17jr.BIN",
							0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&neat_device);
	device_add(&p82c604_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

/* SCAMP */
int
machine_at_pc7286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pc7286/PC7286 BIOS (AM27C010@DIP32).BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add_params(&dw90c50_device, (void *) DW90C50_IDE);
    device_add(&vl82c113_device); /* The keyboard controller is part of the VL82c113. */

    device_add(&vlsi_scamp_device);

    return ret;
}

int
machine_at_auva286ct_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/auva286ct/286-VIPBAM-6-1 M215100-LO.BIN",
								"roms/machines/auva286ct/286-VIPBAM-6-1 M215100-HI.BIN",
								0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_neat_ami_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ami286/AMIC206.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_m215_init(const machine_t *model)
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

    device_add(&neat_nokia_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

static const device_config_t m215_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS",
        .type = CONFIG_BIOS,
        .default_string = "m215_mar89",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "ROM BIOS #7 Version 6.00 (03/22/89)", .internal_name = "m215_mar89", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/m215/m215_mar89.bin", "" } },
			{ .name = "ROM BIOS #7 Version 7.02 (02/01/90)", .internal_name = "m215_feb90", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/m215/m215_feb90.bin", "" } },  
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t m215_device = {
    .name          = "Nokia MikroMikko 3TT m215",
    .internal_name = "m215",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = m215_config
};

int
machine_at_3302_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/3302/f000-flex_drive_test.bin",
                           0x000f0000, 65536, 0);

    if (ret) {
        ret &= bios_load_aux_linear("roms/machines/3302/f800-setup_ncr3.5-013190.bin",
                                    0x000f8000, 32768, 0);
    }

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);
    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_px286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/px286/KENITEC.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&neat_device);

    return ret;
}

/* SCAT */
static void
machine_at_scat_init(const machine_t *model, int is_v4, int is_ami)
{
    machine_at_common_init(model);

    machine_at_add_kbc(model);

    if (is_v4)
        device_add(&scat_4_device);
    else
        device_add(&scat_device);
}

int
machine_at_pc5286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pc5286/PC5286",
                           0x000f0000, 65536, 0);
    ret &= rom_present("roms/machines/pc5286/c000.bin");

    if (bios_only || !ret)
        return ret;

    /* Patch the checksum to avoid checksum error. */
    if (rom[0xffff] == 0x2c)
        rom[0xffff] = 0x2b;

    machine_at_scat_init(model, 1, 0);

    device_add(&f82c710_device);

    device_add(machine_get_ide_device(machine));

    if (gfxcard[0] == VID_INTERNAL)
        device_add(&chips_82c452_pc5286_device);

    return ret;
}

int
machine_at_gw286ct_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/gw286ct/2ctc001.bin",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    device_add(&f82c710_device);

    machine_at_scat_init(model, 1, 0);

    device_add(machine_get_ide_device(machine));

    return ret;
}

int
machine_at_mb1212c_init(const machine_t *model)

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
	
	machine_at_scat_init(model, 0, 1);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);


    return ret;
}


static const device_config_t mb1212c_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "amibios_v1_1",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "AMIBIOS V1.1", .internal_name = "amibios_v1_1", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/mb1212c/amibios_v1_1.bin", "" } },
			{ .name = "AMIBIOS V1.2", .internal_name = "amibios_v1_2", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/mb1212c/amibios_v1_2.bin", "" } },  
            { .name = "C&T BIOS Version 125D (10/26/1990)", .internal_name = "ctbios_oct90", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/mb1212c/ctbios_oct90.bin", "" } },
			{ .name = "C&T BIOS Version 129D3 (01/18/1991)", .internal_name = "ctbios_jan91", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/mb1212c/ctbios_jan91.bin", "" } },  
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t mb1212c_device = {
    .name          = "Biostar MB-1212C",
    .internal_name = "mb1212c",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = mb1212c_config
};

int
machine_at_gdc212m_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/gdc212m/gdc212m_72h.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scat_init(model, 0, 1);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(machine_get_ide_device(machine));

    return ret;
}

int
machine_at_award286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/award286/award.bin",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scat_init(model, 0, 1);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(machine_get_ide_device(machine));

    return ret;
}

int
machine_at_super286tr_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/super286tr/hyundai_award286.bin",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scat_init(model, 0, 1);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_drsm35286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/drsm35286/syab04-665821fb81363428830424.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;
	
    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C651 | FDC37C6XX_IDE_PRI));
   
    machine_at_scat_init(model, 1, 0);
	
    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

int
machine_at_deskmaster286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/deskmaster286/SAMSUNG-DESKMASTER-28612-ROM.BIN",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scat_init(model, 0, 1);

    device_add(&f82c710_device);
        
    device_add(machine_get_ide_device(machine));

    return ret;
}

int
machine_at_spc4200p_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/spc4200p/u8.01",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scat_init(model, 0, 1);

    device_add(&f82c710_device);

    device_add(machine_get_ide_device(machine));

    return ret;
}

int
machine_at_spc4216p_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/spc4216p/7101.U8",
                                "roms/machines/spc4216p/AC64.U10",
                                0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scat_init(model, 1, 1);

    device_add(&f82c710_device);

    return ret;
}

int
machine_at_spc4620p_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/spc4620p/31005h.u8",
                                "roms/machines/spc4620p/31005h.u10",
                                0x000f0000, 131072, 0x8000);

    if (bios_only || !ret)
        return ret;

    if (gfxcard[0] == VID_INTERNAL)
        device_add(&ati28800k_spc4620p_device);

    machine_at_scat_init(model, 1, 1);

    device_add(&f82c710_device);

    device_add(machine_get_ide_device(machine));

    return ret;
}

int
machine_at_senor_scat286_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/senor286/AMI-DSC2-1115-061390-K8.rom",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scat_init(model, 0, 1);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_tekat1_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/tekat1/B700_241.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scat_init(model, 0, 1);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_vsc286e_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/vsc286e/PC7286 BIOS (AM27C010@DIP32).BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add_params(&dw90c50_device, (void *) DW90C50_IDE);
	
	device_add(&vlsi_scamp_device);
	device_add(&vl82c113_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

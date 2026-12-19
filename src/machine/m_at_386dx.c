/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Implementation of 386DX machines.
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
#include <86box/dma.h>
#include <86box/fdd.h>
#include <86box/fdc.h>
#include <86box/fdc_ext.h>
#include <86box/gameport.h>
#include <86box/pic.h>
#include <86box/pit.h>
#include <86box/rom.h>
#include <86box/serial.h>
#include <86box/sio.h>
#include <86box/hdc.h>
#include <86box/port_6x.h>
#include <86box/port_92.h>
#include <86box/video.h>
#include <86box/vid_cga.h>
#include <86box/vid_cga_comp.h>
#include <86box/flash.h>
#include <86box/scsi_ncr53c8xx.h>
#include <86box/hwm.h>
#include <86box/machine.h>
#include <86box/weitek.h>
#include <86box/plat_unused.h>
#include <86box/sound.h>

/* ISA */
/* Bit 3 clear means a Weitek coprocessor is installed, bit 2 clear an 80387. */
uint8_t
machine_compaq_p1_handler(void)
{
    return machine_generic_p1_handler() | (weitek_fitted() ? 0x00 : 0x08) | (hasfpu ? 0x00 : 0x04);
}

static const device_config_t deskpro386_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "deskpro386",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "September 1986",
                .internal_name = "deskpro386_09_1986",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/deskpro386/1986-09-04-HI.json.bin", "" }
            },
            {
                .name          = "May 1988",
                .internal_name = "deskpro386",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/deskpro386/1988-05-10.json.bin", "" }
            },
			{
                .name          = "November 1988",
                .internal_name = "deskpro386_11_1988",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/deskpro386/COMBINED.bin", "" }
            },
			{
                .name          = "April 1989",
                .internal_name = "deskpro386_04_1989",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/deskpro386/8904.bin", "" }
            },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t deskpro386_device = {
    .name          = "Compaq Deskpro 386",
    .internal_name = "deskpro386",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = deskpro386_config
};

int
machine_at_deskpro386_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linearr(fn, 0x000f8000, 65536, 0);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    video_reset(gfxcard[0]);

    device_add(&compaq_386_device);

    machine_at_common_init(model);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_portableiii386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linearr("roms/machines/portableiii/P.2 Combined.bin",
                                0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    video_reset(gfxcard[0]);

    if (hdc_current[0] == HDC_INTERNAL)
        device_add(machine_get_ide_device(machine));

    if (gfxcard[0] == VID_INTERNAL)
        device_add(&compaq_plasma_device);

    device_add(&compaq_386_device);

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_micronics386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/micronics386/386-Micronics-09-00021-EVEN.BIN",
                                "roms/machines/micronics386/386-Micronics-09-00021-ODD.BIN",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_init(model);
    device_add(&port_92_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_micronics386px_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/micronics386/386-Micronics-09-00021-LO.BIN",
                                "roms/machines/micronics386/386-Micronics-09-00021-HI.BIN",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_init(model);
    device_add(&port_92_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_mpfpc16_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/mpfpc16/U41.bin",
								"roms/machines/mpfpc16/U43.bin",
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
machine_at_mpfpc_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/mpfpc/386-bios-u41-v2-20-63794fd125f2b832441578.bin",
								"roms/machines/mpfpc/386-bios-u43-v2-20-63794fd115194441387087.bin",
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
machine_at_acer1100_386dx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/acer1100_386dx/Acer 1100-16-SE 386Bios V2.25 - U9.bin",
								"roms/machines/acer1100_386dx/Acer 1100-16-SE 386Bios V2.25 - U10.bin",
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
machine_at_xeni386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/xeni386/lep1-2-1.std",
							0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	device_add(&cs8220_device);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_pem2000_init(const machine_t *model)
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
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

static const device_config_t pem2000_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "pem2000_feb89",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "DTK 11/09/88", .internal_name = "pem2000_nov88", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/pem2000/pem2000_nov88.bin", "" } },
            { .name = "DTK 02/15/89", .internal_name = "pem2000_feb89", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/pem2000/pem2000_feb89.bin", "" } },
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};


const device_t pem2000_device = {
    .name          = "DTK PEM-2000",
    .internal_name = "pem2000",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = pem2000_config
};

int
machine_at_pem2530_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pem2530/386-DTK PEM-2530-Low.BIN",
								"roms/machines/pem2530/386-DTK PEM-2530-High.BIN",
								0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_pem2501_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn[2];

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    for (uint8_t i = 0; i < 2; i++)
            fn[i] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), i);
        ret = bios_load_interleaved(fn[0], fn[1], 0x000f0000, 65536, 0);
    device_context_restore();

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

static const device_config_t pem2501_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "dtk",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
			{ .name = "DTK 4.26", .internal_name = "dtk", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 131072, .files = { "roms/machines/pem2501/DTK PEM-3301 LOW (v4.26).bin", "roms/machines/pem2501/DTK PEM-3301 HIGH (v4.26).bin", "" } },
            { .name = "Phoenix 80386 ROM BIOS PLUS", .internal_name = "phoenix", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 131072, .files = { "roms/machines/pem2501/DTK_PEM-3301_Phoenix_11001_LOW.bin", "roms/machines/pem2501/DTK_PEM-3301_Phoenix_11001_HIGH.bin", "" } },
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};


const device_t pem2501_device = {
    .name          = "DTK PEM-2501",
    .internal_name = "pem2501",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = pem2501_config
};

int
machine_at_pcax3_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pcax3/EVAX3",
								"roms/machines/pcax3/ODAX3",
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
machine_at_epson_el3_33_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/epson_el3_33/M4.107",
							0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&epson_e01161na_device);
	mem_remap_top(384);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);


    return ret;
}

static const device_config_t intel301_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "phoenix_aug87",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
			{ .name = "Phoenix 3.06 (02/04/87)", .internal_name = "phoenix_feb87", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 65536, .files = { "roms/machines/intel301/451406-001_3.06.u52.bin", "roms/machines/intel301/451407-001_3.06.u53.bin", "" } },
            { .name = "Phoenix 386 1.00 (08/12/87)", .internal_name = "phoenix_aug87", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 65536, .files = { "roms/machines/intel301/U52_D27256@DIP28_EVEN.bin", "roms/machines/intel301/U53_D27256@DIP28_ODD.bin", "" } },
			{ .name = "Phoenix 386 PLUS 1.10", .internal_name = "phoenix_plus", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 65536, .files = { "roms/machines/intel301/v1.10.02.U52.bin", "roms/machines/intel301/v1.10.02.U53.bin", "" } },  
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};


const device_t intel301_device = {
    .name          = "Intel 301 System Board",
    .internal_name = "intel301",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = intel301_config
};

int
machine_at_intel301_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn[2];

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    for (uint8_t i = 0; i < 2; i++)
            fn[i] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios_versions"), i);
    ret = bios_load_interleaved(fn[0], fn[1], 0x000f0000, 65536, 0);
    device_context_restore();

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	mem_remap_top(384);
	
    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_intel302_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/intel302/456720-001_8904.bin",
								"roms/machines/intel302/456721-001_8904.bin",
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
machine_at_intel303_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/intel303/ROM3DX.bin",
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
machine_at_m380_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/m380/Olivetti M380 BIOS Version 1_09 PBUQ.bin",
                                "roms/machines/m380/Olivetti M380 BIOS Version 1_09 PBUZ.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
    device_add(&port_6x_olivetti_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	mem_remap_top(384);
	
	device_add_inst(&ns16450_device, 1);
    device_add_inst(&ns16450_device, 2);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_d525_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d525/BIOSDUMP.ROM",
							0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add(&vlsi_topcat_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_wysepc386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/wysepc386/ROM_socket LOW (10E)_labelled HX4 v3.62_D27256_DIP28.bin",
								"roms/machines/wysepc386/ROM_socket HIGH (10F)_labelled HX1 v3.62_HN27256G_DIP28.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	mem_remap_top(384);
	
	device_add_inst(&ns16450_device, 1);
    device_add_inst(&ns16450_device, 2);

	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_mic386p_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/mic386p/EVEN LOW.BIN",
							    "roms/machines/mic386p/ODD HIGH.BIN",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* ACC 2168 */
int
machine_at_acc386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/acc386/acc386.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&acc2168_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/*
 * HP Vectra 386/25 (D2360) machine assembly.
 *
 * The D2360 stores its 64 KB system BIOS in interleaved even/odd ROMs.  The
 * machine then reuses the common AT platform and adds only the board-specific
 * HP device and the C&T CS8233 chipset.  This keeps HP behaviour out of global
 * 86Box devices and lets the configured CPU remain a normal 386DX/25.
 */
int
machine_at_hpvectra386_init(const machine_t *model)
{
    nvr_t *nvr;
    int    ret;

    /* Load the two 32 KB ROM halves into the standard F0000h reset window. */
    ret = bios_load_interleaved("roms/machines/vectra386/D2360/EVEN.BIN",
                                "roms/machines/vectra386/D2360/ODD.BIN",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    /* Create the common AT core: DMA, PIC, PIT, NVR/RTC and shared buses. */
    machine_at_common_init(model);

    /*
     * machine_at_common_init() has already instantiated the generic AT NVR.
     * Link that same object to the D2360 board device, which owns only the HP
     * status latch and HP-specific CMOS fields/checksum.
     */
    nvr = (nvr_t *) device_get_priv(machine_get_nvr_device(machine));
    if (nvr == NULL)
        return 0;

    device_add_linked(&hpvectra386_board_device, nvr);

    /* Add the indexed CS8233 register, shadow, cache and clock behaviour. */
    device_add(&cs8233_device);

    /* The D2360 uses the standard AT floppy controller when selected. */
    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    /*
     * Instantiate the real AT 8042 selected by the machine-table entry.  This
     * is essential: the BIOS uses the KBC for keyboard status, reset and A20;
     * replacing or omitting it would make early POST diagnostics fail.
     * The HP-HIL controller advertised by the physical machine is not emulated.
     */
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

/* C&T 386/AT */
int
machine_at_ecs386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ecs386/AMI BIOS for ECS-386_32 motherboard - L chip.bin",
                                "roms/machines/ecs386/AMI BIOS for ECS-386_32 motherboard - H chip.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_spc6000a_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/spc6000a/3c80.u27",
                                "roms/machines/spc6000a/9f80.u26",
                                0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_tandy4000_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/tandy4000/BIOS Tandy 4000 v1.03.01.bin",
                           0x000f8000, 32768, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_a3805_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/a3805/AT27C256@DIP28_even.bin",
                                "roms/machines/a3805/AT27C256@DIP28_odd.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_unitron_u5908_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/unitron_u5908/EVEN.bin",
                                "roms/machines/unitron_u5908/ODD.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_ch38620b_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ch38620b/EC&T-1133-040990-K8_LOW_EVEN.bin",
                                "roms/machines/ch38620b/EC&T-1133-040990-K8_HIGH_ODD.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

static const device_config_t pc60iii_config[] = {
    // clang-format off
    {
        .name = "bios",
        .description = "BIOS",
        .type = CONFIG_BIOS,
        .default_string = "v1_0",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
			{ .name = "Phoenix 386 1.00 - 1.0", .internal_name = "v1_0", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 65536, .files = { "roms/machines/pc60iii/cbm-pc60-bios-lo_u52-v1.0-454300-001.bin", "roms/machines/pc60iii/cbm-pc60-bios-lo-u53-v1.0-454301-01.bin", "" } },
            { .name = "Phoenix 386 1.00 - 1.04", .internal_name = "v1_04", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 65536, .files = { "roms/machines/pc60iii/cbm-pc60-bios-lo_u53-v1.04-380892-01.bin", "roms/machines/pc60iii/cbm-pc60-bios-lo_u53-v1.04-380892-02.bin", "" } },
			{ .name = "Phoenix 386 ROM BIOS PLUS 1.10 - 1.30", .internal_name = "v1_30", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 131072, .files = { "roms/machines/pc60iii/cbm-pc60c-bios-lo-v1.30-390473-02.bin", "roms/machines/pc60iii/cbm-pc60c-bios-hi-v1.30-390474-02.bin", "" } },
			{ .name = "Phoenix 386 ROM BIOS PLUS 1.10 - 1.3", .internal_name = "v1_3", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 131072, .files = { "roms/machines/pc60iii/cbm-pc60c-bios-lo-v1.3-390473-02.bin", "roms/machines/pc60iii/cbm-pc60c-bios-hi-v1.3-390474-02.bin", "" } },
			{ .name = "Phoenix 386 ROM BIOS PLUS 1.10 - 1.33", .internal_name = "v1_33", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 131072, .files = { "roms/machines/pc60iii/cbm-pc60-bios-lo-v1.33-390473-04.bin", "roms/machines/pc60iii/cbm-pc60-bios-hi-v1.33-390474-04.bin", "" } },
			{ .name = "Phoenix 386 ROM BIOS PLUS 1.10 - 1.35", .internal_name = "v1_35", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 131072, .files = { "roms/machines/pc60iii/cbm-pc60c-bios-lo-v1.35-390473-06.bin", "roms/machines/pc60iii/cbm-pc60c-bios-hi-v1.35-390474-06.bin", "" } },  
			{ .name = "Phoenix 386 ROM BIOS PLUS 1.10 - 1.36", .internal_name = "v1_36", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 131072, .files = { "roms/machines/pc60iii/cbm-pc60c-bios-lo-v1.36-390473-07.bin", "roms/machines/pc60iii/cbm-pc60c-bios-hi-v1.36-390474-07.bin", "" } },  
			{ .name = "Phoenix 386 ROM BIOS PLUS 1.10 - 1.36.03", .internal_name = "v1_36_03", .bios_type = BIOS_NORMAL,
              .files_no = 2, .local = 0, .size = 131072, .files = { "roms/machines/pc60iii/cbm-pc60c-bios-lo-v1.3603-390473-07.bin", "roms/machines/pc60iii/cbm-pc60c-bios-hi-v1.3603-390474-07.bin", "" } },  
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};


const device_t pc60iii_device = {
    .name          = "Commodore PC-60 III",
    .internal_name = "pc60iii",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available 	   = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = pc60iii_config
};

int
machine_at_pc60iii_init(const machine_t *model)
{
   int         ret = 0;
    const char *fn[2];

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    int phoenix_old = !strcmp(device_get_config_bios("bios"), "v1_0") ||
	                  !strcmp(device_get_config_bios("bios"), "v1_04");
    for (uint8_t i = 0; i < 2; i++)
            fn[i] = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), i);
	if (phoenix_old)
		ret = bios_load_interleaved(fn[0], fn[1], 0x000f0000, 65536, 0);
	else
		    ret = bios_load_interleaved(fn[0], fn[1], 0x000e0000, 131072, 0);

    device_context_restore();

    machine_at_common_init(model);
    device_add(&cs8230_device);
	

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_dt386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/dt386/cbm-dt386-25c-bios-lo-v1.022e-391067-01.bin",
                                "roms/machines/dt386/cbm-dt386-25c-bios-hi-v1.022e-391068-01.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_t386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/t386/cbm-t386-bios-lo-v1.1022c-.bin",
                                "roms/machines/t386/cbm-t386-bios-hi-v1.1022c-.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_dells325_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dells325/F000_64K.ROM",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add(&port_92_device);
    device_add(&cs8230_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_gs386ct_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/gs386ct/386-Goldstar-E.bin",
                                "roms/machines/gs386ct/386-Goldstar-O.bin",
								0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_msi3102_3_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/msi3102-3/BIOS_3102-3_386_387_CHIPS_L_EVEN.bin",
                                "roms/machines/msi3102-3/BIOS_3102-3_386_387_CHIPS_H_ODD.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_msi3102_7_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/msi3102-7/EVEN.bin",
                                "roms/machines/msi3102-7/ODD.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_mxa386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/mxa386/MXA.BIN",
							0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_mk386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/mk386/RYS 103 1038 R4A 1900 IC-POS 55.bin",
                                "roms/machines/mk386/RYS 103 1037 R4A ED00 IC-POS 45.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
    device_add(&cs8230_nokia_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_trump386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/trump386/27C256@DIP28_L.bin",
                                "roms/machines/trump386/27C256@DIP28_H.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_pg750_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pg750/pg750_4.0_386_l.bin",
                                "roms/machines/pg750/pg750_4.0_386_h.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_trigem386v_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/trigem386v/tg386v_2chip_award_bios_lowodd.bin",
                                "roms/machines/trigem386v/tg386v_2chip_award_bios_higheven.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_asuscache386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/asuscache386/mainboard-asus-cache386-33-rev21-low-even-659048247505f355495242.bin",
                                "roms/machines/asuscache386/mainboard-asus-cache386-33-rev21-high-odd-6590482460bf2329957475.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&cs8230_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

/* ALi M1429 */
int
machine_at_ecs386v_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ecs386v/PANDA_386V.BIN",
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

/* OPTi 391 */
static const device_config_t dataexpert386wb_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "dataexpert386wb",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios = {
            {
                .name          = "AMIBIOS 050591",
                .internal_name = "dataexpert386wb_050591",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/dataexpert386wb/386-OPTI-386WB-10.BIN", "" }
            },
            {
                .name          = "MR BIOS V1.26",
                .internal_name = "dataexpert386wb",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/dataexpert386wb/st0386-wb-ver2-0-618f078c738cb397184464.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t dataexpert386wb_device = {
    .name          = "DataExpert 386C",
    .internal_name = "dataexpert386wb",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = dataexpert386wb_config
};

/* OPTi 381 */
int
machine_at_unitron_u5917b_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/unitron_u5917b/Unitron_U5917B-V2_phoenix_bios_v4_03_01.BIN",
						    0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&opti381_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_tam2533_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/tam2533/TAM33O0EVEN.BIN",
								"roms/machines/tam2533/TAM33O0ODD.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&opti381_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_ch38625c_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ch38625c/REF1116.BIN",
							0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add(&opti381_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_c386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/c386/C386V11.BIN",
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

int
machine_at_dataexpert386wb_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000f0000, 65536, 0);

    machine_at_common_init(model);

    device_add(&opti391_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_delta386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/delta386/iqs-6332f3d1d25fa184948209.bin",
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

int
machine_at_m321_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/m321/pcchips-m321-rev2.7_2-6015e43dc9a1c900996853.bin",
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

int
machine_at_d386wb_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d386wb/D386WB.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti391_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add_params(&fdc37c6xx_device, (void *) FDC37C651);

    return ret;
}

int
machine_at_gemini386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/gemini386/g3-bios-v1-10-g17-2-micronics-09-00086-02-27c512-628b8da0bd68d651412403.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&opti495sx_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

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

/* OPTi 495SLC */
int
machine_at_opti495_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/award495/opt495s.awa",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti495slc_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* SiS 310 */
int
machine_at_asus3863364k_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/asus3863364k/am27c512dip28-64b53c26be3d8160533563.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&rabbit_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* SiS 310 */
int
machine_at_asus386_3364k_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/asus386_3364k/am27c512dip28-64b53c26be3d8160533563.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&port_92_key_device);
    device_add(&rabbit_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_asus386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/asus386/ASUS_ISA-386C_BIOS.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&rabbit_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_asus386siq_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/asus386siq/bios-657e297a703d5076313977.bin",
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
int
machine_at_msi3113_7_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/msi3113-7/Mainboard_MSI_3113-7.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&rabbit_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* Symphony SL82C461 "Haydn II" */

int
machine_at_p386dx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p386dx/386_Peacock-P386DX-40-ZA224147.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&sl82c461_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add_params(&w837x7_device, (void *) (W83777F | W837X7_KEY_89));

    return ret;
}

static const device_config_t ac41224_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "nokia_v206",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "Nokia 2.06 (03/21/91)",
                .internal_name = "nokia_v206",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/ac41224/nokia_v206.bin", "" }
            },
            {
                .name          = "ICL 2.15 (02/10/92",
                .internal_name = "icl_v215",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/ac41224/icl_v215.bin", "" }
            },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t ac41224_device = {
    .name          = "Nokia/ICL AC41224",
    .internal_name = "ac41224_device",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = ac41224_config
};

int
machine_at_ac41224_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000f0000, 65536, 0);

    device_add(&tact83000_nokia_device);

    machine_at_common_init(model);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}
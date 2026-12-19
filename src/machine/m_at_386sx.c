/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Implementation of 386SX machines.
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
#include <86box/nvr.h>
#include <86box/port_6x.h>
#include <86box/port_92.h>
#define USE_SIO_DETECT
#include <86box/sio.h>
#include <86box/sound.h>
#include <86box/serial.h>
#include <86box/video.h>
#include <86box/vid_cga.h>
#include <86box/flash.h>
#include <86box/machine.h>

/*
 * HP Vectra 386/16N and 386/20N (D2480 BIOS) machine assembly.
 *
 * The combined 128 KiB image contains the onboard Video Seven/Headland video
 * BIOS in its first 32 KiB and the HP system BIOS in its second 64 KiB.  The
 * machine-specific board device owns the DPU, EEPROM and configurable legacy
 * I/O, while the TACT83000 device owns chipset register and memory behaviour.
 */
int
machine_at_hpvectra386n_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear(
        "roms/machines/vectra386n/HP_Vectra_386-20_D2480_BIOS.BIN",
        0x000e0000,
        131072,
        0
    );

    /*
     * Keep the complete image in the global ROM buffer for the TACT83000 high
     * alias.  The normal low system-BIOS mapping exposes only F0000h-FFFFFh.
     * The onboard HT208 initializer maps the embedded video-ROM slice at C0000h.
     */
    if (ret) {
        mem_mapping_set_addr(&bios_mapping, 0x000f0000, 0x00010000);
        mem_mapping_set_exec(&bios_mapping, &rom[0x00010000]);
    }

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    /* HP-specific DPU, board latch, EEPROM and configurable onboard I/O. */
    device_add(&hpvectra386n_board_device);

    /*
     * SW1/3 equivalent: instantiate the onboard HT208 only when Internal video
     * is selected.  External adapters leave the onboard VGA and its ROM absent.
     */
    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add(&tact83000_device);

    /* The BIOS uses the real AT 8042 for keyboard status, reset and A20. */
    device_add_params(machine_get_kbc_device(machine),
                      (void *) model->kbc_params);

    return ret;
}

/* ISA */
/*
 * Current bugs:
 * - soft-reboot after saving CMOS settings/pressing ctrl-alt-del produces an 8042 error
 */
int
machine_at_pc916sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/pc916sx/ncr_386sx_u46-17_7.3.bin",
                                "roms/machines/pc916sx/ncr_386sx_u12-19_7.3.bin",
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
machine_at_quadt386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/quadt386sx/QTC-SXM-EVEN-U3-05-07.BIN",
                                "roms/machines/quadt386sx/QTC-SXM-ODD-U3-05-07.BIN",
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
machine_at_cpu3216sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/cpu3216sx/3216SX-BIOS-LO.BIN",
                                "roms/machines/cpu3216sx/3216SX-BIOS-HI.BIN",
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
machine_at_p3349_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p3349/M27C1001_Magnavox2_unknown.BIN",
                                0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&vlsi_topcat_device);

    return ret;
}

int
machine_at_ch386scd_init(const machine_t *model)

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
	
	device_add(&intel_82335_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	 if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	

    return ret;
}


static const device_config_t ch386scd_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "amibios_sep89",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "AMIBIOS Version 091589", .internal_name = "amibios_sep89", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/ch386scd/amibios_sep89.bin", "" } },
            { .name = "AMIBIOS Version 040990", .internal_name = "amibios_apr90", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/ch386scd/amibios_apr90.bin", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t ch386scd_device = {
    .name          = "Chicony CH-386S-16C/D ",
    .internal_name = "ch386sd",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = ch386scd_config
};

int
machine_at_drsm55_init(const machine_t *model)

{
    int ret;

    ret = bios_load_linear("roms/machines/drsm55/DUMP1000.BIN",
							0x000f0000, 65536, 0);
							
	if (bios_only || !ret)
        return ret;

	
	machine_at_common_init(model);
	
	device_add(&intel_82335_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	 if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	

    return ret;
}

int
machine_at_ev1856_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/ev1856/AM27C256-EVEN.bin",
								"roms/machines/ev1856/AM27C256-ODD.bin",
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
machine_at_pwrmatesx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pwrmatesx/pwrmatesx.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add(machine_get_ide_device(machine));
	
	if (fdc_current[0] == FDC_INTERNAL) 
        device_add(&fdc_at_device); 
	

    return ret;
}

int
machine_at_d508_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/d508/d508.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&port_92_key_device);
	
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	

	if (fdc_current[0] == FDC_INTERNAL) 
        device_add(&fdc_at_device); 
	
	device_add(&intel_82335_device);
	

    return ret;
}

int
machine_at_d548_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/d548/even_low.rom",
								"roms/machines/d548/odd_high.rom",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&port_92_key_device);
	
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	device_add(&intel_82335_device);

    return ret;
}

int
machine_at_tandon386sx_init(const machine_t *model)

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
	
	mem_remap_top(384);
	
	 if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
 

    return ret;
}

static const device_config_t tandon386sx_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "tandon_v316",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "Tandon BIOS v3.16", .internal_name = "tandon_v316", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/tandon386sx/tandon_v316.bin", "" } },
            { .name = "Tandon BIOS v3.64", .internal_name = "mrbios_nov90", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/tandon386sx/tandon_v364.bin", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t tandon386sx_device = {
    .name          = "TANDON CORPORATION 386SX PAC/TARGA 16MHZ",
    .internal_name = "tandon386sx",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = tandon386sx_config
};

int
machine_at_mxs386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/mxs386/MXS_LOW.bin",
								"roms/machines/mxs386/MXS_HIGH.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	mem_remap_top(384);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	device_add(&intel_82335_device);

    return ret;
}

int
machine_at_octek386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/octek386sx/Low.bin",
								"roms/machines/octek386sx/High.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	device_add(&intel_82335_device);

    return ret;
}

/* ACC2036 */
static const device_config_t pbl300sx_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "pbl300sx",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios           = {
            {
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision 19910723091302",
                .internal_name = "pbl300sx_1991",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/pbl300sx/V1.10_1113_910723.bin", "" }
            },
            {
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision 19920910",
                .internal_name = "pbl300sx",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/pbl300sx/pb_l300sx_1992.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t pbl300sx_device = {
    .name          = "Packard Bell PB300",
    .internal_name = "pbl300sx",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = pbl300sx_config
};

int
machine_at_pbl300sx_init(const machine_t *model)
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

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
    device_add(&acc2036_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add_params(&um866x_device, (void *) (UM82C862F | UM866X_IDE_PRI));

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

/* ALi M1217 */
int
machine_at_arb1374_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/arb1374/1374s.rom",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&ali1217_device);
    device_add(machine_get_ide_device(machine));
    device_add_params(&w83877_device, (void *) (W83877F | W83877_3F0 | W83XX7_IDE_PRI));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_sbc350a_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/sbc350a/350a.rom",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&ali1217_device);
    device_add(machine_get_ide_device(machine));
    device_add_params(&fdc37c6xx_device, (void *) (FDC37C665 | FDC37C6XX_IDE_PRI));
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_flytech386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/flytech386/FLYTECH.BIO",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&ali1217_device);
    device_add(machine_get_ide_device(machine));
    device_add_params(&w837x7_device, (void *) (W83787F | W837X7_KEY_89 | W83XX7_IDE_PRI | W837X7_IDE_START));

    if (gfxcard[0] == VID_INTERNAL)
        device_add(&tvga8900_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

static const device_config_t c325ax_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "325ax",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = { { 0 } },
        .bios = {
            {
                .name          = "AMIBIOS 070791",
                .internal_name = "325ax",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/325ax/M27C512.BIN", "" }
            },
            {
                .name          = "MR BIOS V1.41",
                .internal_name = "mr1217",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/325ax/mrbios.BIN", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t c325ax_device = {
    .name          = "Chaintech 3xxAX/AXB",
    .internal_name = "325ax",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = c325ax_config
};

int
machine_at_325ax_init(const machine_t *model)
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

    device_add(&ali1217_device);
    device_add(&fdc_at_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_mr1217_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/mr1217/mrbios.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&ali1217_device);
    device_add(&fdc_at_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    return ret;
}

int
machine_at_dfi386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dfi386sx/z.rom-5f6dc73f77472686744497.rom",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&ali1217_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_mill_magictronics386_init(const machine_t *model)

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
	
	device_add(&ali1217_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	 if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);


    return ret;
}
static const device_config_t mill_magictronics386_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "amibios_milltronics",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "AMIBIOS (Milltronics)", .internal_name = "amibios_milltronics", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/mill_magictronics386/amibios_milltronics.bin", "" } },
            { .name = "AMIBIOS (Magitronics)", .internal_name = "amibios_magitronics", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/mill_magictronics386/amibios_magitronics.bin", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t mill_magictronics386_device = {
    .name          = "Mill/Magitronics 200-03690-412-6A",
    .internal_name = "mill_magictronics386",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = mill_magictronics386_config
};

/* ALi M1409 */
int
machine_at_acer100t_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/acer100t/acer386.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_ps2_ide_init(model);

    device_add(&ali1409_device);
    if (gfxcard[0] == VID_INTERNAL)
        device_add(&oti077_acer100t_device);
     
    device_add_params(&pc87310_device, (void *) (PC87310_ALI));
    
    return ret;
}

/* HT18 */
int
machine_at_ama932j_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ama932j/ami.bin",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(&oti067_ama932j_device);

    machine_at_headland_common_init(model, 2);

    device_add_params(&pc87310_device, (void *) (PC87310_ALI));

    return ret;
}

int
machine_at_tandy1000rsx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/tandy1000rsx/tandy-1000rsx-1-10.00.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);

    device_add(&headland_ht18c_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    if (sound_card_current[0] == SOUND_INTERNAL)
        machine_snd = device_add(machine_get_snd_device(machine));

    return ret;
}

int
machine_at_bookpc_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/bookpc/BOOK_PC_v11.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    machine_at_headland_common_init(model, 2);

    device_add_params(&pc87310_device, (void *) (PC87310_ALI));

    return ret;
}

int
machine_at_gc113_386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/gc113_386sx/QUADTEL-.BIO",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    machine_at_headland_common_init(model, 1);

	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
    return ret;
}

int
machine_at_mg386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/mg386sx/mg-3862002s_quadtel_bios_101466.bin",
						   0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add(&headland_gc10x_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_nsc_dp8473_device);
    

    return ret;
}

int
machine_at_t1000rsx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/t1000rsx/tandy-1000rsx-1-10.00-5f70fba6020e2422950521.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_ide_init(model);

	device_add(&headland_ht18c_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add(&pssj_1e0_device);
	
	if (gfxcard[0] == VID_INTERNAL)
       device_add(&gd5402_onboard_device);
	
    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_ax3s_25_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ax3s_25/081192.BIN",
						    0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	device_add(&headland_ht18c_device);
	
    return ret;
}

int
machine_at_mecerb64x_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/mecerb64x/B640&B642.bin",
						    0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	device_add(&headland_ht18a_device);
    return ret;
}

int
machine_at_npm162025_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/npm162025/NPM25-H0_LO.bin",
								"roms/machines/npm162025/NPM25-H0_HI.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	device_add(&headland_ht18b_device);
    return ret;
}

/* Intel 82335 */
int
machine_at_adi386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/adi386sx/3iip001l.bin",
                                "roms/machines/adi386sx/3iip001h.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&intel_82335_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_shuttle386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/shuttle386sx/386-Shuttle386SX-Even.BIN",
                                "roms/machines/shuttle386sx/386-Shuttle386SX-Odd.BIN",
                                0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&intel_82335_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* NEAT */
int
machine_at_cmdsl386sx16_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/cmdsl386sx16/cbm-sl386sx-bios-lo-v1.04-390914-04.bin",
                                "roms/machines/cmdsl386sx16/cbm-sl386sx-bios-hi-v1.04-390915-04.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&neat_device);
    device_add(&ide_isa_device);
    /* Two serial ports - on the real hardware SL386SX-16, they are on the single UMC UM82C452. */
    device_add_inst(&ns16450_device, 1);
    device_add_inst(&ns16450_device, 2);

    return ret;
}

int
machine_at_pc50_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/pc50/cbm-pc50c-bios-v1.01.03-391236-02-9b00.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;


    machine_at_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&neat_device);
	
	device_add(machine_get_ide_device(machine));
	
	device_add(&cbm_io_device);
	
    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	

    return ret;
}

int
machine_at_neat_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dtk386/3cto001.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_init(model);

    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_friend386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/friend386sx/FTK_FRIEND_386SX_ENSX-1220-121589-K8_combined.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;


    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	

    return ret;
}

int
machine_at_c386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/c386sx/386SX_L.bin",
								"roms/machines/c386sx/386SX_H.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;


    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	

    return ret;
}

int
machine_at_me386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/me386sx/bios_low_N1.10.20_27C256.bin",
								"roms/machines/me386sx/bios_hi_N1.10.20_27C256.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;


    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	

    return ret;
}

int
machine_at_p3345_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/p3345/BIOS_EVEN.BIN",
								"roms/machines/p3345/BIOS_ODD.BIN",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;


    machine_at_common_ide_init(model);
	
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&neat_device);
	device_add(&p82c604_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	

    return ret;
}

int
machine_at_sx386_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/sx386/LOW.bin",
								"roms/machines/sx386/HIGH.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;


    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	

    return ret;
}

int
machine_at_dataexpert386sxneat_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/dataexpert386sxneat/dataexpert-386sx-EVEN.bin",
								"roms/machines/dataexpert386sxneat/dataexpert-386sx-ODD.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;


    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
	

    return ret;
}

int
machine_at_npm16_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/npm16/386-VIP-M345000even.BIN",
								"roms/machines/npm16/386-VIP-M345000odd.bin",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;


    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&neat_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
    return ret;
}

/* NEATsx */
int
machine_at_k386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/k386sx/k386sx-L.BIN",
								"roms/machines/k386sx/k386sx-H.BIN",
								0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;


    machine_at_common_init(model);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    device_add(&neat_sx_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
	
    return ret;
}

/* NEATsx */
int
machine_at_if386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/if386sx/OKI_IF386SX_odd.bin",
                                "roms/machines/if386sx/OKI_IF386SX_even.bin",
                                0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add(&neat_sx_device);

    device_add(&if386jega_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    /*
       One serial port - on the real hardware IF386AX, it is on the VL 16C451,
       alognside the bidirectional parallel port.
     */
    device_add_inst(&ns16450_device, 1);

    return ret;
}

/* OPTi 283 */
int
machine_at_svc386sxp1_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/svc386sxp1/svc-386sx-am27c512dip28-6468c04f09d89320349795.bin",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&opti283_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_olivetti_m300_01_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/olivetti_m300_01/AM27C010DIP32-unknown.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;
	
	machine_at_common_init(model);
	
	device_add(&port_6x_olivetti_device);
	device_add(&olivetti_nord_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add_params(&pc87310_device, (void *) (PCX73XX_IDE));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
    

    return ret;
}

int
machine_at_olivetti_m300_05_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/olivetti_m300_05/BIOS.ROM",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;
	
	machine_at_common_init(model);
	
	device_add(&port_6x_olivetti_device);
	device_add(&olivetti_nord_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add_params(&pc87310_device, (void *) (PCX73XX_IDE));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
    

    return ret;
}

int
machine_at_olivetti_m300_10_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/olivetti_m300_10/BIOS.ROM",
			   0x000f0000, 65536, 0);

    if (bios_only || !ret)
	return ret;

    machine_at_common_ide_init(model);

    device_add(&olivetti_nord_device);
    
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
    
    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_nsc_dp8473_device);
    
    /* should be a PVGA1B/WD90C00 with custom BIOS */
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    return ret;
}

/* OPTi 283 */

int
machine_at_olivetti_m300_08_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/olivetti_m300_08/BIOS.ROM",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;
	
	machine_at_common_init(model);
	
	device_add(&port_6x_olivetti_device);
	device_add(&opti283_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add(machine_get_ide_device(machine));
	device_add_params(&pc87310_device, (void *) (PC87310_ALI));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
    

    return ret;
}

int
machine_at_olivetti_m300_15_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/olivetti_m300_15/BIOS.ROM",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;
	
	machine_at_common_init(model);
	
	device_add(&port_6x_olivetti_device);
	device_add(&opti283_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	device_add(machine_get_ide_device(machine));
	device_add_params(&pc87310_device, (void *) (PC87310_ALI));
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
    

    return ret;
}

int
machine_at_svc386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/svc386sx/svc-386sx-am27c512dip28-6468c04f09d89320349795.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;
	
	machine_at_common_init(model);
	device_add(&opti283_device);
	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
    

    return ret;
}

int
machine_at_p386sx_init(const machine_t *model)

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
	
	device_add(&opti283_device);
    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);
	
	 if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

static const device_config_t p386sx_config[] = {
    // clang-format off
    {
        .name = "bios_versions",
        .description = "BIOS Versions",
        .type = CONFIG_BIOS,
        .default_string = "amibios_jul91",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 }, /*W1*/
        .bios = {
            { .name = "AMIBIOS (07/1991)", .internal_name = "amibios_jul91", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/p386sx/amibios_jul91.bin", "" } },
            { .name = "Mr. BIOS 1.0A (11/18/1990)", .internal_name = "mrbios_nov90", .bios_type = BIOS_NORMAL,
              .files_no = 1, .local = 0, .size = 65536, .files = { "roms/machines/p386sx/mrbios_nov90.bin", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
};



const device_t p386sx_device = {
    .name          = "QDI P386SX/25 PW",
    .internal_name = "p386sx",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = p386sx_config
};

/* OPTi 291 */
int
machine_at_awardsx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/awardsx/Unknown 386SX OPTi291 - Award (original).BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_init(model);

    device_add(&opti291_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

static const device_config_t golf_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "golf",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .bios           = {
            {
                .name          = "SMT GLMON-SX BIOS - Revision V1R6",
                .internal_name = "golf_v1r6",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/golf/GOLF_SX_V1R6_11M.BIN", "" }
            },
            {
                .name          = "SMT GLMON-SX BIOS - Revision V1R7",
                .internal_name = "golf",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 65536,
                .files         = { "roms/machines/golf/GOLF_SX_V1R7.BIN", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t golf_device = {
    .name          = "SMT-Goupil Golf",
    .internal_name = "golf",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = golf_config
};


int
machine_at_golf_init(const machine_t *model)
{
    int         ret = 0;
    const char *fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn  = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000f0000, 65536, 0);
    device_context_restore();

    if (bios_only || !ret)
        return ret;

    machine_at_init(model);

    device_add(&opti291_device);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* SCAMP */
int
machine_at_n342_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/n342/386-MYSA Tandon.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;
	
    machine_at_common_init(model);
	
    device_add_params(&um866x_device, (void *) (UM82C862F | UM866X_IDE_PRI));
	
    device_add(&vl82c113_device); /* The keyboard controller is part of the VL82c113. */

    device_add(&vlsi_scamp_device);

    return ret;
}

int
machine_at_cmdsl386sx25_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/cmdsl386sx25/f000.rom",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    if (gfxcard[0] == VID_INTERNAL)
        device_add(&gd5402_onboard_commodore_device);

    machine_at_common_init(model);

    device_add(machine_get_ide_device(machine));

    device_add_params(&pc87310_device, (void *) (PC87310_ALI));
    device_add(&vl82c113_device); /* The keyboard controller is part of the VL82c113. */

    device_add(&vlsi_scamp_device);

    return ret;
}

static void
machine_at_scamp_common_init(const machine_t *model, int is_ps2)
{
    machine_at_common_ide_init(model);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&vlsi_scamp_device);
}

int
machine_at_dataexpert386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/dataexpert386sx/5e9f20e5ef967717086346.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scamp_common_init(model, 0);

    return ret;
}

static const device_config_t dells333sl_config[] = {
    // clang-format off
    {
        .name           = "bios",
        .description    = "BIOS Version",
        .type           = CONFIG_BIOS,
        .default_string = "dells333sl",
        .default_int    = 0,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .bios           = {
            {
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision J01 (Jostens OEM)",
                .internal_name = "dells333sl_j01",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/dells333sl/DELL386.BIN", "" }
            },
            {
                .name          = "Phoenix ROM BIOS PLUS 1.10 - Revision A02",
                .internal_name = "dells333sl",
                .bios_type     = BIOS_NORMAL,
                .files_no      = 1,
                .local         = 0,
                .size          = 131072,
                .files         = { "roms/machines/dells333sl/Dell_386SX_30807_UBIOS_B400_VLSI_VL82C311_Cirrus_Logic_GD5420.bin", "" }
            },
            { .files_no = 0 }
        }
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t dells333sl_device = {
    .name          = "Dell System 333s/L",
    .internal_name = "dells333sl",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = dells333sl_config
};

int
machine_at_dells333sl_init(const machine_t *model)
{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000e0000, 262144, 0);
    memcpy(rom, &(rom[0x00020000]), 131072);
    mem_mapping_set_addr(&bios_mapping, 0x0c0000, 0x40000);
    mem_mapping_set_exec(&bios_mapping, rom);
    device_context_restore();

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    machine_at_common_init(model);

    device_add(machine_get_ide_device(machine));

    device_add_params(&pc873xx_device, (void *) (PCX73XX_IDE_PRI | PCX730X_26E));
    device_add(&vl82c113_device); /* The keyboard controller is part of the VL82c113. */

    device_add(&vlsi_scamp_device);

    return ret;
}

static const device_config_t fic386sxvhcom_config[] = {
    // clang-format off
    {
        .name = "bios",
        .description = "BIOS Version",
        .type = CONFIG_BIOS,
        .default_string = "ami",
        .default_int = 0,
        .file_filter = "",
        .spinner = { 0 },
        .bios = {
            { .name = "AMIBIOS", .internal_name = "ami", .bios_type = BIOS_NORMAL, 
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/fic386sxvhcom/Zida386sx.bin", "" } },
            { .name = "Award 3.15", .internal_name = "award", .bios_type = BIOS_NORMAL, 
              .files_no = 1, .local = 0, .size = 131072, .files = { "roms/machines/fic386sxvhcom/386-80386SX-VH-COM.BIN", "" } },
            { .files_no = 0 }
        },
    },
    { .name = "", .description = "", .type = CONFIG_END }
    // clang-format on
};

const device_t fic386sxvhcom_device = {
    .name          = "FIC 80386SX-VH-COM",
    .internal_name = "fic386sxvhcom_device",
    .flags         = 0,
    .local         = 0,
    .init          = NULL,
    .close         = NULL,
    .reset         = NULL,
    .available     = NULL,
    .speed_changed = NULL,
    .force_redraw  = NULL,
    .config        = fic386sxvhcom_config
};

int
machine_at_fic386sxvhcom_init(const machine_t *model)
{
    int ret = 0;
    const char* fn;

    /* No ROMs available */
    if (!device_available(model->device))
        return ret;

    device_context(model->device);
    fn = device_get_bios_file(machine_get_device(machine), device_get_config_bios("bios"), 0);
    ret = bios_load_linear(fn, 0x000f0000, 65536, 0);
    device_context_restore();

    machine_at_common_init(model);
	
    device_add(&vl82c113_device); /* The keyboard controller is part of the VL82c113. */

    device_add(&vlsi_scamp_device);
	
	if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

int
machine_at_ncr3225_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/ncr3225/BIO10600.BIN",
                           0x000c0000, 262144, 0);

    if (bios_only || !ret)
        return ret;
	
	machine_at_common_init(model);
	device_add(&vlsi_scamp_device);
	device_add(&vl82c113_device);
	
	memcpy(&rom[0x00020000], rom, 131072);
	
	video_reset(gfxcard[0]);

    if (gfxcard[0] != VID_INTERNAL) {
        for (uint16_t i = 0; i < 32768; i++)
            rom[i] = mem_readb_phys(0x000c0000 + i);
    }
    mem_mapping_set_addr(&bios_mapping, 0x0c0000, 0x40000);
    mem_mapping_set_exec(&bios_mapping, rom);
	
	 device_add_params(&fdc37c6xx_device, (void *) FDC37C651);
	 
	 if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
    

    return ret;
}

int
machine_at_p3239_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/p3239/p3239.BIN",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;
	
	machine_at_common_init(model);
	device_add(&vlsi_scamp_device);
	device_add(&vl82c113_device);
	
	device_add(machine_get_ide_device(machine));
	
	 if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);
    

    return ret;
}

int
machine_at_spc6033p_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/spc6033p/phoenix.BIN",
                           0x000f0000, 65536, 0x10000);

    if (bios_only || !ret)
        return ret;

    if (gfxcard[0] == VID_INTERNAL)
        device_add(&ati28800k_spc6033p_device);

    machine_at_scamp_common_init(model, 1);

    return ret;
}

/* SCATsx */
static void
machine_at_scatsx_init(const machine_t *model)
{
    machine_at_common_init(model);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    device_add(&scat_sx_device);
}

int
machine_at_etc386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/etc386sx/EISATECH_386SX.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scatsx_init(model);

    return ret;
}

int
machine_at_kmxc02_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/kmxc02/3ctm005.bin",
                           0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scatsx_init(model);

    return ret;
}

int
machine_at_mistation_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/mistation/MITAC3052E_TMS27C010A@DIP32.bin",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add(&scat_device);
	
	if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));
	
	device_add_params(&fdc37c6xx_device, (void *) FDC37C651);

    return ret;
}

int
machine_at_tekat2_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/tekat2/T701_AT2_V220.rom",
                           0x000e0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_scatsx_init(model);

    return ret;
}

int
machine_at_zds386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/zds386sx/Z386SX.BIN",
                           0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    device_add(&wd_fe3600_device);

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    if (fdc_current[0] == FDC_INTERNAL)
        device_add(&fdc_at_device);

    return ret;
}

/* WD76C10 */
int
machine_at_wd76c10_init(const machine_t *model)
{
    int ret;

    ret = bios_load_interleaved("roms/machines/megapc/41651-bios lo.u18",
                                "roms/machines/megapc/211253-bios hi.u19",
                                0x000f0000, 65536, 0x08000);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add(&wd76c10_device);

    return ret;
}

int
machine_at_prolinea386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/prolinea386sx/roadrunner.rom",
                            0x000f0000, 65536, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);
	
    if (gfxcard[0] == VID_INTERNAL)
        device_add(machine_get_vid_device(machine));

    device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add(&wd76c10_device);

    return ret;
}


int
machine_at_gw2kslimline386sx_init(const machine_t *model)
{
    int ret;

    ret = bios_load_linear("roms/machines/gw2kslimline386sx/BIOS_QUADTEL_3.05.06.bin",
                            0x000f0000, 131072, 0);

    if (bios_only || !ret)
        return ret;

    machine_at_common_init(model);

    if (gfxcard[0] == VID_INTERNAL)
        device_add(&paradise_wd90c11_megapc_device);

	device_add_params(machine_get_kbc_device(machine), (void *) model->kbc_params);

    device_add(&wd76c10_device);

    return ret;
}

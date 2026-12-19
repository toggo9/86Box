/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Handling of the emulated machines.
 *
 * Authors: Sarah Walker, <https://pcem-emulator.co.uk/>
 *          Miran Grca, <mgrca8@gmail.com>
 *          Fred N. van Kempen, <decwiz@yahoo.com>
 *          Jasmine Iwanek, <jriwanek@gmail.com>
 *
 *          Copyright 2008-2020 Sarah Walker.
 *          Copyright 2016-2025 Miran Grca.
 *          Copyright 2017-2020 Fred N. van Kempen.
 *          Copyright 2025      Jasmine Iwanek.
 */
#ifndef EMU_MACHINE_H
#define EMU_MACHINE_H

/* Machine feature flags. */
#define MACHINE_BUS_NONE      0x00000000 /* sys has no bus */
/* Feature flags for BUS'es. */
#define MACHINE_BUS_CASSETTE  0x00000001 /* sys has cassette port */
#define MACHINE_BUS_SIDECAR   0x00000002 /* sys has PCjr sidecar bus */
#define MACHINE_BUS_ISA       0x00000004 /* sys has ISA bus */
#define MACHINE_BUS_XT_KBD    0x00000008 /* sys has an XT keyboard port */
#define MACHINE_BUS_CBUS      0x00000010 /* sys has C-BUS bus */
#define MACHINE_BUS_ISA16     0x00000020 /* sys has ISA16 bus - PC/AT architecture */
#define MACHINE_BUS_AT_KBD    0x00000040 /* sys has an AT keyboard port */
#define MACHINE_BUS_MCA       0x00000080 /* sys has MCA bus */
#define MACHINE_BUS_MCA32     0x00000100 /* sys has MCA32 bus */
#define MACHINE_BUS_PS2_PORTS 0x00000200 /* system has PS/2 keyboard and mouse ports */
#define MACHINE_BUS_PS2       MACHINE_BUS_PS2_PORTS
#define MACHINE_BUS_PCMCIA    0x00000400 /* sys has PCMCIA bus */
#define MACHINE_BUS_HIL       0x00000800 /* system has HP HIL keyboard and mouse ports */
#define MACHINE_BUS_EISA      0x00001000 /* sys has EISA bus */
#define MACHINE_BUS_AT32      0x00002000 /* sys has Mylex AT/32 local bus */
#define MACHINE_BUS_OLB       0x00004000 /* sys has OPTi local bus */
#define MACHINE_BUS_VLB       0x00008000 /* sys has VL bus */
#define MACHINE_BUS_PCI       0x00010000 /* sys has PCI bus */
#define MACHINE_BUS_CARDBUS   0x00020000 /* sys has CardBus bus */
#define MACHINE_BUS_USB       0x00040000 /* sys has USB bus */
#define MACHINE_BUS_AGP       0x00080000 /* sys has AGP bus */
#define MACHINE_BUS_AC97      0x00100000 /* sys has AC97 bus (ACR/AMR/CNR slot) */
/* Aliases. */
#define MACHINE_CASSETTE    (MACHINE_BUS_CASSETTE) /* sys has cassette port */
/* Combined flags. */
#define MACHINE_PC          (MACHINE_BUS_ISA)                     /* sys is PC/XT-compatible (ISA) */
#define MACHINE_AT          (MACHINE_BUS_ISA | MACHINE_BUS_ISA16) /* sys is AT-compatible (ISA + ISA16) */
#define MACHINE_PC98        (MACHINE_BUS_CBUS)                    /* sys is NEC PC-98x1 series */
#define MACHINE_EISA        (MACHINE_BUS_EISA | MACHINE_AT)       /* sys is AT-compatible with EISA */
#define MACHINE_VLB         (MACHINE_BUS_VLB | MACHINE_AT)        /* sys is AT-compatible with VLB */
#define MACHINE_VLB98       (MACHINE_BUS_VLB | MACHINE_PC98)      /* sys is NEC PC-98x1 series with VLB (did that even exist?) */
#define MACHINE_VLBE        (MACHINE_BUS_VLB | MACHINE_EISA)      /* sys is AT-compatible with EISA and VLB */
#define MACHINE_MCA         (MACHINE_BUS_MCA)                     /* sys is MCA */
#define MACHINE_PCI         (MACHINE_BUS_PCI | MACHINE_AT)        /* sys is AT-compatible with PCI */
#define MACHINE_PCI98       (MACHINE_BUS_PCI | MACHINE_PC98)      /* sys is NEC PC-98x1 series with PCI */
#define MACHINE_PCIE        (MACHINE_BUS_PCI | MACHINE_EISA)      /* sys is AT-compatible with PCI, and EISA */
#define MACHINE_PCIV        (MACHINE_BUS_PCI | MACHINE_VLB)       /* sys is AT-compatible with PCI and VLB */
#define MACHINE_PCIVE       (MACHINE_BUS_PCI | MACHINE_VLBE)      /* sys is AT-compatible with PCI, VLB, and EISA */
#define MACHINE_PCMCIA      (MACHINE_BUS_PCMCIA | MACHINE_AT)     /* sys is AT-compatible laptop with PCMCIA */
#define MACHINE_AGP         (MACHINE_BUS_AGP | MACHINE_PCI)       /* sys is AT-compatible with AGP  */
#define MACHINE_AGP98       (MACHINE_BUS_AGP | MACHINE_PCI98)     /* sys is NEC PC-98x1 series with AGP (did that even exist?) */

#define MACHINE_PC5150      (MACHINE_CASSETTE | MACHINE_PC)          /* sys is IBM PC 5150 */
#define MACHINE_PCJR        (MACHINE_CASSETTE | MACHINE_BUS_SIDECAR) /* sys is PCjr */
#define MACHINE_PS2         (MACHINE_AT | MACHINE_BUS_PS2)           /* sys is PS/2 */
#define MACHINE_PS2_MCA     (MACHINE_MCA | MACHINE_BUS_PS2)          /* sys is MCA PS/2 */
#define MACHINE_PS2_VLB     (MACHINE_VLB | MACHINE_BUS_PS2)          /* sys is VLB PS/2 */
#define MACHINE_PS2_PCI     (MACHINE_PCI | MACHINE_BUS_PS2)          /* sys is PCI PS/2 */
#define MACHINE_PS2_PCIV    (MACHINE_PCIV | MACHINE_BUS_PS2)         /* sys is VLB/PCI PS/2 */
#define MACHINE_PS2_AGP     (MACHINE_AGP | MACHINE_BUS_PS2)          /* sys is AGP PS/2 */
#define MACHINE_PS2_A97     (MACHINE_PS2_AGP | MACHINE_BUS_AC97)     /* sys is AGP/AC97 PS/2 */
#define MACHINE_PS2_NOISA   (MACHINE_PS2_AGP & ~MACHINE_AT)          /* sys is AGP PS/2 without ISA */
#define MACHINE_PS2_PCIONLY (MACHINE_PS2_NOISA & ~MACHINE_BUS_AGP)   /* sys is PCI PS/2 without ISA */
#define MACHINE_PS2_NOI97   (MACHINE_PS2_A97 & ~MACHINE_AT)          /* sys is AGP/AC97 PS/2 without ISA */

/* Feature flags for miscellaneous internal devices. */
#define MACHINE_FLAGS_NONE        0x0000000000000000ULL /* sys has no int devices */
#define MACHINE_NO_FPU_SOCKET     0x0000000000000001ULL /* sys has no ext FPU socket */
#define MACHINE_SOFTFLOAT_ONLY    0x0000000000000002ULL /* sys requires SoftFloat FPU */
#define MACHINE_VIDEO             0x0000000000000004ULL /* sys has int video */
#define MACHINE_VIDEO_EXT         0x0000000000000008ULL /* sys has ext display */
#define MACHINE_VIDEO_ONLY        0x0000000000000010ULL /* sys has fixed video */
#define MACHINE_KEYBOARD          0x0000000000000020ULL /* sys has int keyboard */
#define MACHINE_MOUSE             0x0000000000000040ULL /* sys has int mouse */
#define MACHINE_FDC               0x0000000000000080ULL /* sys has int FDC */
#define MACHINE_LPT_PRI           0x0000000000000100ULL /* sys has int pri LPT */
#define MACHINE_LPT_SEC           0x0000000000000200ULL /* sys has int sec LPT */
#define MACHINE_LPT_TER           0x0000000000000400ULL /* sys has int ter LPT */
#define MACHINE_PS2_KBC           0x0000000000000800ULL /* sys has a PS/2 keyboard controller */
                                                        /* this is separate from having PS/2 ports */
#define MACHINE_UART_PRI          0x0000000000001000ULL /* sys has int pri UART */
#define MACHINE_UART_SEC          0x0000000000002000ULL /* sys has int sec UART */
#define MACHINE_UART_TER          0x0000000000004000ULL /* sys has int ter UART */
#define MACHINE_UART_QUA          0x0000000000008000ULL /* sys has int qua UART */
#define MACHINE_GAMEPORT          0x0000000000010000ULL /* sys has int game port */
#define MACHINE_SOUND             0x0000000000020000ULL /* sys has int sound */
#define MACHINE_SOUND_FIXED       0x0000002000000000ULL /* sound slot 1 is fixed onboard */
#define MACHINE_NIC_PRI           0x0000000000040000ULL /* sys has int pri NIC */
#define MACHINE_NIC_SEC           0x0000000400000000ULL /* sys has int sec NIC */
/* Feature flags for advanced devices. */
#define MACHINE_APM               0x0000000000080000ULL /* sys has APM */
#define MACHINE_ACPI              0x0000000000100000ULL /* sys has ACPI */
#define MACHINE_PCI_INTERNAL      0x0000000000200000ULL /* sys has only internal PCI */
#define MACHINE_AGP_INTERNAL      0x0000000000400000ULL /* sys has only internal AGP */
#define MACHINE_CARTRIDGE         0x0000000200000000ULL /* sys has cartridge bays */
#define MACHINE_ECC               0x0000004000000000ULL /* sys takes ECC memory, emulated by its chipset */
#define MACHINE_SBLINK            0x0000008000000000ULL /* sys has an SB-Link (PC/PCI DMA) header or its footprint */
/* Feature flags for internal storage controllers. */
#define MACHINE_MFM               0x0000000000800000ULL /* sys has int MFM/RLL */
#define MACHINE_XTA               0x0000000001000000ULL /* sys has int XTA */
#define MACHINE_ESDI              0x0000000002000000ULL /* sys has int ESDI */
#define MACHINE_IDE_PRI           0x0000000004000000ULL /* sys has int pri IDE/ATAPI */
#define MACHINE_IDE_SEC           0x0000000008000000ULL /* sys has int sec IDE/ATAPI */
#define MACHINE_IDE_TER           0x0000000010000000ULL /* sys has int ter IDE/ATAPI */
#define MACHINE_IDE_QUA           0x0000000020000000ULL /* sys has int qua IDE/ATAPI */
#define MACHINE_SCSI              0x0000000040000000ULL /* sys has int SCSI */
#define MACHINE_USB               0x0000000080000000ULL /* sys has int USB */
#define MACHINE_ZENITH            0x0000000100000000ULL /* sys is Zenith */
#define MACHINE_IDE_INTERNAL      0x0000000800000000ULL /* sys int IDE only with the Internal controller */
#define MACHINE_SASI              0x0000010000000000ULL /* sys has int SASI */
#define MACHINE_JAPANESE          0x0000001000000000ULL /* sys is Japanese: its DOS uses code page 932 */
/* Combined flags. */
#define MACHINE_LPT               (MACHINE_LPT_PRI | MACHINE_LPT_SEC | \
                                   MACHINE_LPT_TER | MACHINE_LPT_QUA)
#define MACHINE_UART              (MACHINE_UART_PRI | MACHINE_UART_SEC | \
                                   MACHINE_UART_TER | MACHINE_UART_QUA)
#define MACHINE_VIDEO_FIXED       (MACHINE_VIDEO | MACHINE_VIDEO_ONLY) /* sys has fixed int video */
#define MACHINE_VIDEO_PANEL       (MACHINE_VIDEO_FIXED | MACHINE_VIDEO_EXT) /* sys can drive ext display */
#define MACHINE_SUPER_IO          (MACHINE_FDC | MACHINE_LPT_PRI | MACHINE_UART_PRI | MACHINE_UART_SEC)
#define MACHINE_SUPER_IO_GAME     (MACHINE_SUPER_IO | MACHINE_GAMEPORT)
#define MACHINE_SUPER_IO_DUAL     (MACHINE_SUPER_IO | MACHINE_LPT_SEC | \
                                   MACHINE_UART_TER | MACHINE_UART_QUA)
#define MACHINE_AV                (MACHINE_VIDEO | MACHINE_SOUND)    /* sys has video and sound */
#define MACHINE_AG                (MACHINE_SOUND | MACHINE_GAMEPORT) /* sys has sound and game port */
#define MACHINE_NIC               (MACHINE_NIC_PRI)
/* Combined flag for internal storage controllerss. */
#define MACHINE_IDE               (MACHINE_IDE_PRI) /* sys has int single IDE/ATAPI - mark as pri IDE/ATAPI */
#define MACHINE_IDE_DUAL          (MACHINE_IDE_PRI | MACHINE_IDE_SEC) /* sys has int dual IDE/ATAPI - mark as both pri and sec IDE/ATAPI */
#define MACHINE_IDE_DUALTQ        (MACHINE_IDE_TER | MACHINE_IDE_QUA)
#define MACHINE_IDE_QUAD          (MACHINE_IDE_DUAL | MACHINE_IDE_DUALTQ) /* sys has int quad IDE/ATAPI - mark as dual + both ter and and qua IDE/ATAPI */
#define MACHINE_HDC               (MACHINE_MFM | MACHINE_XTA | \
                                   MACHINE_ESDI | MACHINE_IDE_QUAD | \
                                   MACHINE_SCSI | MACHINE_USB | \
                                   MACHINE_SASI)
/* Special combined flags. */
#define MACHINE_PIIX              (MACHINE_IDE_DUAL)
#define MACHINE_PIIX3             (MACHINE_PIIX | MACHINE_USB)
#define MACHINE_PIIX4             (MACHINE_PIIX3 | MACHINE_ACPI)

#define MACHINE_DMA_0             0x00000001
#define MACHINE_DMA_1             0x00000002
#define MACHINE_DMA_2             0x00000004
#define MACHINE_DMA_3             0x00000008
#define MACHINE_DMA_DISABLED      0x00000010
#define MACHINE_DMA_5             0x00000020
#define MACHINE_DMA_6             0x00000040
#define MACHINE_DMA_7             0x00000080
#define MACHINE_DMA_JUMPERS_MASK  (MACHINE_DMA_0 | MACHINE_DMA_1 | MACHINE_DMA_2 | MACHINE_DMA_3 | \
                                   MACHINE_DMA_DISABLED | MACHINE_DMA_5 | MACHINE_DMA_6 | MACHINE_DMA_7)
#define MACHINE_DMA_USE_MBDMA     0x00000100
#define MACHINE_DMA_USE_CONFIG    0x00000200
#define MACHINE_DMA_EXT_CONFIG    (MACHINE_DMA_USE_MBDMA | MACHINE_DMA_USE_CONFIG)

#define DMA_DISABLED                       4
#define DMA_NONE                          -1
#define DMA_ANY                           -1

#define IS_ARCH(m, a) ((machines[m].bus_flags & (a)) ? 1 : 0)
#define IS_AT(m)      (((machines[m].bus_flags & (MACHINE_BUS_ISA16 | MACHINE_BUS_EISA | MACHINE_BUS_VLB | MACHINE_BUS_MCA | MACHINE_BUS_PCI | MACHINE_BUS_PCMCIA | MACHINE_BUS_AGP | MACHINE_BUS_AC97)) && !(machines[m].bus_flags & MACHINE_PC98)) ? 1 : 0)
#define IS_MCA(m)     ((machines[m].bus_flags & (MACHINE_BUS_MCA | MACHINE_BUS_MCA32)) ? 1 : 0)

#define CPU_BLOCK(...) \
    (const uint8_t[])  \
    {                  \
        __VA_ARGS__, 0 \
    }
#define MACHINE_MULTIPLIER_FIXED -1

#define CPU_BLOCK_NONE           0

/* Make sure it's always an invalid value to avoid misdetections. */
#define MACHINE_AVAILABLE 0xffffffffffffffffULL

enum {
    MACHINE_TYPE_NONE       = 0,
    MACHINE_TYPE_8088,
    MACHINE_TYPE_8086,
    MACHINE_TYPE_186,
    MACHINE_TYPE_286,
    MACHINE_TYPE_386SX,
    MACHINE_TYPE_386EX,
    MACHINE_TYPE_M6117,
    MACHINE_TYPE_486SLC,
    MACHINE_TYPE_386DX,
    MACHINE_TYPE_386DX_486,
    MACHINE_TYPE_SOCKET1,
    MACHINE_TYPE_SOCKET2,
    MACHINE_TYPE_SOCKET3,
    MACHINE_TYPE_SOCKET3_PCI,
    MACHINE_TYPE_SOCKET3_4,
    MACHINE_TYPE_STPC,
    MACHINE_TYPE_SOCKET4,
    MACHINE_TYPE_SOCKET4_5,
    MACHINE_TYPE_SOCKET5,
    MACHINE_TYPE_SOCKET7_3V,
    MACHINE_TYPE_SOCKET7,
    MACHINE_TYPE_SOCKETS7,
    MACHINE_TYPE_SOCKET8,
    MACHINE_TYPE_SLOT1,
    MACHINE_TYPE_SLOT1_2,
    MACHINE_TYPE_SLOT1_370,
    MACHINE_TYPE_SLOT2,
    MACHINE_TYPE_SOCKET370,
    MACHINE_TYPE_MISC,
    MACHINE_TYPE_MAX
};

enum {
    MACHINE_CHIPSET_NONE = 0,
    MACHINE_CHIPSET_DISCRETE,
    MACHINE_CHIPSET_PROPRIETARY,
    MACHINE_CHIPSET_GC100A,
    MACHINE_CHIPSET_GC103,
    MACHINE_CHIPSET_HT18,
	MACHINE_CHIPSET_HTK340,
    MACHINE_CHIPSET_ACC_2036,
    MACHINE_CHIPSET_ACC_2168,
    MACHINE_CHIPSET_ALI_M1217,
    MACHINE_CHIPSET_ALI_M6117,
    MACHINE_CHIPSET_ALI_M1409,
    MACHINE_CHIPSET_ALI_M1429,
    MACHINE_CHIPSET_ALI_M1429G,
    MACHINE_CHIPSET_ALI_M1489,
    MACHINE_CHIPSET_ALI_ALADDIN_IV_PLUS,
    MACHINE_CHIPSET_ALI_ALADDIN_V,
    MACHINE_CHIPSET_ALI_ALADDIN_PRO_II,
    MACHINE_CHIPSET_SCAT,
    MACHINE_CHIPSET_SCAT_SX,
    MACHINE_CHIPSET_NEAT,
    MACHINE_CHIPSET_NEAT_SX,
    MACHINE_CHIPSET_CT_AT,
    MACHINE_CHIPSET_CT_386,
    MACHINE_CHIPSET_CT_CS4031,
    MACHINE_CHIPSET_CONTAQ_82C596,
    MACHINE_CHIPSET_CONTAQ_82C597,
	MACHINE_CHIPSET_ETEQ_ET6000,
    MACHINE_CHIPSET_CYRIX_CX5530,
    MACHINE_CHIPSET_IMS_8848,
    MACHINE_CHIPSET_INTEL_82335,
	MACHINE_CHIPSET_INTEL_82350,
    MACHINE_CHIPSET_INTEL_420TX,
    MACHINE_CHIPSET_INTEL_420ZX,
    MACHINE_CHIPSET_INTEL_420EX,
    MACHINE_CHIPSET_INTEL_430LX,
    MACHINE_CHIPSET_INTEL_430NX,
    MACHINE_CHIPSET_INTEL_430FX,
    MACHINE_CHIPSET_INTEL_430HX,
    MACHINE_CHIPSET_INTEL_430VX,
    MACHINE_CHIPSET_INTEL_430TX,
    MACHINE_CHIPSET_INTEL_450KX,
    MACHINE_CHIPSET_INTEL_450GX,
    MACHINE_CHIPSET_INTEL_440FX,
    MACHINE_CHIPSET_INTEL_440EX,
    MACHINE_CHIPSET_INTEL_440LX,
    MACHINE_CHIPSET_INTEL_440BX,
    MACHINE_CHIPSET_INTEL_440ZX,
    MACHINE_CHIPSET_INTEL_440GX,
    MACHINE_CHIPSET_OPTI_283,
    MACHINE_CHIPSET_OPTI_291,
    MACHINE_CHIPSET_OPTI_381,
    MACHINE_CHIPSET_OPTI_391,
    MACHINE_CHIPSET_OPTI_481,
    MACHINE_CHIPSET_OPTI_493,
    MACHINE_CHIPSET_OPTI_495SLC,
    MACHINE_CHIPSET_OPTI_495SX,
    MACHINE_CHIPSET_OPTI_496,
    MACHINE_CHIPSET_OPTI_498,
    MACHINE_CHIPSET_OPTI_499,
    MACHINE_CHIPSET_OPTI_895_802G,
    MACHINE_CHIPSET_OPTI_547,
    MACHINE_CHIPSET_OPTI_571,
    MACHINE_CHIPSET_OPTI_597,
	MACHINE_CHIPSET_OPTI_VIPER,
    MACHINE_CHIPSET_SARC_RC2016A,
    MACHINE_CHIPSET_SIS_310,
    MACHINE_CHIPSET_SIS_401,
    MACHINE_CHIPSET_SIS_411,
    MACHINE_CHIPSET_SIS_460,
    MACHINE_CHIPSET_SIS_461,
    MACHINE_CHIPSET_SIS_471,
    MACHINE_CHIPSET_SIS_496,
    MACHINE_CHIPSET_SIS_501,
    MACHINE_CHIPSET_SIS_5501,
    MACHINE_CHIPSET_SIS_5511,
    MACHINE_CHIPSET_SIS_5571,
    MACHINE_CHIPSET_SIS_5581,
	MACHINE_CHIPSET_SIS_530,
    MACHINE_CHIPSET_SIS_620,
    MACHINE_CHIPSET_SIS_5591,
    MACHINE_CHIPSET_SIS_5600,
    MACHINE_CHIPSET_SMSC_VICTORYBX_66,
    MACHINE_CHIPSET_STPC_CLIENT,
    MACHINE_CHIPSET_STPC_CONSUMER_II,
    MACHINE_CHIPSET_STPC_ELITE,
    MACHINE_CHIPSET_STPC_ATLAS,
    MACHINE_CHIPSET_SYMPHONY_SL82C460,
	MACHINE_CHIPSET_TI_TACT83000,
    MACHINE_CHIPSET_UMC_UM82C480,
    MACHINE_CHIPSET_UMC_UM82C491,
    MACHINE_CHIPSET_UMC_UM8881,
    MACHINE_CHIPSET_UMC_UM8890BF,
    MACHINE_CHIPSET_UTRON_UT85C50X,
    MACHINE_CHIPSET_VIA_VT82C495,
    MACHINE_CHIPSET_VIA_VT82C496G,
    MACHINE_CHIPSET_VIA_APOLLO_VPX,
    MACHINE_CHIPSET_VIA_APOLLO_VP3,
    MACHINE_CHIPSET_VIA_APOLLO_MVP3,
    MACHINE_CHIPSET_VIA_APOLLO_PRO,
    MACHINE_CHIPSET_VIA_APOLLO_PRO_133,
    MACHINE_CHIPSET_VIA_APOLLO_PRO_133A,
    MACHINE_CHIPSET_VLSI_SCAMP,
    MACHINE_CHIPSET_VLSI_VL82C480,
	MACHINE_CHIPSET_VLSI_VL82C483,
    MACHINE_CHIPSET_VLSI_VL82C481,
    MACHINE_CHIPSET_VLSI_VL82C486,
    MACHINE_CHIPSET_VLSI_SUPERCORE,
    MACHINE_CHIPSET_VLSI_WILDCAT,
	MACHINE_CHIPSET_VLSI_TOPCAT,
    MACHINE_CHIPSET_WD76C10,
    MACHINE_CHIPSET_ZYMOS_POACH,
    MACHINE_CHIPSET_MAX
};

typedef struct _machine_filter_ {
    const char *name;
    const char  id;
} machine_filter_t;

typedef struct _machine_cpu_ {
    uint32_t       package;
    const uint8_t *block;
    uint32_t       min_bus;
    uint32_t       max_bus;
    uint16_t       min_voltage;
    uint16_t       max_voltage;
    float          min_multi;
    float          max_multi;
} machine_cpu_t;

typedef struct _machine_memory_ {
    uint32_t min;
    uint32_t max;
    int      step;
} machine_memory_t;

typedef struct _machine_ {
    const char            *name;
    const char            *internal_name;
    uint32_t               type;
    uintptr_t              chipset;
    int                  (*init)(const struct _machine_ *);
    uint8_t              (*p1_handler)(void);
    uint32_t             (*gpio_handler)(uint8_t write, uint32_t val);
    uintptr_t              available_flag;
    uint32_t             (*gpio_acpi_handler)(uint8_t write, uint32_t val);
    const machine_cpu_t    cpu;
    /* Boards that stretch I/O cycles beyond the CPU's standard count declare
     * it here; 0 means use the CPU default. */
    int                    cpu_io_cycles;
    uintptr_t              bus_flags;
    uintptr_t              flags;
    const machine_memory_t ram;
    int                    ram_granularity;
    int                    nvrmask;
    /* Physical primary display aspect; zero leaves pixel geometry unchanged. */
    int                    display_aspect_x;
    int                    display_aspect_y;
    int                    jumpered_ecp_dma;
    int                    default_jumpered_ecp_dma;
#ifdef EMU_DEVICE_H
    const device_t        *kbc_device;
#else
    void                  *kbc_device;
#endif /* EMU_DEVICE_H */
    uintptr_t              kbc_params;
    /* Explicit UPI-42 keyboard controller firmware image path; NULL disables
     * the firmware-based KBC for this machine. */
    const char            *kbc_fwvers;
#ifdef EMU_DEVICE_H
    const device_t        *nvr_device;
#else
    void                  *nvr_device;
#endif /* EMU_DEVICE_H */
    uintptr_t              nvr_params;
#ifdef EMU_DEVICE_H
    const device_t        *sio_device;
#else
    void                  *sio_device;
#endif /* EMU_DEVICE_H */
    uintptr_t              sio_params;
    /* Bits 23-16: XOR mask, bits 15-8: OR mask, bits 7-0: AND mask. */
    uint32_t               kbc_p1;
    uint32_t               gpio;
    uint32_t               gpio_acpi;
#ifdef EMU_DEVICE_H
    const device_t        *device;
    const device_t        *kbd_device;
    const device_t        *fdc_device;
    const device_t        *vid_device;
    const device_t        *tablet_device;
    const device_t        *snd_device;
    const device_t        *net_device;
    const device_t        *ide_device;  /* on-board IDE chip, not the chipset's */
    const device_t        *scsi_device; /* on-board SCSI chip */
    const device_t        *pcmcia_device; /* on-board PC Card controller */
#else
    void                  *device;
    void                  *kbd_device;
    void                  *fdc_device;
    void                  *vid_device;
    void                  *tablet_device;
    void                  *snd_device;
    void                  *net_device;
    void                  *ide_device;
    void                  *scsi_device;
    void                  *pcmcia_device;
#endif
    const char            *aliases[16];
} machine_t;

/* Global variables. */
extern const machine_filter_t machine_types[];
extern const machine_filter_t machine_chipsets[];
extern const machine_t        machines[];
extern int                    bios_only;
extern int                    machine;
extern void *                 machine_snd;

/* Emulated power button types, for machine_set_power_button(). */
enum {
    POWER_BUTTON_ACPI = 0,           /* Raises an ACPI power button event. */
    POWER_BUTTON_CONVERTIBLE_SUSPEND /* IBM PC Convertible: suspends, then cuts power. */
};

/* Core functions. */
extern int             machine_count(void);
extern int             machine_available(int m);
extern const char *    machine_getname(int m);
extern const char *    machine_get_internal_name(void);
extern const char *    machine_get_nvr_name(void);
extern int             machine_get_machine_from_internal_name(const char *s);
extern void            machine_init(void);
/* The machine's emulated power button: one slot, cleared on every hard reset;
   the last setter wins. machine_power_button_type() returns -1 when there is
   none. Press it on the CPU thread, at a safe point. */
extern void            machine_set_power_button(int type, void (*press)(void *priv), void *priv);
extern int             machine_power_button_type(void);
extern void            machine_power_button_press(void);
#ifdef EMU_DEVICE_H
extern const device_t *machine_get_kbc_device(int m);
extern const device_t *machine_get_kbd_device(int m);
extern const device_t *machine_get_nvr_device(int m);
extern const device_t *machine_get_sio_device(int m);
extern const device_t *machine_get_device(int m);
extern const device_t *machine_get_fdc_device(int m);
extern const device_t *machine_get_vid_device(int m);
extern const device_t *machine_get_tablet_device(int m);
extern const device_t *machine_get_snd_device(int m);
extern const device_t *machine_get_net_device(int m);
extern const device_t *machine_get_pcmcia_device(int m);
extern const device_t *machine_get_ide_device(int m);
extern const device_t *machine_get_scsi_device(int m);
#endif
extern const char *    machine_get_internal_name_ex(int m);
extern const char *    machine_get_nvr_name_ex(int m);
extern int             machine_get_nvrmask(int m);
extern int             machine_has_flags(int m, uintptr_t flags);
extern uintptr_t       machine_has_flags_64(int m, uintptr_t flags);
extern void            machine_set_ps2(void);
extern void            machine_force_ps2(int is_ps2);
extern int             machine_has_flags_ex(uintptr_t flags);
extern int             machine_has_bus(int m, uintptr_t bus_flags);
extern int             machine_has_cartridge(int m);
extern int             machine_has_jumpered_ecp_dma(int m, int dma);
extern int             machine_get_default_jumpered_ecp_dma(int m);
extern int             machine_map_jumpered_ecp_dma(int dma);
extern const char *    machine_get_jumpered_ecp_dma_name(int dma);
extern int             machine_get_min_ram(int m);
extern int             machine_get_max_ram(int m);
extern int             machine_get_ram_granularity(int m);
extern int             machine_get_type(int m);
extern int             machine_get_chipset(int m);
extern void            machine_close(void);
extern int             machine_has_mouse(void);

extern uint8_t         machine_compaq_p1_handler(void);
extern uint8_t         machine_generic_p1_handler(void);
extern uint8_t         machine_ncr_p1_handler(void);
extern uint8_t         machine_ps1_p1_handler(void);
extern uint8_t         machine_ps2_isa_p1_handler(void);
extern uint8_t         machine_vaxmate_p1_handler(void);
extern uint8_t         machine_t3100e_p1_handler(void);

extern uint8_t         machine_get_p1_default(void);
extern void            machine_set_p1_default(uint8_t val);
extern void            machine_set_p1(uint8_t val);
extern void            machine_and_p1(uint8_t val);
extern void            machine_init_p1(void);
extern uint8_t         machine_handle_p1(uint8_t write, uint8_t val);
extern uint8_t         machine_get_p1(uint8_t kbc_p1);
extern uint32_t        machine_get_gpio_default(void);
extern uint32_t        machine_get_gpio(void);
extern void            machine_set_gpio_default(uint32_t val);
extern void            machine_set_gpio(uint32_t val);
extern void            machine_and_gpio(uint32_t val);
extern void            machine_init_gpio(void);
extern uint32_t        machine_handle_gpio(uint8_t write, uint32_t val);
extern uint32_t        machine_get_gpio_acpi_default(void);
extern uint32_t        machine_get_gpio_acpi(void);
extern void            machine_set_gpio_acpi_default(uint32_t val);
extern void            machine_set_gpio_acpi(uint32_t val);
extern void            machine_and_gpio_acpi(uint32_t val);
extern void            machine_init_gpio_acpi(void);
extern uint32_t        machine_handle_gpio_acpi(uint8_t write, uint32_t val);

/* Initialization functions for boards and systems. */

/* machine_common_init_ex() and machine_at_common_init_ex() flags: the ways a board isn't a standard PC or AT, whose parts it sets up itself. */
enum {
    MACHINE_NONSTANDARD_DMA = 0x01, /* no 8237A DMA controllers or page registers, only the DMA core: its DMA unit registers itself with dma_set_controller() */
    MACHINE_NONSTANDARD_PIT = 0x02  /* no standard 8253/8254 PIT: the board sets its timer up, refresh included */
};

extern void            machine_common_init(const machine_t *);
extern int             machine_pc9801vx_init(const machine_t *);
extern int             machine_pc9801bx4_init(const machine_t *);
extern int             machine_pc9821xe10_init(const machine_t *);
extern int             machine_pc98_com_available(int m, int port);
extern int             machine_pc98_has_kbd_leds(int m);
extern int             machine_pc98_has_setup_menu(int m);
extern void            machine_pc98_hard_reset_setup(void);
extern int             machine_pc9821ap2_init(const machine_t *);
extern int             machine_pc9801da_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t pc9801vx_device;
extern const device_t pc9801bx4_device;
extern const device_t pc9821xe10_device;
extern const device_t pc9821ap2_device;
extern const device_t pc9801da_device;
#endif
extern void            machine_common_init_ex(const machine_t *, uint32_t flags);
extern int             machine_ibm5140_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  ibm5140_device;
#endif

/* m_amstrad.c */
#ifdef EMU_DEVICE_H
extern const device_t magiab158_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t b190_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t bc88_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t pc401sd_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t mb1212c_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t tandon386sx_device;
#endif

/* m_at_286.c */
/* ISA */
#ifdef EMU_DEVICE_H
extern const device_t ch386scd_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t p386sx_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  pc900_device;
extern const device_t mill_magictronics386_device;
#endif

/* m_at_tandy_vis.c */
#ifdef EMU_DEVICE_H
extern const device_t acerv10_device;
#endif

/* m_at_vaxmate.c */
#ifdef EMU_DEVICE_H
extern const device_t  vaxmate_device;
extern const device_t  vaxmate_video_device;
extern const device_t dt423s4l_device;
#endif
extern uint8_t         vaxmate_video_spr(void *priv);
extern void            vaxmate_video_spr_set(void *priv, uint8_t val);
extern int             machine_at_vaxmate_init(const machine_t *);

/* ACC 2036 */
#ifdef EMU_DEVICE_H
extern const device_t  c325ax_device;
extern const device_t pck486dx_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t prolineamt_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  ts3x00_device;
extern const device_t geminivlbus_device;
#endif
extern uint32_t        machine_at_ts3x00_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_ts3100_init(const machine_t *);
extern int             machine_at_ts3200_init(const machine_t *);
extern int             machine_at_ts3400_init(const machine_t *);

/* m_at_386ex.c */
/* Intel 386EX-based embedded systems */
#ifdef EMU_DEVICE_H
extern const device_t  dataexpert386wb_device;
extern const device_t netplex486_device;
#endif

/* m_at_386dx.c */
/* ISA */
#ifdef EMU_DEVICE_H
extern const device_t  opti495_ami_device;
extern const device_t pn2000_device;
#endif

/* OPTi 391 */
#ifdef EMU_DEVICE_H
extern const device_t sy5tc_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  precisionv486_device;
extern const device_t sy5td2_device;
#endif

/* VIA VT82C495 */
#ifdef EMU_DEVICE_H
extern const device_t  pb410a_device;
extern const device_t ga5486al_device;
#endif

/* OPTi 493 */
#ifdef EMU_DEVICE_H
extern const device_t ga586am_device;
#endif

/* m_at_socket2.c */
/* ACC 2168 */
#ifdef EMU_DEVICE_H
extern const device_t  win471t_device;
extern const device_t ga586atep_device;
#endif

/* OPTi 895 */
#ifdef EMU_DEVICE_H
extern const device_t ga586dx_device;
#endif

/* SiS 471 */
#ifdef EMU_DEVICE_H
extern const device_t ga586s_device;
#endif

/* OPTi 802G */
#ifdef EMU_DEVICE_H
extern const device_t ms5118_device;
#endif

/* OPTi 895 */
#ifdef EMU_DEVICE_H
extern const device_t  pci400cb_device;
extern const device_t presario4760_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  m4li_device;
extern const device_t presario7100_device;
#endif

/* IMS 8848 */
#ifdef EMU_DEVICE_H
extern const device_t  zida4dps_device;
extern const device_t decpclp_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t d620_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  arb1479_device;
extern const device_t d756_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t d819_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  p5mp3_device;
extern const device_t d800_device;
#endif

/* m_at_socket4.c */
/* i430LX */
#ifdef EMU_DEVICE_H
extern const device_t  batman_device;
extern const device_t d858_device;
#endif
extern int             machine_at_batman_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  pci58pl_device;
extern const device_t d841_device;
#endif
extern int             machine_at_pci58pl_init(const machine_t *);

/* OPTi 597 */
extern int             machine_at_pat58pv_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t d882_device;
#endif

/* OPTi 571 */
#ifdef EMU_DEVICE_H
extern const device_t d1161_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  pt2000_device;
extern const device_t tahoeii_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  zappa_device;
extern const device_t m6vbe_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  powermatev_device;
extern const device_t tigercat_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  bravoms586_device;
extern const device_t trimond_spitfire_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  m54si_device;
extern const device_t md2000_device;
#endif

/* VLSI SuperCore */
#ifdef EMU_DEVICE_H
extern const device_t fic486giovt2_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t vectra52_device;
extern const device_t mb8425uuda_device;
#endif
extern int             machine_at_vectra52_init(const machine_t *);

/* m_at_socket7_3v.c */
/* i430FX */
#ifdef EMU_DEVICE_H
extern const device_t ch880b_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t mp4p4u885g_device;
#endif
extern int             machine_at_monaco_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t ga486am_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t ecs486_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t ms6318_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t ms6323_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t cuv4xcm_device;
#endif

/* SiS 5501 */
#ifdef EMU_DEVICE_H
extern const device_t  ms5124_device;
extern const device_t optigxlgxm_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  td3_device;
extern const device_t optiglplus_device;
#endif
extern int             machine_at_td3_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t dells333sl_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t mb1575pct_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t dimpxxxc_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t dimpxxxt_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  pb810_device;
extern const device_t hpvectravexxx_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t acera1g_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t ibmvaluepointperformance_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  txp4x_device;
extern const device_t pbl300sx_device;
#endif
extern int             machine_at_txp4x_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  awardeval_device;
extern const device_t v12p_device;
#endif
extern int             machine_at_awardeval_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t mbc17plus_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  ms5156_device;
extern const device_t pc330_65x6_device;
#endif
extern int             machine_at_ms5156_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t mic386_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t s61_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t si54paio_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t po6000_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  g5x_device;
extern const device_t acerp3_device;
#endif
extern int             machine_at_g5x_init(const machine_t *);

/* ALi ALADDiN IV+ */
#ifdef EMU_DEVICE_H
extern const device_t  ms5169_device;
extern const device_t acera1gx_device;
#endif
extern int             machine_at_ms5169_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t ga686_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  ga5smm_device;
extern const device_t bx6_device;
#endif
extern int             machine_at_ga5smm_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t lx6_device;
#endif

/* SiS 530/5595 */
#ifdef EMU_DEVICE_H
extern const device_t  tx100_device;
extern const device_t ms6119_device;
#endif
extern int             machine_at_tx100_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  aurora_device;
extern const device_t ms6147_device;
#endif
extern int             machine_at_aurora_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  ficpo6000_device;
extern const device_t dventp5xxx_device;
#endif

/* VIA VPX */
#ifdef EMU_DEVICE_H
extern const device_t starion9xx_device;
#endif
#ifdef EMU_DEVICE_H
extern const device_t  zida6dxp_device;
extern const device_t cu430hx_device;
#endif
extern int             machine_at_6dxp_init(const machine_t *);

/* i450GX */
#ifdef EMU_DEVICE_H
extern const device_t  acerv62x_device;
extern const device_t  vid_1512_device;
#endif
extern int             machine_pc1512_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  p6kdi_device;
extern const device_t  vid_1640_device;
#endif
extern int             machine_at_p6kdi_init(const machine_t *);
extern int             machine_pc1640_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  vid_200_device;
#endif
extern int             machine_pc200_init(const machine_t *);

/* i440FX */
#ifdef EMU_DEVICE_H
extern const device_t  bravomst6233_device;
extern const device_t  vid_ppc512_device;
#endif
extern int             machine_ppc512_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  vid_pc2086_device;
#endif
extern int             machine_pc2086_init(const machine_t *);

/* i440LX */
#ifdef EMU_DEVICE_H
extern const device_t  vid_pc3086_device;
#endif
extern int             machine_pc3086_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  ibmat_device;
#endif
extern int             machine_at_ibmat_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  optiplexe1_device;
extern const device_t  ibmxt286_device;
#endif
extern int             machine_at_ibmxt286_init(const machine_t *);
extern int             machine_at_tbunk286_init(const machine_t *);
extern int             machine_at_cmdpc_init(const machine_t *);
extern int machine_at_pc40iii_init(const machine_t *);
extern int             machine_at_portableii_init(const machine_t *);
extern int             machine_at_portableiii_init(const machine_t *);
extern int             machine_at_ft286_init(const machine_t *);
extern int             machine_at_decstation220_init(const machine_t *);
extern int             machine_at_grid1520_init(const machine_t *);
extern int             machine_at_pc900_init(const machine_t *);
extern int             machine_at_mr286_init(const machine_t *);
extern int             machine_at_pc8_init(const machine_t *);
extern int             machine_at_m203_init(const machine_t *);
extern int             machine_at_m250_init(const machine_t *);
extern int             machine_at_m250e_init(const machine_t *);
extern int             machine_at_m280_init(const machine_t *);
extern int             machine_at_m290_init(const machine_t *);
extern int             machine_at_pxat_init(const machine_t *);
/* IBM AT with Quadtel BIOS */
extern int             machine_at_ibmatquadtel_init(const machine_t *);
extern int             machine_at_pb286_init(const machine_t *);
extern int             machine_at_mbc17_init(const machine_t *);
extern int machine_at_dart125_init(const machine_t *);

/* i440EX */
#ifdef EMU_DEVICE_H
extern const device_t  como_device;
extern const device_t  wl286_device;
#endif
extern int machine_at_wl286_init(const machine_t *);
extern int machine_at_pc40_init(const machine_t *);
extern int machine_at_b1200d_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  be6ii_device;
extern const device_t  agi286_device;
#endif
extern int             machine_at_be6ii_init(const machine_t *);
extern int machine_at_agi286_init(const machine_t *);
extern int machine_at_pb286_init(const machine_t *);
extern int machine_at_atturbo286_init(const machine_t *);
extern int machine_at_pcax_init(const machine_t *);
extern int machine_at_pcax2e_init(const machine_t *);
extern int machine_at_epson_axport_init(const machine_t *);
extern int machine_at_ws286_init(const machine_t *);
extern int machine_at_kat286_init(const machine_t *);
extern int machine_at_mbc17plus_init(const machine_t *);
extern int             machine_at_ax286_init(const machine_t *);

extern int machine_at_pcd2_init(const machine_t *); // Siemens PCD-2 (?)
extern int machine_at_pcd2m_init(const machine_t *); // Siemens PCD-2M.
/* Siemens PCD-2L. N82330 discrete machine. It segfaults in some places */
extern int             machine_at_siemens_init(const machine_t *);

extern int machine_at_tm7002_init(const machine_t *);
extern int machine_at_mic800_init(const machine_t *);
extern int machine_at_ms00102_init(const machine_t *);
extern int machine_at_laserl286_2_init(const machine_t *);
extern int machine_at_wy2108_init(const machine_t *);
extern int machine_at_al6410_init(const machine_t *);
extern int machine_at_ev1856_init(const machine_t *);
extern int machine_at_p3202_init(const machine_t *); 
extern int machine_at_p3204_init(const machine_t *); 
extern int machine_at_emerson4412_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  octekg2_device;
#endif
extern int machine_at_octekg2_init(const machine_t *);
extern int machine_at_pcs286_init(const machine_t *);
extern int machine_at_p3230_init(const machine_t *);
extern int machine_at_schsys240_init(const machine_t *model);
extern int machine_at_mkj17801_init(const machine_t *);
extern int machine_at_s286_mfp_init(const machine_t *);
extern int machine_at_p3238_init(const machine_t *);
extern int machine_at_ecsg2_init(const machine_t *);
extern int machine_at_super286eplus_init(const machine_t *);
extern int machine_at_ptm1630_init(const machine_t *);
extern int machine_at_m216_init(const machine_t *);
extern int machine_at_auva286ct_init(const machine_t *);
extern int machine_at_elt286b_init(const machine_t *);
extern int machine_at_elt286b_160eb_init(const machine_t *);
extern int machine_at_n8810m30_init(const machine_t *);

/* SCAMP */
extern int             machine_at_pc7286_init(const machine_t *);
extern int machine_at_m40_init(const machine_t *);
extern int machine_at_tc16_init(const machine_t *);
extern int machine_at_tekat1_init(const machine_t *);
extern int machine_at_vsc286e_init(const machine_t *);
extern int machine_at_etc386sx_init(const machine_t *);

/* C&T PC/AT */
extern int             machine_at_dell286_init(const machine_t *);
extern int machine_at_xformer286_init(const machine_t *);

/* C&T PC/AT */
extern int             machine_at_dells200_init(const machine_t *);
extern int             machine_at_ftbaby286_init(const machine_t *);
extern int             machine_at_super286c_init(const machine_t *);
extern int             machine_at_at122_init(const machine_t *);
extern int             machine_at_dell286_init(const machine_t *);
extern int             machine_at_tuliptc7_init(const machine_t *);
extern int             machine_at_tuliptc9_init(const machine_t *);
extern int machine_at_ftcbaby286_init(const machine_t *);
extern int machine_at_pc286_1_init(const machine_t *);
extern int machine_at_powerat_init(const machine_t *);
extern int machine_at_pwa286c_init(const machine_t *);
extern int machine_at_pwrmate2_init(const machine_t *);
extern int machine_at_pb286b_init(const machine_t *);
extern int machine_at_s286_init(const machine_t *);
extern int machine_at_4l1024k_init(const machine_t *);
extern int             machine_at_quadtat_init(const machine_t *);
extern void            machine_at_headland_common_init(const machine_t *model, int type);
extern int             machine_at_tg286m_init(const machine_t *);
/* Wells American A*Star with custom award BIOS. */
extern int             machine_at_wellamerastar_init(const machine_t *);

/* GC103 */
extern int             machine_at_quadt286_init(const machine_t *);
extern int             machine_at_ataripc4_init(const machine_t *);
extern int             machine_at_neat_ami_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  p2bls_device;
extern const device_t  m215_device;
#endif
extern int             machine_at_m215_init(const machine_t *);
extern int             machine_at_netps286v_init(const machine_t *);
extern int             machine_at_3302_init(const machine_t *);

/* NEAT */
extern int             machine_at_px286_init(const machine_t *);

/* SCAT */
extern int             machine_at_pc5286_init(const machine_t *);
extern int             machine_at_gw286ct_init(const machine_t *);
extern int             machine_at_gdc212m_init(const machine_t *);
extern int             machine_at_award286_init(const machine_t *);
extern int             machine_at_super286tr_init(const machine_t *);
extern int             machine_at_drsm35286_init(const machine_t *);
extern int             machine_at_deskmaster286_init(const machine_t *);
extern int             machine_at_spc4200p_init(const machine_t *);
extern int             machine_at_spc4216p_init(const machine_t *);
extern int             machine_at_spc4620p_init(const machine_t *);
extern int             machine_at_senor_scat286_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  tvis_device;
extern const device_t  tvis_memcard_device;
#endif
extern int             machine_at_tandy_vis_init(const machine_t *);


/* m_at_386sx.c */
extern int machine_at_bookpc_init(const machine_t *);
extern int machine_at_gc113_386sx_init(const machine_t *);
extern int machine_at_ax3s_25_init(const machine_t *);
extern int machine_at_mecerb64x_init(const machine_t *);
extern int machine_at_mg386sx_init(const machine_t *);
extern int machine_at_t1000rsx_init(const machine_t *);
extern int machine_at_npm162025_init(const machine_t *);
extern int machine_at_friend386sx_init(const machine_t *);
extern int machine_at_c386sx_init(const machine_t *);
extern int machine_at_me386sx_init(const machine_t *);
extern int machine_at_p3345_init(const machine_t *);
extern int machine_at_sx386_init(const machine_t *);
extern int machine_at_dataexpert386sxneat_init(const machine_t *);
extern int machine_at_npm16_init(const machine_t *);
extern int machine_at_mb1212c_init(const machine_t *);
extern int machine_at_pc50_init(const machine_t *);
extern int machine_at_ncr3225_init(const machine_t *);
extern int machine_at_p3239_init(const machine_t *);
extern int machine_at_tekat2_init(const machine_t *);
extern int machine_at_zds386sx_init(const machine_t *);
extern int machine_at_prolinea386sx_init(const machine_t *);
extern int machine_at_gw2kslimline386sx_init(const machine_t *);
extern int machine_at_mill_magictronics386_init(const machine_t *);
extern int machine_at_p386sx_init(const machine_t *);
extern int machine_at_svc386sx_init(const machine_t *);
extern int machine_at_olivetti_m300_01_init(const machine_t *);
extern int machine_at_olivetti_m300_05_init(const machine_t *);
extern int machine_at_olivetti_m300_08_init(const machine_t *);
extern int machine_at_olivetti_m300_10_init(const machine_t *);
extern int machine_at_olivetti_m300_15_init(const machine_t *);

/* i440BX */
#ifdef EMU_DEVICE_H
extern const device_t  hpvectra386n_board_device;
#endif
extern int             machine_at_hpvectra386n_init(const machine_t *);

/* m_at_386sx.c */
/* ISA */
extern int             machine_at_pc916sx_init(const machine_t *);
extern int machine_at_ch386scd_init(const machine_t *);
extern int machine_at_drsm55_init(const machine_t *);
extern int machine_at_pwrmatesx_init(const machine_t *);
extern int machine_at_d508_init(const machine_t *);
extern int machine_at_d548_init(const machine_t *);
extern int machine_at_tandon386sx_init(const machine_t *);
extern int machine_at_mxs386_init(const machine_t *);
extern int machine_at_octek386sx_init(const machine_t *);
extern int machine_at_p3349_init(const machine_t *);
extern int machine_at_cpu3216sx_init(const machine_t *);
extern int             machine_at_quadt386sx_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  pbl300sx_device;
#endif
extern int             machine_at_pbl300sx_init(const machine_t *);
extern int             machine_at_arb1374_init(const machine_t *);

/* ALi M1217 */
extern int             machine_at_sbc350a_init(const machine_t *);
extern int             machine_at_flytech386_init(const machine_t *);
extern int             machine_at_325ax_init(const machine_t *);
extern int             machine_at_mr1217_init(const machine_t *);
extern int             machine_at_dfi386sx_init(const machine_t *);

/* ALi M1409 */
extern int             machine_at_acer100t_init(const machine_t *);

/* HT18 */
extern int             machine_at_ama932j_init(const machine_t *);
extern int             machine_at_tandy1000rsx_init(const machine_t *);

/* Intel 82335 */
extern int             machine_at_adi386sx_init(const machine_t *);
extern int             machine_at_shuttle386sx_init(const machine_t *);

/* NEAT */
extern int             machine_at_cmdsl386sx16_init(const machine_t *);
extern int             machine_at_neat_init(const machine_t *);

/* NEATsx */
extern int             machine_at_k386sx_init(const machine_t *);

/* NEATsx */
extern int             machine_at_if386sx_init(const machine_t *);

/* OPTi 283 */
extern int             machine_at_svc386sxp1_init(const machine_t *);

/* OPTi 291 */
extern int             machine_at_awardsx_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  golf_device;
#endif
extern int             machine_at_golf_init(const machine_t *);

/* SCAMP */
extern int             machine_at_n342_init(const machine_t *);

/* SCAMP */
extern int             machine_at_cmdsl386sx25_init(const machine_t *);
extern int             machine_at_dataexpert386sx_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  pavilion85xx_device;
extern const device_t  dells333sl_device;
#endif
extern int             machine_at_pavilion85xx_init(const machine_t *);
extern int             machine_at_dells333sl_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  fic386sxvhcom_device;
#endif
extern int             machine_at_fic386sxvhcom_init(const machine_t *);
extern int             machine_at_spc6033p_init(const machine_t *);

/* SCATsx */
extern int             machine_at_kmxc02_init(const machine_t *);
extern int             machine_at_mistation_init(const machine_t *);

/* WD76C10 */
extern int             machine_at_wd76c10_init(const machine_t *);

/* m_at_m6117.c */
/* ALi M6117D */
extern int             machine_at_pja511m_init(const machine_t *);
extern int             machine_at_icop6021_init(const machine_t *);
extern int             machine_at_mops386a_init(const machine_t *);
extern int             machine_at_prox1332_init(const machine_t *);

/* m_at_386dx.c */
extern int machine_at_a3805_init(const machine_t *);
extern int machine_at_unitron_u5917b_init(const machine_t *);
extern int machine_at_tam2533_init(const machine_t *);
extern int machine_at_ch38625c_init(const machine_t *);
extern int machine_at_c386_init(const machine_t *);
extern int machine_at_m321_init(const machine_t *);
extern int machine_at_d386wb_init(const machine_t *);
extern int machine_at_air486lc_init(const machine_t *);
extern int machine_at_d620_init(const machine_t *);
extern int machine_at_pkm3300_init(const machine_t *);
extern int machine_at_486ocvplus_init(const machine_t *);
extern int machine_at_p386dx_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  se440bx2_device;
extern const device_t  ac41224_device;
#endif
extern int machine_at_ac41224_init(const machine_t *);
extern int machine_at_msi3113_7_init(const machine_t *);
extern int machine_at_gemini386_init(const machine_t *);
extern int machine_at_mpfpc16_init(const machine_t *);
extern int machine_at_mpfpc_init(const machine_t *);
extern int machine_at_acer1100_386dx_init(const machine_t *);
extern int machine_at_xeni386_init(const machine_t *);
extern int machine_at_unitron_u5908_init(const machine_t *);
extern int machine_at_ch38620b_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  ms6117_device;
extern const device_t  pc60iii_device;
#endif
extern int             machine_at_ms6117_init(const machine_t *);
extern int machine_at_pc60iii_init(const machine_t *);
extern int machine_at_dt386_init(const machine_t *);
extern int machine_at_t386_init(const machine_t *);
extern int machine_at_dells325_init(const machine_t *);
extern int machine_at_msi3102_3_init(const machine_t *);
extern int machine_at_gs386ct_init(const machine_t *);
extern int machine_at_msi3102_7_init(const machine_t *);
extern int machine_at_mxa386_init(const machine_t *);
extern int machine_at_mk386_init(const machine_t *);
extern int machine_at_trump386_init(const machine_t *);
extern int machine_at_pg750_init(const machine_t *);
extern int machine_at_trigem386v_init(const machine_t *);
extern int machine_at_asuscache386_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  pem2000_device;
#endif
extern int machine_at_pem2000_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  pem2501_device;
#endif
extern int machine_at_pem2501_init(const machine_t *);
extern int machine_at_pem2530_init(const machine_t *);
extern int machine_at_pcax3_init(const machine_t *);
extern int machine_at_epson_el3_33_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  intel301_device;
#endif
extern int machine_at_intel301_init(const machine_t *);
extern int machine_at_intel302_init(const machine_t *);
extern int machine_at_intel303_init(const machine_t *);
extern int machine_at_m380_init(const machine_t *);
extern int machine_at_d525_init(const machine_t *);
extern int machine_at_wysepc386_init(const machine_t *);
extern int machine_at_mic386p_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  s1846_device;
extern const device_t  deskpro386_device;
#endif
extern int             machine_at_deskpro386_init(const machine_t *);
extern int             machine_at_portableiii386_init(const machine_t *);
extern int             machine_at_micronics386_init(const machine_t *);
extern int             machine_at_micronics386px_init(const machine_t *);

/* ACC 2168 */
extern int             machine_at_acc386_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  hpvectra386_board_device;
#endif
extern int             machine_at_hpvectra386_init(const machine_t *);

/* C&T 386/AT */
extern int             machine_at_ecs386_init(const machine_t *);
extern int             machine_at_spc6000a_init(const machine_t *);
extern int             machine_at_tandy4000_init(const machine_t *);

/* ALi M1429 */
extern int             machine_at_ecs386v_init(const machine_t *);
extern int             machine_at_dataexpert386wb_init(const machine_t *);
extern int             machine_at_delta386_init(const machine_t *);

/* OPTi 495SLC */
extern int             machine_at_opti495_init(const machine_t *);

/* SiS 310 */
extern int             machine_at_asus3863364k_init(const machine_t *);

/* SiS 310 */
extern int             machine_at_asus386_3364k_init(const machine_t *);
extern int             machine_at_asus386_init(const machine_t *);

/* SiS 460 */
extern int             machine_at_asus386siq_init(const machine_t *);

/* m_at_486slc.c */
/* OPTi 283 */
extern int             machine_at_rycleopardlx_init(const machine_t *);

/* m_at_386dx_486.c */
extern int machine_at_acervi9_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  p3v133_device;
extern const device_t  fic4386vcv_device;
#endif
extern int machine_at_fic4386vcv_init(const machine_t *);
extern int machine_at_fic4386vio_init(const machine_t *);

/* m_at_386dx_486.c */
/* ALi M1429G */
extern int             machine_at_exp4349_init(const machine_t *);

/* OPTi 495SX */
extern int             machine_at_c747_init(const machine_t *);
extern int             machine_at_opti495_ami_init(const machine_t *);

/* Symphony SL82C460 */
extern int             machine_at_pred1plus_init(const machine_t *);
extern int             machine_at_opti495_mr_init(const machine_t *);

/* m_at_common.c */

/* m_at_common.c */
extern void            machine_at_common_init(const machine_t *);
extern void            machine_at_common_init_ex(const machine_t *, uint32_t flags);
extern void            machine_at_add_kbc(const machine_t *);
extern void            machine_at_init(const machine_t *);
extern void            machine_at_ps2_init(const machine_t *);
extern void            machine_at_common_ide_init(const machine_t *);
extern void            machine_at_ide_init(const machine_t *);
extern void            machine_at_ps2_ide_init(const machine_t *);

/* m_at_socket1.c */
extern int machine_at_apcpredatoriplus_init(const machine_t *);
extern int machine_at_c486dx50_init(const machine_t *);
extern int machine_at_dt423s4l_init(const machine_t *);
extern int             machine_at_cx486_init(const machine_t *);
extern int machine_at_pck486dx_init(const machine_t *);
extern int machine_at_gdc425g_init(const machine_t *);
extern int machine_at_advantage486_init(const machine_t *);
extern int machine_at_ch486s_init(const machine_t *);
extern int machine_at_cpc2000_init(const machine_t *);
extern int machine_at_precisionv486_init(const machine_t *);
extern int             machine_at_cpc2000le_init(const machine_t *);
extern int             machine_at_svc486wb_init(const machine_t *);
extern int machine_at_decpc400mt_init(const machine_t *);
extern int machine_at_pwrmate486opti_init(const machine_t *);
extern int machine_at_evoiv_init(const machine_t *);
extern int machine_at_lp486ms_init(const machine_t *);
extern int machine_at_prolineamt_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  prolinea425s_device;
#endif
extern int machine_at_prolinea425s_init(const machine_t *);
extern int machine_at_prolinea450_init(const machine_t *);
extern int machine_at_prolinea466_init(const machine_t *);
extern int machine_at_classic_e_series_init(const machine_t *);
extern int machine_at_ms4130_init(const machine_t *);
extern int machine_at_auva486_init(const machine_t *);
extern int machine_at_geminivlbus_init(const machine_t *);
extern int machine_at_gemini33_init(const machine_t *);
extern int machine_at_jx30g_init(const machine_t *);
extern int machine_at_decpclp_init(const machine_t *);
extern int machine_at_c747_init(const machine_t *);
extern int machine_at_d756_init(const machine_t *);

/* OPTi 495SX */
extern int             machine_at_pb400_init(const machine_t *);
extern int machine_at_svc486bb_init(const machine_t *);
extern int machine_at_tandyopti_init(const machine_t *);

/* Contaq 82C596 */
extern int             machine_at_b860b_init(const machine_t *);

/* C&T 386/AT */
extern int             machine_at_dt486_init(const machine_t *);
extern int             machine_at_pc70iii_init(const machine_t *);
extern int             machine_at_t486_init(const machine_t *);

/* m_at_socket1.c */
/* CS4031 */
extern int             machine_at_cs4031_init(const machine_t *);

/* ETEQ ET6000 */
extern int             machine_at_l486_init(const machine_t *);

/* Headland HTK340 (Shasta) */
extern int             machine_at_d674_init(const machine_t *);

/* OPTi 481 */
extern int             machine_at_ga486l_init(const machine_t *);
extern int             machine_at_vantage4865c_init(const machine_t *);
extern int             machine_at_c486_init(const machine_t *);

/* OPTi 491 */
extern int             machine_at_mst486a_init(const machine_t *);

/* OPTi 498 */
extern int             machine_at_mvi486_init(const machine_t *);

/* SiS 401 */
extern int             machine_at_isa486_init(const machine_t *);
extern int             machine_at_sis401_init(const machine_t *);

extern int             machine_at_eisa486e_init(const machine_t *);
extern int             machine_at_intel403e_init(const machine_t *);

/* SiS 411 */
extern int             machine_at_486sv1_init(const machine_t *);
extern int             machine_at_enterpriseiii_init(const machine_t *);

/* SiS 460 */
extern int             machine_at_av4_init(const machine_t *);

/* SiS 471 */
extern int             machine_at_advantage40xxd_init(const machine_t *);

/* Symphony SL42C460 */
extern int             machine_at_dtk461_init(const machine_t *);

/* VIA VT82C495 */
extern int             machine_at_486vchd_init(const machine_t *);

/* VLSI 82C480 */
extern int             machine_at_vect486vl_init(const machine_t *);

/* VLSI 82C483 */
extern int             machine_at_vect486vl2_init(const machine_t *);

/* VLSI 82C481 */
extern int             machine_at_d824_init(const machine_t *);
extern int             machine_at_tuliptc38_init(const machine_t *);

/* ZyMOS Poach */
extern int             machine_at_asus48625_init(const machine_t *);

/* VLSI 82C486 */
extern int             machine_at_pcs44c_init(const machine_t *);
extern int             machine_at_sensation1_init(const machine_t *);
extern int             machine_at_isa486c_init(const machine_t *);
extern int             machine_at_genoa486_init(const machine_t *);

/* m_at_socket2.c */
extern int machine_at_olivettim4_init(const machine_t *);
extern int machine_at_olivettim6_init(const machine_t *);
extern int machine_at_pkm0037s_init(const machine_t *);
extern int machine_at_valueplusdl_init(const machine_t *);
extern int             machine_at_pb410a_init(const machine_t *);
extern int             machine_at_acera1g_init(const machine_t *);
extern int             machine_at_winbios1429_init(const machine_t *);

/* ALi M1429G */
extern int             machine_at_ali1429_init(const machine_t *);

/* i420TX */
extern int machine_at_m4p_init(const machine_t *);

/* i420TX */
extern int             machine_at_pci400ca_init(const machine_t *);

/* IMS 8848 */
extern int             machine_at_g486ip_init(const machine_t *);
extern int             machine_at_cobalt_init(const machine_t *);

/* OPTi 499 */
extern int             machine_at_cougar_init(const machine_t *);

/* OPTi 499 */
extern int             machine_at_xenon_init(const machine_t *);

/* SiS 411 */
extern int             machine_at_s1437_init(const machine_t *);

/* SiS 460 */
extern int             machine_at_spc7500p_init(const machine_t *);

/* SiS 461 */
extern int             machine_at_auvacam_init(const machine_t *);
extern int             machine_at_decpclpv_init(const machine_t *);
extern int             machine_at_dell466np_init(const machine_t *);
extern int 			   machine_at_netplex486_init(const machine_t *);
extern int             machine_at_valuepoint433_init(const machine_t *);

/* VIA VT82C495 */
extern int machine_at_fic486vav_init(const machine_t *);

/* VLSI 82C480 */
extern int             machine_at_monsoon_init(const machine_t *);
extern int             machine_at_martin_init(const machine_t *);
extern int             machine_at_martin_scsi_init(const machine_t *);

/* VLSI 82C486 */
extern int             machine_at_sensation2_init(const machine_t *);

/* m_at_socket3.c */
/* ACC 2168 */
extern int             machine_at_pb430_init(const machine_t *);

/* m_at_socket3.c */
extern int machine_at_d819_init(const machine_t *);
extern int machine_at_d802a_init(const machine_t *);
extern int machine_at_dim486_init(const machine_t *);
extern int machine_at_pres486_init(const machine_t *);
extern int machine_at_pres425_init(const machine_t *);
extern int machine_at_tekat4_init(const machine_t *);
extern int machine_at_sensation_init(const machine_t *);
extern int machine_at_sensationii_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  m748mr_device;
extern const device_t  fic486gac2_device;
#endif
extern int             machine_at_m748mr_init(const machine_t *);
extern int machine_at_fic486gac2_init(const machine_t *);
extern int machine_at_fic486giovt2_init(const machine_t *);
extern int machine_at_hyundaisolomon486_init(const machine_t *);
extern int machine_at_ergoproe240_init(const machine_t *);
extern int machine_at_ibmaptiva486c2_init(const machine_t *);
extern int machine_at_ih4077d_init(const machine_t *);
extern int machine_at_globalyst525_init(const machine_t *);
extern int machine_at_decpclpxplus_init(const machine_t *);
extern int machine_at_xps486_init(const machine_t *);
extern int machine_at_jx30g04p_init(const machine_t *);
extern int machine_at_jx30vlbus_init(const machine_t *);
extern int machine_at_jx30gcvlbus_init(const machine_t *);
extern int machine_at_lpx30wb_init(const machine_t *);
extern int machine_at_mpower4_init(const machine_t *);
extern int machine_at_lpm30_init(const machine_t *);
extern int machine_at_micronicsjx30wb_init(const machine_t *);
extern int machine_at_magiabl2463_init(const machine_t *);
extern int machine_at_acera1_init(const machine_t *);
extern int machine_at_acera2_init(const machine_t *);
extern int machine_at_acera1gx_init(const machine_t *);
extern int machine_at_acera1gx2_init(const machine_t *);
extern int machine_at_alrexpressvl_init(const machine_t *);
extern int machine_at_acerv20486aio_init(const machine_t *);

/* i440ZX */
#ifdef EMU_DEVICE_H
extern const device_t  m726mrt_device;
extern const device_t  hippodcaii486_device;
#endif
extern int             machine_at_m726mrt_init(const machine_t *);
extern int machine_at_hippodcaii486_init(const machine_t *);
/* ALi M1429G */
extern int             machine_at_atc1762_init(const machine_t *);
extern int             machine_at_ecsal486_init(const machine_t *);
extern int             machine_at_ap4100aa_init(const machine_t *);

/* Contaq 82C596A */
extern int             machine_at_4gpv5_init(const machine_t *);

/* Contaq 82C597 */
extern int             machine_at_greenb_init(const machine_t *);

/* VIA Apollo Pro 133 */
#ifdef EMU_DEVICE_H
extern const device_t  j403tg_device;
#endif
extern int             machine_at_403tg_init(const machine_t *);
extern int             machine_at_403tg_d_init(const machine_t *);
extern int             machine_at_403tg_d_mr_init(const machine_t *);

/* SiS 461 */
extern int             machine_at_acerv10_init(const machine_t *);
extern int             machine_at_amadeus_init(const machine_t *);
extern int             machine_at_win471_init(const machine_t *);
extern int             machine_at_win471t_init(const machine_t *);
extern int             machine_at_vi15g_init(const machine_t *);
extern int             machine_at_vli486sv2g_init(const machine_t *);
extern int             machine_at_dvent4xx_init(const machine_t *);
extern int             machine_at_dtk486_init(const machine_t *);
extern int             machine_at_ami471_init(const machine_t *);
extern int             machine_at_px471_init(const machine_t *);
extern int             machine_at_tg486g_init(const machine_t *);

/* Symphony SL82C460 */
extern int             machine_at_vs486f3vl_init(const machine_t *);

/* m_at_socket3_pci.c */
extern int machine_at_globalyst550_init(const machine_t *);
extern int machine_at_ibmpc330_type6571_init(const machine_t *);
extern int machine_at_ibmvaluepointperformance_init(const machine_t *);

/* m_at_socket3_pci.c */
/* ALi M1429G */
extern int             machine_at_ms4134_init(const machine_t *);
extern int             machine_at_tg486gp_init(const machine_t *);

/* ALi M1489 */
extern int             machine_at_sbc490_init(const machine_t *);
extern int             machine_at_abpb4_init(const machine_t *);
extern int             machine_at_arb1476_init(const machine_t *);
extern int             machine_at_win486pci_init(const machine_t *);
extern int             machine_at_tf486_init(const machine_t *);
extern int             machine_at_ms4145_init(const machine_t *);
extern int machine_at_ga5486al_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  s2dge_device;
extern const device_t  pc330_6573_device;
#endif
extern int             machine_at_pc330_6573_init(const machine_t *);

/* SiS 620 */
#ifdef EMU_DEVICE_H
extern const device_t  em440_device;
extern const device_t  pb450_device;
#endif
extern int             machine_at_em440_init(const machine_t *);

/* i440ZX */
extern int             machine_at_acerv66ma_init(const machine_t *);
extern int             machine_at_bl440zx_init(const machine_t *);
extern int             machine_at_pb450_init(const machine_t *);

/* i420EX */
extern int             machine_at_486pi_init(const machine_t *);
extern int             machine_at_bat4ip3e_init(const machine_t *);
extern int             machine_at_bravoms486_init(const machine_t *);
extern int             machine_at_486ap4_init(const machine_t *);
extern int machine_at_entrada_init(const machine_t *);
extern int             machine_at_ninja_init(const machine_t *);
extern int             machine_at_sb486p_init(const machine_t *);

/* i420TX */
extern int             machine_at_amis76_init(const machine_t *);
extern int             machine_at_bat486ip_init(const machine_t *);
extern int             machine_at_486sp3_init(const machine_t *);
extern int             machine_at_alfredo_init(const machine_t *);

/* i420ZX */
extern int machine_at_d800_init(const machine_t *);

/* i420ZX */
extern int             machine_at_486sp3g_init(const machine_t *);
extern int             machine_at_deskproxl4_init(const machine_t *);

/* m_at_slot1_socket370.c */
/* ALi ALADDiN-PRO II */
#ifdef EMU_DEVICE_H
extern const device_t  me99_device;
extern const device_t  sb486pv_device;
#endif
extern int             machine_at_me99_init(const machine_t *);
extern int             machine_at_sb486pv_init(const machine_t *);
extern int             machine_at_pci400cb_init(const machine_t *);

/* SiS 496 */
extern int             machine_at_acerp3_init(const machine_t *);
extern int             machine_at_486sp3c_init(const machine_t *);
extern int             machine_at_ls486e_init(const machine_t *);
extern int             machine_at_m4li_init(const machine_t *);
extern int             machine_at_ms4144_init(const machine_t *);
extern int             machine_at_r418_init(const machine_t *);
extern int             machine_at_4saw2_init(const machine_t *);
extern int             machine_at_4dps_init(const machine_t *);

/* UMC 8881 */
extern int             machine_at_advt575_init(const machine_t *);

/* UMC 8881 */
extern int             machine_at_atc1415_init(const machine_t *);
extern int             machine_at_84xxuuda_init(const machine_t *);
extern int             machine_at_pl4600c_init(const machine_t *);
extern int             machine_at_ch880b_init(const machine_t *);
extern int             machine_at_presario7100486_init(const machine_t *);
extern int             machine_at_ecs486_init(const machine_t *);
extern int machine_at_mb8425uuda_init(const machine_t *);
extern int machine_at_ga486am_init(const machine_t *);
extern int machine_at_d882_init(const machine_t *);
extern int machine_at_mp4p4u885g_init(const machine_t *);
extern int             machine_at_actionpc2600_init(const machine_t *);
extern int             machine_at_actiontower8400_init(const machine_t *);
extern int             machine_at_m919_init(const machine_t *);
extern int             machine_at_m915i_init(const machine_t *);
extern int             machine_at_spc7700plw_init(const machine_t *);

/* i440BX */
#ifdef EMU_DEVICE_H
extern const device_t  cairo5_device;
extern const device_t  hot433a_device;
#endif
extern int             machine_at_cairo5_init(const machine_t *);
extern int             machine_at_hot433a_init(const machine_t *);

/* VIA VT82C496G */
extern int             machine_at_globalyst530_init(const machine_t *);

/* VIA VT82C496G */
extern int             machine_at_g486vpa_init(const machine_t *);
extern int             machine_at_486vipio2_init(const machine_t *);

/* m_at_socket3_4.c */
/* OPTi 571 */
extern int             machine_at_pat45pv_init(const machine_t *);
extern int             machine_at_486pio2_init(const machine_t *);

/* m_at_stpc.c */
/* STPC Client */
extern int             machine_at_itoxstar_init(const machine_t *);

/* STPC Consumer-II */
extern int             machine_at_arb1423c_init(const machine_t *);
extern int             machine_at_arb1479_init(const machine_t *);
extern int             machine_at_iach488_init(const machine_t *);

/* STPC Elite */
extern int             machine_at_pcm9340_init(const machine_t *);

/* STPC Atlas */
extern int             machine_at_pcm5330_init(const machine_t *);

extern int machine_at_dpxe560_init(const machine_t *);
extern uint8_t machine_at_dpxe560_p1(void);
#ifdef EMU_DEVICE_H
extern const device_t  in620_device;
extern const device_t  v12p_device;
#endif
extern int             machine_at_in620_init(const machine_t *);
extern int             machine_at_v12p_init(const machine_t *);
extern int             machine_at_deskproxl_init(const machine_t *);
extern int             machine_at_ambradp60_init(const machine_t *);
extern int             machine_at_excaliburpci_init(const machine_t *);
extern int             machine_at_p5mp3_init(const machine_t *);
extern int             machine_at_dellxp60_init(const machine_t *);
extern int 			   machine_at_evolutionvstpci_init(const machine_t *);
extern int             machine_at_d841_init(const machine_t *);
extern int             machine_at_d818_init(const machine_t *);
extern int             machine_at_opti560l_init(const machine_t *);
extern void            machine_at_award_common_init(const machine_t *);
extern int             machine_at_586is_init(const machine_t *);
extern int             machine_at_valuepointp60_init(const machine_t *);
extern void            machine_at_premiere_common_init(const machine_t *, int);
extern int             machine_at_revenge_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  m5pe_device;
#endif
extern int             machine_at_m5pe_init(const machine_t *);
extern int             machine_at_deskproxl5_init(const machine_t *);

/* SiS 620 */
#ifdef EMU_DEVICE_H
extern const device_t  m5pi_device;
#endif
extern int             machine_at_m5pi_init(const machine_t *);
extern int             machine_at_pb520r_init(const machine_t *);
extern int             machine_at_excalibur_init(const machine_t *);
extern int             machine_at_globalyst330_p5_init(const machine_t *);
extern int             machine_at_p5vl_init(const machine_t *);

/* SiS 501 */
extern int             machine_at_excaliburpci2_init(const machine_t *);
extern void            machine_at_sp4_common_init(const machine_t *model);
extern int             machine_at_p5sp4_init(const machine_t *);
extern int             machine_at_ecs50x_init(const machine_t *);

/* m_at_socket4_5.c */
/* OPTi 571 */
extern int             machine_at_pci56001_init(const machine_t *);

/* m_at_socket5.c */
#ifdef EMU_DEVICE_H
extern const device_t  propentium_device;
#endif
extern int machine_at_propentium_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  propentium2_device;
#endif
extern int machine_at_propentium2_init(const machine_t *);
/* i430NX */
extern int             machine_at_p54np4_init(const machine_t *);
extern int             machine_at_p54np4d_init(const machine_t *);
extern int             machine_at_celebxl_init(const machine_t *);
extern int             machine_at_optiplexxl_init(const machine_t *);
extern int             machine_at_586ip_init(const machine_t *);
extern int machine_at_vectraxu5_init(const machine_t *model);
#ifdef EMU_DEVICE_H
extern const device_t plato_device;
#endif
extern int             machine_at_plato_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  m54pe_device;
#endif
extern int             machine_at_m54pe_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  at_msp54c_device;
#endif
extern int             machine_at_msp54c_init(const machine_t *);

/* m_europc.c */
#ifdef EMU_DEVICE_H
extern const device_t  at_d823_device;
#endif
extern int             machine_at_d823_init(const machine_t *);
extern int 	           machine_at_pn2000_init(const machine_t *);

/* m_xt_olivetti.c */
#ifdef EMU_DEVICE_H
extern const device_t  d842_device;
#endif
extern int             machine_at_d842_init(const machine_t *);
extern int             machine_at_tek932_init(const machine_t *);
extern int 			   machine_at_m54pi_init(const machine_t *);
extern int 			   machine_at_p590_init(const machine_t *);
extern int 			   machine_at_coralmax3_init(const machine_t *);

/* i430FX */
extern int             machine_at_acerv30_init(const machine_t *);
extern int 			   machine_at_acerv30l_init(const machine_t *);
extern int             machine_at_apollo_init(const machine_t *);
extern int             machine_at_optiplexgxl_init(const machine_t *);
extern int 			   machine_at_dimpxxxc_init(const machine_t *);
extern int 			   machine_at_dimpxxxt_init(const machine_t *);
extern int 			   machine_at_optiglplus_init(const machine_t *);
extern int 			   machine_at_optigxlgxm_init(const machine_t *);
extern int 			   machine_at_aladdin_init(const machine_t *);
extern int             machine_at_pt2000_init(const machine_t *);
extern int             machine_at_morrison32_init(const machine_t *);
extern int             machine_at_zappa_init(const machine_t *);
extern int machine_at_morrison32_hp_init(const machine_t *);
extern int machine_at_advt8100p_init(const machine_t *);

/* m_pcjr.c */
#ifdef EMU_DEVICE_H
extern const device_t  morrison64_device;
#endif
extern int machine_at_morrison64_init(const machine_t *);
extern int machine_at_morrisonmc_init(const machine_t *);
extern int machine_at_pc330_65x6_init(const machine_t *);
extern int             machine_at_atlantis_init(const machine_t *);
extern uint32_t        machine_at_monaco_gpio_handler(uint8_t write, uint32_t val);

/* m_pcjx.c */
#ifdef EMU_DEVICE_H
extern const device_t  monaco_device;
#endif
extern int machine_at_monaco_init(const machine_t *);
extern int machine_at_ap5200if_init(const machine_t *);
extern int machine_at_m54hi_init(const machine_t *);
extern int machine_at_powermatev_init(const machine_t *);
extern int             machine_at_pb570_init(const machine_t *);
extern int             machine_at_sjp54csr_init(const machine_t *);
extern int machine_at_ready7022_init(const machine_t *);
extern int             machine_at_powermatev_init(const machine_t *);
extern int             machine_at_hawk_init(const machine_t *);
extern int             machine_at_milano_init(const machine_t *);
extern int machine_at_d858_init(const machine_t *);
extern int machine_at_d912_init(const machine_t *);

/* OPTi 547 */
extern int             machine_at_ncselp90_init(const machine_t *);

/* OPTi 571 */
extern int             machine_at_pci54pl_init(const machine_t *);

/* OPTi 597 */
extern int             machine_at_hot543_init(const machine_t *);
extern int             machine_at_pat54pv_init(const machine_t *);
extern int machine_at_mb1575pct_init(const machine_t *);
extern int machine_at_cat3010_init(const machine_t *);

/* OPTi Viper */
extern int             machine_at_acerm1_init(const machine_t *);
extern int             machine_at_g586opa_init(const machine_t *);

/* m_ps1.c */
#ifdef EMU_DEVICE_H
extern const device_t  ergoproviper_device;
#endif
extern uint32_t        machine_at_ergoproviper_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_ergoproviper_init(const machine_t *);
extern int             machine_at_goober_init(const machine_t *);

/* m_ps1_hdc.c */
#ifdef EMU_DEVICE_H
extern const device_t  pres9200_9600_device;
#endif
extern int             machine_at_pres9200_9600_init(const machine_t *);

/* m_ps2_isa.c */
#ifdef EMU_DEVICE_H
extern const device_t  tandy_2000_device;
extern const device_t  tandy_2000_video_device;
extern const device_t  pres5500_9500_device;
#endif
extern int             machine_tandy2000_init(const machine_t *);
extern int             machine_at_pres5500_9500_init(const machine_t *);
extern int             machine_at_bristol_init(const machine_t *);

/* SiS 501 */
extern int             machine_at_p54sp4_init(const machine_t *);
extern int             machine_at_sq588_init(const machine_t *);
extern int             machine_at_starion9xx_init(const machine_t *);
extern int             machine_at_dventp5xxx_init(const machine_t *);
extern int             machine_at_p54sps_init(const machine_t *);
extern int             machine_at_ms5109_init(const machine_t *);
extern int machine_at_advt4075p_init(const machine_t *);
extern int machine_at_action8xxx_init(const machine_t *);
extern int machine_at_si54paio_init(const machine_t *);
extern int machine_at_pwrmatevp75_init(const machine_t *);

/* SiS 5501 */
extern int             machine_at_torino_init(const machine_t *);
extern int machine_at_m54li_init(const machine_t *);
extern int machine_at_ms5109_init(const machine_t *);
extern int machine_at_fm520_init(const machine_t *);
extern int machine_at_pwrmatevp75e_init(const machine_t *);
extern int             machine_at_hot539_init(const machine_t *);
extern int machine_at_mb8500urc_init(const machine_t *);

/* m_ps2_mca.c */
#ifdef EMU_DEVICE_H
extern const device_t ch890b_device;
#endif
extern int machine_at_ch890b_init(const machine_t *);

/* UMC 889x */
extern int             machine_at_pl5600d_init(const machine_t *);
extern int machine_at_ga586am_init(const machine_t *);
extern int             machine_at_bravoms586_init(const machine_t *);
extern int             machine_at_presario900586_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  prescdspent_device;
#endif
extern int             machine_at_prescdspent_init(const machine_t *);

/* VLSI SuperCore */
extern int             machine_at_celebris5xx_init(const machine_t *);
extern int             machine_at_pc3x0pent_init(const machine_t *);
extern int             machine_at_dimvlsi_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  g586vpma_device;
#endif
extern int             machine_at_g586vpma_init(const machine_t *);
extern int             machine_at_vectrave5_init(const machine_t *);
extern int             machine_at_g586vpmc_init(const machine_t *);
extern int             machine_at_lpx54_init(const machine_t *);
extern int             machine_at_lpx54_init(const machine_t *);
extern int             machine_at_m54si_init(const machine_t *);
extern int             machine_at_pb600_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  prolinea5xxxe_device;
#endif
extern int             machine_at_prolinea5xxxe_init(const machine_t *);

/* VLSI Wildcat */
extern int             machine_at_globalyst620_init(const machine_t *);

/* m_at_socket7_3v.c */
extern int machine_at_deskpro4000p_init(const machine_t *);
extern uint32_t        machine_at_deskpro4000p_gpio_handler(uint8_t write, uint32_t val);
extern int machine_at_mbp5nsp_init(const machine_t *);

/* m_tandy2k.c */
#ifdef EMU_DEVICE_H
extern const device_t  p54tp4xe_device;
#endif
extern int             machine_at_p54tp4xe_init(const machine_t *);
extern int             machine_at_p54tp4xe_mr_init(const machine_t *);
extern int machine_at_apchunterindustrial_init(const machine_t *);
extern int machine_at_bctpx1_init(const machine_t *);
extern int machine_at_presario8700_init(const machine_t *);
extern int             machine_at_exp8551_init(const machine_t *);
extern int             machine_at_holly_init(const machine_t *);
extern int machine_at_delloptigsplus_init(const machine_t *);
extern int machine_at_celebrisgl_init(const machine_t *);
extern int machine_at_delloptigmplus_init(const machine_t *);
extern int machine_at_ga586atep_init(const machine_t *);
extern int machine_at_hpvectravexxx_init(const machine_t *);
extern int machine_at_vectra500mt_init(const machine_t *);
extern int machine_at_pwrmatep150166_init(const machine_t *);
extern int machine_at_ready9616_init(const machine_t *);
extern int machine_at_readypowerplayer_init(const machine_t *);
extern int machine_at_simaticpcri25_init(const machine_t *);
extern int machine_at_sy5tc_init(const machine_t *);
extern int machine_at_sy5td2_init(const machine_t *);
extern int machine_at_diamond_init(const machine_t *);
extern int machine_at_pb5400d_init(const machine_t *);
extern int             machine_at_gw2katx_init(const machine_t *);
extern int             machine_at_vectra54_init(const machine_t *);

/* m_v86p.c */
#ifdef EMU_DEVICE_H
extern const device_t  thor_device;
#endif
extern int             machine_at_thor_init(const machine_t *);
extern int             machine_at_mrthor_init(const machine_t *);
extern uint32_t        machine_at_endeavor_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_endeavor_init(const machine_t *);
extern int machine_at_stimpy_init(const machine_t *);

/* m_xt.c */
/* 8088 */
#ifdef EMU_DEVICE_H
extern const device_t dtk_device;
extern const device_t  ms5119_device;
#endif
extern int             machine_at_ms5119_init(const machine_t *);
extern int             machine_at_pb640_init(const machine_t *);
extern int             machine_at_mb500n_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  fmb_device;
#endif
extern int             machine_at_fmb_init(const machine_t *);
extern int             machine_at_sjptm_init(const machine_t *);

/* i430HX */
extern int             machine_at_acerv35lan_init(const machine_t *);

/* i430HX */
extern int             machine_at_acerv35n_init(const machine_t *);
extern int             machine_at_acerv36la_init(const machine_t *);
extern int             machine_at_acerfuj_init(const machine_t *);
extern int             machine_at_ap53_init(const machine_t *);
extern int             machine_at_8500tuc_init(const machine_t *);
extern int machine_at_deskpro2000_init(const machine_t *);
extern int machine_at_hpruby_init(const machine_t *);
extern int machine_at_pc330_6577_init(const machine_t *);
extern int machine_at_rhinestone_init(const machine_t *);
extern int machine_at_ms5141_init(const machine_t *);
extern int machine_at_pv5000hx_init(const machine_t *);
extern uint32_t        machine_at_trent_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_trent_init(const machine_t *);
extern int             machine_at_tomcat430hx_init(const machine_t *);
extern int machine_at_m550d_init(const machine_t *);
extern uint32_t        machine_at_d943_gpio_handler(uint8_t write, uint32_t val);
#ifdef EMU_DEVICE_H
extern const device_t  d943_device;
#endif
extern int             machine_at_d943_init(const machine_t *);
extern int             machine_at_op47_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  d943_256k_device;
#endif
extern int             machine_at_d943_256k_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  pctheatre9xxx_device;
#endif
extern int machine_at_pctheatre9xxx_init(const machine_t *);
extern int machine_at_md45600_init(const machine_t *);
extern int machine_at_presario4760_init(const machine_t *);
extern uint32_t        machine_at_ergoe452_gpio_handler(uint8_t write, uint32_t val);
#ifdef EMU_DEVICE_H
extern const device_t  ergoe452_device;
extern const device_t  d1107_device;
#endif
extern int             machine_at_ergoe452_init(const machine_t *);
extern int             machine_at_d1107_init(const machine_t *);

/* i430VX */
extern int             machine_at_gw2kma_init(const machine_t *);

/* OPTi Viper */
extern int             machine_at_rhino8_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  c5sbm2_device;
#endif
extern int             machine_at_5sbm2_init(const machine_t *);

/* SiS 5511 */
extern int             machine_at_amis727_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  ap5s_device;
#endif
extern int             machine_at_ap5s_init(const machine_t *);
extern int machine_at_fm562_init(const machine_t *);
extern int machine_at_venturisfx_init(const machine_t *);
extern uint32_t       hp_vecboard_gpio(uint8_t write, uint32_t val);
#ifdef EMU_DEVICE_H
extern const device_t  laserxt_device;
extern const device_t  hp_vecboard_device;
#endif
extern uint32_t        machine_at_vectrave5s3_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_vectrave5s3_init(const machine_t *);
extern int             machine_at_pc140_6260_init(const machine_t *);
extern int             machine_at_pc340_6560_init(const machine_t *);
extern uint32_t        machine_at_pc340_6560_gpio_handler(uint8_t write, uint32_t val);
extern int machine_at_ms5118_init(const machine_t *);
extern int             machine_at_ms5124_init(const machine_t *);

/* VLSI Wildcat */
extern int             machine_at_zeoswildcat_init(const machine_t *);

/* VLSI Wildcat */
extern int machine_at_boa_init(const machine_t *);

/* m_at_socket7.c */
/* i430HX */
extern int             machine_at_acerm3a_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  at_54tdp_device;
extern const device_t  d823_device;
#endif
extern int             machine_at_p6ndp_init(const machine_t *);

/* m_at_eisa_pci.c */
/* i430HX */
extern int             machine_at_54tdp_init(const machine_t *);
extern int             machine_at_p55t2p4_init(const machine_t *);
extern int machine_at_delloptigxi_init(const machine_t *);
extern int machine_at_ga586dx_init(const machine_t *);
extern int machine_at_genovagt_init(const machine_t *);
extern uint32_t        machine_at_d969_gpio_handler(uint8_t write, uint32_t val);
#ifdef EMU_DEVICE_H
extern void            machine_at_p65up5_common_init(const machine_t *, const device_t *northbridge);
/* Validated helper keeps the caller-selected northbridge/CPU-card path. */
extern void            machine_at_p65up5_validated_up_init(const machine_t *, const device_t *northbridge);
extern int machine_at_d963_init(const machine_t *);
extern const device_t  d969_device;
#endif
extern int machine_at_d969_init(const machine_t *);

/* m_xt_ibm5550.c */
#ifdef EMU_DEVICE_H
extern void            machine_at_p65up5_common_init(const machine_t *, const device_t *northbridge);
#endif
extern int             machine_at_p65up5_cp55t2d_init(const machine_t *);
extern int             machine_at_rubyusb_init(const machine_t *);
extern int             machine_at_cu430hx_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t tc430hx_device;
#endif
extern int             machine_at_tc430hx_init(const machine_t *);
extern int machine_at_millennialxamta_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  m7shi_device;
#endif
extern int             machine_at_m7shi_init(const machine_t *);
extern int             machine_at_epc2101_init(const machine_t *);
extern int             machine_at_epc2102_init(const machine_t *);
extern int             machine_at_pcv90_init(const machine_t *);
extern int             machine_at_p55t2s_init(const machine_t *);
extern int             machine_at_infinia7200_init(const machine_t *);

/* m_at_ibm_pc700_power.c */
#ifdef EMU_DEVICE_H
extern const device_t  ibm_pc700_power_device;
#endif

/* IBM PC 730/750 (types 6877/6887) */
extern uint32_t         machine_at_ibm_pc700_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_ibm_pc700_init(const machine_t *);

/* i430VX */
extern int             machine_at_ap5vm_init(const machine_t *);
extern int             machine_at_p55tvp4_init(const machine_t *);
extern int             machine_at_5ivg_init(const machine_t *);
extern int             machine_at_8500tvxa_init(const machine_t *);
extern int             machine_at_fm567_568_init(const machine_t *);
extern int             machine_at_presario2240_init(const machine_t *);
extern int             machine_at_presario4500_init(const machine_t *);
extern int             machine_at_dellhannibalp_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  p5vxb_device;
#endif
extern int             machine_at_p5vxb_init(const machine_t *);
extern int             machine_at_p55va_init(const machine_t *);
extern int             machine_at_gw2kte_init(const machine_t *);
extern int             machine_at_brio80xx_init(const machine_t *);
extern uint32_t        machine_at_pc300gl_vx_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_pc300gl_vx_init(const machine_t *);
extern int             machine_at_pb680_init(const machine_t *);
extern int             machine_at_pb770_init(const machine_t *);
extern int             machine_at_pb810_init(const machine_t *);
extern int             machine_at_mb520n_init(const machine_t *);
extern int machine_at_m520_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  lgibmx52_device;
#endif
extern int machine_at_lgibmx52_init(const machine_t *);
extern int             machine_at_i430vx_init(const machine_t *);
extern int             machine_at_trigemgiant_init(const machine_t *);

/* i430TX */
extern int             machine_at_nupro592_init(const machine_t *);
extern int             machine_at_tx97_init(const machine_t *);
extern int machine_at_tx97n_init(const machine_t *);
extern int machine_at_tx97xv_init(const machine_t *);
extern int machine_at_txr_init(const machine_t *);
extern int machine_at_pres48xx_init(const machine_t *);
extern int machine_at_venturisfx2_init(const machine_t *);
extern void            machine_at_optiplex_21152_init(void);
extern int             machine_at_optiplexgn_init(const machine_t *);
extern int             machine_at_v38la_init(const machine_t *);
extern int             machine_at_tomahawk_init(const machine_t *);
extern int machine_at_gman_init(const machine_t *);
extern int machine_at_gw2k_businessman_init(const machine_t *);
extern int machine_at_pcv130150_init(const machine_t *);
extern int             machine_at_ym430tx_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  thunderbolt_device;
#endif
extern int             machine_at_thunderbolt_init(const machine_t *);
extern int             machine_at_ma23c_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  an430tx_device;
#endif
extern int             machine_at_an430tx_init(const machine_t *);
extern int             machine_at_mb540n_init(const machine_t *);
extern int             machine_at_56a5_init(const machine_t *);
extern int             machine_at_p5mms98_init(const machine_t *);
extern uint32_t        machine_at_d1025_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_d990_init(const machine_t *);
extern int             machine_at_d1025_init(const machine_t *);
extern int             machine_at_d1034_init(const machine_t *);
extern int             machine_at_d1042_init(const machine_t *);
extern int machine_at_t1153_init(const machine_t *);
extern int             machine_at_richmond_init(const machine_t *);
extern int machine_at_hurricane_init(const machine_t *);
extern int machine_at_trimond_mustang_init(const machine_t *);
extern int machine_at_trimond_spitfire_init(const machine_t *);

/* VIA VPX */
extern int             machine_at_ficva502_init(const machine_t *);
extern int             machine_at_deskpro4000_init(const machine_t *);
extern uint32_t        machine_at_deskpro4000_gpio_handler(uint8_t write, uint32_t val);
extern int machine_at_dp2kamd_init(const machine_t *);

/* VIA VP3 */
extern int             machine_at_ficpa2012_init(const machine_t *);
extern int             machine_at_5avp3_init(const machine_t *);
extern int             machine_at_via809ds_init(const machine_t *);

/* SiS 5571 */
extern int             machine_at_cb52xsi_init(const machine_t *);

/* Cyrix MediaGX MMX + Cx5530 */
extern int             machine_at_p5gxm_init(const machine_t *);
extern uint32_t        machine_at_p5gxm_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_t3032_init(const machine_t *);
extern int             machine_at_awp601_init(const machine_t *);
extern int             machine_at_msc655b_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  ms5146_device;
#endif
extern int             machine_at_ms5146_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  r534f_device;
#endif
extern int             machine_at_r534f_init(const machine_t *);

/* SiS 5581 */
extern int machine_at_sbc556_init(const machine_t *);

/* SiS 5581 */
extern int             machine_at_sp97xv_init(const machine_t *);
extern int             machine_at_sq578_init(const machine_t *);
extern int machine_at_ga586s_init(const machine_t *);
extern int machine_at_littlemonster_init(const machine_t *);
extern int machine_at_monorailaio_init(const machine_t *);
extern int machine_at_586step_init(const machine_t *);
extern int machine_at_p5stbr_init(const machine_t *);
/* SiS 5591 */
extern int             machine_at_ms5172_init(const machine_t *);

/* ALi ALADDiN IV+ */
#ifdef EMU_DEVICE_H
extern const device_t  m5ata_device;
#endif
extern int             machine_at_m5ata_init(const machine_t *);
extern int             machine_at_ms5164_init(const machine_t *);
extern int             machine_at_m560_init(const machine_t *);

/* Utron UT85C50x */
extern int             machine_at_m558_init(const machine_t *);

/* m_at_sockets7.c */
/* ALi ALADDiN V */
extern int             machine_at_v70la_init(const machine_t *);

/* m_at_sockets7.c */
/* ALi ALADDiN V */
#ifdef EMU_DEVICE_H
extern const device_t  acerv70ma_device;
#endif
extern int             machine_at_acerv70ma_init(const machine_t *);
extern int             machine_at_p5a_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  cobalt3k_carmel_device;
extern const device_t  cobalt3k_pacifica_device;
#endif
extern int             machine_at_cobalt3k_init(const machine_t *);
extern int             machine_at_coolmonsterisa_init(const machine_t *);
extern int             machine_at_m579_init(const machine_t *);
extern int machine_at_m5alc_init(const machine_t *);
extern int             machine_at_gwlucas_init(const machine_t *);
extern int             machine_at_5aa_init(const machine_t *);
extern int             machine_at_5ax_init(const machine_t *);

/* SiS 530/5595 */
extern int machine_at_mustang_init(const machine_t *);
extern int             machine_at_in530_init(const machine_t *);
extern int             machine_in530_boot_logo(void);
extern int             machine_at_compaqms_init(const machine_t *);
extern int             machine_in530_boot_logo_enabled(void);
#ifdef EMU_DEVICE_H
extern const device_t  in530_device;
#endif
extern int             machine_at_aptiva2187_init(const machine_t *);

/* VIA MVP3 */
extern int             machine_at_ax59pro_init(const machine_t *);
extern int             machine_at_typhoon10_init(const machine_t *);
extern int             machine_at_pres5600s_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  camaro_device;
#endif
extern int machine_at_camaro_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  mitac5114vu_device;
#endif
extern int machine_at_mitac5114vu_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  delhi3_device;
#endif
extern int             machine_at_delhi3_init(const machine_t *);
extern int             machine_at_mvp3_init(const machine_t *);
extern int             machine_at_ficva503a_init(const machine_t *);
extern int             machine_at_5emapro_init(const machine_t *);
extern int             machine_at_k6bv3p_a_init(const machine_t *);

/* SiS 5591 */
extern int             machine_at_5sg100_init(const machine_t *);

/* m_at_socket8.c */
/* i450KX */
extern int             machine_at_ap61_init(const machine_t *);
extern int             machine_at_p6rp4_init(const machine_t *);
extern int             machine_at_deskproxl6_init(const machine_t *);
extern int             machine_at_ficpo6000_init(const machine_t *);
extern int machine_at_po6000_init(const machine_t *);
extern int machine_at_bravomst6150_init(const machine_t *);
extern int machine_at_prolineappro_init(const machine_t *);
extern int machine_at_pc360_6598_init(const machine_t *);
extern int             machine_at_msmt329_init(const machine_t *);
extern int             machine_at_m6pi_init(const machine_t *);

/* i440FX */
extern int             machine_at_acerv60n_init(const machine_t *);
extern int             machine_at_dual6st_init(const machine_t *);
extern int             machine_at_p65up5_cp6nd_init(const machine_t *);
extern int             machine_at_8600ttc_init(const machine_t *);
extern int             machine_at_bravomst6xx0_init(const machine_t *);
extern int             machine_at_deskproppro_init(const machine_t *);
extern int             machine_at_profwork5000_init(const machine_t *);
extern uint32_t        machine_at_profwork5000_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_dellvenus_init(const machine_t *);
extern int             machine_at_gw2kvenus_init(const machine_t *);
extern int             machine_at_686nx_init(const machine_t *);
extern uint32_t machine_at_pc365_gpio_handler(uint8_t write, uint32_t val);
extern int      machine_at_pc365_init(const machine_t *);
extern uint32_t        machine_ap440fx_vs440fx_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_ap440fx_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  vs440fx_device;
#endif
extern int             machine_at_vs440fx_init(const machine_t *);
extern int machine_at_w6li_init(const machine_t *);
extern int machine_at_d970_init(const machine_t *);
extern int machine_at_d983_init(const machine_t *);
extern int machine_at_d1000_init(const machine_t *);
extern int             machine_at_lgibmx61_init(const machine_t *);
extern int             machine_at_m6mi_init(const machine_t *);
extern int             machine_at_mb600n_init(const machine_t *);

/* m_at_slot1.c */
/* ALi ALADDiN-PRO II */
extern int             machine_at_m729_init(const machine_t *);
extern int             machine_at_acerv62x_init(const machine_t *);
extern int             machine_at_p65up5_cpknd_init(const machine_t *);
extern int             machine_at_kn97_init(const machine_t *);
extern int             machine_at_fickn6000_init(const machine_t *);
extern int             machine_at_dualfortress_init(const machine_t *);
extern int             machine_at_dfort_init(const machine_t *);
extern int             machine_at_pc300xl_init(const machine_t *);
extern int machine_at_ms6109_init(const machine_t *);
extern int machine_at_d992_init(const machine_t *);
extern int machine_at_tahoeii_init(const machine_t *);
extern int             machine_at_lx6_init(const machine_t *);
extern int             machine_at_bravomst6233_init(const machine_t *);
extern int machine_at_sbc775_init(const machine_t *);
extern int machine_at_andover_init(const machine_t *);
extern int machine_at_amiatlantis_init(const machine_t *);
extern int             machine_at_pres4834_init(const machine_t *);
extern int             machine_at_titanii_init(const machine_t *);
extern int             machine_at_deskpro4000lx_init(const machine_t *);
extern int             machine_at_pres486x_init(const machine_t *);
extern int             machine_at_pc3500_init(const machine_t *);
extern int             machine_at_optiplexgxa_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  hp_vlboard_device;
#endif
extern uint32_t        machine_at_vectravl6s7_gpio_handler(uint8_t write, uint32_t val);
extern int             machine_at_vectravl6s7_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  al440lx_device;
#endif
extern int             machine_at_al440lx_init(const machine_t *);
extern int machine_at_vl601sni_init(const machine_t *);
extern int             machine_at_spitfire_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  titanii_device;
#endif
extern int machine_at_ms6111_init(const machine_t *);
extern int machine_at_ergoprox364_init(const machine_t *);
extern int machine_at_tigercat_init(const machine_t *);
extern uint32_t        machine_at_d1025_gpio_handler(uint8_t write, uint32_t val);
extern uint32_t        machine_at_d1085_gpio_handler(uint8_t write, uint32_t val);
extern int machine_at_legendv_init(const machine_t *);
extern int machine_at_lightninglx_init(const machine_t *);
extern int machine_at_kl97a_init(const machine_t *);
extern int machine_at_p2l98xv_init(const machine_t *);
extern int machine_at_kl6011_init(const machine_t *);

extern int machine_at_brio8xxx440lx_init(const machine_t *);
extern int             machine_at_ma30d_init(const machine_t *);
extern int machine_at_sea440lx_init(const machine_t *);
extern int machine_at_d981_init(const machine_t *);
extern int machine_at_d1026_init(const machine_t *);
extern int machine_at_d1085_init(const machine_t *);
extern int machine_at_p6dlh_init(const machine_t *);
extern int machine_at_ti6nlm_init(const machine_t *);

/* i440EX */
#ifdef EMU_DEVICE_H
extern const device_t  acerv65ma_device;
#endif
extern int             machine_at_acerv65ma_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  in440ex_device;
#endif
extern int             machine_at_in440ex_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  in440exd_device;
#endif
extern int             machine_at_in440exd_init(const machine_t *);
extern int             machine_at_pc300gl_ex_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  p6i440e2_device;
#endif
extern int             machine_at_p6i440e2_init(const machine_t *);
extern int machine_at_garry_init(const machine_t *);
extern int machine_at_optiplexe1_init(const machine_t *);
extern int             machine_at_brio83xx_init(const machine_t *);
extern int machine_at_vl603sni_init(const machine_t *);
extern int machine_at_ergoproe366_init(const machine_t *);
extern int machine_at_como_init(const machine_t *);

/* i440BX */
extern int machine_at_sbc770_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  be6ii_12_20_device;
#endif
extern int             machine_at_be6ii_12_20_init(const machine_t *);
extern int             machine_at_bf6_init(const machine_t *);
extern int             machine_at_bx6_init(const machine_t *);
extern int             machine_at_v66xa_init(const machine_t *);
extern int             machine_at_aptiva2163_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  ax6bc_device;
#endif
extern int             machine_at_ax6bc_init(const machine_t *);
extern int machine_at_deskpro440bx_init(const machine_t *);
extern int machine_at_deskproen_init(const machine_t *);
extern int machine_at_deskproensff_init(const machine_t *);
extern int machine_at_ap200_init(const machine_t *);
extern int machine_at_prosignia310_init(const machine_t *);
extern int machine_at_prosignia720_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  pres5600_device;
#endif
extern int             machine_at_pres5600_init(const machine_t *);
extern int machine_at_m003_init(const machine_t *);
extern int machine_at_msmt3_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  optiplexgx1_device;
#endif
extern int             machine_at_optiplexgx1_init(const machine_t *);
extern int             machine_at_ergox365_init(const machine_t *);
extern int machine_at_ergoprox365_init(const machine_t *);
extern int machine_at_ergoproxd_init(const machine_t *);
extern int             machine_at_p2bae_init(const machine_t *);
extern int             machine_at_p2bls_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  p3bf_device;
#endif
extern int             machine_at_p3bf_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  sahara2_device;
#endif
extern int             machine_at_sahara2_init(const machine_t *);
extern int             machine_at_vl609_init(const machine_t *);
extern int             machine_at_ga686_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  vb609_device;
#endif
extern int             machine_at_vb609_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  rc440bx_device;
#endif
extern int             machine_at_rc440bx_init(const machine_t *);
extern int machine_at_kbi6130compaq_init(const machine_t *);
extern int 			   machine_at_fscreferenz_init(const machine_t *);
extern int machine_at_hpbrio845xx_init(const machine_t *);
extern int machine_at_idotexplora_init(const machine_t *);
extern int             machine_at_se440bx2_init(const machine_t *);
extern int             machine_at_ms6119_init(const machine_t *);
extern int             machine_at_ms6147_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  p6sba_device;
#endif
extern int             machine_at_p6sba_init(const machine_t *);
extern int             machine_at_s1846_init(const machine_t *);
extern int machine_at_tp90_init(const machine_t *);
extern int machine_at_d1064_init(const machine_t *);
extern int machine_at_d1161_init(const machine_t *);
extern int machine_at_pcvl_init(const machine_t *);
extern int machine_at_phantom_init(const machine_t *);
extern int machine_at_s1833d_init(const machine_t *);

/* i440ZX */
#ifdef EMU_DEVICE_H
extern const device_t  vei8_device;
#endif
extern int             machine_at_vei8_init(const machine_t *);
extern int             machine_at_ms6168_init(const machine_t *);
extern int             machine_at_borapro_init(const machine_t *);
extern int machine_at_ergoproet_init(const machine_t *);
extern int machine_at_med9901_init(const machine_t *);
extern int machine_at_d1115_init(const machine_t *);
extern int machine_at_d1156_init(const machine_t *);
extern int machine_at_hn440zx_init(const machine_t *);
extern int machine_at_in440_init(const machine_t *);

/* SMSC VictoryBX-66 */
extern int             machine_at_atc6310bxii_init(const machine_t *);

/* VIA Apollo Pro */
extern int machine_at_ficka31_init(const machine_t *);
extern int machine_at_ficvb601v_init(const machine_t *);
extern int machine_at_med9901via_init(const machine_t *);

/* VIA Apollo Pro */
extern int             machine_at_ficka6130_init(const machine_t *);

/* VIA Apollo Pro 133 */
#ifdef EMU_DEVICE_H
extern const device_t  pwaavnv_device;
#endif
extern int machine_at_pwaavnv_init(const machine_t *);
extern int             machine_at_p3v133_init(const machine_t *);
extern int             machine_at_e200_init(const machine_t *);
extern int             machine_at_aptiva2178_init(const machine_t *);
/* VIA Apollo Pro 133A */
#ifdef EMU_DEVICE_H
extern const device_t  ms6199va_device;
#endif
extern int machine_at_ms6199va_init(const machine_t *);
extern int machine_at_s61_init(const machine_t *);
extern int machine_at_m6vbe_init(const machine_t *);

/* VIA Apollo Pro 133A */
extern int             machine_at_p3v4x_init(const machine_t *);
extern int             machine_at_gt694va_init(const machine_t *);

/* SiS 5600 */
extern int             machine_at_p6f99_init(const machine_t *);
extern int             machine_at_m747_init(const machine_t *);

/* m_at_slot1_2.c */
/* i440GX */
extern int             machine_at_fw6400gx_init(const machine_t *);

/* m_at_slot1_socket370.c */
/* i440BX */
#ifdef EMU_DEVICE_H
extern const device_t  prosignias31x_device;
#endif
extern int             machine_at_prosignias31x_bx_init(const machine_t *);
extern int             machine_at_s1857_init(const machine_t *);

/* VIA Apollo Pro 133 */
extern int             machine_at_p6bat_init(const machine_t *);

/* m_at_slot2.c */
/* i440GX */
#ifdef EMU_DEVICE_H
extern const device_t  acerm21a_device;
#endif
extern int             machine_at_acerm21a_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  gxbm_device;
#endif
extern int             machine_at_gxbm_init(const machine_t *);
extern int             machine_at_6gxu_init(const machine_t *);
extern int             machine_at_s2dg2_init(const machine_t *);
extern int             machine_at_s2dge_init(const machine_t *);

/* m_at_socket370.c */
/* i440LX */
extern int machine_at_ergoproed_init(const machine_t *);

/* m_at_socket370.c */
/* i440LX */
extern int             machine_at_s370slm_init(const machine_t *);

/* i440BX */
#ifdef EMU_DEVICE_H
extern const device_t  bp6_device;
#endif
extern int             machine_at_bp6_init(const machine_t *);
extern int             machine_at_awo671r_init(const machine_t *);
extern int             machine_at_ambx133_init(const machine_t *);
extern int             machine_at_cubx_init(const machine_t *);
extern int machine_at_multitainer_init(const machine_t *);
extern int             machine_at_63a1_init(const machine_t *);

/* SMSC VictoryBX-66 */
extern int             machine_at_atc7020bxii_init(const machine_t *);
extern int             machine_at_m773_init(const machine_t *);

/* VIA Apollo Pro */
extern int             machine_at_vim863s_init(const machine_t *);

/* VIA Apollo Pro */
extern int             machine_at_apas3_init(const machine_t *);

/* VIA Apollo Pro 133 */
extern int             machine_at_p6bap_init(const machine_t *);

/* VIA Apollo Pro 133A */
extern int machine_at_cuvnt_init(const machine_t *);
extern int machine_at_cuv4xls_init(const machine_t *);
extern int machine_at_cuv4xm_init(const machine_t *);

/* VIA Apollo Pro 133A */
extern int             machine_at_acerm23d_init(const machine_t *);
extern int             machine_at_6via90ap_init(const machine_t *);
extern int             machine_at_cuv4xls_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  elise_device;
#endif
extern int             machine_at_elise_init(const machine_t *);
extern int machine_at_ms6323_init(const machine_t *);
extern int machine_at_m6vct_init(const machine_t *);
extern int machine_at_ms6309_init(const machine_t *);
extern int machine_at_ms6318_init(const machine_t *);
extern int             machine_at_m790mr_init(const machine_t *);
extern int machine_at_euro850_init(const machine_t *);
extern int machine_at_md2000_init(const machine_t *);
extern int machine_at_cuv4xcm_init(const machine_t *);

/* SiS 600 */
extern int             machine_at_7sbb_init(const machine_t *);

/* m_at_misc.c */
extern int             machine_at_vpc2007_init(const machine_t *);
extern int machine_at_vmware_init(const machine_t *);

/* m_at_t3100e.c */
extern int             machine_at_t3100e_init(const machine_t *);

/* m_elt.c */
extern int machine_elt_init(const machine_t *);

/* m_europc.c */
#ifdef EMU_DEVICE_H
extern const device_t  europc_device;
#endif
extern int             machine_europcii_init(const machine_t *);
extern int             machine_europc_init(const machine_t *);

/* m_xt_olivetti.c */
#ifdef EMU_DEVICE_H
extern const device_t  m19_vid_device;
#endif
extern int             machine_xt_m19_init(const machine_t *);
extern int             machine_xt_m24_init(const machine_t *);
extern int             machine_xt_m240_init(const machine_t *);

/* m_pcjr.c */
#ifdef EMU_DEVICE_H
extern const device_t  pcjr_device;
#endif
extern int             machine_pcjr_init(const machine_t *);

/* m_pcjx.c */
#ifdef EMU_DEVICE_H
extern const device_t  pcjx_device;
#endif
extern int             machine_pcjx_init(const machine_t *);
extern int             machine_is_pcjx(int m);

/* m_ps1.c */
#ifdef EMU_DEVICE_H
extern const device_t  ps1_2011_device;
extern const device_t  ps1_2121_device;
extern const device_t  ps1_2133_device;
#endif
extern int             machine_ps1_m2011_init(const machine_t *);
extern int             machine_ps1_m2121_init(const machine_t *);
extern int             machine_ps1_m2133_init(const machine_t *);

/* m_ps1_hdc.c */
#ifdef EMU_DEVICE_H
extern void            ps1_hdc_inform(void *, uint8_t *);
extern void            ps1_hdc_set_enabled(void *, int);
extern const device_t  ps1_hdc_device;
extern const device_t  ps2_m25_hdc_device;
#endif

/* m_ps2_isa.c */
#ifdef EMU_DEVICE_H
extern const device_t  ps2_m25_device;
extern const device_t  ps2_m30_device;
extern const device_t  ps2_m30_286_device;
extern const device_t  ibm7690_device;
#endif
extern int             machine_ps2_8086_init(const machine_t *);
extern int             machine_ps2_m30_286_init(const machine_t *);


/* m_ps2_mca.c */
#ifdef EMU_DEVICE_H
extern const device_t  ps2_model_50_device;
#endif
extern int             machine_ps2_model_50_init(const machine_t *);
extern int             machine_ps2_model_60_init(const machine_t *);
extern int             machine_ps2_model_55ls_init(const machine_t *);
extern int             machine_ps2_model_55sx_init(const machine_t *);
extern int             machine_ps2_model_65sx_init(const machine_t *);
extern int             machine_ps2_model_70_type1_init(const machine_t *);
extern int             machine_ps2_model_70_type2_init(const machine_t *);
extern int             machine_ps2_model_70_type3_init(const machine_t *);
extern int             machine_ps2_model_70_type4_init(const machine_t *);
extern int             machine_ps2_model_80_type1_init(const machine_t *);
extern int             machine_ps2_model_80_type2_init(const machine_t *);
extern int             machine_ps2_model_80_type3_init(const machine_t *);
extern int             machine_ps2_model_p70_type1_init(const machine_t *);
extern int             machine_ps2_model_p70_type2_init(const machine_t *);
extern int             machine_ps55_model_5535s_init(const machine_t *);
extern int             machine_ps55_model_5540t_init(const machine_t *);
extern int             machine_ps55_model_5550t_init(const machine_t *);
extern int             machine_ps55_model_5550v_init(const machine_t *);

/* m_tandy1k.c */
extern int tandy1k_eeprom_read(void);
#ifdef EMU_DEVICE_H
extern const device_t  tandy_1000sx_video_device;
#endif
extern int             machine_tandy1000sx_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  tandy_1000hx_video_device;
#endif
extern int             machine_tandy1000hx_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  tandy_1000sl_video_device;
#endif
extern int             machine_tandy1000sl2_init(const machine_t *);

/* m_mindset.c */
#ifdef EMU_DEVICE_H
extern const device_t  kbc_mindset_device;
extern const device_t  mindset_video_device;
extern const device_t  mindset_sound_device;
extern const device_t  keyboard_mindset_device;
#endif
extern int             machine_mindset_init(const machine_t *);

/* m_v86p.c */
#ifdef EMU_DEVICE_H
extern const device_t  v86p_device;
#endif
extern int             machine_v86p_init(const machine_t *);

/* m_xt.c */
/* 8088 */
#ifdef EMU_DEVICE_H
extern const device_t  ibmpc_device;
#endif
extern int             machine_ibmpc_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  ibmpc82_device;
#endif
extern int             machine_ibmpc82_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  ibmxt_device;
#endif
extern int             machine_ibmxt_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  ibmxt_inboard386_device;
#endif
extern int             machine_ibmxt_inboard386_init(const machine_t *);
extern int             machine_xt_ibm3270pc_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  ibmxt86_device;
#endif
extern int             machine_ibmxt86_init(const machine_t *);
extern int             machine_xt_americxt_init(const machine_t *);
extern int             machine_xt_cp1000_init(const machine_t *);
extern int             machine_xt_amixt_init(const machine_t *);
extern int             machine_xt_ataripc3_init(const machine_t *);
extern int             machine_xt_bw230_init(const machine_t *);
extern int             machine_xt_mpc1600_init(const machine_t *);
extern int             machine_xt_compaq_portable_init(const machine_t *);
extern int             machine_xt_dtk_init(const machine_t *);
extern int             machine_xt_pcspirit_init(const machine_t *);
extern int             machine_genxt_init(const machine_t *);
extern int             machine_xt_glabios_init(const machine_t *);
extern int             machine_xt_top88_init(const machine_t *);
extern int             machine_xt_ergodata_init(const machine_t *);
extern int             machine_xt_super16t_init(const machine_t *);
extern int             machine_xt_super16te_init(const machine_t *);
extern int machine_xt_xturbo_init(const machine_t *);
extern int machine_xt_acer710iin_init(const machine_t *);
extern int machine_xt_desk3021_init(const machine_t *);
extern int machine_xt_jumboturbo_init(const machine_t *);
extern int machine_xt_hed918_init(const machine_t *);
extern int machine_xt_icl2500_init(const machine_t *);
extern int machine_xt_spc3100_init(const machine_t *);
extern int machine_xt_pcterm2094_init(const machine_t *);
extern int machine_xt_tandonxt_init(const machine_t *);
extern int machine_xt_pc10iii_init(const machine_t *);
extern int machine_xt_exprxt_init(const machine_t *);
extern int machine_xt_asi009_init(const machine_t *);
extern int machine_xt_2000xt_init(const machine_t *);
extern int machine_xt_arcxturbo_init(const machine_t *);
extern int machine_xt_superturbo_init(const machine_t *);
extern int machine_xt_auvaxt_init(const machine_t *);
extern int machine_xt_auvatxm8_init(const machine_t *);
extern int machine_xt_auvajukoxt_init(const machine_t *);
extern int machine_xt_b190_init(const machine_t *);
extern int machine_xt_bc88_init(const machine_t *);
extern int machine_xt_megaboard1_init(const machine_t *);
extern int machine_xt_eppc_init(const machine_t *);
extern int machine_xt_pc401sd_init(const machine_t *);
extern int machine_xt_speed22_init(const machine_t *);
extern int machine_xt_t1200ct_init(const machine_t *);
extern int machine_xt_micropc_init(const machine_t *);
extern int machine_xt_turboplus_init(const machine_t *);
extern int machine_xt_dt88_init(const machine_t *);
extern int machine_xt_ls1720_init(const machine_t *);
extern int machine_xt_magiab158_init(const machine_t *);
extern int machine_xt_mpc1000n_init(const machine_t *);
extern int machine_xt_xt12_init(const machine_t *);
extern int machine_xt_xtclone_init(const machine_t *);
extern int machine_xt_gem10_init(const machine_t *);
extern int machine_xt_rimosxt_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  jukopc_device;
#endif
extern int             machine_xt_jukopc_init(const machine_t *);
extern int             machine_xt_kaypropc_init(const machine_t *);
extern int             machine_xt_micoms_xl7turbo_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t pc500_device;
#endif
extern int             machine_xt_pc500_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t pc500plus_device;
#endif
extern int             machine_xt_pc500plus_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t pc700_device;
#endif
extern int             machine_xt_pc700_init(const machine_t *);
extern int             machine_xt_pc4i_init(const machine_t *);
extern int             machine_xt_openxt_init(const machine_t *);
extern int machine_xt_p3102_init(const machine_t *);
extern int             machine_xt_p3105_init(const machine_t *);
extern int             machine_xt_pxxt_init(const machine_t *);
extern int             machine_xt_pravetz16_imko4_init(const machine_t *);
extern int             machine_xt_mxl7t_init(const machine_t *);
extern int             machine_xt_pravetz16s_cpu12p_init(const machine_t *);
extern int             machine_xt_pb8810_init(const machine_t *);
extern int             machine_xt_sansx16_init(const machine_t *);
extern int             machine_xt_pcxt_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  to16_device;
#endif
extern int             machine_xt_to16_init(const machine_t *);
#ifdef EMU_DEVICE_H
extern const device_t  vendex_device;
#endif
extern int             machine_xt_vendex_init(const machine_t *);
extern int             machine_xt_laserxt_init(const machine_t *);
extern int             machine_xt_znic_init(const machine_t *);
extern int             machine_xt_z151_init(const machine_t *);
extern int             machine_xt_z159_init(const machine_t *);
extern int             machine_xt_z184_init(const machine_t *);

/* GC100A */
extern int             machine_xt_p2120_init(const machine_t *);

/* GC100A */
extern int             machine_xt_p3120_init(const machine_t *);

/* V20 */
extern int             machine_xt_v20xt_init(const machine_t *);
extern int             machine_xt_tuliptc8_init(const machine_t *);
extern int machine_xt_tulip_pccompact2_init(const machine_t *);

/* 8086 */
extern int             machine_xt_pc5086_init(const machine_t *);
extern int             machine_xt_maz1016_init(const machine_t *);
extern int             machine_xt_iskra3104_init(const machine_t *);
extern int             machine_xt_lxt3_init(const machine_t *);
extern int             machine_xt_compaq_deskpro_init(const machine_t *);

/* m_xt_ibm5550.c */
#ifdef EMU_DEVICE_H
extern const device_t  ibm5550_device;
extern const device_t  ibm5535_device;
extern const device_t  ibm3477_device;
#endif
extern int             machine_xt_ibm5550_init(const machine_t *);
extern int             machine_xt_ibm5535_init(const machine_t *);
extern int             machine_xt_ibm3477_init(const machine_t *);


/* m_xt_t1000.c */
#ifdef EMU_DEVICE_H
extern const device_t  t1000_video_device;
extern const device_t  t1200_video_device;
#endif
extern int             machine_xt_t1000_init(const machine_t *);
extern int             machine_xt_t1200_init(const machine_t *);

/* m_xt_xi8088.c */
#ifdef EMU_DEVICE_H
extern const device_t  xi8088_device;
#endif
extern int             machine_xt_xi8088_init(const machine_t *);

#endif /*EMU_MACHINE_H*/

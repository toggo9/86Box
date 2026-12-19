/* Compaq Extended CMOS / NVRAM Device for Deskpro */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#define HAVE_STDARG_H
#include <86box/86box.h>
#include <86box/machine.h>
#include <86box/device.h>
#include <86box/io.h>
#include <86box/mem.h>
#include <86box/timer.h>
#include <86box/nvr.h>
#include <86box/rom.h>
#include <86box/log.h>

/* 128‑byte extended CMOS */
typedef struct {
    uint8_t ext[128];
} cpq_ext_cmos_t;

static cpq_ext_cmos_t cpq;

static void cpq_ext_load(void)
{
    FILE *f = fopen("cpq_ext_cmos.bin", "rb");
    if (f) {
        fread(cpq.ext, 1, 128, f);
        fclose(f);
    } else {
        memset(cpq.ext, 0xFF, 128);
    }
}

static void cpq_ext_save(void)
{
    FILE *f = fopen("cpq_ext_cmos.bin", "wb");
    if (f) {
        fwrite(cpq.ext, 1, 128, f);
        fclose(f);
    }
}

/* INT15 E823 read/write will be attached later */

static void *cpq_ext_cmos_init(const device_t *info)
{
    memset(&cpq, 0xFF, sizeof(cpq));
    cpq_ext_load();
    return &cpq;
}

static void cpq_ext_cmos_close(void *priv)
{
    cpq_ext_save();
}

/* Deskpro extended CMOS initialization helper */
void deskproppro_init_ext_cmos(nvr_t *nvr_dev, uint32_t mem_size)
{
    uint8_t *nvr = nvr_dev->data;

    nvr[0x80] = 0x00;
    nvr[0x81] = 0x01;
    nvr[0x82] = 0x23;
    nvr[0x83] = 0x45;
    nvr[0x84] = 0x67;
    nvr[0x85] = 0x89;

    uint32_t ramsize = mem_size >> 10;
    nvr[0x90] = (ramsize >> 8) & 0xFF;
    nvr[0x91] = ramsize & 0xFF;
    nvr[0x81] = nvr[0x90];
    nvr[0x82] = nvr[0x91];
    nvr[0x93] = 0x01;

    nvr[0x9F] = 'C'; nvr[0xA0] = 'O'; nvr[0xA1] = 'M'; nvr[0xA2] = 'P';
    nvr[0xA3] = 'A'; nvr[0xA4] = 'Q'; nvr[0xA5] = 0;

    uint16_t sum = 0;
    for (int i = 0x90; i <= 0xDD; i++) sum += nvr[i];
    nvr[0xDE] = (sum >> 8) & 0xFF;
    nvr[0xDF] = sum & 0xFF;
}

const device_t cpq_ext_cmos_device = {
    .name = "Compaq Extended CMOS",
    .internal_name = "cpq_ext_cmos",
    .init = cpq_ext_cmos_init,
    .close = cpq_ext_cmos_close,
};

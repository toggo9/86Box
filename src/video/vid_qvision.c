/*
 * 86Box    A hypervisor and IBM PC system emulator that specializes in
 *          running old operating systems and software designed for IBM
 *          PC systems and compatibles from 1981 through fairly recent
 *          system designs based on the PCI bus.
 *
 *          This file is part of the 86Box distribution.
 *
 *          Compaq QVision 1280 (on-board, Deskpro XE) emulation.
 *
 *          VGA-Kern (svga), Kennungs- und Entsperrregister, virtueller
 *          Controller (83C4 / zC85), DAC-Alias 13C6..13C9, Hardware-Cursor,
 *          BitBLT-Engine und Linien-Engine.
 *          Das Video-BIOS sind die ersten 32 KB des System-BIOS.
 *
 * Authors: (Eigenentwicklung nach Compaq QVision Technical Reference)
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <86box/86box.h>
#include <86box/io.h>
#include <86box/mem.h>
#include <86box/rom.h>
#include <86box/device.h>
#include <86box/timer.h>
#include <86box/video.h>
#include <86box/vid_svga.h>
#include <86box/vid_svga_render.h>
#include <86box/plat_unused.h>

#define QV_BIOS_PATH "roms/machines/dpxe560/rompaq.bin"

#define QV_VERSION   0x71 /* QVision 1280 */
#define QV_VGA_ID    0x01 /* Board-Revision/Virtual Controller ID nach Reset (Referenz: 0001) */
#define QV_MONITOR_ID 0x06 /* geraten: QVision-150/170-Monitor, kann alle Aufloesungen */

typedef struct qvision_t {
    svga_t svga;
    rom_t  bios_rom;

    uint8_t ext[0x70];   /* 3CF.xx Erweiterungsregister */
    uint8_t gdc_index;   /* roher Wert von 3CE */
    uint8_t unlocked;    /* 3CF.0F == 5 */
    uint8_t vc_select;   /* 83C4 */
    uint8_t vc_id;       /* zC85 */
    uint8_t ctl1;        /* 63CA */
    uint8_t ctl2;        /* 23C7 */
    uint8_t mmio_base;   /* 23C6 */
    uint8_t enable_46e8; /* 46E8 */
    int     vram_kb;     /* 1024 oder 2048 */

    /* Video-DAC (Bt477-Abkoemmling): Befehlsregister und Cursor-Reste */
    uint8_t dac_cmd0;    /* 83C6 */
    uint8_t dac_cmd1;    /* 13C8 */
    uint8_t dac_cmd2;    /* 13C9 */
    uint8_t dac_cmd3;    /* indirekt ueber 13C6 */

    /* Hardware-Cursor des DACs */
    uint8_t  cur_ram[2][512]; /* Ebene 0 / Ebene 1 (13C7) */
    int      cur_addr;        /* 10-Bit-Zaehler: A9..A8 aus Befehlsregister 3, A7 = Ebene */
    uint8_t  cur_col[4][3];   /* Ueberlappfarbe, Cursorfarben 1..3 (83C7..83C9) */
    int      cur_wi, cur_wc;  /* Schreibindex / Komponente */
    int      cur_ri, cur_rc;  /* Leseindex / Komponente */
    uint16_t cur_x, cur_y;    /* 93C8/9, 93C6/7 */

    /* BitBLT-Engine (Register 23Cx/33Cx/63Cx) und Linien-Engine (3CF.60.., 83Cx) */
    uint8_t  ctl3;       /* 63CB */
    uint16_t blt_w;      /* 23C2/3 */
    uint16_t blt_h;      /* 23C4/5 */
    uint16_t blt_spitch; /* 23CA/B */
    uint16_t blt_dpitch; /* 23CE/F */
    uint16_t blt_doff;   /* 23CC/D (nur gespeichert) */
    uint16_t blt_src;    /* 23C0/1 (nur gespeichert) */
    uint16_t sx;         /* 63C0/1: Quelle X bzw. linear niedrig / Linie X0 */
    uint16_t sy;         /* 63C2/3: Quelle Y bzw. linear hoch / Linie Y0 */
    uint16_t dx;         /* 63CC/D, 83CC/D: Ziel X bzw. linear niedrig / Linie X1 */
    uint16_t dy;         /* 63CE/F, 83CE/F: Ziel Y bzw. linear hoch / Linie Y1 */
    uint8_t  bcmd0;      /* 33CE */
    uint8_t  bcmd1;      /* 33CF */
    uint8_t  preg[8];    /* 0..3 primaer, 4..7 sekundaer (33CA..33CD) */
    uint8_t  rop[4];     /* 33C5 (Ebene 0) .. 33C2 (Ebene 3) */
    uint8_t  bmask[2];   /* 33C0/33C1 */
    uint8_t  brot;       /* 33C8 */
    uint8_t  bskew;      /* 33C9 */
    uint32_t line_pat;   /* 83C0..83C3 */

    /* laufende CPU->Bildschirm-Uebertragung */
    int      cpu_wait;
    int      cpu_row;
    int      cpu_pos;
    int      cpu_rowbytes;
    struct qv_job {
        int      pb;         /* Bits je Pixel: 4 oder 8 */
        int      ne;         /* Elemente (Pixel) je Zeile */
        int      h;
        int      kind;       /* siehe QV_K_* */
        int      expand;
        int      hdir;
        int      fg, bg;
        uint32_t dbit, sbit;
        int32_t  drow, srow;
        int      pat_start;  /* Anfangs-Pixel im Muster / Anfangsbit */
        int      pat_row;    /* Anfangszeile im Farbexpansions-Muster */
        int      cpu_off;
    } job;
    uint8_t  cpu_buf[4200];
} qvision_t;

enum { QV_K_SCREEN, QV_K_PAT, QV_K_CPU, QV_K_PAT_EXP, QV_K_SCR_EXP, QV_K_CPU_EXP };

static video_timings_t timing_qvision = { .type = VIDEO_ISA, .write_b = 8, .write_w = 16, .write_l = 32, .read_b = 8, .read_w = 16, .read_l = 32 };

static int
qv_active(const qvision_t *qv)
{
    return (qv->vc_select & 0x0f) == (qv->vc_id & 0x0f);
}

/* Seitenregister 3CF.45/46: Adresse im CPU-Fenster -> Bildspeicheradresse */
static uint32_t
qv_translate(uint32_t addr, void *priv)
{
    const svga_t    *svga = (svga_t *) priv;
    const qvision_t *qv   = (qvision_t *) svga->priv;
    uint32_t         page;

    if (!(qv->ext[0x40] & 0x01))
        return addr;

    switch ((svga->gdcreg[6] >> 2) & 3) {
        case 0: /* A0000, 128 KB: A16 waehlt das Seitenregister */
            page = (addr & 0x10000) ? qv->ext[0x46] : qv->ext[0x45];
            return (page << 12) + (addr & 0xffff);
        case 1: /* A0000, 64 KB: A15 waehlt das Seitenregister */
            page = (addr & 0x8000) ? qv->ext[0x46] : qv->ext[0x45];
            return (page << 12) + (addr & 0x7fff);
        case 2:
            return (qv->ext[0x45] << 12) + (addr & 0x7fff);
        default:
            return (qv->ext[0x46] << 12) + (addr & 0x7fff);
    }
}

/* Hardware-Cursor: Lage, Groesse und Freigabe an svga uebergeben */
static void
qv_cursor_update(qvision_t *qv)
{
    svga_t   *svga = &qv->svga;
    const int size = (qv->dac_cmd3 & 4) ? 64 : 32;
    const int x    = (int) qv->cur_x - size;
    const int y    = (int) qv->cur_y - size;

    svga->dac_hwcursor.cur_xsize = size;
    svga->dac_hwcursor.cur_ysize = size;
    svga->dac_hwcursor.x         = x;
    svga->dac_hwcursor.y         = (y < 0) ? 0 : y; /* oberhalb des Bildes: ab Zeile 0, mit Zeilenversatz */
    svga->dac_hwcursor.xoff      = 0;
    svga->dac_hwcursor.yoff      = (y < 0) ? -y : 0;
    svga->dac_hwcursor.addr      = svga->dac_hwcursor.yoff * (size >> 3);
    /* Position 0 in X oder Y blendet den Cursor aus */
    svga->dac_hwcursor.ena       = (qv->dac_cmd2 & 0x03) && qv->cur_x && qv->cur_y;
}

static uint32_t
qv_cursor_color(const qvision_t *qv, int i)
{
    uint8_t c[3];

    for (int k = 0; k < 3; k++) {
        c[k] = qv->cur_col[i][k];
        if (!(qv->dac_cmd0 & 0x02))
            c[k] = (uint8_t) ((c[k] << 2) | ((c[k] >> 4) & 3)); /* 6-Bit-DAC */
    }
    return makecol32(c[0], c[1], c[2]);
}

static void
qv_cursor_draw(svga_t *svga, int displine)
{
    const qvision_t *qv    = (qvision_t *) svga->priv;
    const int        size  = svga->dac_hwcursor_latch.cur_xsize;
    const int        pitch = size >> 3;
    const int        mode  = qv->dac_cmd2 & 3;
    const uint32_t   clr[4] = { 0, qv_cursor_color(qv, 1), qv_cursor_color(qv, 2), qv_cursor_color(qv, 3) };
    int              offset = svga->dac_hwcursor_latch.x;
    int              row    = svga->dac_hwcursor_latch.addr;
    uint32_t        *p;

    if (displine < 0 || displine >= 2048)
        return;
    p = &svga->monitor->target_buffer->line[displine][0];

    for (int xb = 0; xb < pitch; xb++) {
        const uint8_t b0 = qv->cur_ram[0][(row + xb) & 0x1ff];
        const uint8_t b1 = qv->cur_ram[1][(row + xb) & 0x1ff];

        for (int bit = 7; bit >= 0; bit--, offset++) {
            const int comb = ((b0 >> bit) & 1) | (((b1 >> bit) & 1) << 1);
            const int xp   = offset + svga->x_add;

            if (offset < 0 || xp < 0 || xp >= 2048)
                continue;
            switch (mode) {
                case 1: /* 3 Farben */
                    if (comb)
                        p[xp] = clr[comb];
                    break;
                case 2: /* Microsoft Windows: AND = Ebene 1, XOR = Ebene 0 */
                    if (comb == 0)
                        p[xp] = clr[1];
                    else if (comb == 1)
                        p[xp] = clr[2];
                    else if (comb == 3)
                        p[xp] ^= 0xffffff;
                    break;
                case 3: /* X-Windows */
                    if (comb == 2)
                        p[xp] = clr[1];
                    else if (comb == 3)
                        p[xp] = clr[2];
                    break;
                default:
                    break;
            }
        }
    }
    svga->dac_hwcursor_latch.addr += pitch;
}

static uint8_t
qv_dac_read(qvision_t *qv, uint16_t addr)
{
    svga_t *svga = &qv->svga;

    switch (addr) {
        case 0x13c6:
            if (qv->dac_cmd1 & 0x80) {
                if (svga->dac_addr == 0)
                    return 0x80 | (svga->dac_pos & 3); /* ID: 1280-faehig, Rev C */
                if (svga->dac_addr == 1)
                    return qv->dac_cmd3;
            }
            return 0x00;
        case 0x13c7: {
            const int a   = qv->cur_addr & 0x3ff;
            const int off = (qv->dac_cmd3 & 4) ? (((a >> 8) << 7) | (a & 0x7f)) : (a & 0x7f);
            const uint8_t v = qv->cur_ram[(a >> 7) & 1][off];

            qv->cur_addr = (a + 1) & 0x3ff;
            return v;
        }
        case 0x13c8:
            return qv->dac_cmd1;
        case 0x13c9:
            return qv->dac_cmd2;
        case 0x83c6:
            return qv->dac_cmd0;
        case 0x83c7:
            return (uint8_t) qv->cur_ri;
        case 0x83c8:
            return (uint8_t) qv->cur_wi;
        case 0x83c9: {
            const uint8_t v = qv->cur_col[qv->cur_ri & 3][qv->cur_rc];

            if (++qv->cur_rc == 3) {
                qv->cur_rc = 0;
                qv->cur_ri = (qv->cur_ri + 1) & 3;
            }
            return v;
        }
        case 0x93c6:
            return qv->cur_y & 0xff;
        case 0x93c7:
            return (qv->cur_y >> 8) & 0x0f;
        case 0x93c8:
            return qv->cur_x & 0xff;
        default: /* 93C9 */
            return (qv->cur_x >> 8) & 0x0f;
    }
}

static void
qv_dac_write(qvision_t *qv, uint16_t addr, uint8_t val)
{
    svga_t *svga = &qv->svga;

    switch (addr) {
        case 0x13c6:
            if ((qv->dac_cmd1 & 0x80) && svga->dac_addr == 1) {
                qv->dac_cmd3 = val & 0x0f;
                qv->cur_addr = (qv->cur_addr & 0xff) | ((val & 3) << 8);
                qv_cursor_update(qv);
            }
            break;
        case 0x13c7: {
            const int a   = qv->cur_addr & 0x3ff;
            const int off = (qv->dac_cmd3 & 4) ? (((a >> 8) << 7) | (a & 0x7f)) : (a & 0x7f);

            qv->cur_ram[(a >> 7) & 1][off] = val;
            qv->cur_addr = (a + 1) & 0x3ff;
            break;
        }
        case 0x13c8:
            qv->dac_cmd1 = val;
            svga_recalctimings(svga);
            break;
        case 0x13c9:
            qv->dac_cmd2 = val;
            qv_cursor_update(qv);
            break;
        case 0x83c6:
            qv->dac_cmd0 = val;
            /* Bit 1: 8-Bit-DAC statt 6-Bit */
            svga_set_ramdac_type(svga, (val & 0x02) ? RAMDAC_8BIT : RAMDAC_6BIT);
            break;
        case 0x83c7:
            qv->cur_ri = val & 3;
            qv->cur_rc = 0;
            break;
        case 0x83c8:
            qv->cur_wi = val & 3;
            qv->cur_wc = 0;
            break;
        case 0x83c9:
            qv->cur_col[qv->cur_wi & 3][qv->cur_wc] = val;
            if (++qv->cur_wc == 3) {
                qv->cur_wc = 0;
                qv->cur_wi = (qv->cur_wi + 1) & 3;
            }
            break;
        case 0x93c6:
            qv->cur_y = (qv->cur_y & 0x0f00) | val;
            qv_cursor_update(qv);
            break;
        case 0x93c7:
            qv->cur_y = (qv->cur_y & 0x00ff) | ((val & 0x0f) << 8);
            qv_cursor_update(qv);
            break;
        case 0x93c8:
            qv->cur_x = (qv->cur_x & 0x0f00) | val;
            qv_cursor_update(qv);
            break;
        default: /* 93C9 */
            qv->cur_x = (qv->cur_x & 0x00ff) | ((val & 0x0f) << 8);
            qv_cursor_update(qv);
            break;
    }
}

/* ------------------------------------------------------------------------ */
/* BitBLT- und Linien-Engine (QVision-spezifischer Modus, 63CA Bit 0)         */
/* Funktionsmodell nach der QVision Technical Reference, Kapitel 5-7 und 9.8  */
/* Die Engine arbeitet sofort (kein Zeitverhalten), SS/Start werden dabei     */
/* in demselben Schreibzugriff wieder geloescht.                              */
/* ------------------------------------------------------------------------ */

#define QV_PB(qv)      ((((qv)->ctl1 >> 1) & 3) ? 8 : 4)
#define QV_BYTESPP(qv) ((((qv)->ctl1 >> 1) & 3) == 2 ? 2 : ((((qv)->ctl1 >> 1) & 3) == 3 ? 4 : 1))

static int
qv_regs_ok(const qvision_t *qv)
{
    return (((qv->ctl2 >> 4) & 7) == 1) || (qv->unlocked && (qv->ext[0x10] & 0x08));
}

static uint8_t
qv_pix_rd(qvision_t *qv, uint32_t bit, int pb)
{
    const svga_t  *svga = &qv->svga;
    const uint32_t a    = (bit >> 3) & svga->vram_mask;

    if (pb == 8)
        return svga->vram[a];
    return (bit & 4) ? (svga->vram[a] & 0x0f) : (svga->vram[a] >> 4);
}

/*
 * Ein Pixel durch den Schreibpfad schicken: Pixelmaske (3C5.02), ROP je Byte-Lane,
 * Ebenenmaske (3CF.08).  prim = 1/0: Quellbit bei Farbexpansion (1 = Primaerfarbe),
 * -1: keine Expansion.
 */
static void
qv_put(qvision_t *qv, uint32_t bit, int pb, uint8_t s, int prim)
{
    svga_t        *svga = &qv->svga;
    const uint8_t  dp   = qv->ext[0x5a];
    const uint32_t a    = (bit >> 3) & svga->vram_mask;
    const int      lane = a & 3;
    const int      idx  = (pb == 8) ? lane : (lane * 2 + ((bit & 4) ? 1 : 0));
    const int      rops = dp >> 6;
    uint8_t        pm   = ((dp & 0x0c) == 0x04) ? 0xff : svga->gdcreg[8];
    uint8_t        d;
    uint8_t        r;

    if (!((svga->seqregs[2] >> idx) & 1))
        return;
    if ((dp & 0x10) && prim >= 0 && !prim)
        return; /* Pixelmaske UND Quelldaten: nur Primaerpixel schreiben (Durchsicht-Modus) */

    d = qv_pix_rd(qv, bit, pb);
    if (rops == 3 || (rops == 2 && prim != 1) || (rops == 1 && prim == 1)) {
        const uint8_t rop = qv->rop[lane];

        r = 0;
        if (rop & 0x01)
            r |= (uint8_t) (~s & ~d);
        if (rop & 0x02)
            r |= (uint8_t) (~s & d);
        if (rop & 0x04)
            r |= (uint8_t) (s & ~d);
        if (rop & 0x08)
            r |= (uint8_t) (s & d);
    } else
        r = s;

    if (pb == 4) {
        pm &= 0x0f;
        r &= 0x0f;
        d &= 0x0f;
    }
    r = (r & pm) | (d & ~pm);

    if (pb == 8)
        svga->vram[a] = r;
    else if (bit & 4)
        svga->vram[a] = (svga->vram[a] & 0xf0) | (r & 0x0f);
    else
        svga->vram[a] = (svga->vram[a] & 0x0f) | (r << 4);
    svga->changedvram[a >> 12] = svga->monitor->mon_changeframecount;
}

static uint32_t
qv_xy_pitch(const qvision_t *qv, int pb)
{
    if (pb == 4)
        return 512;
    if (QV_BYTESPP(qv) > 1 && qv->svga.rowoffset)
        return (uint32_t) qv->svga.rowoffset << 3;
    return 1024;
}

static uint32_t
qv_lin_mask(const qvision_t *qv)
{
    return (qv->vram_kb >= 2048) ? 0xffffff : 0x7fffff;
}

static const uint8_t *
qv_pat8(const qvision_t *qv, uint8_t out[8])
{
    /* Die Engine liest immer erst den sekundaeren Satz: PReg4..7, dann PReg0..3 */
    for (int i = 0; i < 4; i++) {
        out[i]     = qv->preg[4 + i];
        out[4 + i] = qv->preg[i];
    }
    return out;
}

/* Zeile r der laufenden Operation zeichnen. cpu zeigt auf die CPU-Daten der Zeile. */
static void
qv_blt_row(qvision_t *qv, int r, const uint8_t *cpu)
{
    const struct qv_job *j = &qv->job;
    uint8_t              pat[8];
    int                  step = j->hdir ? -j->pb : j->pb;

    qv_pat8(qv, pat);

    for (int i = 0; i < j->ne; i++) {
        const uint32_t dbit = j->dbit + (int32_t) (r * j->drow) + (int32_t) (i * step);
        uint8_t        s    = 0;
        int            prim = -1;
        int            b;

        switch (j->kind) {
            case QV_K_SCREEN:
                s = qv_pix_rd(qv, j->sbit + (int32_t) (r * j->srow) + (int32_t) (i * step), j->pb);
                break;
            case QV_K_PAT:
                if (j->pb == 8) {
                    const int k = (j->hdir ? (j->pat_start - i) : (j->pat_start + i)) & 7;
                    s           = pat[k];
                } else {
                    const int k = (j->hdir ? (j->pat_start - i) : (j->pat_start + i)) & 15;
                    s           = (k & 1) ? (pat[k >> 1] & 0x0f) : (pat[k >> 1] >> 4);
                }
                break;
            case QV_K_CPU:
                if (j->pb == 8)
                    s = cpu[j->cpu_off + i];
                else {
                    const int k = j->cpu_off + i;
                    s           = (k & 1) ? (cpu[k >> 1] & 0x0f) : (cpu[k >> 1] >> 4);
                }
                break;
            case QV_K_PAT_EXP:
                b = (pat[(j->pat_row + r) & 7] >> (7 - ((j->pat_start + i) & 7))) & 1;
                goto expand;
            case QV_K_SCR_EXP: {
                const uint32_t sb = j->sbit + (int32_t) (r * j->srow) + (int32_t) (j->hdir ? -i : i);

                b = (qv->svga.vram[(sb >> 3) & qv->svga.vram_mask] >> (7 - (sb & 7))) & 1;
                goto expand;
            }
            default: /* QV_K_CPU_EXP */
                b = (cpu[(j->cpu_off + i) >> 3] >> (7 - ((j->cpu_off + i) & 7))) & 1;
expand:
                prim = b;
                if (j->expand == 2)
                    s = b ? j->fg : j->bg;
                else if (j->expand == 3)
                    s = b ? j->bg : j->fg;
                else
                    s = b ? 0xff : 0x00;
                break;
        }
        qv_put(qv, dbit, j->pb, s, prim);
    }
}

static void
qv_blt_finish(qvision_t *qv)
{
    svga_t *svga = &qv->svga;

    if (qv->cpu_wait) {
        qv->cpu_wait = 0;
        mem_mapping_set_handler(&svga->mapping, svga_read, NULL, NULL, svga_write, NULL, NULL);
    }
    qv->bcmd0 &= ~0x01;
}

static void
qv_cpu_feed(qvision_t *qv, uint8_t val)
{
    qv->cpu_buf[qv->cpu_pos++] = val;
    if (qv->cpu_pos >= qv->cpu_rowbytes) {
        qv_blt_row(qv, qv->cpu_row, qv->cpu_buf);
        qv->cpu_pos = 0;
        if (++qv->cpu_row >= qv->job.h)
            qv_blt_finish(qv);
    }
}

static void
qv_cpu_write(uint32_t addr, uint8_t val, void *priv)
{
    qvision_t *qv = (qvision_t *) ((svga_t *) priv)->priv;

    (void) addr;
    if (qv->cpu_wait)
        qv_cpu_feed(qv, val);
}

static void
qv_blt_start(qvision_t *qv)
{
    svga_t        *svga   = &qv->svga;
    struct qv_job *j      = &qv->job;
    const uint8_t  dp     = qv->ext[0x5a];
    const int      srcsel = dp & 3;
    const int      expand = (qv->ctl1 >> 3) & 3;
    const int      pb     = QV_PB(qv);
    const int      bpp    = QV_BYTESPP(qv);
    const int      dxy    = !!(qv->bcmd1 & 0x80);
    const int      sxy    = !!(qv->bcmd1 & 0x40);
    const uint32_t lmask  = qv_lin_mask(qv);
    const uint32_t lin_s  = (((uint32_t) qv->sy << 16) | qv->sx) & lmask;
    const uint32_t lin_d  = (((uint32_t) qv->dy << 16) | qv->dx) & lmask;
    const uint32_t xyp    = qv_xy_pitch(qv, pb);
    const int      pixb   = (pb == 4) ? 4 : 8 * bpp; /* Bits je Pixel (x-y-Format) */
    int            w      = qv->blt_w & 0xfff;
    int            h      = qv->blt_h & 0x7ff;

    memset(j, 0, sizeof(*j));
    j->pb     = pb;
    j->h      = h;
    j->expand = expand;
    j->hdir   = !!(qv->bcmd0 & 0x40);
    j->fg     = qv->ext[0x43];
    j->bg     = qv->ext[0x44];
    if (pb == 4) {
        j->fg &= 0x0f;
        j->bg &= 0x0f;
    }

    if (w == 0 || h == 0 || srcsel == 3) {
        qv_blt_finish(qv);
        return;
    }

    /* Ziel */
    if (dxy) {
        j->dbit = (uint32_t) ((int32_t) (int16_t) qv->dy * (int32_t) (xyp * 8)) + (uint32_t) ((int32_t) (int16_t) qv->dx * pixb);
        j->drow = (int32_t) (xyp * 8);
        if (j->hdir)
            j->drow = -j->drow;
    } else {
        j->dbit = lin_d;
        j->drow = (int32_t) (int16_t) qv->blt_dpitch * 32;
    }

    /* Quelle */
    if (expand == 0) {
        j->ne = (pb == 8) ? w * bpp : w;
        switch (srcsel) {
            case 1:
                j->kind = QV_K_SCREEN;
                if (sxy) {
                    j->sbit = (uint32_t) ((int32_t) (int16_t) qv->sy * (int32_t) (xyp * 8)) + (uint32_t) ((int32_t) (int16_t) qv->sx * pixb);
                    j->srow = (int32_t) (xyp * 8);
                    if (j->hdir)
                        j->srow = -j->srow;
                } else {
                    j->sbit = lin_s;
                    j->srow = (int32_t) (int16_t) qv->blt_spitch * 32;
                }
                break;
            case 2:
                j->kind = QV_K_PAT;
                if (sxy)
                    j->pat_start = (pb == 8) ? (qv->sx & 7) : (qv->sx & 15);
                else
                    j->pat_start = (pb == 8) ? ((lin_s & 63) >> 3) : ((lin_s & 63) >> 2);
                break;
            default:
                j->kind = QV_K_CPU;
                if (sxy)
                    j->cpu_off = (pb == 8) ? (qv->sx & 3) : (qv->sx & 7);
                else
                    j->cpu_off = (pb == 8) ? ((lin_s & 31) >> 3) : ((lin_s & 31) >> 2);
                break;
        }
    } else {
        j->ne = w;
        switch (srcsel) {
            case 1:
                j->kind = QV_K_SCR_EXP;
                if (sxy) {
                    j->sbit = (uint32_t) ((int32_t) (int16_t) qv->sy * 8192) + (uint32_t) (int32_t) (int16_t) qv->sx;
                    j->srow = 8192;
                } else {
                    j->sbit = lin_s;
                    j->srow = (int32_t) (int16_t) qv->blt_spitch * 32;
                }
                break;
            case 2:
                j->kind      = QV_K_PAT_EXP;
                j->pat_start = qv->sx & 7;
                j->pat_row   = (qv->sx >> 3) & 7;
                break;
            default:
                j->kind    = QV_K_CPU_EXP;
                j->cpu_off = qv->sx & 7;
                break;
        }
    }

    if (j->kind == QV_K_CPU || j->kind == QV_K_CPU_EXP) {
        /* Daten kommen von der CPU: Zeilenweise einlesen und zeichnen */
        if (j->kind == QV_K_CPU_EXP)
            qv->cpu_rowbytes = (j->cpu_off + j->ne + 7) >> 3;
        else if (pb == 8)
            qv->cpu_rowbytes = ((j->cpu_off + j->ne + 3) >> 2) << 2;
        else
            qv->cpu_rowbytes = (((j->cpu_off + j->ne) + 7) >> 3) << 2;
        if (qv->cpu_rowbytes > (int) sizeof(qv->cpu_buf)) {
            qv_blt_finish(qv);
            return;
        }
        qv->cpu_wait = 1;
        qv->cpu_pos  = 0;
        qv->cpu_row  = 0;
        mem_mapping_set_handler(&svga->mapping, svga_read, NULL, NULL, qv_cpu_write, NULL, NULL);
        return;
    }

    for (int r = 0; r < h; r++)
        qv_blt_row(qv, r, NULL);
    qv_blt_finish(qv);
}

static void
qv_blt_reset(qvision_t *qv)
{
    qv->sx = qv->sy = qv->dx = qv->dy = 0;
    qv->bcmd0 = qv->bcmd1 = 0;
    if (qv->cpu_wait)
        qv_blt_finish(qv);
}

/* --- Linien-Engine --- */

static void
qv_line_pixel(qvision_t *qv, int x, int y, int b)
{
    const int      pb    = QV_PB(qv);
    const int      bpp   = QV_BYTESPP(qv);
    const int      expnd = (qv->ctl1 >> 3) & 3;
    static const int pitchpx[4] = { 512, 1024, 2048, 2048 };
    const uint32_t pitch = pitchpx[(qv->ctl3 >> 2) & 3];
    uint8_t        s;

    if (expnd == 2)
        s = b ? qv->ext[0x43] : qv->ext[0x44];
    else if (expnd == 3)
        s = b ? qv->ext[0x44] : qv->ext[0x43];
    else
        s = b ? 0xff : 0x00;

    if (pb == 4) {
        const uint32_t bit = ((uint32_t) y * pitch + (uint32_t) x) * 4;

        qv_put(qv, bit, 4, s & 0x0f, b);
    } else {
        for (int k = 0; k < bpp; k++) {
            const uint32_t bit = (((uint32_t) y * pitch + (uint32_t) x) * bpp + k) * 8;

            qv_put(qv, bit, 8, s, b);
        }
    }
}

static void
qv_line_run(qvision_t *qv)
{
    uint8_t *e     = qv->ext;
    const uint8_t cmd = e[0x60];
    const uint8_t oct = e[0x63];
    const int     sdx = !!(oct & 4);
    const int     sdy = !!(oct & 2);
    const int     ymj = !!(oct & 1);
    int           x   = (int16_t) qv->sx;
    int           y   = (int16_t) qv->sy;
    int           cnt = e[0x64] | (e[0x65] << 8);
    int           err = (int16_t) (e[0x66] | (e[0x67] << 8));
    const int     k1  = (int16_t) (e[0x68] | (e[0x69] << 8));
    const int     k2  = (int16_t) (e[0x6a] | (e[0x6b] << 8));
    int           ptr = e[0x61] & 0x1f;
    const int     end = e[0x62] & 0x1f;

    for (int n = 0; n < cnt; n++) {
        const int b = (qv->line_pat >> ptr) & 1;
        int       both;

        if (!(n == cnt - 1 && (cmd & 0x04)))
            qv_line_pixel(qv, x, y, b);

        if (--ptr < end)
            ptr = 31;

        if (err < 0)
            both = 0;
        else if (err > 0)
            both = 1;
        else
            both = (cmd & 0x20) ? !sdx : !(cmd & 0x40);
        err += both ? k2 : k1;

        if (ymj) {
            y += sdy ? -1 : 1;
            if (both)
                x += sdx ? -1 : 1;
        } else {
            x += sdx ? -1 : 1;
            if (both)
                y += sdy ? -1 : 1;
        }
    }

    if (!(cmd & 0x10))
        ptr = 31;
    e[0x61] = ptr;
    if (!(cmd & 0x08)) {
        qv->sx = qv->dx;
        qv->sy = qv->dy;
    }
    e[0x60] &= ~0x01;
}

/* Y1 wurde geschrieben: Hilfsgroessen berechnen, ggf. sofort zeichnen */
static void
qv_line_calc(qvision_t *qv)
{
    uint8_t *e   = qv->ext;
    const int dx = (int16_t) qv->dx - (int16_t) qv->sx;
    const int dy = (int16_t) qv->dy - (int16_t) qv->sy;
    const int ax = abs(dx);
    const int ay = abs(dy);
    const int maj = (ax >= ay) ? ax : ay;
    const int mnr = (ax >= ay) ? ay : ax;
    const int err = 2 * mnr - maj;
    const int k1  = 2 * mnr;
    const int k2  = 2 * (mnr - maj);
    const int cnt = maj + 1;

    e[0x63] = (dx < 0 ? 4 : 0) | (dy < 0 ? 2 : 0) | (ax >= ay ? 0 : 1);
    e[0x64] = cnt & 0xff;
    e[0x65] = (cnt >> 8) & 0xff;
    e[0x66] = err & 0xff;
    e[0x67] = (err >> 8) & 0xff;
    e[0x68] = k1 & 0xff;
    e[0x69] = (k1 >> 8) & 0xff;
    e[0x6a] = k2 & 0xff;
    e[0x6b] = (k2 >> 8) & 0xff;

    if (!(e[0x60] & 0x02))
        qv_line_run(qv);
}

static void
qv_line_cmd_write(qvision_t *qv, uint8_t val)
{
    uint8_t *e = qv->ext;

    if (val & 0x80) {
        /* Line-Reset: Zustand der Engine, nicht der Datenpfad */
        e[0x60] = 0;
        e[0x61] = 0x1f;
        e[0x62] = 0;
        qv->sx = qv->sy = qv->dx = qv->dy = 0;
        return;
    }
    e[0x60] = val & 0x7e;
    if (val & 0x01)
        qv_line_run(qv);
}

static void
qv_recalc_banks(qvision_t *qv)
{
    svga_t *svga = &qv->svga;

    if (qv->ext[0x40] & 0x01) {
        /* Erweiterter 256-Farben-Modus: Seitenregister in 4-KB-Schritten */
        svga->write_bank = qv->ext[0x45] << 12;
        svga->read_bank  = qv->ext[0x45] << 12;
    } else {
        svga->write_bank = 0;
        svga->read_bank  = 0;
    }
}

static void
qv_ext_write(qvision_t *qv, uint8_t idx, uint8_t val)
{
    svga_t *svga = &qv->svga;

    if (idx == 0x0f) {
        qv->unlocked = ((val & 0x0f) == 0x05);
        qv->ext[0x0f] = val & 0x0f;
        return;
    }
    if (!qv->unlocked)
        return;

    switch (idx) {
        case 0x60:
            qv_line_cmd_write(qv, val);
            break;
        case 0x10:
            if ((val & 0x40) && !(qv->ext[0x10] & 0x40))
                qv_blt_reset(qv);
            qv->ext[idx] = val;
            break;
        case 0x0b:
        case 0x0e:
        case 0x11:
        case 0x40:
        case 0x45:
        case 0x46:
        case 0x48:
        case 0x49:
        case 0x50:
        case 0x52:
        case 0x53:
            qv->ext[idx] = val;
            if (idx == 0x48 || idx == 0x49)
                qv->ext[idx + 0x10] = val; /* 58/59: Schattenregister */
            qv_recalc_banks(qv);
            svga_recalctimings(svga);
            break;
        default:
            if (idx < sizeof(qv->ext) && idx != 0x0c && idx != 0x0d)
                qv->ext[idx] = val;
            break;
    }
}

static uint8_t
qv_ext_read(qvision_t *qv, uint8_t idx)
{
    svga_t *svga = &qv->svga;

    if (idx == 0x0f)
        return qv->unlocked ? ((qv->ext[0x0f] & 0x0f) | 0xf0) : 0x0f; /* Bits 7..4: Jumper (geraten) */

    if (!qv->unlocked) {
        switch (idx) {
            case 0x40:
            case 0x50:
                return svga->gdcreg[0];
            case 0x46:
                return svga->gdcreg[6];
            case 0x48:
            case 0x58:
                return svga->gdcreg[8];
            case 0x54:
                return qv->ext[0x54];
            default:
                return 0x0f;
        }
    }

    switch (idx) {
        case 0x0c:
            return QV_VERSION;
        case 0x0d:
            return 0x00;
        case 0x54:
            return (qv->vram_kb >= 2048) ? 0x08 : 0x04; /* 1 MB / 2 MB */
        case 0x55:
            return 0x08; /* geraten */
        case 0x56:
            return 0x36;
        case 0x57:
            return 0x09;
        default:
            if (idx < sizeof(qv->ext))
                return qv->ext[idx];
            return 0xff;
    }
}

/* Ports der BLT-/Linien-Engine (ausser 63CA, 23C6, 23C7) */
static void
qv_eng_out(uint16_t addr, uint8_t val, void *priv)
{
    qvision_t *qv = (qvision_t *) priv;

    if (!qv_active(qv) || !qv_regs_ok(qv))
        return;

#define LO(r) (r) = ((r) & 0xff00) | val
#define HI(r) (r) = ((r) & 0x00ff) | (val << 8)

    switch (addr) {
        case 0x23c0: LO(qv->blt_src); break;
        case 0x23c1: HI(qv->blt_src); break;
        case 0x23c2: LO(qv->blt_w); break;
        case 0x23c3: HI(qv->blt_w); break;
        case 0x23c4: LO(qv->blt_h); break;
        case 0x23c5: HI(qv->blt_h); break;
        case 0x23ca: LO(qv->blt_spitch); break;
        case 0x23cb: HI(qv->blt_spitch); break;
        case 0x23cc: LO(qv->blt_doff); break;
        case 0x23cd: HI(qv->blt_doff); break;
        case 0x23ce: LO(qv->blt_dpitch); break;
        case 0x23cf: HI(qv->blt_dpitch); break;

        case 0x33c0: qv->bmask[0] = val; break;
        case 0x33c1: qv->bmask[1] = val; break;
        case 0x33c2: qv->rop[3] = val & 0x0f; break;
        case 0x33c3: qv->rop[2] = val & 0x0f; break;
        case 0x33c4: qv->rop[1] = val & 0x0f; break;
        case 0x33c5: qv->rop[0] = val & 0x0f; break;
        case 0x33c6:
            memset(qv->preg, val, sizeof(qv->preg));
            break;
        case 0x33c7:
            memset(qv->rop, val & 0x0f, sizeof(qv->rop));
            break;
        case 0x33c8: qv->brot = val & 0x07; break;
        case 0x33c9: qv->bskew = val; break;
        case 0x33ca:
        case 0x33cb:
        case 0x33cc:
        case 0x33cd:
            qv->preg[4 + (addr - 0x33ca)] = qv->preg[addr - 0x33ca];
            qv->preg[addr - 0x33ca]       = val;
            break;
        case 0x33ce:
            if (val & 0x01) {
                if (qv->cpu_wait)
                    qv_blt_finish(qv);
                qv->bcmd0 = (val & 0xc0) | 0x01;
                qv_blt_start(qv);
            } else {
                if (qv->cpu_wait)
                    qv_blt_finish(qv);
                qv->bcmd0 = val & 0xc0;
            }
            break;
        case 0x33cf: qv->bcmd1 = val; break;

        case 0x63c0: LO(qv->sx); break;
        case 0x63c1: HI(qv->sx); break;
        case 0x63c2: LO(qv->sy); break;
        case 0x63c3: HI(qv->sy); break;
        case 0x63cb: qv->ctl3 = val; break;
        case 0x63cc: case 0x83cc: LO(qv->dx); break;
        case 0x63cd: case 0x83cd: HI(qv->dx); break;
        case 0x63ce: case 0x83ce: LO(qv->dy); break;
        case 0x63cf: HI(qv->dy); break;

        case 0x83c0: qv->line_pat = (qv->line_pat & 0xffffff00) | val; break;
        case 0x83c1: qv->line_pat = (qv->line_pat & 0xffff00ff) | (val << 8); break;
        case 0x83c2: qv->line_pat = (qv->line_pat & 0xff00ffff) | (val << 16); break;
        case 0x83c3: qv->line_pat = (qv->line_pat & 0x00ffffff) | ((uint32_t) val << 24); break;
        case 0x83cf:
            HI(qv->dy);
            qv_line_calc(qv); /* Y1 geschrieben: Linie berechnen und zeichnen */
            break;
        default:
            break;
    }
#undef LO
#undef HI
}

static uint8_t
qv_eng_in(uint16_t addr, void *priv)
{
    qvision_t *qv = (qvision_t *) priv;

    if (!qv_active(qv))
        return 0xff;
    if (!qv_regs_ok(qv))
        return 0x0f;

    switch (addr) {
        case 0x23c0: return qv->blt_src & 0xff;
        case 0x23c1: return qv->blt_src >> 8;
        case 0x23c2: return qv->blt_w & 0xff;
        case 0x23c3: return qv->blt_w >> 8;
        case 0x23c4: return qv->blt_h & 0xff;
        case 0x23c5: return qv->blt_h >> 8;
        case 0x23c8:
        case 0x23c9: return 0x00; /* verbleibende Zeilen: Engine arbeitet sofort */
        case 0x23ca: return qv->blt_spitch & 0xff;
        case 0x23cb: return qv->blt_spitch >> 8;
        case 0x23cc: return qv->blt_doff & 0xff;
        case 0x23cd: return qv->blt_doff >> 8;
        case 0x23ce: return qv->blt_dpitch & 0xff;
        case 0x23cf: return qv->blt_dpitch >> 8;

        case 0x33c0: return qv->bmask[0];
        case 0x33c1: return qv->bmask[1];
        case 0x33c2: return qv->rop[3];
        case 0x33c3: return qv->rop[2];
        case 0x33c4: return qv->rop[1];
        case 0x33c5: return qv->rop[0];
        case 0x33c8: return qv->brot;
        case 0x33c9: return qv->bskew;
        case 0x33ca:
        case 0x33cb:
        case 0x33cc:
        case 0x33cd:
            return (qv->bcmd1 & 0x20) ? qv->preg[4 + (addr - 0x33ca)] : qv->preg[addr - 0x33ca];
        case 0x33ce: return qv->bcmd0 | (qv->cpu_wait ? 0x01 : 0x00);
        case 0x33cf: return qv->bcmd1;

        case 0x63c0: return qv->sx & 0xff;
        case 0x63c1: return qv->sx >> 8;
        case 0x63c2: return qv->sy & 0xff;
        case 0x63c3: return qv->sy >> 8;
        case 0x63cb: return qv->ctl3;
        case 0x63cc: case 0x83cc: return qv->dx & 0xff;
        case 0x63cd: case 0x83cd: return qv->dx >> 8;
        case 0x63ce: case 0x83ce: return qv->dy & 0xff;
        case 0x63cf: case 0x83cf: return qv->dy >> 8;

        case 0x83c0: return qv->line_pat & 0xff;
        case 0x83c1: return (qv->line_pat >> 8) & 0xff;
        case 0x83c2: return (qv->line_pat >> 16) & 0xff;
        case 0x83c3: return qv->line_pat >> 24;
        default:
            return 0xff;
    }
}

static void
qvision_out(uint16_t addr, uint8_t val, void *priv)
{
    qvision_t *qv   = (qvision_t *) priv;
    svga_t    *svga = &qv->svga;
    uint8_t    old;
    int        mono;

    if (!qv_active(qv))
        return;

    /* Solange die Videoausgabe gesperrt ist (46E8 Bit 3 = 0, Zustand beim Einschalten und waehrend der
       Initialisierung), antwortet der CRTC unabhaengig vom Misc-Output-Bit nur bei 3B4/3B5 */
    mono = !(svga->miscout & 1) || !(qv->enable_46e8 & 0x08);
    if ((addr == 0x3b4 || addr == 0x3b5 || addr == 0x3d4 || addr == 0x3d5) && ((addr >= 0x3d0) == mono))
        return;
    if (((addr & 0xfff0) == 0x3d0 || (addr & 0xfff0) == 0x3b0) && mono)
        addr ^= 0x60;

    switch (addr) {
        case 0x3d4:
            svga->crtcreg = val & 0x3f;
            return;
        case 0x3d5:
            if ((svga->crtcreg < 7) && (svga->crtc[0x11] & 0x80))
                return;
            if ((svga->crtcreg == 7) && (svga->crtc[0x11] & 0x80))
                val = (svga->crtc[7] & ~0x10) | (val & 0x10);
            old = svga->crtc[svga->crtcreg];
            svga->crtc[svga->crtcreg] = val;
            if (old != val) {
                if ((svga->crtcreg < 0x0e) || (svga->crtcreg > 0x10)) {
                    if ((svga->crtcreg == 0x0c) || (svga->crtcreg == 0x0d)) {
                        svga->fullchange    = 3;
                        svga->memaddr_latch = ((svga->crtc[0x0c] << 8) | svga->crtc[0x0d]) + ((svga->crtc[8] & 0x60) >> 5);
                    } else {
                        svga->fullchange = svga->monitor->mon_changeframecount;
                        svga_recalctimings(svga);
                    }
                }
            }
            return;
        case 0x3c7:
        case 0x3c8:
            svga_out(addr, val, svga);
            qv->cur_addr = ((qv->dac_cmd3 & 3) << 8) | val; /* gleicher Zaehler wie fuer die Palette */
            return;
        case 0x3ce:
            qv->gdc_index = val;
            break;
        case 0x3cf:
            if (qv->gdc_index >= 0x0b) {
                qv_ext_write(qv, qv->gdc_index, val);
                return;
            }
            break;
        case 0x13c6:
        case 0x13c7:
        case 0x13c8:
        case 0x13c9:
        case 0x83c6:
        case 0x83c7:
        case 0x83c8:
        case 0x83c9:
        case 0x93c6:
        case 0x93c7:
        case 0x93c8:
        case 0x93c9:
            qv_dac_write(qv, addr, val);
            return;
        case 0x3c5:
            /* Sequencer-Reset: erweiterter 256-Farben-Modus aus, Seitenregister 1 = 0 */
            if ((svga->seqaddr & 0x0f) == 0x00 && !(val & 0x02) && ((qv->ext[0x40] & 0x01) || qv->ext[0x46])) {
                qv->ext[0x40] &= ~0x01;
                qv->ext[0x46] = 0;
                svga_out(addr, val, svga);
                qv_recalc_banks(qv); /* Bank-Verschiebung der Seitenregister mit zuruecknehmen */
                svga_recalctimings(svga);
                return;
            }
            break;
        case 0x63ca:
            qv->ctl1 = val;
            svga_recalctimings(svga);
            return;
        case 0x23c6:
            qv->mmio_base = val & 0x7f;
            return;
        case 0x23c7:
            qv->ctl2 = val;
            return;
        default:
            break;
    }
    svga_out(addr, val, svga);
}

static uint8_t
qvision_in(uint16_t addr, void *priv)
{
    qvision_t *qv   = (qvision_t *) priv;
    svga_t    *svga = &qv->svga;
    int        mono;

    if (!qv_active(qv))
        return 0xff;

    mono = !(svga->miscout & 1) || !(qv->enable_46e8 & 0x08);
    if ((addr == 0x3b4 || addr == 0x3b5 || addr == 0x3d4 || addr == 0x3d5) && ((addr >= 0x3d0) == mono))
        return 0xff;
    if (((addr & 0xfff0) == 0x3d0 || (addr & 0xfff0) == 0x3b0) && mono)
        addr ^= 0x60;

    switch (addr) {
        case 0x3d4:
            return svga->crtcreg;
        case 0x3d5:
            return svga->crtc[svga->crtcreg];
        case 0x3cf:
            if (qv->gdc_index >= 0x0b)
                return qv_ext_read(qv, qv->gdc_index);
            break;
        case 0x13c6:
        case 0x13c7:
        case 0x13c8:
        case 0x13c9:
        case 0x83c6:
        case 0x83c7:
        case 0x83c8:
        case 0x83c9:
        case 0x93c6:
        case 0x93c7:
        case 0x93c8:
        case 0x93c9:
            return qv_dac_read(qv, addr);
        case 0x63ca:
            return (qv->ctl1 & 0x3f) | (qv->cpu_wait ? 0x40 : 0x00); /* Bit 6: Engine beschaeftigt */
        case 0x23c6:
            return qv->unlocked ? qv->mmio_base : 0x0f;
        case 0x23c7:
            return qv->unlocked ? qv->ctl2 : 0x0f;
        default:
            break;
    }
    return svga_in(addr, svga);
}

/* 83C4: Virtual Controller Select, 46E8: Video Enable, 0C80..0C85: Kennung */
static void
qv_sys_out(uint16_t addr, uint8_t val, void *priv)
{
    qvision_t *qv = (qvision_t *) priv;

    switch (addr) {
        case 0x83c4:
            qv->vc_select = val;
            break;
        case 0x46e8:
            qv->enable_46e8 = val;
            break;
        case 0x0c85:
            qv->vc_id = val & 0x1f;
            break;
        default:
            break;
    }
}

static uint8_t
qv_sys_in(uint16_t addr, void *priv)
{
    qvision_t *qv = (qvision_t *) priv;

    switch (addr) {
        case 0x83c4:
            return qv->vc_select;
        case 0x46e8:
            return qv->enable_46e8;
        case 0x0c80:
            return 0x0e; /* EISA-Kennung Compaq 0x0E11 ... */
        case 0x0c81:
            return 0x11;
        case 0x0c82:
            return 0x30; /* geraten */
        case 0x0c83:
            return 0x20; /* Bits 7..4 = 0010: ISA */
        case 0x0c85:
            return qv->vc_id | 0x10; /* Bit 4: 32-KB-ROM */
        default:
            return 0xff;
    }
}

/* 4 bpp gepackt, linear: zwei Pixel je Byte (hohes Halbbyte zuerst), Farben ueber die Attribut-Palette */
static void
qv_render_4bpp(svga_t *svga)
{
    uint32_t *p;
    uint32_t  dat;

    if ((svga->displine + svga->y_add) < 0)
        return;

    if (svga->changedvram[svga->memaddr >> 12] || svga->changedvram[(svga->memaddr >> 12) + 1] || svga->fullchange) {
        p = &svga->monitor->target_buffer->line[svga->displine + svga->y_add][svga->x_add];

        if (svga->firstline_draw == 2000)
            svga->firstline_draw = svga->displine;
        svga->lastline_draw = svga->displine;

        for (int x = 0; x <= svga->hdisp; x += 8) {
            dat = *(uint32_t *) (&svga->vram[svga->memaddr & svga->vram_display_mask]);
            for (int i = 0; i < 4; i++) {
                const uint8_t b = (dat >> (i * 8)) & 0xff;

                p[(i * 2)]     = svga->pallook[svga->egapal[b >> 4] & svga->dac_mask];
                p[(i * 2) + 1] = svga->pallook[svga->egapal[b & 0x0f] & svga->dac_mask];
            }
            svga->memaddr += 4;
            p += 8;
        }
        svga->memaddr &= svga->vram_display_mask;
    }
}

static void
qvision_recalctimings(svga_t *svga)
{
    const qvision_t *qv = (qvision_t *) svga->priv;

    svga->fb_only           = 0;
    svga->force_old_addr    = 0;
    svga->translate_address = NULL; /* nur im gepackten Modus: sonst kaputte Wort-Zugriffe */

    if (qv->ext[0x40] & 0x01) {
        /* Erweiterter Modus: gepackte Pixel, linearer Bildspeicher */
        svga->translate_address = qv_translate;
        svga->fb_only           = 1;
        svga->hoverride         = 1; /* kein verschobener Bildrand aus den Austastwerten */
        svga->force_old_addr    = 1;

        /* Modi 2Eh/32h: DAC im VGA-Betrieb (4:1 nicht aktiv), der CRTC zaehlt in Vier-Pixel-Schritten
           (wie bei Modus 13h im Chain-4-Format) statt in Acht-Pixel-Zeichen */
        if (((qv->dac_cmd1 >> 5) & 3) == 0) {
            svga->hdisp >>= 1;
            svga->dots_per_clock = 4;
        }

        switch ((qv->dac_cmd1 >> 5) & 3) {
            case 1: /* 16 bpp */
                svga->bpp    = (qv->dac_cmd1 & 0x08) ? 16 : 15;
                svga->render = svga_render_16bpp_highres;
                break;
            case 3: /* 4 bpp, zwei Pixel je Byte */
                svga->bpp    = 8;
                svga->render = qv_render_4bpp;
                break;
            default: /* 8 bpp (die 4/24/32-bpp-Modi sind nicht umgesetzt) */
                svga->bpp    = 8;
                svga->map8   = svga->pallook;
                svga->render = svga_render_8bpp_highres;
                break;
        }
    }
}

static void *
qvision_init(const device_t *info)
{
    qvision_t *qv = calloc(1, sizeof(qvision_t));

    video_inform_card(&qv->svga.timing, &timing_qvision, VIDEO_FLAG_TYPE_SPECIAL, video_monitor_pending);

    rom_init(&qv->bios_rom, QV_BIOS_PATH, 0xc0000, 0x8000, 0x7fff, 0, MEM_MAPPING_EXTERNAL);

    qv->vram_kb = device_get_config_int("memory");
    if (qv->vram_kb < 1024)
        qv->vram_kb = 1024;
    svga_init(info, &qv->svga, qv, qv->vram_kb << 10,
              qvision_recalctimings, qvision_in, qvision_out, NULL, NULL);
    qv->svga.dac_hwcursor_draw = qv_cursor_draw;

    /* Einschaltwerte (aus der Beschreibung der Register 3CF.50/52/53; Monitor-ID "QVision 150/170" geraten) */
    qv->ext[0x50] = 0x30;
    qv->ext[0x52] = 0xc0;
    qv->ext[0x53] = (QV_MONITOR_ID << 4) | QV_VGA_ID;

    qv->vc_id     = QV_VGA_ID;
    qv->vc_select = QV_VGA_ID;

    io_sethandler(0x03a0, 0x0040, qvision_in, NULL, NULL, qvision_out, NULL, NULL, qv);
    io_sethandler(0x13c6, 0x0004, qvision_in, NULL, NULL, qvision_out, NULL, NULL, qv);
    io_sethandler(0x83c6, 0x0004, qvision_in, NULL, NULL, qvision_out, NULL, NULL, qv);
    io_sethandler(0x93c6, 0x0004, qvision_in, NULL, NULL, qvision_out, NULL, NULL, qv);
    io_sethandler(0x23c6, 0x0002, qvision_in, NULL, NULL, qvision_out, NULL, NULL, qv);
    io_sethandler(0x63ca, 0x0001, qvision_in, NULL, NULL, qvision_out, NULL, NULL, qv);
    io_sethandler(0x23c0, 0x0006, qv_eng_in, NULL, NULL, qv_eng_out, NULL, NULL, qv);
    io_sethandler(0x23c8, 0x0008, qv_eng_in, NULL, NULL, qv_eng_out, NULL, NULL, qv);
    io_sethandler(0x33c0, 0x0010, qv_eng_in, NULL, NULL, qv_eng_out, NULL, NULL, qv);
    io_sethandler(0x63c0, 0x000a, qv_eng_in, NULL, NULL, qv_eng_out, NULL, NULL, qv);
    io_sethandler(0x63cb, 0x0005, qv_eng_in, NULL, NULL, qv_eng_out, NULL, NULL, qv);
    io_sethandler(0x83c0, 0x0004, qv_eng_in, NULL, NULL, qv_eng_out, NULL, NULL, qv);
    io_sethandler(0x83cc, 0x0004, qv_eng_in, NULL, NULL, qv_eng_out, NULL, NULL, qv);
    io_sethandler(0x83c4, 0x0001, qv_sys_in, NULL, NULL, qv_sys_out, NULL, NULL, qv);
    io_sethandler(0x46e8, 0x0001, qv_sys_in, NULL, NULL, qv_sys_out, NULL, NULL, qv);
    io_sethandler(0x0c80, 0x0006, qv_sys_in, NULL, NULL, qv_sys_out, NULL, NULL, qv);

    qv->svga.bpp     = 8;
    qv->svga.miscout = 0;

    return qv;
}

static int
qvision_available(void)
{
    return rom_present(QV_BIOS_PATH);
}

static void
qvision_close(void *priv)
{
    qvision_t *qv = (qvision_t *) priv;

    svga_close(&qv->svga);
    free(qv);
}

static void
qvision_speed_changed(void *priv)
{
    qvision_t *qv = (qvision_t *) priv;

    svga_recalctimings(&qv->svga);
}

static void
qvision_force_redraw(void *priv)
{
    qvision_t *qv = (qvision_t *) priv;

    qv->svga.fullchange = qv->svga.monitor->mon_changeframecount;
}

static const device_config_t qvision_config[] = {
    {
        .name           = "memory",
        .description    = "Video memory",
        .type           = CONFIG_SELECTION,
        .default_string = NULL,
        .default_int    = 1024,
        .file_filter    = NULL,
        .spinner        = { 0 },
        .selection      = {
            { .description = "1 MB", .value = 1024 },
            { .description = "2 MB", .value = 2048 },
            { .description = ""                    }
        },
        .bios           = { { 0 } }
    },
    { .name = "", .description = "", .type = CONFIG_END }
};

const device_t qvision_onboard_device = {
    .name          = "Compaq QVision 1280 (on-board)",
    .internal_name = "qvision_onboard",
    .flags         = DEVICE_ISA,
    .local         = 0,
    .init          = qvision_init,
    .close         = qvision_close,
    .reset         = NULL,
    .available     = qvision_available,
    .speed_changed = qvision_speed_changed,
    .force_redraw  = qvision_force_redraw,
    .config        = qvision_config
};

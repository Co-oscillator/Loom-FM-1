/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* SAMPLE: IMA ADPCM sample sets. */
static const char *const N_ONOFF_E[] = {"OFF", "ON"};
/* IMA ADPCM sample sets (tools/gen_samples.py), native rates, zones across
 * the keyboard, loops with the ADPCM state stored at the loop start.
 * SET is P_E0 (EDIT 1, KNOB 1). SET 4 was PERC, the GM drum kit: retired, an alias of PIANO; its sounds
 * load as the DRUM engine (core.h drum_from_perc). */
typedef struct {
    uint32_t off, n, ls, le;     /* byte offset, samples, loop start / end (sample index) */
    uint32_t rate;               /* source rate / 44100, Q16 */
    int16_t root16;              /* root pitch in 1/16 semitone */
    int16_t pred;                /* ADPCM state at the loop start */
    uint8_t idx, lo, hi, looped;
} smp_zone_t;
typedef struct {
    const char *name;
    uint16_t z0, nz;
} smp_set_t;
#include "felucca_samples.h"
#if defined(SMP_PERC_SLOT) && SMP_PERC_SLOT != SMP_SET_PERC
#error "tools/gen_samples.py PERC_SLOT != core.h SMP_SET_PERC"
#endif

static const int16_t IMA_STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
    107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
    4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350,
    22385, 24623, 27086, 29794, 32767};
static const int8_t IMA_IDX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
/* 2^(i/192), Q16: pitch ratios in 1/16 semitones, d16 >= -3072 (16 octaves down) */
static uint32_t pow2_q16(int32_t d16)
{
    uint32_t u = (uint32_t)(d16 + 192 * 16), oct = u / 192u;     /* no loop for negative d16 */
    uint32_t r = pitch_inc(1600 + u % 192u) / (pitch_inc(1600) >> 16);   /* 2^(d/192) via the pitch table */
    return oct >= 16u ? r << (oct - 16u) : r >> (16u - oct);
}

/* ---- user sample slots (active bank loaded into RAM-backed XIP, persisted by LoomVibe)
 * 8 slots of 512-byte header + 1 MiB IMA data at flash 0xA0000.. (Felucca data region),
 * read through the plain XIP window. Slot = header (magic, count, name, data length, CRC32)
 * + up to 16 zones in the smp_zone_t layout (off relative to the slot's data at +512)
 * + IMA ADPCM data. */
#include "../hal/fm1_xip.h"   /* relative: hostsim includes this file too */
#define SMP_USER_SLOTS 8
#define SMP_USER_BASE 0xA0000u
#define SMP_USER_SIZE 0x100200u
#define SMP_USER_DATA 512u
#define SMP_USER_MASK (SMP_USER_SLOTS - 1u)
#define SMP_USER_MAGIC 0x504D5346u                  /* "FSMP" */
#define SMP_NALL (SMP_NSETS + SMP_USER_SLOTS)
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint8_t nz, rsv;
    char name[8];
    uint32_t data_len, crc, rsv2[2];
    smp_zone_t zone[16];
} smp_user_hdr_t;                                   /* 32 + 16 x 28 = 480 B, data at +512 */
static smp_zone_t usr_zone[SMP_USER_SLOTS][16];     /* RAM copy, off rebased onto SMP_DATA */
static uint8_t usr_nz[SMP_USER_SLOTS];
static uint32_t usr_grid[SMP_USER_SLOTS][128];      /* precomputed zone-0 decoder grid (control flow) */
static uint8_t usr_grid_ok[SMP_USER_SLOTS];
static void smp_user_grid_build(uint32_t k);
static const char *const SMP_ALL_NAMES[SMP_NALL] = {SMP_SET_NAMES_INIT, "USR1", "USR2", "USR3", "USR4", "USR5", "USR6", "USR7", "USR8"};

#ifndef SMP_USER_XIP                                /* host tests: a RAM image of the slots */
#define SMP_USER_XIP(k) fm1_xip_ptr(SMP_USER_BASE + (k) * SMP_USER_SIZE)
#endif
static const uint8_t *smp_user_xip(uint32_t k) { return SMP_USER_XIP(k); }
#if FELUCCA_SLICE
static void slc_user_scan(uint32_t k, int valid);   /* eng_slice.c: SLICE's slice table of the slot */
#else
#define slc_user_scan(k, valid) ((void)0)
#endif
static uint32_t smp_user_gen;                       /* + 1 per slot scan (GRAIN: its seek index follows uploads) */

/* (re)read slot k from flash: valid header -> zones usable; call after boot and after an upload
 * (main loop: SLICE scans the slot's audio here). The zones are checked in a copy: an unusable slot leaves
 * every zone of it empty (n 0: a voice still on it ends), never a half-checked one */
static void smp_user_scan(uint32_t k)
{
    const smp_user_hdr_t *h = (const smp_user_hdr_t *)smp_user_xip(k);
    smp_zone_t zt[16];
    uint32_t i, base, nz = 0;
    smp_user_gen++;
    usr_nz[k] = 0;
    usr_grid_ok[k] = 0;
    slc_user_scan(k, 0);
    if (h->magic == SMP_USER_MAGIC && h->version == 1 && h->nz && h->nz <= 16u &&
        h->data_len <= SMP_USER_SIZE - SMP_USER_DATA) {
        base = (uint32_t)(uintptr_t)(smp_user_xip(k) + SMP_USER_DATA) - (uint32_t)(uintptr_t)SMP_DATA;
        for (nz = h->nz, i = 0; i < nz; i++) {
            smp_zone_t *z = &zt[i];
            *z = h->zone[i];
            if (z->off > h->data_len || z->n > 2u * SMP_USER_SIZE || z->off + (z->n + 1u) / 2u > h->data_len ||
                z->idx > 88u || !z->rate || z->rate > 4u << 16 || z->ls > z->le || z->le >= z->n || z->lo > z->hi) {
                nz = 0;                             /* zone outside the data or malformed: slot unusable */
                break;
            }
            z->off += base;
        }
    }
    for (i = 0; i < 16u; i++)
        usr_zone[k][i] = i < nz ? zt[i] : (smp_zone_t){0};
    if (!nz)
        return;
    usr_nz[k] = (uint8_t)nz;
    slc_user_scan(k, 1);
    smp_user_grid_build(k);
}

/* A missing sample (SAMPLE, GRAIN, SLICE: an empty or invalid user slot, a set this build has no data for) plays
 * this instead, like a hardware sampler with its sample gone: a plain sine at the note's pitch (+ d16, 1/16
 * semitones), at half the peak of a full sample, through the engine's one-pole low-pass (lp Q15, state *y) and the
 * voice's amp (the ADSR: no click at the start, phase 0, or the end). *ph its phase. The UI says so once
 * (engines.c snd_missing, ui_input.c sample_notice). */
static void smp_sine(int32_t *out, uint32_t n, const vmod_t *m, int32_t d16, int32_t lp, uint32_t *ph, int32_t *y)
{
    uint32_t i, p = *ph, inc = pitch_inc((uint32_t)clamp(m->pitch16 + d16, 0, 2047));
    int32_t s = *y;
    for (i = 0; i < n; i++, p += inc) {
        s += mulq15((sine_i(p) >> 1) - s, lp);
        out[i] += voice_amp(s, m, i) << 1;
    }
    *ph = p;
    *y = s;
}
/* SET / SRC si (0..SMP_NALL - 1) has no sample data: an empty or invalid user slot, a built-in set without data */
static int smp_set_missing(uint32_t si)
{
    if (si < SMP_NSETS)
        return !SMP_ZONES[SMP_SETS[si].z0].n;
    return !usr_nz[(si - SMP_NSETS) % SMP_USER_SLOTS];
}

/* zone index in a voice: < 0x8000 built-in, else 0x8000 | slot << 5 | zone */
static inline const smp_zone_t *smp_zone(uint32_t zi)
{
    return zi < 0x8000u ? &SMP_ZONES[zi] : &usr_zone[(zi >> 5) & SMP_USER_MASK][zi & 31u];
}

/* voice: ph[0] position (samples), ph[1] fraction Q16, s[0] predictor, s[1] step
 * index, s[2] previous sample, s[3] current sample, s[4] zone, s[5] step Q16 */
static inline int32_t sample_next(const smp_zone_t *z, voice_t *v, int loop)
{
    uint32_t pos = v->ph[0], b = SMP_DATA[z->off + (pos >> 1)];
    uint32_t code = (pos & 1u) ? (b >> 4) : (b & 15u);
    int32_t step = IMA_STEP[(uint32_t)v->s[1] <= 88u ? v->s[1] : 88], vd = step >> 3;
    if (code & 4u)
        vd += step;
    if (code & 2u)
        vd += step >> 1;
    if (code & 1u)
        vd += step >> 2;
    v->s[0] = clamp(v->s[0] + ((code & 8u) ? -vd : vd), -32768, 32767);
    v->s[1] = clamp(v->s[1] + IMA_IDX[code & 7u], 0, 88);
    pos++;
    if (loop) {
        if (z->looped && z->le > z->ls && pos > z->le) {
            pos = z->ls;
            v->s[0] = z->pred;
            v->s[1] = z->idx;
        } else if (pos >= z->n) {
            pos = (z->looped && z->ls < z->le) ? z->ls : 0;
            v->s[0] = z->looped ? z->pred : 0;
            v->s[1] = z->looped ? z->idx : 0;
        }
    }
    v->ph[0] = pos;
    return v->s[0];
}

#define SMP_RB 64u
#define SMP_GRID 128u
#define SMP_SCACHE 512u
#define SMP_UI_SLICES 16u

typedef struct {
    uint32_t grid[SMP_GRID];
    uint32_t grid_zone;          /* zone + 1 (0 = empty): the zone the grid was built for */
    uint32_t r_ws[NVOICE];
    int16_t rbuf[NVOICE][SMP_RB];
    /* unified sampler SCRUB mode: heavy platter physics + sliding PCM window */
    int64_t spos, starget, ssmoothed;   /* Q16 source sample positions */
    int32_t svel;                /* Q16 source samples / output sample */
    int32_t sprev_step;
    int32_t slp;
    int16_t slast_ui;
    uint16_t stouch;
    uint32_t scache_start, scache_count;
    int16_t scache[SMP_SCACHE];
    uint8_t ssrc, sinit, sauto_gate, srsv;
} smp_part_t;

/* Unified SAMPLER UI state per melodic part (sample waveform editor + scrub position). The audio flow
 * reads nsl/cut/scrub continuously; the control flow writes one field at a time (as with the other UI
 * parameters). Persisted in loomvibe.sav v5. */
typedef struct {
    uint16_t cut[SMP_UI_SLICES + 1];   /* Q16 normalized slice boundaries, cut[0]=0, cut[nsl]=65535 */
    uint16_t view;                     /* Q16 start of the visible waveform window */
    uint16_t zoom;                     /* Q4: 16 = 1x .. 256 = 16x */
    uint8_t nsl;                       /* 1..16 slices */
    uint8_t scrub;                     /* 0..100 scrub position inside trim */
    uint8_t scrub_hold;                /* control flow sets blocks of scrub interaction; audio decays it */
    uint8_t rsv;
} smp_ui_t;
static smp_ui_t smp_ui[NPART];
static void smp_ui_reset(smp_ui_t *u)
{
    uint32_t n = 8u, i;
    u->nsl = (uint8_t)n;
    u->zoom = 16u;
    u->view = 0;
    u->scrub = 0;
    u->scrub_hold = 0;
    u->rsv = 0;
    for (i = 0; i <= SMP_UI_SLICES; i++) u->cut[i] = (uint16_t)(i == 0 ? 0 : i >= n ? 65535u : (uint32_t)i * 65535u / n);
}
static void smp_ui_init_all(void)
{
    for (uint32_t p = 0; p < NPART; p++) smp_ui_reset(&smp_ui[p]);
}
static void smp_ui_sanitize(smp_ui_t *u)
{
    if (u->nsl < 1u || u->nsl > SMP_UI_SLICES) { smp_ui_reset(u); return; }
    uint32_t n = u->nsl, i;
    int bad = u->cut[0] != 0u || u->cut[n] != 65535u;
    for (i = 1; i < n; i++) if (u->cut[i] <= u->cut[i - 1u] || u->cut[i] >= 65535u) bad = 1;
    if (bad) {
        for (i = 0; i <= SMP_UI_SLICES; i++)
            u->cut[i] = (uint16_t)(i == 0 ? 0 : i >= n ? 65535u : (uint32_t)i * 65535u / n);
    }
    if (u->zoom < 16u) u->zoom = 16u;
    if (u->zoom > 256u) u->zoom = 256u;
    uint32_t span = (65535u * 16u) / u->zoom;
    if (span < 4095u) span = 4095u;
    if (u->view > 65535u - span) u->view = (uint16_t)(65535u - span);
    if (u->scrub > 100u) u->scrub = 100u;
    u->scrub_hold = 0;
    u->rsv = 0;
}

enum { SMP_ONE = 0, SMP_SUS, SMP_LOOP, SMP_REV, SMP_PING, SMP_CHOPS, SMP_ONECHOP, SMP_LOOPCHOP, SMP_SCRUB, SMP_NMODE };
ENG_MEM_FITS("SAMPLE", sizeof(smp_part_t));

static inline uint32_t smp_trk_index(const track_t *t)
{
    uint32_t p = (uint32_t)(t - trk);
    return p < NPART ? p : 0u;
}
static inline smp_part_t *smp_part_of(const track_t *t)
{
    uint32_t p = (uint32_t)(t - trk);
    return p < NPART ? (smp_part_t *)ENG_MEM(p) : 0;
}
static inline uint32_t smp_mode_of(const int16_t *p)
{
    int32_t m = p[P_E1];
    if (m < 0) m = 0;
    if (m >= SMP_NMODE) m = SMP_NMODE - 1;
    return (uint32_t)m;
}
static inline int smp_is_chop(uint32_t mode) { return mode >= SMP_CHOPS && mode <= SMP_LOOPCHOP; }

/* ---- IMA ADPCM helpers, sliding PCM cache and arbitrary-position decoder state ---- */
static inline int32_t smp_ima_step(uint32_t code, int32_t *pred, int32_t *idx)
{
    int32_t step = IMA_STEP[(uint32_t)*idx <= 88u ? (uint32_t)*idx : 88u], vd = step >> 3;
    if (code & 4u) vd += step;
    if (code & 2u) vd += step >> 1;
    if (code & 1u) vd += step >> 2;
    *pred = clamp(*pred + ((code & 8u) ? -vd : vd), -32768, 32767);
    *idx = clamp(*idx + IMA_IDX[code & 7u], 0, 88);
    return *pred;
}
static inline int32_t smp_decode_at(const smp_zone_t *z, uint32_t pos, int32_t *pred, int32_t *idx)
{
    uint32_t b = SMP_DATA[z->off + (pos >> 1)];
    uint32_t code = (pos & 1u) ? (b >> 4) : (b & 15u);
    return smp_ima_step(code, pred, idx);
}
/* control flow: precompute the 128 decoder checkpoints of user slot k's first zone once */
static void smp_user_grid_build(uint32_t k)
{
    if (k >= SMP_USER_SLOTS) return;
    for (uint32_t j = 0; j < 128u; j++) usr_grid[k][j] = 0;
    usr_grid_ok[k] = 0;
    if (!usr_nz[k]) return;
    const smp_zone_t *z = &usr_zone[k][0];
    if (!z->n) return;
    uint32_t pos = 0;
    int32_t pred = 0, idx = 0;
    for (uint32_t j = 0; j < 128u; j++) {
        uint32_t target = (uint32_t)(((uint64_t)j * z->n) >> 7);
        while (pos < target && pos < z->n) {
            smp_decode_at(z, pos, &pred, &idx);
            pos++;
        }
        usr_grid[k][j] = (uint32_t)(uint16_t)pred | ((uint32_t)idx << 16);
    }
    usr_grid_ok[k] = 1;
}
static void smp_ensure_grid(smp_part_t *sp, const smp_zone_t *z, uint32_t zi)
{
    if (!sp) return;
    if (sp->grid_zone == zi + 1u) return;
    sp->grid_zone = zi + 1u;
    if (!z || !z->n) return;
    if (zi >= 0x8000u && (zi & 31u) == 0u) {
        uint32_t us = (zi >> 5) & SMP_USER_MASK;
        if (us < SMP_USER_SLOTS && usr_grid_ok[us] && z == &usr_zone[us][0] && usr_zone[us][0].n == z->n) {
            memcpy(sp->grid, usr_grid[us], sizeof sp->grid);
            return;
        }
    }
    uint32_t pos = 0, k;
    int32_t pred = 0, idx = 0;
    for (k = 0; k < SMP_GRID; k++) {
        uint32_t target = (uint32_t)(((uint64_t)k * z->n) >> 7);
        while (pos < target && pos < z->n) {
            smp_decode_at(z, pos, &pred, &idx);
            pos++;
        }
        sp->grid[k] = (uint32_t)(uint16_t)pred | ((uint32_t)idx << 16);
    }
}
/* decoder state ready to read sample pos (decodes grid checkpoint .. pos) */
static void smp_seek_state(smp_part_t *sp, const smp_zone_t *z, uint32_t zi, uint32_t pos, int32_t *pred, int32_t *idx)
{
    *pred = 0; *idx = 0;
    if (!z || !z->n) return;
    if (pos >= z->n) pos = z->n - 1u;
    if (!sp) {
        for (uint32_t p = 0; p < pos; p++) smp_decode_at(z, p, pred, idx);
        return;
    }
    smp_ensure_grid(sp, z, zi);
    uint32_t k = (uint32_t)(((uint64_t)pos << 7) / z->n);
    if (k >= SMP_GRID) k = SMP_GRID - 1u;
    uint32_t p = (uint32_t)(((uint64_t)k * z->n) >> 7);
    int32_t pr = (int16_t)(sp->grid[k] & 0xFFFFu);
    int32_t ix = (int32_t)((sp->grid[k] >> 16) & 127u);
    while (p < pos && p < z->n) { smp_decode_at(z, p, &pr, &ix); p++; }
    *pred = pr; *idx = ix;
}
static void smp_cache_fill(smp_part_t *sp, const smp_zone_t *z, uint32_t zi, uint32_t start)
{
    if (!sp || !z || !z->n) { if (sp) sp->scache_count = 0; return; }
    if (start >= z->n) start = z->n - 1u;
    smp_ensure_grid(sp, z, zi);
    uint32_t k = (uint32_t)(((uint64_t)start << 7) / z->n);
    if (k >= SMP_GRID) k = SMP_GRID - 1u;
    uint32_t pos = (uint32_t)(((uint64_t)k * z->n) >> 7);
    int32_t pred = (int16_t)(sp->grid[k] & 0xFFFFu);
    int32_t idx = (int32_t)((sp->grid[k] >> 16) & 127u);
    while (pos < start && pos < z->n) { smp_decode_at(z, pos, &pred, &idx); pos++; }
    uint32_t count = 0;
    while (count < SMP_SCACHE && pos < z->n) {
        sp->scache[count++] = (int16_t)smp_decode_at(z, pos, &pred, &idx);
        pos++;
    }
    sp->scache_start = start;
    sp->scache_count = count;
}
static inline int32_t smp_pcm_at(smp_part_t *sp, const smp_zone_t *z, uint32_t zi, int32_t pos)
{
    if (!sp || !z || !z->n) return 0;
    if (pos < 0) pos = 0;
    if ((uint32_t)pos >= z->n) pos = (int32_t)z->n - 1;
    if (!(sp->scache_count && (uint32_t)pos >= sp->scache_start &&
          (uint32_t)pos < sp->scache_start + sp->scache_count)) {
        uint32_t start = (uint32_t)pos > 128u ? (uint32_t)pos - 128u : 0u;
        smp_cache_fill(sp, z, zi, start);
    }
    if ((uint32_t)pos >= sp->scache_start && (uint32_t)pos < sp->scache_start + sp->scache_count)
        return sp->scache[(uint32_t)pos - sp->scache_start];
    return 0;
}
static inline int32_t smp_cubic_q15(int32_t y0, int32_t y1, int32_t y2, int32_t y3, int32_t mu_q15)
{
    int32_t a0 = ((3 * (y1 - y2) - y0 + y3) >> 1);
    int32_t a1 = y0 + 2 * y2 - ((5 * y1 + y3) >> 1);
    int32_t a2 = (y2 - y0) >> 1;
    int32_t t = (int32_t)(((int64_t)a0 * mu_q15) >> 15) + a1;
    t = (int32_t)(((int64_t)t * mu_q15) >> 15) + a2;
    return (int32_t)(((int64_t)t * mu_q15) >> 15) + y1;
}

static void smp_fill_rbuf(smp_part_t *sp, const smp_zone_t *z, uint32_t vi, uint32_t ws, uint32_t n)
{
    if (!z || !z->n || vi >= NVOICE) return;
    uint32_t k = (uint32_t)(((uint64_t)ws << 7) / z->n);
    if (k >= SMP_GRID) k = SMP_GRID - 1u;
    uint32_t pos = (uint32_t)(((uint64_t)k * z->n) >> 7);
    int32_t pred = (int16_t)(sp->grid[k] & 0xFFFFu);
    int32_t idx = (int32_t)((sp->grid[k] >> 16) & 127u);

    while (pos < ws && pos < z->n) {
        smp_decode_at(z, pos, &pred, &idx);
        pos++;
    }

    for (uint32_t i = 0; i < n && pos < z->n; i++) {
        int32_t v = smp_decode_at(z, pos, &pred, &idx);
        sp->rbuf[vi][i] = (int16_t)v;
        pos++;
    }
    sp->r_ws[vi] = ws;
}

static inline int32_t sample_rev_next(const smp_zone_t *z, voice_t *v, smp_part_t *sp, uint32_t vi, uint32_t start_pos)
{
    uint32_t q = v->ph[0];
    if (q <= start_pos) return 0;
    q--;
    if (!sp) {
        v->ph[0] = q;
        return 0;
    }
    uint32_t ws = sp->r_ws[vi];
    if (ws == 0xFFFFFFFFu || q < ws || q >= ws + SMP_RB) {
        ws = (q + 1u >= start_pos + SMP_RB) ? (q + 1u - SMP_RB) : start_pos;
        smp_fill_rbuf(sp, z, vi, ws, SMP_RB);
    }
    v->ph[0] = q;
    return sp->rbuf[vi][q - ws];
}

static const char *const N_SMP_MODE[] = {"ONE", "SUS", "LOOP", "REV", "PING", "CHOPS", "1CHOP", "LCHOP", "SCRUB"};
static const char *const N_SMP_SYNC[] = {
    "--", "1 STEP", "2 STEPS", "1 BEAT", "2 BEATS", "1 BAR", "2 BARS", "4 BARS"
};
static const uint8_t SMP_SYNC_STEPS[8] = {
    0, 1, 2, 4, 8, 16, 32, 64
};

/* ---- zone selection and normalized trim/slice ranges ---- */
static uint32_t smp_zone_first(uint32_t si)
{
    if (si < SMP_NSETS) return SMP_SETS[si].z0;
    uint32_t k = (si - SMP_NSETS) % SMP_USER_SLOTS;
    return usr_nz[k] ? (0x8000u | (k << 5)) : 0xFFFFu;
}
static uint32_t smp_zone_for_note(uint32_t si, uint32_t note)
{
    if (si < SMP_NSETS) {
        const smp_set_t *set = &SMP_SETS[si];
        for (uint32_t i = 0; i < set->nz; i++)
            if (note >= SMP_ZONES[set->z0 + i].lo && note <= SMP_ZONES[set->z0 + i].hi)
                return set->z0 + i;
        return set->z0;
    }
    uint32_t k = (si - SMP_NSETS) % SMP_USER_SLOTS;
    for (uint32_t i = 0; i < usr_nz[k]; i++)
        if (note >= usr_zone[k][i].lo && note <= usr_zone[k][i].hi)
            return 0x8000u | (k << 5) | i;
    return usr_nz[k] ? (0x8000u | (k << 5)) : 0xFFFFu;
}
static void smp_trim_range(const track_t *t, const smp_zone_t *z, uint32_t *a, uint32_t *b)
{
    *a = *b = 0;
    if (!z || !z->n) return;
    uint32_t sp = (uint32_t)clamp((int32_t)t->p[P_E5], 0, 100);
    uint32_t ep = (uint32_t)clamp((int32_t)t->p[P_E6], 0, 100);
    if (ep <= sp) ep = 100u;
    uint32_t apos = (uint32_t)(((uint64_t)z->n * sp) / 100u);
    uint32_t bpos = (uint32_t)(((uint64_t)z->n * ep) / 100u);
    if (bpos > z->n) bpos = z->n;
    if (apos >= z->n) apos = z->n ? z->n - 1u : 0u;
    if (bpos <= apos) bpos = (apos + 1u <= z->n) ? apos + 1u : z->n;
    *a = apos; *b = bpos;
}
static void smp_slice_range(const track_t *t, const smp_zone_t *z, uint32_t sl, uint32_t *a, uint32_t *b)
{
    *a = *b = 0;
    if (!z || !z->n) return;
    uint32_t ti = smp_trk_index(t);
    smp_ui_t *u = &smp_ui[ti];
    uint32_t n = u->nsl;
    if (n < 1u || n > SMP_UI_SLICES) n = 8u;
    sl %= n;
    uint32_t c0 = sl ? u->cut[sl] : 0u;
    uint32_t c1 = (sl + 1u >= n) ? 65535u : u->cut[sl + 1u];
    if (sl && !c0) c0 = (uint32_t)sl * 65535u / n;
    if (sl + 1u < n && !c1) c1 = (uint32_t)(sl + 1u) * 65535u / n;
    if (c0 >= 65535u) c0 = 0;
    if (c1 > 65535u) c1 = 65535u;
    if (c1 <= c0) { c0 = (uint32_t)sl * 65535u / n; c1 = (uint32_t)(sl + 1u) * 65535u / n; }
    uint32_t sa = (uint32_t)(((uint64_t)z->n * c0) / 65535u);
    uint32_t sb = (uint32_t)(((uint64_t)z->n * c1) / 65535u);
    if (sb <= sa) sb = (sa + 1u <= z->n) ? sa + 1u : z->n;
    uint32_t ta, tb;
    smp_trim_range(t, z, &ta, &tb);
    uint32_t ra = sa < ta ? ta : sa;
    uint32_t rb = sb > tb ? tb : sb;
    if (rb > ra) { *a = ra; *b = rb; }
    else { *a = sa; *b = sb > z->n ? z->n : sb; }   /* slice lies outside trim: play the slice itself */
}
static uint32_t smp_play_step(const track_t *t, const smp_zone_t *z, int32_t p16)
{
    int32_t d16 = clamp(p16 + (int32_t)t->p[P_E2] * 16 - z->root16, -1536, 576);
    uint32_t r = pow2_q16(d16);
    uint32_t speed_pct = (uint32_t)clamp(t->p[P_E3] ? t->p[P_E3] : 100, 10, 400);
    uint32_t stepq = (uint32_t)((((uint64_t)(r >> 8) * (z->rate >> 8)) * speed_pct) / 100u);
    uint32_t strch_pct = (uint32_t)clamp(t->p[P_E4] ? t->p[P_E4] : 100, 25, 400);
    uint32_t adv = (stepq * 100u) / strch_pct;
    if (!adv) adv = 1u;
    return adv;
}

static void sample_tempo_sync(track_t *t, int sync_idx)
{
    if (sync_idx <= 0 || sync_idx > 7)
        return;
    uint32_t steps = SMP_SYNC_STEPS[sync_idx];
    uint32_t bpm = song.g[G_BPM] ? (uint32_t)song.g[G_BPM] : 120u;

    uint32_t si = (uint32_t)t->p[P_E0] % SMP_NALL;
    uint32_t zi = smp_zone_first(si);
    const smp_zone_t *z = smp_zone(zi);
    if (!z || !z->n)
        return;

    uint32_t start_pct = (uint32_t)clamp(t->p[P_E5], 0, 100);
    uint32_t end_pct = (uint32_t)clamp(t->p[P_E6], 0, 100);
    if (end_pct <= start_pct) end_pct = 100u;
    uint32_t start_pos = (z->n / 100u) * start_pct + ((z->n % 100u) * start_pct) / 100u;
    uint32_t end_pos = (z->n / 100u) * end_pct + ((z->n % 100u) * end_pct) / 100u;
    uint32_t n_samples = (end_pos > start_pos) ? (end_pos - start_pos) : z->n;
    if (!n_samples)
        return;

    int32_t d16 = clamp((int32_t)t->p[P_E2] * 16, -1536, 576);
    uint32_t r = pow2_q16(d16);
    uint32_t speed_pct = (uint32_t)clamp(t->p[P_E3] ? t->p[P_E3] : 100, 10, 400);
    uint32_t stepq = (uint32_t)((((uint64_t)(r >> 8) * (z->rate >> 8)) * speed_pct) / 100u);
    if (!stepq) stepq = 65536u;

    uint32_t s_target = (steps * 661500u) / bpm;
    uint32_t rate_q16 = (uint32_t)(((uint64_t)s_target * (uint64_t)stepq) >> 16);
    uint32_t strch = (uint32_t)((rate_q16 * 100u) / (n_samples ? n_samples : 1u));

    t->p[P_E4] = (int16_t)clamp((int32_t)strch, 25, 400);
}

static void sample_note_on(track_t *t, voice_t *v)
{
    uint32_t si = (uint32_t)t->p[P_E0] % SMP_NALL, i, zi = 0xFFFFu, width = 128u;
    uint32_t mode = smp_mode_of(t->p);
    int pad_slice = (v->note < 16u);                /* pads send 0..15: always trigger slices of the first zone */
    if (smp_is_chop(mode) || pad_slice) {
        zi = smp_zone_first(si);
    } else if (si < SMP_NSETS) {                    /* a built-in set: its zones split the keyboard */
        const smp_set_t *set = &SMP_SETS[si];
        for (i = 0; i < set->nz; i++)
            if (v->note >= SMP_ZONES[set->z0 + i].lo && v->note <= SMP_ZONES[set->z0 + i].hi) {
                zi = set->z0 + i;
                break;
            }
        if (zi == 0xFFFFu) zi = set->z0;
    } else {                                        /* user slot: silent if empty; the narrowest zone plays */
        uint32_t k = si - SMP_NSETS;
        for (i = 0; i < usr_nz[k]; i++) {
            const smp_zone_t *z = &usr_zone[k][i];
            if (v->note >= z->lo && v->note <= z->hi && z->hi - z->lo <= width) {
                zi = 0x8000u | k << 5 | i;
                width = z->hi - z->lo;
            }
        }
        if (zi == 0xFFFFu) zi = 0;
    }
    v->s[4] = (int32_t)(zi == 0xFFFFu ? 0 : zi);
    const smp_zone_t *z = smp_zone((uint32_t)v->s[4]);
    smp_part_t *sp = smp_part_of(t);
    uint32_t vi = (uint32_t)(v - t->v);
    v->ph[0] = 0; v->ph[1] = 0; v->ph[2] = 0;
    v->s[0] = 0; v->s[1] = 0; v->s[2] = 0; v->s[3] = 0;
    v->s[5] = 0; v->s[6] = (int32_t)(zi == 0xFFFFu); v->s[7] = 0;
    if (smp_set_missing(si)) {
        v->s[6] = 2;                                /* no sample data: sine fallback */
        return;
    }
    if (!z || !z->n) { v->s[6] = 2; return; }

    if (mode == SMP_SCRUB) {
        if (v == &t->v[0] && sp) sp->sauto_gate = 0;
        v->ph[0] = 0;
        return;
    }
    uint32_t start_pos, end_pos;
    if (smp_is_chop(mode) || pad_slice) {
        uint32_t ns = smp_ui[smp_trk_index(t)].nsl;
        if (ns < 1u || ns > SMP_UI_SLICES) ns = 8u;
        uint32_t sl = pad_slice ? ((uint32_t)v->note % ns)
                    : (v->note >= 60u) ? ((uint32_t)v->note - 60u) % ns : 0u;
        v->s[5] = (int32_t)sl | (pad_slice ? 0x100 : 0);
        smp_slice_range(t, z, sl, &start_pos, &end_pos);
    } else {
        smp_trim_range(t, z, &start_pos, &end_pos);
    }
    if (sp) {
        smp_ensure_grid(sp, z, (uint32_t)v->s[4]);
        if (mode == SMP_PING) sp->r_ws[vi] = 0xFFFFFFFFu;
    }
    if (mode == SMP_REV) {
        v->ph[0] = end_pos;
        v->ph[2] = 1;                               /* playing backwards */
        int32_t pr, ix;
        smp_seek_state(sp, z, (uint32_t)v->s[4], end_pos > 0u ? end_pos - 1u : 0u, &pr, &ix);
        v->s[0] = pr; v->s[1] = ix;
    } else {
        if (mode == SMP_PING) {
            v->ph[0] = start_pos;
            v->ph[2] = 2;                           /* ping-pong, currently forward */
        } else {
            v->ph[0] = start_pos;
            v->ph[2] = 0;
        }
        smp_seek_state(sp, z, (uint32_t)v->s[4], start_pos, &v->s[0], &v->s[1]);
    }
}

/* ---- unified SCRUB mode: block-rate heavy platter physics ---- */
static void sample_block(track_t *t)
{
    if (smp_mode_of(t->p) != SMP_SCRUB) return;
    uint32_t pi = (uint32_t)(t - trk);
    if (pi >= NPART) return;
    smp_part_t *sp = smp_part_of(t);
    if (!sp) return;
    uint32_t si = (uint32_t)t->p[P_E0] % SMP_NALL;
    if (smp_set_missing(si)) return;
    uint32_t zi = smp_zone_for_note(si, 60u);
    const smp_zone_t *z = smp_zone(zi);
    if (!z || !z->n) return;
    smp_ui_t *u = &smp_ui[pi];
    uint32_t ta, tb;
    smp_trim_range(t, z, &ta, &tb);
    if (!sp->sinit || sp->ssrc != (uint8_t)si) {
        sp->sinit = 1; sp->ssrc = (uint8_t)si;
        sp->spos = sp->starget = sp->ssmoothed = (int64_t)ta << 16;
        sp->svel = 0; sp->sprev_step = 0; sp->stouch = 0; sp->slp = 0;
        sp->slast_ui = (int16_t)u->scrub; sp->sauto_gate = 0; sp->scache_count = 0;
    }
    smp_ensure_grid(sp, z, zi);
    if (u->scrub_hold > 0u) u->scrub_hold--;
    uint32_t spct = (uint32_t)clamp((int32_t)u->scrub, 0, 100);
    int64_t target = ((int64_t)ta << 16) + ((int64_t)(tb - ta) * (int64_t)spct << 16) / 100;
    if ((int16_t)spct != sp->slast_ui || u->scrub_hold > 0u) {
        if (sp->stouch == 0u) sp->ssmoothed = sp->spos;
        sp->slast_ui = (int16_t)spct;
        sp->starget = target;
        sp->stouch = 1100u;
    }
    if (sp->stouch > 0u) sp->stouch--;

    int32_t motor = 0;
    if (sp->stouch == 0u) {
        if (song.playing || (t->v[0].active && t->v[0].gate && !sp->sauto_gate))
            motor = (int32_t)smp_play_step(t, z, 60 * 16);
    }
    if (sp->stouch > 0u) {
        /* heavy mass-spring-damper: smooth target slew, proportional velocity servo, platter momentum */
        const int32_t slew_alpha = 760;
        int64_t pd = sp->starget - sp->ssmoothed;
        int64_t ps = (pd * slew_alpha) / 32768;
        if (ps == 0 && pd != 0) ps = pd > 0 ? 1 : -1;
        sp->ssmoothed += ps;
        int64_t err = sp->ssmoothed - sp->spos;
        int32_t k_vel = 36;
        int64_t tv64 = (err * k_vel) / 32768;
        if (tv64 > 393216) tv64 = 393216;
        if (tv64 < -393216) tv64 = -393216;
        int32_t target_vel = (int32_t)tv64;
        int32_t vd = target_vel - sp->svel;
        int32_t vs = (int32_t)(((int64_t)vd * 860) / 32768);
        if (vs == 0 && vd != 0) vs = vd > 0 ? 1 : -1;
        sp->svel += vs;
        int64_t abserr = err < 0 ? -err : err;
        int64_t rem = sp->starget - sp->spos;
        if (rem < 0) rem = -rem;
        if (abserr < 16384 && rem < 65536 && sp->svel > -256 && sp->svel < 256) {
            sp->spos = sp->starget;
            sp->ssmoothed = sp->starget;
            sp->svel = 0;
        }
    } else if (motor != 0) {
        sp->svel += (int32_t)(((int64_t)(motor - sp->svel) * 420) >> 15);
    } else {
        sp->svel = (int32_t)(((int64_t)sp->svel * 31900) >> 15);
        int32_t coul = 48;
        if (sp->svel > 0) sp->svel = sp->svel > coul ? sp->svel - coul : 0;
        else if (sp->svel < 0) sp->svel = sp->svel < -coul ? sp->svel + coul : 0;
        if (sp->svel > -64 && sp->svel < 64) sp->svel = 0;
    }
    if (sp->svel > 524288) sp->svel = 524288;
    if (sp->svel < -524288) sp->svel = -524288;

    if (!t->v[0].active && (sp->stouch > 0u || song.playing)) {
        voice_t *v = &t->v[0];
        v->active = 1; v->gate = 1; v->stage = 2; v->note = 60; v->vel = 127;
        v->env = 1 << 24; v->env_out = 32767;
        v->pitch16 = 60 * 16; v->pitch_cur = 60 * 16;
        v->ph[0] = 0; v->ph[1] = 0; v->ph[2] = 0;
        v->s[4] = (int32_t)zi; v->s[5] = 0; v->s[6] = 0; v->s[7] = 0;
        sp->sauto_gate = 1;
    }
    if (t->v[0].active && t->v[0].gate && sp->sauto_gate && !song.playing && sp->stouch == 0u && motor == 0) {
        t->v[0].gate = 0; t->v[0].stage = 3; t->v[0].fstage = 3; sp->sauto_gate = 0;
    }
}

static void sample_render_scrub(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int32_t lp = 4000 + ((clamp((127 << 8) + m->cutoff, 0, 127 << 8) * 28767) >> 15);
    if (v != &t->v[0]) return;
    smp_part_t *sp = smp_part_of(t);
    uint32_t si = (uint32_t)p[P_E0] % SMP_NALL;
    uint32_t zi = smp_zone_for_note(si, 60u);
    const smp_zone_t *z = smp_zone(zi);
    if (v->s[6] == 2 || smp_set_missing(si) || !sp || !z || !z->n) {
        smp_sine(out, n, m, p[P_E2] * 16, lp, &v->ph[0], &v->s[7]);
        return;
    }
    uint32_t ta, tb;
    smp_trim_range(t, z, &ta, &tb);
    if (!sp->sinit) {
        sp->sinit = 1; sp->ssrc = (uint8_t)si;
        sp->spos = sp->starget = sp->ssmoothed = (int64_t)ta << 16;
        sp->svel = sp->sprev_step = 0; sp->slast_ui = (int16_t)smp_ui[smp_trk_index(t)].scrub;
    }
    int64_t lo = (int64_t)ta << 16, hi = (int64_t)tb << 16;   /* Q16 source sample bounds */
    int32_t target_step = sp->svel;
    int32_t cur_step = sp->sprev_step;
    int32_t step_inc = (target_step - cur_step) / (int32_t)(n ? n : 1u);
    int32_t spd = target_step < 0 ? -target_step : target_step;
    int32_t speed_scale_q15 = 0;
    if (spd >= 1024) speed_scale_q15 = 32768;
    else if (spd >= 32) speed_scale_q15 = (spd * 32768) / 1024;
    int32_t user_cutoff = 6000 + ((clamp(28000 + m->cutoff, 0, 127 << 8) * 26767) >> 15);
    int32_t sf = spd >> 1; if (sf > 32768) sf = 32768;
    int32_t lp_scale = 11000 + ((21768 * sf) >> 15);
    int32_t lp_eff = clamp((user_cutoff * lp_scale) >> 15, 4500, 30000);
    for (uint32_t i = 0; i < n; i++) {
        cur_step += step_inc;
        sp->spos += cur_step;
        if (sp->spos <= lo) { sp->spos = lo; sp->svel = 0; }
        else if (sp->spos >= hi) { sp->spos = hi; sp->svel = 0; }
        if (speed_scale_q15 <= 16) {
            sp->slp = (int32_t)(((int64_t)sp->slp * 31000) >> 15);
            continue;
        }
        int32_t p1 = (int32_t)(sp->spos >> 16);
        int32_t frac_q15 = (int32_t)((sp->spos >> 1) & 0x7FFF);
        int32_t y0 = smp_pcm_at(sp, z, zi, p1 - 1);
        int32_t y1 = smp_pcm_at(sp, z, zi, p1);
        int32_t y2 = smp_pcm_at(sp, z, zi, p1 + 1);
        int32_t y3 = smp_pcm_at(sp, z, zi, p1 + 2);
        int32_t s_val = clamp(smp_cubic_q15(y0, y1, y2, y3, frac_q15), -32768, 32767);
        if (speed_scale_q15 < 32768) s_val = (s_val * speed_scale_q15) >> 15;
        sp->slp += mulq15(s_val - sp->slp, lp_eff);
        out[i] += voice_amp(sp->slp, m, i) << 1;
    }
    sp->sprev_step = target_step;
}

static void sample_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t mode = smp_mode_of(p);
    if (mode == SMP_SCRUB) {
        sample_render_scrub(t, v, out, n, m);
        return;
    }
    const smp_zone_t *z = smp_zone((uint32_t)v->s[4]);
    int32_t lp = 4000 + ((clamp((127 << 8) + m->cutoff, 0, 127 << 8) * 28767) >> 15);
    if (v->s[6] == 2) {                               /* no sample data: the sine at the note's pitch + PTCH */
        smp_sine(out, n, m, p[P_E2] * 16, lp, &v->ph[0], &v->s[7]);
        return;
    }
    if (v->s[6] || !z || !z->n) {
        v->active = 0;
        return;
    }
    uint32_t i, frac = v->ph[1];
    uint32_t stepq_adv = smp_play_step(t, z, m->pitch16);
    uint32_t start_pos, end_pos;
    if (smp_is_chop(mode) || (v->s[5] & 0x100))
        smp_slice_range(t, z, (uint32_t)(v->s[5] >= 0 ? (v->s[5] & 0x0FF) : 0), &start_pos, &end_pos);
    else smp_trim_range(t, z, &start_pos, &end_pos);
    uint32_t loop_start = start_pos, loop_end = end_pos;
    if (mode == SMP_LOOP && z->looped && z->ls < z->le && z->ls >= start_pos && z->le <= end_pos) {
        loop_start = z->ls; loop_end = z->le;
    }
    int loopy = (mode == SMP_SUS || mode == SMP_LOOP || mode == SMP_CHOPS || mode == SMP_LOOPCHOP);

    smp_part_t *sp = smp_part_of(t);
    uint32_t vi = (uint32_t)(v - t->v);
    uint32_t is_rev = v->ph[2] & 1u;
    uint32_t is_ping = (mode == SMP_PING);

    if (v->ph[1] == 0 && v->s[3] == 0) {
        if (is_rev) {
            v->s[3] = sample_rev_next(z, v, sp, vi, start_pos);
        } else {
            v->s[3] = sample_next(z, v, 0);         /* prime the interpolator */
        }
    }
    for (i = 0; i < n; i++) {
        int32_t s;
        frac += stepq_adv;
        while (frac >= 65536u) {
            frac -= 65536u;
            v->s[2] = v->s[3];
            if (is_rev) {
                if (v->ph[0] <= start_pos) {
                    if (is_ping) {
                        /* Ping-pong: bounce off start_pos, switch to forward */
                        is_rev = 0;
                        v->ph[2] &= ~1u;
                        v->ph[0] = start_pos;
                        smp_seek_state(sp, z, (uint32_t)v->s[4], start_pos, &v->s[0], &v->s[1]);
                        v->s[3] = sample_next(z, v, 0);
                    } else {
                        v->s[6] = 1;
                        v->s[3] = 0;
                        if (frac >= 65536u) {
                            v->s[2] = 0;
                            frac &= 65535u;
                        }
                        break;
                    }
                } else {
                    v->s[3] = sample_rev_next(z, v, sp, vi, start_pos);
                }
            } else {
                if (v->ph[0] >= loop_end || v->ph[0] >= z->n) {   /* reached end of slice/trim/sample */
                    if (is_ping) {
                        /* Ping-pong: bounce off end_pos, switch to reverse */
                        is_rev = 1;
                        v->ph[2] |= 1u;
                        v->ph[0] = end_pos;
                        if (sp) sp->r_ws[vi] = 0xFFFFFFFFu;
                        v->s[3] = sample_rev_next(z, v, sp, vi, start_pos);
                    } else if (loopy && v->gate) {                  /* loop while held */
                        v->ph[0] = loop_start;
                        if (mode == SMP_LOOP && loop_start == z->ls && z->looped) {
                            v->s[0] = z->pred; v->s[1] = z->idx;
                        } else {
                            smp_seek_state(sp, z, (uint32_t)v->s[4], loop_start, &v->s[0], &v->s[1]);
                        }
                        v->s[3] = sample_next(z, v, 0);
                    } else {
                        v->s[6] = 1;
                        v->s[3] = 0;
                        if (frac >= 65536u) {            /* past the last sample-to-zero interval */
                            v->s[2] = 0;
                            frac &= 65535u;
                        }
                        break;
                    }
                } else {
                    v->s[3] = sample_next(z, v, 0);
                }
            }
        }
        s = v->s[2] + (((v->s[3] - v->s[2]) * (int32_t)(frac >> 1)) >> 15);
        v->s[7] += mulq15(s - v->s[7], lp);           /* gentle tone control (CUT) */
        out[i] += voice_amp(v->s[7], m, i) << 1;
        if (v->s[6])
            break;
    }
    v->ph[1] = frac;
}

static int32_t sample_amp(track_t *t, voice_t *v, int32_t adsr)
{
    uint32_t mode = smp_mode_of(t->p);
    if ((mode == SMP_ONE || mode == SMP_REV || mode == SMP_ONECHOP) && v->stage == 3u && v->s[6] == 0) {
        v->stage = 2; /* one-shot modes: note-off does not cut off the sample; plays to end */
    }
    return adsr;
}

static const preset_t SAMPLE_PRESETS[] = {
    {"PIANO", {0, 1, 0, 100, 100, 0, 100, 0}, {0, 127, 127, 70}, 0, 0, FX(0, 0, 0, 0)},
    {"EP",    {1, 1, 0, 100, 100, 0, 100, 0}, {0, 127, 127, 70}, 0, 0, FX(0, 10, 0, 15)},
    {"FLUTE", {2, 2, 0, 100, 100, 0, 100, 0}, {12, 80, 120, 60}, 0, 0, FX(0, 0, 0, 0)},
    {"SAX",   {3, 2, 0, 100, 100, 0, 100, 0}, {12, 80, 120, 60}, 0, 0, FX(0, 0, 0, 0)},
};

static const engine_t ENG_SAMPLE = {
    .name = "SAMPLE",
    .page_title = {"PLAY", "TRIM"},
    .edit = {
        {"SET", F_ENUM, 0, SMP_NALL - 1, 0, SMP_ALL_NAMES, 0},
        {"MODE", F_ENUM, 0, SMP_NMODE - 1, 1, N_SMP_MODE, 0},
        {"PTCH", F_SEMI, -24, 24, 0, 0, 0},
        {"SPEED", F_PCT, 10, 400, 100, 0, 0},
        {"STRCH", F_PCT, 25, 400, 100, 0, 0},
        {"START", F_PCT, 0, 100, 0, 0, 0},
        {"END", F_PCT, 0, 100, 100, 0, 0},
        {"SYNC", F_ENUM, 0, 7, 0, N_SMP_SYNC, 0},
    },
    .presets = SAMPLE_PRESETS,
    .npresets = NELEM(SAMPLE_PRESETS),
    .note_on = sample_note_on,
    .render = sample_render,
    .amp = sample_amp,
    .block = sample_block,
    .knob = {P_E2, P_E3, P_E5, P_E6},
    .sampled = 1,
    .mem = sizeof(smp_part_t),
};

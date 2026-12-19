/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Effects: per-track DIST and INSERT (1.5), then sends into three
 * shared buses (chorus, tempo delay, reverb). Mono buses, stereo dry mix. */
#define DLY_LEN 65536u           /* 1.49 s: 1/4 fits from 41 BPM, 1/4D from 61, 1/2 from 81 */
#define CHO_LEN 2048u
static int16_t dly_buf[DLY_LEN] __attribute__((section(".pool")));
static int16_t cho_buf[CHO_LEN] __attribute__((section(".pool")));
static const uint16_t REV_COMB[4] = {1116, 1188, 1277, 1356};
static const uint16_t REV_AP[2] = {556, 441};
static int16_t rev_comb[1116 + 1188 + 1277 + 1356] __attribute__((section(".pool")));
static union {                          /* ROOM's allpasses; SPRING's allpass chain (int32: no clamps) */
    int16_t ap[556 + 441];
    int32_t sp[(556 + 441) / 2];
} rev_u __attribute__((section(".pool")));
#define rev_ap (rev_u.ap)
static struct {
    uint32_t dly_w, cho_w, cho_ph;
    int32_t dly_lp;
    uint32_t dly_wow_ph, dly_flutter_ph; /* Loom Tape Echo wow & flutter LFOs */
    int32_t dly_cur;                     /* Tape Echo smoothed delay length */
    int32_t cho_lp;                      /* Chorus Tone filter */
    int32_t rev_tone_lp;                 /* Reverb Tone filter */
    uint32_t dly_ping_ph;                /* Tape Echo ping-pong cross phase */
    int32_t dly_side[CTL];               /* Tape Echo ping-pong stereo difference */
    uint16_t comb_i[4], ap_i[2];
    int32_t comb_lp[4];
    uint8_t rtype;                       /* the reverb model running (G_RTYPE: 0 ROOM, 1 SPRING, 2 HALL) */
    uint16_t sp_w;                       /* SPRING: the loop's write index (SP_MASK) */
    int32_t sp_lp, sp_hp, sp_he, sp_size;   /* .. its loop low-pass, low cut (and its remainder), the loop
                                             * length (Q8, glides) */
    uint32_t sp_ph;                      /* .. the output tap's wobble */
} fx;

/* SPRING (G_RTYPE 1): one spring of a spring tank, mono like the other buses, in the ROOM's own buffers (no
 * RAM of its own): the input and the loop's return -> a low cut (~110 Hz: a spring carries little bass) ->
 * SP_N stretched first-order allpasses, (a + z^-4) / (1 + a z^-4) (after Valimaki, Parker and Abel: below
 * fs / 8 = 5.5 kHz the group delay rises with frequency, the chirp; each pass round the loop adds more of
 * it: the "boing", the drips) -> the loop's delay line (rev_comb, SP_LEN) -> back through a one-pole
 * low-pass (DAMP) and the decay gain (SIZE). The output: the spring's far end, half way along the loop
 * (the first sound 15 .. 30 ms after the send: the tank's own pre-delay; a slow wobble of a sample or two
 * on it), plus a second, quieter pickup at three quarters (a shorter spring beside it: denser). SIZE sets
 * the loop's length (30 .. 60 ms) and its decay; DAMP the loop's low-pass. The allpasses' states: 4
 * samples each (int32), in rev_ap's memory. Changing the model fades the old one's block out and clears both buffers. */
#define SP_LEN 4096u                     /* the loop's line in rev_comb (4937 samples) */
#define SP_MASK (SP_LEN - 1u)
#define SP_N 10u                         /* allpass stages */
#define SP_A 2867                        /* their coefficient, Q12 (0.7: Q12 keeps (x - o) * a in 32 bits up to
                                          * |x - o| < 749000, far past any peak the chain reaches) */
_Static_assert(sizeof rev_comb / 2u >= SP_LEN && sizeof rev_u.sp / 4u >= 4u * (SP_N + 1u), "SPRING in ROOM's buffers");

/* HALL (G_RTYPE 2, 1.2): a smooth, dense, stereo reverb, again in ROOM's buffers (its few states and one block
 * of work in the pool, no .bss). ROOM's 4 combs each ring on their own (the metallic tone); here every echo
 * goes round 8 lines that all feed each other, and they run at half the rate (22.05 kHz: the same memory holds
 * twice the time, so twice the resonances, at half the work; the tail stops near 10 kHz, as a hall's air
 * does). The send (every other sample of it, low-passed 1 2 1; ROOM's level) -> a low cut (~110 Hz: no boom
 * in a long tail) -> 2 allpass diffusers (rev_ap: a drum's click smeared into a burst) -> into the 8 lines
 * (rev_comb, mutually prime lengths, 21 .. 34 ms). Lines 1, 2, 4, 7 are read through slow sines (+-HL_MOD
 * samples, between samples; 0.37 or 0.74 Hz, each in its own phase): the resonances drift instead of ringing.
 * Lines 0, 3, 5, 6, read at their ends, go through a one-pole low-pass (DAMP: the mixing takes every echo
 * through them); every
 * line through its gain (from its length: all decay alike; RT60 below the damping 0.5 s at SIZE 0, 4 s at
 * 90, 9 s at 127; ~2.4 s heard at 90 with DAMP 60); then the 8 x 8 mixing: a conference matrix (Paley,
 * order 8: every line feeds the 7 others, +-1 each, none itself: no flutter at a line's own length), with
 * the send added. Stereo: left lines 0 3 4 -7, right 1 2 5 6 (sums spread over the matrix's rows); the wet
 * bus (mono) gets left + right, rev_side left - right, which mix_block adds to the left and takes from the
 * right (rev_side_mix). Back to 44.1 kHz between samples. Rounding: a loud line's gain rounds to the nearest
 * (the tail decays as it should), a quiet one's towards zero (it ends in exact silence: no limit cycle), and
 * the low-passes keep their steps' remainders (no offset). */
#define HL_NL 8u                         /* lines */
#define HL_NAP 2u                        /* diffusers */
#define HL_NC (CTL / 2u)                 /* a block at half the rate */
#define HL_MOD 8                         /* the taps' swing, samples (read 2 .. 18 samples short of the end) */
#define HL_LPM 0x69u                     /* the lines with a low-pass */
#define HL_KD(d) (32767 - (d) * 180)     /* its coefficient (Q15) for DAMP d: none at 0 .. ~1 kHz at 127 */
#define HL_LOUD 32                       /* a line this loud (two samples' sum) rounds its gain to the nearest */
#define HL_OUT 4                         /* the outputs' gain: the level of ROOM's tail */
static const uint16_t HL_LEN[HL_NL] = {467, 509, 547, 593, 631, 673, 709, 743};   /* (+1 each: the mirror) */
static const uint16_t HL_AP[HL_NAP] = {131, 307};
static const int16_t HL_APG[HL_NAP] = {11469, 10240};               /* Q14: 0.7, 0.625 */
_Static_assert(467 + 509 + 547 + 593 + 631 + 673 + 709 + 743 + HL_NL <= sizeof rev_comb / 2u &&
               131 + 307 <= sizeof rev_u.ap / 2u, "HALL in ROOM's buffers");
_Static_assert(CTL % 2u == 0u && HL_NC + 2u * HL_MOD + 2u < 467u && HL_NC <= 131u, "HALL: one wrap a block at most");
static struct {                          /* HALL's state (in the pool: no .bss) */
    uint16_t i[HL_NL], d[HL_NAP];        /* the lines' write indices, the diffusers' */
    int32_t lp[HL_NL], le[HL_NL];        /* the low-passes and their steps' remainders */
    int32_t x, m, s, hp, he;             /* the send's last sample, its low cut and that step's remainder; the
                                          * last mid and side out (half rate) */
    int16_t g[HL_NL], sz;                /* the lines' gains / sqrt(7) (Q14), for SIZE sz - 1 (0: none yet) */
    uint32_t ph;                         /* the taps' drift */
    uint8_t side;                        /* sd holds this block's stereo difference (HALL running) */
    int32_t sd[CTL];                     /* the block's left minus right (mix_block: rev_side_mix) */
    int32_t bx[HL_NC], l[HL_NC], r[HL_NC];   /* the block at half the rate: the diffused send, left, right */
    int16_t y[HL_NL][HL_NC];             /* the lines' ends, then what goes back into them */
} hl __attribute__((section(".pool")));
#define rev_side (hl.sd)

/* Sidechain Ducker: keyed to dedicated drum track (trk[4] / ENGI_DRUM).
 * DUCK (P_DUCK): per-track ducking depth 0..100% (gain reduction up to -inf).
 * Dedicated drum track is the trigger source and is NEVER ducked.
 * Master Send FX Ducking: ducks Reverb and Tape Delay send returns (song.sc[2]).
 * Trigger Source: KICK (0), K+SN (1), K+TM (2), ALL (3).
 * Attack time (song.sc[1]): 0..50 (0 = instant, ~0.5ms..25ms).
 * Release time (song.sc[0]): 10..100 (~20ms..600ms). */
static struct {
    int32_t env;        /* 0..32768: current ducking gain reduction envelope */
    int32_t prev_env;   /* envelope at start of current block (smooth linear interp) */
    int32_t target;     /* target peak level from hit trigger */
} sc_state;

void fx_sidechain_trigger(uint32_t lane, uint32_t vel)
{
    if (!vel)
        return;
    uint32_t src = (uint32_t)song.sc[3] & 3u;
    int match = 0;
    switch (src) {
    case 0: /* KICK */
        match = (lane == 0u);
        break;
    case 1: /* K+SN */
        match = (lane == 0u || lane == 1u);
        break;
    case 2: /* K+TM */
        match = (lane == 0u || lane == 5u || lane == 6u || lane == 7u);
        break;
    case 3: /* ALL */
        match = 1;
        break;
    }
    if (!match)
        return;

    int32_t peak = ((int32_t)vel * 32768) / 127;
    if (peak > 32768)
        peak = 32768;
    if (song.sc[1] == 0) {
        /* Instant attack */
        sc_state.env = peak;
        sc_state.target = 0;
    } else {
        sc_state.target = peak;
    }
}

int32_t fx_sidechain_env(void)
{
    return sc_state.env;
}

static void sidechain_tick(uint32_t n)
{
    (void)n;
    sc_state.prev_env = sc_state.env;

    int32_t atk = clamp(song.sc[1], 0, 50);
    int32_t rel = clamp(song.sc[0], 10, 100);

    /* Release coefficient: rel 10 (~20ms) .. 100 (~600ms) */
    int32_t k_rel = 32768 - (327680 / (rel * 6 + 10));

    if (sc_state.target > sc_state.env) {
        /* Attack phase */
        if (atk == 0) {
            sc_state.env = sc_state.target;
            sc_state.target = 0;
        } else {
            int32_t atk_step = 32768 / (atk * 2 + 1);
            sc_state.env += atk_step;
            if (sc_state.env >= sc_state.target) {
                sc_state.env = sc_state.target;
                sc_state.target = 0;
            }
        }
    } else {
        /* Release phase */
        sc_state.target = 0;
        sc_state.env = (sc_state.env * k_rel) >> 15;
        if (sc_state.env < 8)
            sc_state.env = 0;
    }
}

static void track_duck(track_t *t, int32_t *b, uint32_t n)
{
    /* Dedicated drum track (trk[4]) is the trigger, never ducked */
    if (t == &trk[4] || !t->p[P_DUCK] || (!sc_state.prev_env && !sc_state.env))
        return;
    int32_t d = t->p[P_DUCK];
    int32_t e_start = sc_state.prev_env;
    int32_t e_end = sc_state.env;
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t e = e_start + (((e_end - e_start) * (int32_t)i) >> 6);
        int32_t red = (d * e) >> 7;
        int32_t gain = 32768 - red;
        b[i] = (b[i] * gain) >> 15;
    }
}

static void track_duck_spread(track_t *t, int32_t *b, int32_t *d, uint32_t n)
{
    if (t == &trk[4] || !t->p[P_DUCK] || (!sc_state.prev_env && !sc_state.env))
        return;
    int32_t depth = t->p[P_DUCK];
    int32_t e_start = sc_state.prev_env;
    int32_t e_end = sc_state.env;
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t e = e_start + (((e_end - e_start) * (int32_t)i) >> 6);
        int32_t red = (depth * e) >> 7;
        int32_t gain = 32768 - red;
        b[i] = (b[i] * gain) >> 15;
        d[i] = (d[i] * gain) >> 15;
    }
}

/* master: peak limiter in front of the soft clipper. Fast attack (~0.1 ms),
 * ~150 ms release, threshold where tanh is still nearly linear, so chords
 * get quieter instead of crushed. */
#define LIM_T 18000
/* one master chain's state: dc blocker, the optional LOWCUT / BASS+, peak limiter and soft clipper.
 * master_tone serves the synth (and the USB input tap); usb_out_tone processes the host USB audio
 * pass-through (audio.c usb_audio_out_mix) so it gets the same speaker tone and headroom. */
typedef struct {
    int32_t lim_env;
    int32_t dc_l, dc_r, dce_l, dce_r;
    int32_t lc_l1, lc_l2, lc_r1, lc_r2, lce[4];
    int32_t sb_lp1, sb_lp2, sb_lp3, sb_lp4, sb_env, sb_h1, sb_h2, sb_hl;
} master_tone_t;
static master_tone_t master_tone = {LIM_T};
static master_tone_t usb_out_tone = {LIM_T};
/* MENU > USB LEVEL FIXED (for #42: record over USB with the speaker turned down): the mix goes to master_out at the
 * full MASTER level, USB audio takes that (audio.c uac_tap), and only then does MASTER scale what the DAC gets
 * (usb_fixed_dac). MASTER (0, the default): MASTER before master_out, as always (USB follows the knob) */
static volatile uint8_t fx_usb_fixed;
#define MASTER_FULL 4096                /* main.c: the MASTER knob's top, Q12 */
/* the MASTER pot (ADC 0..1023, smoothed in main.c) to its level, square law: 0 .. 4088 (Q12) */
static inline uint32_t master_of_pot(uint32_t k10) { return (k10 * k10) >> 8; }
static __attribute__((noinline)) void usb_fixed_dac(int32_t *out, uint32_t n)   /* audio ISR, after uac_tap */
{
    uint32_t i;
    int32_t m = (int32_t)song.master_q12;
    for (i = 0; i < 2u * n; i++)
        out[i] = (out[i] * m) >> 12;                /* (|out| <= 32767 after the soft clip: fits) */
}
static volatile uint8_t fx_lowcut;     /* settings: 1 LOWCUT 12 dB/oct ~110 Hz, 2 BASS+ (the small speaker):
                                        * 12 dB/oct ~220 Hz plus the harmonics of the bass (spk_bass) */

/* DC blocker (~2 Hz), always on: a leaky integrator of the input (Q6 state) subtracted from it.
 * The >> 12 step keeps its remainder (error feedback, 0..4095) and adds it to the next one, so no
 * part of the step is lost: the state follows the input exactly, down to 0 after the sound stops.
 * (A rounded step of (x - dc) / 4096 would stop moving at |x - dc| < 2048 and leave an offset of up
 * to +-31 at the output after silence.) */
static inline int32_t dc_block(int32_t x, int32_t *dc, int32_t *err)
{
    int32_t e = (x << 6) - *dc + *err, d = e >> 12;
    *err = e - (d << 12);
    *dc += d;
    return x - ((*dc + 32) >> 6);
}

static inline int32_t lowcut1(int32_t x, int32_t *lc, int32_t *err, uint32_t sh)   /* x minus its one-pole low-pass */
{
    int32_t e = x - *lc + *err, d = e >> sh;
    *err = e - (d << sh);
    *lc += d;
    return x - *lc;
}

/* BASS+: what the speaker cannot play, heard through its harmonics. The bass below ~150 Hz is clipped at its
 * own envelope (a level-following trapezoid: odd harmonics), then band-passed ~220 Hz..1 kHz and added.
 * The low-pass has 4 poles (#42: with 2, the trapezoid rebuilt the 300 .. 600 Hz of the mix itself, late,
 * and cancelled up to 6 dB of it; now under 0.5 dB) */
static inline int32_t spk_bass_tone(int32_t m, master_tone_t *s)
{
    int32_t a, t, u;
    s->sb_lp1 += ((m - s->sb_lp1) * 692) >> 15;
    s->sb_lp2 += ((s->sb_lp1 - s->sb_lp2) * 692) >> 15;
    s->sb_lp3 += ((s->sb_lp2 - s->sb_lp3) * 692) >> 15;
    s->sb_lp4 += ((s->sb_lp3 - s->sb_lp4) * 692) >> 15;
    a = s->sb_lp4 < 0 ? -s->sb_lp4 : s->sb_lp4;
    if (a > s->sb_env)
        s->sb_env += (a - s->sb_env) >> 2;
    else if (s->sb_env > 0)
        s->sb_env -= (s->sb_env >> 11) + 1;
    t = clamp(s->sb_lp4 * 8, -s->sb_env, s->sb_env);
    s->sb_h1 += (t - s->sb_h1) >> 5;
    u = t - s->sb_h1;
    s->sb_h2 += (u - s->sb_h2) >> 5;
    u -= s->sb_h2;
    s->sb_hl += (u - s->sb_hl) >> 3;
    return s->sb_hl + (s->sb_hl >> 1);      /* x1.5 (#180: x3 peaked at 1.5 .. 3.5 x a full-scale kick, the limiter */
}                                     /* pulled the mix down up to 16 dB on each hit and the buzz took over) */

static inline void master_out_tone(int32_t *l, int32_t *r, master_tone_t *s)
{
    int32_t al, ar, a;
    *l = dc_block(*l, &s->dc_l, &s->dce_l);
    *r = dc_block(*r, &s->dc_r, &s->dce_r);
    if (fx_lowcut) {                  /* two one-pole high-passes, error feedback as dc_block (the */
        uint32_t sh = fx_lowcut == 2u ? 5u : 6u;    /* rounded step stopped at |x - lc| < 32: an offset) */
        int32_t b = fx_lowcut == 2u ? spk_bass_tone((*l + *r) >> 1, s) : 0;
        *l = lowcut1(*l, &s->lc_l1, &s->lce[0], sh);
        *l = lowcut1(*l, &s->lc_l2, &s->lce[1], sh) + b;
        *r = lowcut1(*r, &s->lc_r1, &s->lce[2], sh);
        *r = lowcut1(*r, &s->lc_r2, &s->lce[3], sh) + b;
    }
    al = *l < 0 ? -*l : *l;
    ar = *r < 0 ? -*r : *r;
    a = al > ar ? al : ar;
    if (a > s->lim_env)
        s->lim_env += (a - s->lim_env) >> 2;
    else if (s->lim_env > LIM_T)
        s->lim_env -= ((s->lim_env - LIM_T) >> 12) + 1;
    if (s->lim_env > LIM_T) {
        int32_t g = (int32_t)(((uint32_t)LIM_T << 15) / (uint32_t)s->lim_env);   /* < 32768 */
        *l = ((*l >> 4) * g) >> 11;                      /* >> 4 first: |l| may be far above Q15 */
        *r = ((*r >> 4) * g) >> 11;
    }
    *l = softclip(*l);
    *r = softclip(*r);
}

static inline void master_out(int32_t *l, int32_t *r) { master_out_tone(l, r, &master_tone); }
static inline void master_out_usb(int32_t *l, int32_t *r) { master_out_tone(l, r, &usb_out_tone); }
static void master_out_usb_reset(void)
{
    memset(&usb_out_tone, 0, sizeof usb_out_tone);
    usb_out_tone.lim_env = LIM_T;
}

/* length of one division (N_DIV order) in samples at the song tempo */
static const uint8_t DIV_DEN[6] = {1, 2, 4, 8, 3, 6};    /* original IDs stay fixed; slow rates append */
static uint32_t midi_beat_samples;                    /* zero until an external clock has a measured tempo */
static uint32_t beat_samples(void)
{
    return song.g[G_CLOCK] && midi_beat_samples ? midi_beat_samples : (uint32_t)FS * 60u / (uint32_t)song.g[G_BPM];
}
static uint32_t div_samples(uint32_t div)
{
    uint32_t quarter = beat_samples();
    return div < 6u ? quarter / DIV_DEN[div] : div < 10u ? quarter << (div - 5u) : quarter / DIV_DEN[div % 6u];
}

#include "perform.c"                                 /* the FX hold layer's effects (the master) */
#include "click.c"                                   /* the metronome's click (after the master: audio.c) */

/* Loom Tape Echo continuous delay time: maps 0..102 smoothly from 1 ms to 1400 ms */
static uint32_t delay_samples(void)
{
    uint32_t v = (uint32_t)clamp(song.g[G_DTIME], 0, 102);
    uint32_t ms10 = TIME_MS_X10[v];
    uint32_t s = (ms10 * 441u) / 100u;
    return s < 32u ? 32u : s >= DLY_LEN - 2u ? DLY_LEN - 2u : s;
}

/* ROOM (G_RTYPE 0): 4 damped combs + 2 allpasses (Freeverb-like, mono), added to out */
static __attribute__((noinline)) void rev_room(const int32_t *rev_in, int32_t *out, uint32_t n)
{
    uint32_t i, k;
    int32_t size = 25000 + song.g[G_RSIZE] * 50, damp = 32767 - song.g[G_RDAMP] * 200;
    for (i = 0; i < n; i++) {
        int32_t a = 0;
        int16_t *c = rev_comb;
        int32_t in = mulq15(rev_in[i], 2580);           /* 1/8 at -4 dB: level as before the allpass fix */
        for (k = 0; k < 4u; k++) {
            int32_t o = c[fx.comb_i[k]];
            fx.comb_lp[k] = o + mulq15(fx.comb_lp[k] - o, 32767 - damp);
            c[fx.comb_i[k]] = (int16_t)clamp(in + mulq15(fx.comb_lp[k], size), -32768, 32767);
            if (++fx.comb_i[k] >= REV_COMB[k])
                fx.comb_i[k] = 0;
            a += o;
            c += REV_COMB[k];
        }
        c = rev_ap;
        for (k = 0; k < 2u; k++) {
            int32_t o = c[fx.ap_i[k]];
            int32_t v = a + (o >> 1);
            c[fx.ap_i[k]] = (int16_t)clamp(v, -32768, 32767);
            a = o - a;                                  /* Freeverb: out = buf - in (o - v is a notch comb) */
            if (++fx.ap_i[k] >= REV_AP[k])
                fx.ap_i[k] = 0;
            c += REV_AP[k];
        }
        out[i] += a;
    }
}

/* SPRING (see the top), added to out */
static __attribute__((noinline)) void rev_spring(const int32_t *rev_in, int32_t *out, uint32_t n)
{
    uint32_t i, k, s = (uint32_t)song.g[G_RSIZE];
    int32_t g = 19661 + (int32_t)s * 85;                /* the loop's gain: 0.6 .. 0.93 */
    int32_t kl = 26000 - song.g[G_RDAMP] * 160;         /* its low-pass: ~9 kHz .. ~1.3 kHz */
    int32_t len = (int32_t)(1323u + ((s * 1323u) >> 7)) << 8, L, L2, L3, f, w;
    int16_t *ln = rev_comb;
    int32_t *ap = rev_u.sp;
    if (!fx.sp_size)
        fx.sp_size = len;
    fx.sp_size += clamp(len - fx.sp_size, -256, 256);   /* SIZE glides (a sample a block at most) */
    L = fx.sp_size >> 8;
    fx.sp_ph += 2u * LFO_INC[24];                       /* the wobble: a slow sine, 1.5 samples deep */
    w = (fx.sp_size >> 1) + ((osc_sine(fx.sp_ph) * 3) >> 8);   /* the far end, Q8 */
    L2 = w >> 8;
    f = w & 255;
    L3 = (L * 3) >> 2;
    for (i = 0; i < n; i++) {
        uint32_t wp = fx.sp_w, j = (wp & 3u) * (SP_N + 1u);
        int32_t x = mulq15(rev_in[i], 2580), r = ln[(wp - (uint32_t)L) & SP_MASK], p, o;
        int32_t t0 = ln[(wp - (uint32_t)L2) & SP_MASK], t1 = ln[(wp - (uint32_t)L2 - 1u) & SP_MASK];
        fx.sp_lp += mulq15(r - fx.sp_lp, kl);
        o = fx.sp_lp * g;
        x += (o + ((o >> 31) & 32767)) >> 15;           /* towards 0: a loop of floors would hold an offset */
        o = x - fx.sp_hp + fx.sp_he;                    /* the low cut, its step's remainder kept (as */
        fx.sp_he = o & 63;                              /* dc_block): no dead band to hold an offset in the loop */
        fx.sp_hp += o >> 6;
        x -= fx.sp_hp;
        p = ap[j];                                      /* the chain: ap[j + k], stage k's output 4 samples ago */
        ap[j] = x;
        for (k = 1; k <= SP_N; k++) {                   /* (lossless: bounded by the loop's input, no clamp) */
            int32_t v = (x - ap[j + k]) * SP_A;         /* towards 0, as the loop's gain: floors would feed */
            o = ap[j + k];                              /* the loop a little offset and noise for ever */
            x = ((v + ((v >> 31) & 4095)) >> 12) + p;
            p = o;
            ap[j + k] = x;
        }
        ln[wp & SP_MASK] = (int16_t)clamp(x, -32768, 32767);
        fx.sp_w = (uint16_t)(wp + 1u);
        out[i] += (t0 + (((t1 - t0) * f) >> 8)) * 4 + ln[(wp - (uint32_t)L3) & SP_MASK] * 2;
    }
}

/* HALL's helpers: m / 2^sh rounded towards zero (a product that feeds back must not floor: a loop of floors
 * holds an offset and a little noise for ever) */
static inline int32_t sh_tz(int32_t m, uint32_t sh) { return (m + ((m >> 31) & ((1 << sh) - 1))) >> sh; }
/* 2^-x, x Q16 (0 .. 16): Q15 (32768 at x = 0). 2^-x = 2^u / 2^(i + 1), u = 1 - frac(x); 2^u by a cubic (1e-4) */
static uint32_t exp2_neg(uint32_t x)
{
    uint32_t i = x >> 16, u = 32768u - ((x & 0xFFFFu) >> 1), p = 2579u;
    p = ((p * u) >> 15) + 7409u;
    p = ((p * u) >> 15) + 22780u;
    p = ((p * u) >> 15) + 32768u;
    return i < 15u ? p >> (i + 1u) : 0u;
}
/* the lines' gains for SIZE s: RT60 = 0.5 s * 2^(s / 30); a line of D samples (22.05 kHz) loses 60 dB in
 * RT60 * 22050 / D passes: g = 2^(-D * 3 log2(10) / (22050 * RT60)) = 2^(-D * 59.2 / 65536 * 2^(-s / 30)),
 * at most 0.99, over sqrt(7) (the matrix's rows have 7 entries of +-1: / sqrt(7) makes it orthogonal) */
static __attribute__((noinline)) void hall_gains(int32_t s)
{
    uint32_t q = exp2_neg((uint32_t)s * 65536u / 30u), k, g;
    for (k = 0; k < HL_NL; k++) {
        g = exp2_neg((HL_LEN[k] * 59u * q) >> 15);
        hl.g[k] = (int16_t)(((g > 32440u ? 32440u : g) * 6193u) >> 15);
    }
    hl.sz = (int16_t)(s + 1);
}

/* an allpass diffuser over x[0 .. n) from q (its next samples, no wrap): its state rounded towards zero */
static inline void hall_ap(int16_t *q, int32_t g, int32_t *x, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t y = q[i], v = x[i] + sh_tz(y * g, 14);
        q[i] = (int16_t)clamp(v, -32768, 32767);
        x[i] = y - ((v * g + 8192) >> 14);
    }
}
/* a line's end over y[0 .. n) from b (no wrap; b[n] is still the line's: its mirror at the end): between b[i]
 * and b[i + 1], f / 256 of the way (rounded to the nearest: it stays between the two), times its gain g (Q14).
 * The gain's product: rounded to the nearest while the line is loud (lo 0: the tail decays as it should; a
 * truncation would make it die early, the sooner the quieter), towards zero once it is quiet (lo 1: the last
 * steps of the tail, which then ends in exact silence) */
static inline void hall_end(const int16_t *b, int32_t f, int16_t *y, uint32_t n, int32_t g, int lo)
{
    uint32_t i;
    if (lo)
        for (i = 0; i < n; i++)
            y[i] = (int16_t)sh_tz((b[i] + (((b[i + 1u] - b[i]) * f + 128) >> 8)) * g, 14);
    else
        for (i = 0; i < n; i++)
            y[i] = (int16_t)(((b[i] + (((b[i + 1u] - b[i]) * f + 128) >> 8)) * g + 8192) >> 14);
}
/* a line's end over y[0 .. n) from b (no wrap), through the low-pass (kd, Q15; the state *lp and its step's
 * remainder *le), times its gain g (rounded as hall_end's) */
static inline void hall_end_lp(const int16_t *b, int16_t *y, uint32_t n, int32_t g, int lo, int32_t *lp, int32_t *le,
                               int32_t kd)
{
    uint32_t i;
    int32_t l = *lp, r = *le, e;
    if (lo)
        for (i = 0; i < n; i++) {
            e = (b[i] - l) * kd + r, r = e & 32767, l += e >> 15;
            y[i] = (int16_t)sh_tz(l * g, 14);
        }
    else
        for (i = 0; i < n; i++) {
            e = (b[i] - l) * kd + r, r = e & 32767, l += e >> 15;
            y[i] = (int16_t)((l * g + 8192) >> 14);
        }
    *lp = l;
    *le = r;
}
/* the block's HL_NC samples of a circular buffer of len from index d in at most two runs, no wrap inside them:
 * body with s (the run's start in the block) and k (its length); d moves on */
#define HL_RUNS(d, len, k, s, body)                                                         \
    for (s = 0; s < HL_NC; s += k) {                                                        \
        k = (len) - (d) < HL_NC - s ? (len) - (d) : HL_NC - s;                              \
        body;                                                                               \
        d = (d) + k >= (len) ? 0u : (d) + k;                                                \
    }

/* HALL (see the top): a block of the send (n = CTL samples: audio.c) -> the mid added to out, the side into
 * rev_side. At half the rate (HL_NC samples) in passes over the block, each with few states (every line is
 * longer than a block: what the lines give in this block was written before it): the send, every other
 * sample, low cut, diffusers (hl.bx); the lines' ends at their drifting taps, low-passed, scaled (hl.y); the
 * outputs and the matrix; back into the lines; the outputs back to 44.1 kHz. */
#define HL_LFO ((uint32_t)(0.37 * CTL / FS * 4294967296.0))   /* the drift: 0.37 Hz (even lines), 0.74 Hz (odd) */
static __attribute__((noinline)) void rev_hall(const int32_t *rev_in, int32_t *out, uint32_t n)
{
    int16_t *b = rev_comb, *a = rev_ap;
    uint32_t i, k, s, m, d;
    int32_t kd = HL_KD(song.g[G_RDAMP]);
    int32_t xp = hl.x, hp = hl.hp, he = hl.he, mp = hl.m, sp = hl.s;
    (void)n;
    if (hl.sz != song.g[G_RSIZE] + 1)
        hall_gains(song.g[G_RSIZE]);
    for (i = 0; i < HL_NC; i++) {
        int32_t x = (xp + 2 * rev_in[2u * i] + rev_in[2u * i + 1u]) >> 2, v;   /* every other sample, 1 2 1 */
        xp = rev_in[2u * i + 1u];
        x = mulq15(clamp(x, -262143, 262143), 2580);    /* (ROOM's level) */
        v = x - hp + he;                                /* the low cut, its step's remainder kept */
        he = v & 31;
        hp += v >> 5;
        hl.bx[i] = x - hp;
    }
    hl.x = xp, hl.hp = hp, hl.he = he;
    for (k = 0; k < HL_NAP; k++) {                      /* the diffusers */
        d = hl.d[k];
        HL_RUNS(d, HL_AP[k], m, s, hall_ap(a + d, HL_APG[k], hl.bx + s, m));
        hl.d[k] = (uint16_t)d;
        a += HL_AP[k];
    }
    hl.ph += HL_LFO;
    for (k = 0; k < HL_NL; k++) {                       /* the lines' ends */
        int32_t g = hl.g[k], f = 0, lo;
        if ((HL_LPM >> k) & 1u)
            d = hl.i[k];                                /* (low-passed: the line's end) */
        else {                                          /* (drifting: HL_MOD + 2 +- HL_MOD samples short of it) */
            uint32_t r = (uint32_t)(((HL_MOD + 2) << 8) +
                                    ((osc_sine(hl.ph * (1u + (k & 1u)) + k * 0x2C000000u) * HL_MOD) >> 7));
            f = (int32_t)(r & 255u);
            d = hl.i[k] + (r >> 8);
            d = d >= HL_LEN[k] ? d - HL_LEN[k] : d;
        }
        s = d + HL_LEN[k] / 2u;                         /* quiet? (two samples half a line apart) */
        s = s >= HL_LEN[k] ? s - HL_LEN[k] : s;
        lo = (b[d] < 0 ? -b[d] : b[d]) + (b[s] < 0 ? -b[s] : b[s]) < HL_LOUD;
        if ((HL_LPM >> k) & 1u) {
            HL_RUNS(d, HL_LEN[k], m, s, hall_end_lp(b + d, hl.y[k] + s, m, g, lo, &hl.lp[k], &hl.le[k], kd));
        } else {
            HL_RUNS(d, HL_LEN[k], m, s, hall_end(b + d, f, hl.y[k] + s, m, g, lo));
        }
        b += HL_LEN[k] + 1u;
    }
    for (i = 0; i < HL_NC; i++) {
        int32_t y0 = hl.y[0][i], y1 = hl.y[1][i], y2 = hl.y[2][i], y3 = hl.y[3][i];
        int32_t y4 = hl.y[4][i], y5 = hl.y[5][i], y6 = hl.y[6][i], y7 = hl.y[7][i], x = hl.bx[i];
        int32_t t, p0, p1, p2, p3, p4, p5, p6;
        hl.l[i] = y0 + y3 + y4 - y7;                    /* the outputs */
        hl.r[i] = y1 + y2 + y5 + y6;
        /* the matrix: C = [0 1; -1 Q], Q (7 x 7) = chi(j - i), the quadratic character mod 7 (+1 at distances
         * 1 2 4, -1 at 3 5 6): row 1 + i of Q y = 2 (the three at +1) - (the sum of the 7) + y_1+i */
        t = y1 + y2 + y3 + y4 + y5 + y6 + y7;
        p0 = y2 + y3 + y5, p1 = y3 + y4 + y6, p2 = y4 + y5 + y7, p3 = y5 + y6 + y1;
        p4 = y6 + y7 + y2, p5 = y7 + y1 + y3, p6 = y1 + y2 + y4;
        y0 += t;
        hl.y[0][i] = (int16_t)clamp(t + x, -32768, 32767);   /* (+ the send: signs spread over the rows) */
        hl.y[1][i] = (int16_t)clamp(2 * p0 + y1 - y0 + x, -32768, 32767);
        hl.y[2][i] = (int16_t)clamp(2 * p1 + y2 - y0 + x, -32768, 32767);
        hl.y[3][i] = (int16_t)clamp(2 * p2 + y3 - y0 + x, -32768, 32767);
        hl.y[4][i] = (int16_t)clamp(2 * p3 + y4 - y0 + x, -32768, 32767);
        hl.y[5][i] = (int16_t)clamp(2 * p4 + y5 - y0 + x, -32768, 32767);
        hl.y[6][i] = (int16_t)clamp(2 * p5 + y6 - y0 + x, -32768, 32767);
        hl.y[7][i] = (int16_t)clamp(2 * p6 + y7 - y0 - x, -32768, 32767);
    }
    b = rev_comb;
    for (k = 0; k < HL_NL; k++) {                       /* back into the lines (and the mirror after a wrap) */
        d = hl.i[k];
        HL_RUNS(d, HL_LEN[k], m, s, for (i = 0; i < m; i++) b[d + i] = hl.y[k][s + i]; if (!d) b[HL_LEN[k]] = b[0]);
        hl.i[k] = (uint16_t)d;
        b += HL_LEN[k] + 1u;
    }
    for (i = 0; i < HL_NC; i++) {                       /* back to 44.1 kHz, between samples */
        int32_t mm = (hl.l[i] + hl.r[i]) * HL_OUT, ss = (hl.l[i] - hl.r[i]) * HL_OUT;
        out[2u * i] += (mp + mm) >> 1;
        out[2u * i + 1u] += mm;
        rev_side[2u * i] = (sp + ss) >> 1;
        rev_side[2u * i + 1u] = ss;
        mp = mm;
        sp = ss;
    }
    hl.m = mp, hl.s = sp;
    hl.side = 1;
}

/* SPACE (G_RTYPE 3): Lush, deep modulated cosmic reverb with multi-rate LFO detuning
 * across all lines and massive atmospheric wash */
static __attribute__((noinline)) void rev_space(const int32_t *rev_in, int32_t *out, uint32_t n)
{
    int16_t *b = rev_comb, *a = rev_ap;
    uint32_t i, k, s, m, d;
    int32_t kd = HL_KD(song.g[G_RDAMP]);
    int32_t xp = hl.x, hp = hl.hp, he = hl.he, mp = hl.m, sp = hl.s;
    (void)n;
    if (hl.sz != (int16_t)(-(song.g[G_RSIZE] + 1))) {
        /* Space gains: slower decay / higher retention for massive ambient wash */
        uint32_t q = exp2_neg((uint32_t)song.g[G_RSIZE] * 65536u / 36u);
        for (k = 0; k < HL_NL; k++) {
            uint32_t g = exp2_neg((HL_LEN[k] * 46u * q) >> 15);
            hl.g[k] = (int16_t)(((g > 32600u ? 32600u : g) * 6193u) >> 15);
        }
        hl.sz = (int16_t)(-(song.g[G_RSIZE] + 1));
    }
    for (i = 0; i < HL_NC; i++) {
        int32_t x = (xp + 2 * rev_in[2u * i] + rev_in[2u * i + 1u]) >> 2, v;
        xp = rev_in[2u * i + 1u];
        x = mulq15(clamp(x, -262143, 262143), 2580);
        v = x - hp + he;
        he = v & 31;
        hp += v >> 5;
        hl.bx[i] = x - hp;
    }
    hl.x = xp, hl.hp = hp, hl.he = he;
    for (k = 0; k < HL_NAP; k++) {
        d = hl.d[k];
        HL_RUNS(d, HL_AP[k], m, s, hall_ap(a + d, HL_APG[k], hl.bx + s, m));
        hl.d[k] = (uint16_t)d;
        a += HL_AP[k];
    }
    hl.ph += HL_LFO * 2u; /* Rich multi-phase pitch modulation */
    for (k = 0; k < HL_NL; k++) {
        int32_t g = hl.g[k], f = 0, lo;
        uint32_t mod_depth = (HL_MOD * 5) / 2;
        uint32_t r = (uint32_t)(((mod_depth + 2) << 8) +
                                ((osc_sine(hl.ph * (1u + (k & 3u)) + k * 0x3A000000u) * (int32_t)mod_depth) >> 7));
        f = (int32_t)(r & 255u);
        d = hl.i[k] + (r >> 8);
        d = d >= HL_LEN[k] ? d - HL_LEN[k] : d;
        s = d + HL_LEN[k] / 2u;
        s = s >= HL_LEN[k] ? s - HL_LEN[k] : s;
        lo = (b[d] < 0 ? -b[d] : b[d]) + (b[s] < 0 ? -b[s] : b[s]) < HL_LOUD;
        if ((HL_LPM >> k) & 1u) {
            HL_RUNS(d, HL_LEN[k], m, s, hall_end_lp(b + d, hl.y[k] + s, m, g, lo, &hl.lp[k], &hl.le[k], kd));
        } else {
            HL_RUNS(d, HL_LEN[k], m, s, hall_end(b + d, f, hl.y[k] + s, m, g, lo));
        }
        b += HL_LEN[k] + 1u;
    }
    for (i = 0; i < HL_NC; i++) {
        int32_t y0 = hl.y[0][i], y1 = hl.y[1][i], y2 = hl.y[2][i], y3 = hl.y[3][i];
        int32_t y4 = hl.y[4][i], y5 = hl.y[5][i], y6 = hl.y[6][i], y7 = hl.y[7][i], x = hl.bx[i];
        int32_t t, p0, p1, p2, p3, p4, p5, p6;
        hl.l[i] = y0 + y3 + y4 - y7;
        hl.r[i] = y1 + y2 + y5 + y6;
        t = y1 + y2 + y3 + y4 + y5 + y6 + y7;
        p0 = y2 + y3 + y5, p1 = y3 + y4 + y6, p2 = y4 + y5 + y7, p3 = y5 + y6 + y1;
        p4 = y6 + y7 + y2, p5 = y7 + y1 + y3, p6 = y1 + y2 + y4;
        y0 += t;
        hl.y[0][i] = (int16_t)clamp(t + x, -32768, 32767);
        hl.y[1][i] = (int16_t)clamp(2 * p0 + y1 - y0 + x, -32768, 32767);
        hl.y[2][i] = (int16_t)clamp(2 * p1 + y2 - y0 + x, -32768, 32767);
        hl.y[3][i] = (int16_t)clamp(2 * p2 + y3 - y0 + x, -32768, 32767);
        hl.y[4][i] = (int16_t)clamp(2 * p3 + y4 - y0 + x, -32768, 32767);
        hl.y[5][i] = (int16_t)clamp(2 * p4 + y5 - y0 + x, -32768, 32767);
        hl.y[6][i] = (int16_t)clamp(2 * p5 + y6 - y0 + x, -32768, 32767);
        hl.y[7][i] = (int16_t)clamp(2 * p6 + y7 - y0 - x, -32768, 32767);
    }
    b = rev_comb;
    for (k = 0; k < HL_NL; k++) {
        d = hl.i[k];
        HL_RUNS(d, HL_LEN[k], m, s, for (i = 0; i < m; i++) b[d + i] = hl.y[k][s + i]; if (!d) b[HL_LEN[k]] = b[0]);
        hl.i[k] = (uint16_t)d;
        b += HL_LEN[k] + 1u;
    }
    for (i = 0; i < HL_NC; i++) {
        int32_t mm = (hl.l[i] + hl.r[i]) * HL_OUT, ss = (hl.l[i] - hl.r[i]) * HL_OUT;
        out[2u * i] += (mp + mm) >> 1;
        out[2u * i + 1u] += mm;
        rev_side[2u * i] = (sp + ss) >> 1;
        rev_side[2u * i + 1u] = ss;
        mp = mm;
        sp = ss;
    }
    hl.m = mp, hl.s = sp;
    hl.side = 1;
}

/* the reverb's buffers and states to silence (the model changed) */
static void rev_clear(void)
{
    uint32_t i;
    for (i = 0; i < sizeof rev_comb / 2u; i++)
        rev_comb[i] = 0;
    for (i = 0; i < sizeof rev_u.ap / 2u; i++)          /* (int16: 997 of them, an odd count the int32 view misses one of) */
        rev_u.ap[i] = 0;
    for (i = 0; i < 4u; i++)
        fx.comb_lp[i] = 0;
    for (i = 0; i < HL_NL; i++)
        hl.lp[i] = hl.le[i] = 0;
    fx.sp_lp = fx.sp_hp = fx.sp_he = 0;
    hl.x = hl.m = hl.s = hl.hp = hl.he = 0;
}

static int32_t part_buf[CTL];                            /* a part's block (mix_part); the fade of a model change */

/* the model changed (to rt): the old one's block fades out (HALL's stereo difference with it), its buffers are
 * cleared, the new one starts from silence */
static __attribute__((noinline)) void rev_switch(const int32_t *rev_in, int32_t *wet, uint32_t n, int32_t rt)
{
    int32_t *t = part_buf, g = 65536, d = 65536 / (int32_t)n;
    uint32_t i;
    for (i = 0; i < n; i++)
        t[i] = 0;
    if (fx.rtype == 3u)
        rev_space(rev_in, t, n);
    else if (fx.rtype == 2u)
        rev_hall(rev_in, t, n);
    else if (fx.rtype)
        rev_spring(rev_in, t, n);
    else
        rev_room(rev_in, t, n);
    for (i = 0; i < n; i++, g -= d) {
        wet[i] += mulq16(t[i], (uint32_t)g);
        rev_side[i] = mulq16(rev_side[i], (uint32_t)g);   /* (HALL/SPACE only: hl.side set) */
    }
    rev_clear();
    fx.rtype = (uint8_t)rt;
}

/* process the three buses for one block; sends in, wet stereo-equal out */
static void fx_buses(const int32_t *cho_in, const int32_t *dly_in, const int32_t *rev_in, int32_t *wet,
                     uint32_t n)
{
    if (n > CTL) n = CTL;
    uint32_t i, dl = delay_samples();
    int32_t fb = clamp(song.g[G_DFDBK], 0, 120) * 180;
    int32_t tape_amt = clamp(song.g[G_DCOLOR], 0, 127); /* TAPE knob: 0..127 */
    int32_t col = 32000 - (tape_amt * 120); /* tape head high-cut damping */
    int32_t sat_gain = 4096 + (tape_amt * 48);
    int32_t inv_sat_q15 = (4096 * 32768) / sat_gain;
    int32_t cross_amt = clamp(song.g[G_DMIX], 0, 127);
    uint32_t ping_inc = dl > 64u ? (uint32_t)(0x80000000ULL / (uint64_t)dl) : 0u;
    int32_t cdepth = song.g[G_CDEPTH] * 6, rt;
    uint32_t cinc = LFO_INC[song.g[G_CRATE] & 127] / CTL;
    uint32_t nvoices = (uint32_t)clamp(song.g[G_CVOICE], 0, 3) + 1u; /* 1..4 chorus voices */
    int32_t ctone = song.g[G_CTONE]; /* Chorus Tone: -64..+63 */

    if (pf.ew1 && fb < THR_FB)
        fb += mulq16(THR_FB - fb, (uint32_t)pf.ew1 << 1);   /* ECHO THROW (perform.c): more feedback while held, 0.7
                                                             * at most (the loop's gain below 1: it never runs away) */
    for (i = 0; i < n; i++) {
        int32_t y = 0, x;

        /* Multi-Voice Chorus: 1..4 voices with evenly distributed LFO phases */
        cho_buf[fx.cho_w & (CHO_LEN - 1u)] = (int16_t)clamp(cho_in[i] >> 1, -32768, 32767);
        fx.cho_ph += cinc;
        int32_t cho_sum = 0;
        uint32_t v;
        for (v = 0; v < nvoices; v++) {
            /* Evenly spaced phase offsets: 1v: 0, 2v: 0/180 deg, 3v: 0/120/240 deg, 4v: 0/90/180/270 deg */
            uint32_t vph = fx.cho_ph + (uint32_t)(((uint64_t)v << 32) / (uint64_t)nvoices);
            int32_t vr = (400 << 8) + ((osc_sine(vph) + 32768) * cdepth >> 8);
            uint32_t ri = (uint32_t)vr >> 8;
            if (ri < 2u) ri = 2u;
            else if (ri >= CHO_LEN - 2u) ri = CHO_LEN - 2u;
            int32_t f = vr & 255;
            int32_t c0 = cho_buf[(fx.cho_w - ri) & (CHO_LEN - 1u)];
            int32_t c1 = cho_buf[(fx.cho_w - ri - 1u) & (CHO_LEN - 1u)];
            cho_sum += c0 + (((c1 - c0) * f) >> 8);
        }
        cho_sum = (cho_sum << 1) / (int32_t)nvoices;

        /* Chorus Tone: BBD Warm Lowpass vs Crisp Shimmer */
        if (ctone < 0) {
            int32_t k_lp = 32767 + ctone * 360; /* Warm analog lowpass down to ~9700 */
            fx.cho_lp += mulq15(cho_sum - fx.cho_lp, k_lp);
            cho_sum = fx.cho_lp;
        } else if (ctone > 0) {
            int32_t diff = cho_sum - fx.cho_lp;
            fx.cho_lp += mulq15(diff, 20000);
            cho_sum = clamp(cho_sum + ((diff * ctone) >> 6), -32768, 32767);
        }
        y += cho_sum;
        fx.cho_w++;

        /* Loom Tape Echo: wow & flutter (wow is 3x flutter) + physical tape inertia + saturation */
        fx.dly_wow_ph += 48677u;       /* ~0.5 Hz */
        fx.dly_flutter_ph += 1168257u; /* ~12.0 Hz */
        int32_t wow = (osc_sine(fx.dly_wow_ph) * (tape_amt * 3)) >> 15;
        int32_t flt = (osc_sine(fx.dly_flutter_ph) * (tape_amt * 1)) >> 15;
        int32_t target_dl = (int32_t)dl << 8;

        /* Tape speed inertia slew rate limiter: smooth tape pitch glide without sluggish creep */
        if (!fx.dly_cur) {
            fx.dly_cur = target_dl;
        } else {
            int32_t diff = target_dl - fx.dly_cur;
            if (diff > -8 && diff < 8) {
                fx.dly_cur = target_dl;
            } else {
                int32_t step = diff >> 6;
                const int32_t max_slew = 48; /* max ~0.19 samples/sample slew rate: musical +/-3 semitone glide */
                if (step > max_slew) step = max_slew;
                else if (step < -max_slew) step = -max_slew;
                if (step == 0 && diff != 0) step = diff > 0 ? 1 : -1;
                fx.dly_cur += step;
            }
        }

        int32_t cur_tap = fx.dly_cur + wow + flt;
        uint32_t dri = (uint32_t)(cur_tap >> 8);
        if (dri < 2u) dri = 2u;
        else if (dri >= DLY_LEN - 2u) dri = DLY_LEN - 2u;
        int32_t dfr = cur_tap & 255;
        int32_t d0 = dly_buf[(fx.dly_w - dri) & (DLY_LEN - 1u)];
        int32_t d1 = dly_buf[(fx.dly_w - dri - 1u) & (DLY_LEN - 1u)];
        x = d0 + (((d1 - d0) * dfr) >> 8);

        /* Tape head wear low-pass filtering and unity-gain tape saturation on feedback */
        fx.dly_lp += mulq15(x - fx.dly_lp, col);
        int32_t fb_sig = (fx.dly_lp * fb) / 32768;
        int32_t sat_fb = (softclip((fb_sig * sat_gain) >> 12) * inv_sat_q15) / 32768;
        dly_buf[fx.dly_w & (DLY_LEN - 1u)] =
            (int16_t)clamp((dly_in[i] >> 1) + sat_fb, -32768, 32767);
        fx.dly_w++;
        fx.dly_ping_ph += ping_inc;
        int32_t pan = (osc_sine(fx.dly_ping_ph) * cross_amt) >> 7;
        fx.dly_side[i] = (x * pan) >> 15;
        y += x;
        wet[i] = y;
    }

    /* Save pre-reverb wet base to isolate reverb output for Tone shaping */
    int32_t base_wet[CTL];
    for (i = 0; i < n; i++) base_wet[i] = wet[i];

    rt = song.g[G_RTYPE];
    rt = rt == 1 || rt == 2 || rt == 3 ? rt : 0;
    hl.side = 0;
    if (rt != fx.rtype)
        rev_switch(rev_in, wet, n, rt);
    else if (rt == 3)
        rev_space(rev_in, wet, n);
    else if (rt == 2)
        rev_hall(rev_in, wet, n);
    else if (rt)
        rev_spring(rev_in, wet, n);
    else
        rev_room(rev_in, wet, n);

    /* Reverb Tone: Warmer (-64..-1) vs Harder (+1..+63) */
    int32_t rtone = song.g[G_RTONE];
    if (rtone != 0) {
        for (i = 0; i < n; i++) {
            int32_t rev_only = wet[i] - base_wet[i];
            if (rtone < 0) {
                int32_t k_lp = 32767 + rtone * 360; /* Warm lowpass down to ~9700 */
                fx.rev_tone_lp += mulq15(rev_only - fx.rev_tone_lp, k_lp);
                rev_only = fx.rev_tone_lp;
            } else {
                int32_t diff = rev_only - fx.rev_tone_lp;
                fx.rev_tone_lp += mulq15(diff, 18000);
                rev_only = clamp(rev_only + ((diff * rtone) >> 6), -32768, 32767);
            }
            wet[i] = base_wet[i] + rev_only;
        }
        if (rt == 2 || rt == 3) {
            static int32_t rev_side_lp = 0;
            for (i = 0; i < n; i++) {
                if (rtone < 0) {
                    int32_t k_lp = 32767 + rtone * 360;
                    rev_side_lp += mulq15(rev_side[i] - rev_side_lp, k_lp);
                    rev_side[i] = rev_side_lp;
                } else {
                    int32_t diff = rev_side[i] - rev_side_lp;
                    rev_side_lp += mulq15(diff, 18000);
                    rev_side[i] = clamp(rev_side[i] + ((diff * rtone) >> 6), -32768, 32767);
                }
            }
        }
    }
}

/* after the buses: HALL's stereo difference to the left and from the right of the dry mix (the wet bus adds the
 * same to both) */
static __attribute__((noinline)) void rev_side_mix(int32_t *l, int32_t *r, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        l[i] += rev_side[i];
        r[i] -= rev_side[i];
    }
}

/* INSERT (1.5, Discussions #78 and #177): one effect per track, after DIST and before the SLICER, with a dry / wet
 * MIX. TYPE (P_ITYPE, N_ITYPE; stored, append-only) and its three values A B C (P_IA .. P_IC, what they mean: params.c
 * ins_desc):
 *   SOFT HARD FOLD FUZZ  DRIVE (1x .. ~13x, squared), TONE (two one-pole low-passes at F_CUTOFF), LEVEL (F_DB, as the
 *                        track's LEVEL: 112 is 0 dB). A slow low cut in front (~27 Hz), a DC blocker after (FUZZ is
 *                        lopsided). SOFT tanh, HARD a flat clip at a voice's level, FOLD a triangle folder (the wave
 *                        reflected at +-16384: every fold more harmonics), FUZZ a hard top and a soft, halved bottom;
 *   CRUSH                BITS (1 .. 16, of a voice's full scale), RATE (a held sample, 689 Hz .. 44.1 kHz, INS_HOLD:
 *                        aliasing as the old samplers), LPF (two one-pole low-passes at F_CUTOFF after them, #177);
 *   PHASR                RATE (F_LFOHZ), DEPTH (the sweep around ~850 Hz: 0 still .. the whole 150 Hz .. 4.8 kHz),
 *                        FDBK (0 .. 0.7): the FX layer's four all-pass stages (perform.c PH_A), mono, per track;
 *   FLANG CHOR           RATE, DEPTH, FDBK: a 256-sample line per track (5.8 ms); FLANG swept 0.25 .. 5 ms (the FX
 *                        layer's squared triangle), feedback 0 .. 0.85; CHOR a sine around 3.2 ms (+-2.3 ms at DEPTH
 *                        127), feedback 0 .. 0.4. A DC blocker on the swept copy (a clipped loud input is lopsided).
 * The swept ones are the pedals': their wet is (dry + swept) / 2, the notches need both, so MIX 100 % is the whole
 * effect and less a lighter one. MIX (P_IMIX) blends dry and wet linearly; MIX 0 or TYPE OFF: the track bit for bit
 * as before (nothing runs). MIX glides (2.9 ms, SL_SLOPE); a TYPE change fades the old one out, clears the state,
 * fades the new one in; so does a start from MIX 0 (no stale line or filter). With SPREAD (mix_spread) the insert
 * takes the mono sum b, as DIST does; the side passes it by.
 * Order: DIST -> INSERT -> SLICER: the insert colours the sound as DIST does; the SLICER's gate (and its STUT
 * recordings) comes after, so its edges stay sharp (no flanger feedback or phaser ringing smears them) and a STUT
 * repeats the processed sound. State in the pool, per track (ins[], 580 B each); noinline, its own loops: the audio
 * ISR's inlined path gains one test per part (track_t ins_run) */
enum { IT_OFF, IT_SOFT, IT_HARD, IT_FOLD, IT_FUZZ, IT_CRUSH, IT_PHASER, IT_FLANGER, IT_CHORUS,
       IT_WOBBLE, IT_OCTAVER, IT_OVERDRIVE, IT_PANNER, IT_N };
#define IL_LEN 256u                     /* FLANG / CHOR: the line, samples (a power of 2: masked) */
static const uint8_t INS_HOLD[16] = {64, 48, 40, 32, 24, 20, 16, 12, 10, 8, 6, 5, 4, 3, 2, 1};   /* CRUSH RATE */
typedef struct {
    int32_t w;                          /* the wet share now, Q15 */
    uint8_t type;                       /* the type running */
    uint8_t cnt;                        /* CRUSH: samples left of the held one */
    uint16_t wp;                        /* FLANG / CHOR: the line's next write */
    uint32_t ph;                        /* the sweep's phase */
    int32_t hp, lp1, lp2, dc, hold;     /* low cut (Q8), the two low-passes, DC blocker (Q8), CRUSH's held sample */
    int32_t px[PH_ST], py[PH_ST], fb;   /* PHASR: each stage's last input and output, the fed back */
    int16_t line[IL_LEN];               /* FLANG / CHOR, at a quarter (headroom) */
} ins_t;
static ins_t ins[NTRK] __attribute__((section(".pool")));

static inline int32_t ins_mixq(int32_t m) { return m >= 127 ? 32768 : m <= 0 ? 0 : m * 258; }   /* MIX -> Q15 */
/* the one-pole low-pass (topology-preserving) coefficient of cutoff index c, Q16: G = g / (1 + g), g = tan(pi fc / FS) */
static int32_t ins_lpk(int32_t c)
{
    uint32_t g = SVF_G[clamp(c, 0, 127)];
    return (int32_t)((g << 16) / (4096u + g));
}
/* the drives' and CRUSH's shape of v (a voice's full scale 32768; v already through DRIVE): the curve the INSERT
 * graph draws too */
static inline int32_t ins_shape(uint32_t ty, int32_t v, uint32_t sh)
{
    switch (ty) {
    case IT_SOFT:
        return softclip(v);
    case IT_HARD:
        return clamp(v, -24000, 24000);
    case IT_FOLD: {
        int32_t u = (int32_t)((uint32_t)(v + 16384) & 0xFFFFu) - 32768;   /* a triangle of period 65536: +-16384 */
        u = 16384 - (u < 0 ? -u : u);
        return u + (u >> 1);                            /* x 1.5 (no divide) */
    }
    case IT_FUZZ:
        return v > 0 ? (v > 20000 ? 20000 : v) : softclip(v) >> 1;
    case IT_CRUSH:                                      /* sh: 16 - BITS; to the nearest step */
        return sh ? ((v + (1 << (sh - 1u))) >> sh) << sh : v;
    default:
        return v;
    }
}
static inline uint32_t ins_bits_sh(int32_t a) { return 15u - (uint32_t)(clamp(a, 0, 127) >> 3); }   /* BITS 1..16 */

/* SOFT .. FUZZ: low cut -> DRIVE -> shape -> TONE -> LEVEL -> DC blocker; CRUSH: held sample -> bits -> LPF */
static __attribute__((noinline)) void ins_drive(ins_t *s, const track_t *t, int32_t *b, uint32_t n, int32_t tw)
{
    uint32_t i, ty = s->type, crush = ty == IT_CRUSH, sh = ins_bits_sh(t->p[P_IA]);
    uint32_t hold = INS_HOLD[clamp(t->p[P_IB], 0, 127) >> 3];
    int32_t a = t->p[P_IA], g = 4096 + a * a * 3;       /* DRIVE, Q12: 1x .. 12.8x, gentle at first */
    int32_t k = ins_lpk(crush ? t->p[P_IC] : t->p[P_IB]), lvl = crush ? 4096 : LEVEL_Q12[t->p[P_IC] & 127];
    for (i = 0; i < n; i++) {
        int32_t x = b[i], y, v;
        s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
        if (crush) {
            if (!s->cnt) {
                s->hold = ins_shape(IT_CRUSH, clamp(x, -262144, 262143), sh);
                s->cnt = (uint8_t)hold;
            }
            s->cnt--;
            y = s->hold;
        } else {
            s->hp += ((x << 8) - s->hp) >> 8;            /* ~27 Hz low cut (Q8: no offset left by the rounding) */
            v = clamp(x - (s->hp >> 8), -230000, 230000);
            y = ins_shape(ty, ((v >> 3) * g) >> 9, 0);    /* (>> 3 first: 32 bits) */
        }
        y <<= 4;                                        /* (x16: the low cutoffs' rounding leaves no offset) */
        v = mulq16(y - s->lp1, (uint32_t)k);             /* TONE / LPF: two one-pole low-passes */
        y = v + s->lp1;
        s->lp1 = y + v;
        v = mulq16(y - s->lp2, (uint32_t)k);
        y = v + s->lp2;
        s->lp2 = y + v;
        y = (y + 8) >> 4;
        if (!crush) {
            y = (y * lvl) >> 12;                        /* LEVEL */
            s->dc += ((y << 8) - s->dc) >> 9;           /* DC blocker, ~14 Hz (FUZZ's lopsided halves) */
            y -= s->dc >> 8;
        }
        b[i] = pf_mix(x, y, s->w);
    }
}

/* PHASR, FLANG, CHOR: the sweep at RATE (one LFO per track), DEPTH, FDBK */
static __attribute__((noinline)) void ins_swept(ins_t *s, const track_t *t, int32_t *b, uint32_t n, int32_t tw)
{
    uint32_t i, inc = LFO_INC[clamp(t->p[P_IA], 0, 127)] / CTL, dep = (uint32_t)clamp(t->p[P_IB], 0, 127);
    int32_t c = clamp(t->p[P_IC], 0, 127);
    if (s->type == IT_PHASER) {                         /* the coefficients a block at a time (at its middle) */
        uint32_t tr = pf_tri(s->ph + (n >> 1) * inc), q = 32768u + (uint32_t)(((int32_t)tr - 32768) * (int32_t)dep / 127);
        int32_t a = PH_A[q >> 11] + (((PH_A[(q >> 11) + 1u] - PH_A[q >> 11]) * (int32_t)(q & 2047u)) >> 11);
        int32_t fbk = c * 180;                          /* 0 .. 0.7, Q15 */
        for (i = 0; i < n; i++) {
            int32_t x = b[i], xs = clamp((x + 4) >> 3, -16383, 16383), u = xs + ((s->fb * fbk + 16384) >> 15), y = u;
            uint32_t st;
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            for (st = 0; st < PH_ST; st++) {            /* y = a (u - y1) + u1 */
                y = clamp(s->px[st] + ((a * (u - s->py[st]) + 8192) >> 14), -65535, 65535);
                s->px[st] = u;
                s->py[st] = y;
                u = y;
            }
            s->fb = clamp(y, -32767, 32767);
            y <<= 2;                                    /* (y: at an eighth) */
            s->dc += ((y << 8) - s->dc) >> 9;           /* DC blocker, ~14 Hz (a clipped loud input is lopsided) */
            b[i] = pf_mix(x, (x >> 1) + y - (s->dc >> 8), s->w);   /* (dry + all-passed) / 2 */
        }
        s->ph += n * inc;
        return;
    }
    {
        int32_t chorus = s->type == IT_CHORUS, fbk = c * (chorus ? 103 : 219);   /* 0 .. 0.4 / 0 .. 0.85, Q15 */
        uint32_t dq = dep * 516u;                       /* DEPTH, Q16 */
        for (i = 0; i < n; i++, s->ph += inc) {
            int32_t x = b[i], r0, r1, v, fr;
            uint32_t d;                                 /* the delay, Q16 samples */
            s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);
            if (chorus) {
                d = (uint32_t)((140 << 16) + ((osc_sine(s->ph) * (int32_t)dep * 50) >> 5));   /* 3.2 +- 2.3 ms */
            } else {
                uint32_t tr = pf_tri(s->ph), sw = (tr * tr) >> 16;   /* longer near the short end (perform.c) */
                d = (11u << 16) + 209u * (((sw >> 1) * dq) >> 15);  /* 0.25 .. 5 ms */
            }
            r0 = (int32_t)(s->wp - (d >> 16)) & (int32_t)(IL_LEN - 1u);
            r1 = (r0 - 1) & (int32_t)(IL_LEN - 1u);
            fr = (int32_t)((d >> 1) & 0x7FFFu);
            v = s->line[r0] + (((s->line[r1] - s->line[r0]) * fr) >> 15);
            s->line[s->wp] = (int16_t)clamp((x >> 2) + softclip(mulq15(v, fbk)), -32767, 32767);
            s->wp = (uint16_t)((s->wp + 1u) & (IL_LEN - 1u));
            v <<= 1;                                    /* (v: at a quarter) */
            s->dc += ((v << 8) - s->dc) >> 9;           /* DC blocker (the line's clip on a loud lopsided wave) */
            b[i] = pf_mix(x, (x >> 1) + v - (s->dc >> 8), s->w);   /* (dry + delayed) / 2 */
        }
    }
}

/* IT_WOBBLE: Loom Tape Wobble (wow & flutter pitch modulation + tape saturation) */
static __attribute__((noinline)) void ins_wobble(ins_t *s, const track_t *t, int32_t *b, uint32_t n, int32_t tw)
{
    uint32_t inc = LFO_INC[clamp(t->p[P_IA], 0, 127)] / CTL;
    uint32_t dep = (uint32_t)clamp(t->p[P_IB], 0, 127);
    int32_t sat = clamp(t->p[P_IC], 0, 127);
    int32_t sat_gain = 4096 + sat * 64;
    uint32_t i;

    for (i = 0; i < n; i++, s->ph += inc) {
        int32_t x = b[i];
        s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);

        int32_t mod = (osc_sine(s->ph) * (int32_t)dep) >> 15;
        uint32_t d = (uint32_t)((64 << 16) + (mod * 200));
        int32_t r0 = (int32_t)(s->wp - (d >> 16)) & (int32_t)(IL_LEN - 1u);
        int32_t r1 = (r0 - 1) & (int32_t)(IL_LEN - 1u);
        int32_t fr = (int32_t)((d >> 1) & 0x7FFFu);
        int32_t v = s->line[r0] + (((s->line[r1] - s->line[r0]) * fr) >> 15);

        s->line[s->wp] = (int16_t)clamp(x >> 1, -32767, 32767);
        s->wp = (uint16_t)((s->wp + 1u) & (IL_LEN - 1u));

        if (sat > 0)
            v = softclip((v * sat_gain) >> 12);
        v <<= 1;

        b[i] = pf_mix(x, v, s->w);
    }
}

/* IT_OCTAVER: Loom Granular Pitch Shift Octaver & Harmonies */
static __attribute__((noinline)) void ins_octaver(ins_t *s, const track_t *t, int32_t *b, uint32_t n, int32_t tw)
{
    int32_t mode = clamp(t->p[P_IA], 0, 9);
    int32_t tone = clamp(t->p[P_IC], 0, 127);
    int32_t tone_k = ins_lpk(tone);
    uint32_t i;

    static const int32_t RATIOS[10][3] = {
        {131072, 0, 0},
        {262144, 0, 0},
        {32768, 0, 0},
        {16384, 0, 0},
        {131072, 32768, 0},
        {49097, 82570, 0},
        {49097, 82570, 116773},
        {49097, 82570, 123715},
        {49097, 77935, 116773},
        {46341, 77935, 0},
    };

    const int32_t *r = RATIOS[mode];
    const uint32_t win_len = 128u;
    const uint32_t win_len_q16 = win_len << 16;

    for (i = 0; i < n; i++) {
        int32_t x = b[i];
        s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);

        s->line[s->wp] = (int16_t)clamp(x, -32767, 32767);

        int32_t wet = 0;
        uint32_t v;
        for (v = 0; v < 3u && r[v] > 0; v++) {
            int32_t drift = 65536 - r[v];
            s->px[v] += drift;
            while (s->px[v] < 0) s->px[v] += (int32_t)win_len_q16;
            while (s->px[v] >= (int32_t)win_len_q16) s->px[v] -= (int32_t)win_len_q16;

            uint32_t p1 = (uint32_t)s->px[v];
            uint32_t p2 = (p1 + (win_len_q16 >> 1)) % win_len_q16;

            uint32_t tap1 = p1 >> 16;
            uint32_t tap2 = p2 >> 16;
            int32_t diff1 = (int32_t)p1 - (int32_t)(win_len_q16 >> 1);
            if (diff1 < 0) diff1 = -diff1;
            int32_t diff2 = (int32_t)p2 - (int32_t)(win_len_q16 >> 1);
            if (diff2 < 0) diff2 = -diff2;

            int32_t w1 = (int32_t)(win_len_q16 >> 1) - diff1;
            int32_t w2 = (int32_t)(win_len_q16 >> 1) - diff2;

            int32_t samp1 = s->line[(s->wp - tap1) & (IL_LEN - 1u)];
            int32_t samp2 = s->line[(s->wp - tap2) & (IL_LEN - 1u)];

            int32_t voice_val = (samp1 * (w1 >> 8) + samp2 * (w2 >> 8)) >> 14;
            wet += voice_val;
        }

        s->wp = (uint16_t)((s->wp + 1u) & (IL_LEN - 1u));

        int32_t diff = wet - s->lp1;
        s->lp1 += mulq16(diff, (uint32_t)tone_k);
        wet = softclip(s->lp1);

        b[i] = pf_mix(x, wet, s->w);
    }
}

/* IT_OVERDRIVE: Loom Overdrive (bass tightening + multi-stage clipping + wavefolding grit) */
static __attribute__((noinline)) void ins_overdrive(ins_t *s, const track_t *t, int32_t *b, uint32_t n, int32_t tw)
{
    int32_t drv = clamp(t->p[P_IA], 0, 127);
    int32_t drv_gain = 4096 + drv * 320;
    int32_t tone = clamp(t->p[P_IB], 0, 127);
    int32_t tone_k = ins_lpk(tone);
    int32_t grit = clamp(t->p[P_IC], 0, 127);
    uint32_t i;

    for (i = 0; i < n; i++) {
        int32_t x = b[i];
        s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);

        s->hp += ((x << 8) - s->hp) >> 5;
        int32_t tight = x - (s->hp >> 8);

        int32_t driven = (tight * drv_gain) >> 12;
        int32_t st1 = softclip(driven);

        if (grit > 0 && (st1 > 12000 || st1 < -12000)) {
            int32_t gterm = (osc_sine((uint32_t)(st1 * 4)) * grit) >> 10;
            st1 = softclip(st1 + gterm);
        }

        int32_t diff = st1 - s->lp1;
        s->lp1 += mulq16(diff, (uint32_t)tone_k);

        b[i] = pf_mix(x, s->lp1, s->w);
    }
}

/* IT_PANNER: Loom AutoPanner (LFO modulated panning / tremolo) */
static __attribute__((noinline)) void ins_panner(ins_t *s, const track_t *t, int32_t *b, uint32_t n, int32_t tw)
{
    uint32_t inc = LFO_INC[clamp(t->p[P_IA], 0, 127)] / CTL;
    uint32_t dep = (uint32_t)clamp(t->p[P_IB], 0, 127);
    int32_t shape = clamp(t->p[P_IC], 0, 2);
    uint32_t i;

    for (i = 0; i < n; i++, s->ph += inc) {
        int32_t x = b[i];
        s->w += clamp(tw - s->w, -SL_SLOPE, SL_SLOPE);

        int32_t lfo = 0;
        if (shape == 0) {
            lfo = osc_sine(s->ph);
        } else if (shape == 1) {
            lfo = (int32_t)pf_tri(s->ph) * 2 - 65536;
        } else {
            lfo = (s->ph & 0x80000000u) ? -32767 : 32767;
        }

        int32_t mod = (lfo * (int32_t)dep) >> 16;
        int32_t wet = (x * (32768 + mod)) >> 15;

        b[i] = pf_mix(x, wet, s->w);
    }
}

/* the INSERT at rest at once (mix_part: TYPE turned OFF while the part was silent, its fade never ran) */
static __attribute__((noinline)) void ins_rest(track_t *t)
{
    memset(&ins[(uint32_t)(t - trk) % NTRK], 0, sizeof(ins_t));
    t->ins_run = 0;
}

/* the track's INSERT on its block b (mix_part, mix_spread): nothing while TYPE is OFF or MIX is 0 and faded */
static __attribute__((noinline)) void track_insert(track_t *t, int32_t *b, uint32_t n)
{
    ins_t *s = &ins[(uint32_t)(t - trk) % NTRK];
    int32_t ty = clamp(t->p[P_ITYPE], 0, IT_N - 1), tw;
    if (s->type != ty && !s->w)                         /* faded out: the new type from rest */
        s->type = (uint8_t)ty;
    tw = s->type == ty && ty ? ins_mixq(t->p[P_IMIX]) : 0;
    if (!s->w) {
        if (!tw) {
            t->ins_run = 0;
            return;                                     /* dry: bit for bit */
        }
        memset(s, 0, sizeof *s);                        /* starting: no stale line or filter */
        s->type = (uint8_t)ty;
    }
    if (s->type == IT_WOBBLE)
        ins_wobble(s, t, b, n, tw);
    else if (s->type == IT_OCTAVER)
        ins_octaver(s, t, b, n, tw);
    else if (s->type == IT_OVERDRIVE)
        ins_overdrive(s, t, b, n, tw);
    else if (s->type == IT_PANNER)
        ins_panner(s, t, b, n, tw);
    else if (s->type >= IT_PHASER && s->type <= IT_CHORUS)
        ins_swept(s, t, b, n, tw);
    else
        ins_drive(s, t, b, n, tw);
    t->ins_run = s->w != 0;                             /* (mix_part calls again while it fades) */
}

/* one block of the whole mix (shared with hostsim.c): events -> each part (with its modulation matrix)
 * -> dist -> INSERT -> SLICER -> level / pan / sends -> buses -> master; out: stereo Q15 */
static void events_block(uint32_t n);                    /* seq.c */
static int32_t send_c[CTL], send_d[CTL], send_r[CTL], wet[CTL], mix_l[CTL], mix_r[CTL];

/* SPREAD (#148): a POLY or UNISON part whose SPRD is above 0. Its voices start left and right of PAN in turn (voice.c
 * voice_start; UNISON's detuned voices alternate), at PAN -/+ SPRD / 2 (SPRD 127: hard left and right), with the pan
 * law PAN has (the far side down, the near one as it is). track_render gives every voice (b, as always) and the left
 * ones (spread_buf); here d = left - right, the side signal, so for a pair of pans L = b (gla + glb) / 2 + d (gla - glb)
 * / 2 (R alike): the mono sum is b's, the level of a centre pan less by SPRD / 256 at most. b goes through DIST, the
 * SLICER and the FX layer's mute key as always; d gets the SLICER's gate and the mute's ramp (slicer_track_sd,
 * perf_mute_sd) and passes DIST by (the spread of a distorted chord is its voices' clean difference). The sends
 * take b, mono, as before. SPRD 0, MONO or LEGATO: mix_part's own loop, bit for bit as before. The cost: a block's
 * clear and sum of spread_buf, the side and a wider mix loop, per part; per voice none (it picks its buffer) */
static __attribute__((noinline)) void mix_spread(track_t *t, int32_t *b, uint32_t n)
{
    int32_t *d = spread_buf;
    uint32_t i;
    int32_t lvl = LEVEL_Q12[t->p[P_LEVEL] & 127], pan = t->p[P_PAN], s = (t->p[P_SPRD] + 1) >> 1;
    int32_t pa = clamp(pan - s, -64, 63), pb = clamp(pan + s, -64, 63);
    int32_t gla = 4096 - (pa > 0 ? pa * 64 : 0), gra = 4096 + (pa < 0 ? pa * 64 : 0);
    int32_t glb = 4096 - (pb > 0 ? pb * 64 : 0), grb = 4096 + (pb < 0 ? pb * 64 : 0);
    int32_t glm = (gla + glb) >> 1, grm = (gra + grb) >> 1, gld = (gla - glb) >> 1, grd = (gra - grb) >> 1;
    int32_t c = t->p[P_CHOR] * 258, dl = t->p[P_DLY] * 258, r = t->p[P_REV] * 258, pk = t->peak;
    int32_t xmax = c > dl ? c : dl;
    xmax = 0x7FFFFFFF / ((xmax > r ? xmax : r) | 1);
    for (i = 0; i < n; i++)
        d[i] = (d[i] << 1) - b[i];                      /* left - right */
    track_duck_spread(t, b, d, n);
    if (t->p[P_ITYPE] | t->ins_run)
        track_insert(t, b, n);                          /* (the mono sum, as DIST) */
    slicer_track_sd(t, b, d, n);
    if ((pf.mute >> (t - trk)) & 1u)
        perf_mute_sd((uint32_t)(t - trk), b, d, n);
    for (i = 0; i < n; i++) {
        int32_t x = ((b[i] >> 2) * lvl) >> 10, a = x < 0 ? -x : x, y = ((d[i] >> 2) * lvl) >> 10;
        int32_t xs = clamp(x, -xmax, xmax);
        if (a > pk)
            pk = a;
        if (c)
            send_c[i] += mulq15(xs, c);
        if (dl)
            send_d[i] += mulq15(xs, dl);
        if (r)
            send_r[i] += mulq15(xs, r);
        mix_l[i] += ((x * glm) >> 12) + ((y * gld) >> 12);
        mix_r[i] += ((x * grm) >> 12) + ((y * grd) >> 12);
    }
    t->peak = pk;
}

/* one synth part into the dry mix and the sends; a part with no voice sounding costs
 * the LFO tick and a cleared buffer only (after the DIST tail has run out) */
static void mix_part(track_t *t, uint32_t n)
{
    int32_t *b = part_buf;
    uint32_t i;
    mod_begin(t);                                       /* the matrix's per-block values into t->p (mod.c) */
    lfo_block_begin(t);                                 /* the LFO's per-block destinations into t->p (voice.c) */
    spread_on = t->p[P_SPRD] > 0 && (trk_vmode(t) == V_POLY || trk_vmode(t) == V_UNISON);   /* (SPREAD, mix_spread) */
    if (track_render(t, b, n))
        t->tail = t->p[P_ITYPE] ? 64 : 16;              /* blocks of INSERT state to run out after the last voice */
    else if ((!t->tail || !t->p[P_ITYPE] || !--t->tail) && !slicer_busy(t)) {
        slicer_track(t, 0, n);                          /* (the SLICER's step clock runs on) */
        if (t->ins_run && !t->p[P_ITYPE])
            ins_rest(t);                                /* TYPE OFF while silent: no fade-out left for the next note */
        lfo_block_end(t);
        if (mod.on)
            mod_end(t);
        return;
    }
    if (spread_on)
        mix_spread(t, b, n);
    else {
        track_duck(t, b, n);
        if (t->p[P_ITYPE] | t->ins_run)
            track_insert(t, b, n);                      /* the INSERT (1.5): off, nothing */
        slicer_track(t, b, n);                          /* slicer.c: before the level, pan and sends */
        if ((pf.mute >> (t - trk)) & 1u)
            perf_mute((uint32_t)(t - trk), b, n);       /* perform.c: a black key in the FX layer */
    }
    if (!spread_on) {                                   /* (the mix's values read after the calls: none is held over
                                                         * them, no spill in the loop: the ISR's cost as before 1.5) */
        int32_t lvl = LEVEL_Q12[t->p[P_LEVEL] & 127], pan = t->p[P_PAN];
        int32_t gl = 4096 - (pan > 0 ? pan * 64 : 0), gr = 4096 + (pan < 0 ? pan * 64 : 0);
        int32_t c = t->p[P_CHOR] * 258, d = t->p[P_DLY] * 258, r = t->p[P_REV] * 258, pk = t->peak;
        int32_t xmax = c > d ? c : d;
        xmax = 0x7FFFFFFF / ((xmax > r ? xmax : r) | 1);   /* sends: loud chords at a high LEVEL */
        for (i = 0; i < n; i++) {
            int32_t x = ((b[i] >> 2) * lvl) >> 10, a = x < 0 ? -x : x;   /* pre-shift: 8 loud voices */
            int32_t xs = clamp(x, -xmax, xmax);         /* sends: mulq15 would overflow */
            if (a > pk)
                pk = a;
            if (c)
                send_c[i] += mulq15(xs, c);
            if (d)
                send_d[i] += mulq15(xs, d);
            if (r)
                send_r[i] += mulq15(xs, r);
            mix_l[i] += (x * gl) >> 12;
            mix_r[i] += (x * gr) >> 12;
        }
        t->peak = pk;
    }
    if (pf.thr)
        perf_throw(t, b, send_d, send_r, n);            /* perform.c: REV / ECHO THROW (1.5.1), the sends towards full */
    lfo_block_end(t);                                   /* the LFO's per-block values back */
    if (mod.on)
        mod_end(t);                                     /* the stored values back */
}

/* the HOME oscilloscope (ui_graph.c graph_scope): every other sample of the left channel. MENU > DISPLAY > SCOPE (1.2,
 * Discussion #165): OUT (0, the default) what goes out, after MASTER (audio.c audio_block, before the click); MIX the
 * mix before MASTER (and before the FX layer, SPEAKER EQ and the limiter), at the level MASTER at its top gives, so its
 * size does not follow the volume. The click is in neither */
#define SCOPE_N 1024u                          /* 1.8.8: 2048 original samples (~46 ms) of every other left sample */
#define SCOPE_WIN 512u                         /* latest ~23 ms window for the mountain-range scope (ui_graph.c) */
#define SCOPE_FRAMES 9u
#define SCOPE_PTS 64u
static int16_t scope_buf[SCOPE_N] __attribute__((section(".pool")));
static uint32_t scope_w;
static volatile uint8_t scope_mix;
static __attribute__((noinline)) void scope_take_mix(uint32_t n)
{
    uint32_t i;
    for (i = 1; i < n; i += 2u)                         /* (((x >> 2) * MASTER_FULL) >> 10 is x) */
        scope_buf[scope_w++ & (SCOPE_N - 1u)] = (int16_t)clamp(mix_l[i] + wet[i], -32767, 32767);
}

/* 1.8.8.x: master output filter (combo low-pass / high-pass sweep) + resonance, after the master chain and
 * the FX layer, before the scope/USB/DAC. P_MFILT (global, mirrored in every track) is -64..63: 0 bypass,
 * negative sweeps the low-pass down, positive sweeps the high-pass up; P_MRES 0..127 is the resonance.
 * The per-block LFO destinations and the knob macros add to the stored values here. 0/0 stays bit-identical. */
#define MF_LOW (28 << 8)        /* ~114 Hz at the low end of the sweep */
#define MF_TOP (126 << 8)       /* ~15 kHz when open */
static struct {
    int32_t lc, hc, la, ha, reso;
    tsvf_t lp, hp;
    int32_t lz[4], hz[4];
} mf = { .lc = MF_TOP, .hc = MF_LOW };
static inline int32_t mf_tsvf(int32_t x, int32_t *ic1, int32_t *ic2, const tsvf_t *c, int32_t kd, int hp)
{
    int32_t v3 = x - *ic2;
    int32_t v1 = (c->a1 * *ic1 + c->a2 * v3) >> 13;
    int32_t v2 = *ic2 + ((c->a2 * *ic1 + c->a3 * v3) >> 13);
    *ic1 = clamp(2 * v1 - *ic1, -150000, 150000);
    *ic2 = clamp(2 * v2 - *ic2, -150000, 150000);
    return hp ? x - ((kd * v1) >> 12) - v2 : v2;
}
static __attribute__((noinline)) void master_macro_off(int32_t *fo, int32_t *ro)
{
    int32_t f = 0, r = 0;
    for (uint32_t m = 0; m < NMACROS; m++) {
        const macro_t *mc = &loom_macros[m];
        uint32_t s = mc->src;
        if (!s || s >= MS_N)
            continue;
        int32_t x;
        if (s == MS_KNOB) {
            x = (int32_t)mc->val * 258;
        } else {
            const track_t *st = &trk[m < NTRK ? m : 0];
            x = mod_tsrc(st, s, mulq15(st->lfo_val, st->lfo_fade));
        }
        for (uint32_t d = 0; d < NMACRO_DESTS; d++) {
            const macro_dest_t *dst = &mc->dest[d];
            if (!dst->amt || (dst->dest != MACRO_DEST_MFILTER && dst->dest != MACRO_DEST_MRESO))
                continue;
            if (dst->dest == MACRO_DEST_MFILTER) {
                int32_t xx = s == MS_KNOB ? (x - 16384) * 2 : x;   /* knob centre = bypass, 0..127 sweeps LP -> HP */
                f += (((xx * dst->amt) >> 6) * (TP[P_MFILT].max - TP[P_MFILT].min)) >> 15;
            } else {
                r += (((x * dst->amt) >> 6) * (TP[P_MRES].max - TP[P_MRES].min)) >> 15;
            }
        }
    }
    *fo = f;
    *ro = r;
}
static __attribute__((noinline)) void master_filter_block(int32_t *out, uint32_t n)
{
    int32_t fo, ro;
    master_macro_off(&fo, &ro);
    int32_t v = clamp((int32_t)trk[0].p[P_MFILT] + fo + master_lfo_off[0], TP[P_MFILT].min, TP[P_MFILT].max);
    int32_t res = clamp((int32_t)trk[0].p[P_MRES] + ro + master_lfo_off[1], TP[P_MRES].min, TP[P_MRES].max);
    mf.reso += clamp(res - mf.reso, -4, 4);
    int32_t vp = v < 0 ? v * 100 / 64 : v * 100 / 63;
    int32_t lt = MF_TOP, ht = MF_LOW;
    if (vp < 0)
        lt = MF_TOP + vp * (MF_TOP - MF_LOW) / 100;
    else if (vp > 0)
        ht = MF_LOW + vp * (MF_TOP - MF_LOW) / 100;
    mf.lc += clamp(lt - mf.lc, -384, 384);
    mf.hc += clamp(ht - mf.hc, -384, 384);
    int32_t lon = (vp < 0 || mf.lc < MF_TOP) ? 32768 : 0;
    int32_t hon = (vp > 0 || mf.hc > MF_LOW) ? 32768 : 0;
    mf.la += clamp(lon - mf.la, -SL_SLOPE, SL_SLOPE);
    mf.ha += clamp(hon - mf.ha, -SL_SLOPE, SL_SLOPE);
    if (!mf.la && !mf.ha) {
        mf.lz[0] = mf.lz[1] = mf.lz[2] = mf.lz[3] = 0;
        mf.hz[0] = mf.hz[1] = mf.hz[2] = mf.hz[3] = 0;
        return;
    }
    int32_t kd = 4096 - mf.reso * 3504 / 127;      /* Q12 damping: 1.0 clean .. 0.145 resonant */
    tsvf_coef_k(&mf.lp, mf.lc, kd);
    tsvf_coef_k(&mf.hp, mf.hc, kd);
    for (uint32_t i = 0; i < n; i++) {
        int32_t l = out[2u * i], r = out[2u * i + 1u];
        if (mf.la) {
            int32_t fl = mf_tsvf(l, &mf.lz[0], &mf.lz[1], &mf.lp, kd, 0);
            int32_t fr = mf_tsvf(r, &mf.lz[2], &mf.lz[3], &mf.lp, kd, 0);
            l = pf_mix(l, fl, mf.la);
            r = pf_mix(r, fr, mf.la);
        }
        if (mf.ha) {
            int32_t fl = mf_tsvf(l, &mf.hz[0], &mf.hz[1], &mf.hp, kd, 1);
            int32_t fr = mf_tsvf(r, &mf.hz[2], &mf.hz[3], &mf.hp, kd, 1);
            l = pf_mix(l, fl, mf.ha);
            r = pf_mix(r, fr, mf.ha);
        }
        out[2u * i] = softclip(l);
        out[2u * i + 1u] = softclip(r);
    }
}

/* the master with the FX layer's effects between its level and master_out (perform.c) */
static __attribute__((noinline)) void perf_master(int32_t *out, uint32_t n)
{
    uint32_t i;
    int32_t mg = fx_usb_fixed ? MASTER_FULL : (int32_t)song.master_q12;   /* (USB LEVEL FIXED: MASTER after) */
    for (i = 0; i < n; i++) {
        mix_l[i] = (((mix_l[i] + wet[i]) >> 2) * mg) >> 10;
        mix_r[i] = (((mix_r[i] + wet[i]) >> 2) * mg) >> 10;
    }
    perf_block(mix_l, mix_r, n);
    for (i = 0; i < n; i++) {
        int32_t l = mix_l[i], r = mix_r[i];
        master_out(&l, &r);
        out[2u * i] = l;
        out[2u * i + 1u] = r;
    }
}

static void mix_block(int32_t *out, uint32_t n)
{
    uint32_t i;
    int perf;
    int32_t mg = fx_usb_fixed ? MASTER_FULL : (int32_t)song.master_q12;   /* (USB LEVEL FIXED: MASTER after) */
    sidechain_tick(n);
    master_lfo_reset();                                 /* the LFO destinations of the master filter/resonance */
    for (i = 0; i < n; i++)
        send_c[i] = send_d[i] = send_r[i] = mix_l[i] = mix_r[i] = 0;
    events_block(n);
    perf = perf_begin(n);                               /* the FX hold layer at work (perform.c) */
    for (i = 0; i < NTRK; i++)
        mix_part(&trk[i], n);
    if (perf)
        perf_pre(mix_l, mix_r, send_d, send_r, n);
    fx_buses(send_c, send_d, send_r, wet, n);
    /* Master Send FX Ducking: ducks Reverb and Tape Delay send returns during drum hits */
    if (song.sc[2] > 0 && (sc_state.prev_env || sc_state.env)) {
        int32_t fx_duck_amt = song.sc[2];
        int32_t e_start = sc_state.prev_env;
        int32_t e_end = sc_state.env;
        for (i = 0; i < n; i++) {
            int32_t e = e_start + (((e_end - e_start) * (int32_t)i) >> 6);
            int32_t red = (fx_duck_amt * e) >> 7;
            int32_t gain = 32768 - red;
            wet[i] = (wet[i] * gain) >> 15;
            if (hl.side)
                rev_side[i] = (rev_side[i] * gain) >> 15;
            fx.dly_side[i] = (fx.dly_side[i] * gain) >> 15;
        }
    }
    if (hl.side)
        rev_side_mix(mix_l, mix_r, n);                  /* HALL: stereo */
    if (song.g[G_DMIX] > 0) {
        for (i = 0; i < n; i++) {
            mix_l[i] += fx.dly_side[i];
            mix_r[i] -= fx.dly_side[i];
        }
    }
    if (scope_mix)
        scope_take_mix(n);
    if (perf) {
        perf_master(out, n);
    } else {
        for (i = 0; i < n; i++) {
            int32_t l = (((mix_l[i] + wet[i]) >> 2) * mg) >> 10;
            int32_t r = (((mix_r[i] + wet[i]) >> 2) * mg) >> 10;
            master_out(&l, &r);
            out[2u * i] = l;
            out[2u * i + 1u] = r;
        }
    }
    master_filter_block(out, n);
}

/* the synth master's state used to be plain file-scope variables (the host tests still poke them to
 * reset a run): keep those names as aliases of master_tone */
#define lim_env master_tone.lim_env
static inline int32_t spk_bass(int32_t m) { return spk_bass_tone(m, &master_tone); }
#define lce master_tone.lce
#define dc_l master_tone.dc_l
#define dc_r master_tone.dc_r
#define dce_l master_tone.dce_l
#define dce_r master_tone.dce_r
#define lc_l1 master_tone.lc_l1
#define lc_l2 master_tone.lc_l2
#define lc_r1 master_tone.lc_r1
#define lc_r2 master_tone.lc_r2
#define sb_lp1 master_tone.sb_lp1
#define sb_lp2 master_tone.sb_lp2
#define sb_lp3 master_tone.sb_lp3
#define sb_lp4 master_tone.sb_lp4
#define sb_env master_tone.sb_env
#define sb_h1 master_tone.sb_h1
#define sb_h2 master_tone.sb_h2
#define sb_hl master_tone.sb_hl

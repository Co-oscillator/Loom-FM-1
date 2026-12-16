/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* I2S output (ALNK0 -> external codec) and the
 * audio ISR: per half buffer, blocks of CTL samples: mix_block (fx.c: events ->
 * each synth part -> dist -> level / pan -> sends -> buses -> master) -> USB audio (uac_tap) -> the metronome's
 * click (click.c, the DAC only) -> 24-bit stereo. */
/* registers: hal/fm1_audio.h */
#define HALF_WORDS (HALF_FRAMES * 2u)
#define DAC_TICKS 544u            /* TIMER4 ticks per I2S frame (24 MHz / 44,117.6 Hz) */
#define CPU_AVG (4096u / HALF_FRAMES)   /* halves the load meter averages: ~93 ms whatever the half */
#define OUT_SHIFT 7               /* Q15 -> 24-bit, -6 dBFS ceiling (M0f ran clean at -18 dBFS) */

static int32_t abuf[2u * HALF_WORDS] __attribute__((aligned(4)));

/* diagnostics, kept across resets and UBOOT entry: read with `fm1t memr` */
#define DBG_MAGIC 0x44424731u                       /* "DBG1" */
struct felucca_dbg {
    uint32_t magic, halves, max_us, nested, in_audio, late, timer_irqs, ui_frames;
    uint32_t last_us, cpu_q8, boots;
    uint32_t stage, page, home;           /* where the main loop is (breadcrumbs) */
    uint32_t prev_stage, prev_page, prev_home, prev_rst, prev_frames;   /* as found at boot */
} felucca_dbg __attribute__((section(".noinit")));
static volatile uint32_t audio_halves, audio_max_us;
static volatile uint32_t t5_nested_ticks;              /* TIMER4 ticks TIMER5 spent nested in this ISR (main.c) */
static uint32_t audio_cpu_rem;                         /* keep the fractional IIR step: no low-load bias */

#if FELUCCA_UAC_OUT
/* Control-surface mode: mix the host's USB audio (UAC OUT, 44.1 kHz stereo) into the DAC
 * output. The host is asynchronous to the I2S clock (44,117.6 Hz): linear interpolation at
 * 44100/44117.6 consumes the ring at the host rate; an elastic band resyncs on long drift.
 * The USB capture tap (uac_tap) runs before this, so host audio never loops back to the host. */
static void usb_audio_out_mix(int32_t *out, uint32_t n)
{
    uint32_t i;
    int32_t mg;
    if (!ctl_surface || uac_out.sink != 2u)
        return;
    mg = (int32_t)song.master_q12;                      /* MASTER, Q12 (same as the DAC path) */
    for (i = 0; i < n; i++) {
        uint32_t w = uac_out.w;
        int32_t l = 0, r = 0;
        if (!uac_out.play_prime) {
            if (w - uac_out.r < UAC_OUT_PRIME) {
                uac_out.last_l = uac_out.last_r = 0;
                continue;                               /* priming: silence until the cushion is in */
            }
            uac_out.play_pos = (w - UAC_OUT_PRIME) << 16;
            uac_out.r = w - UAC_OUT_PRIME;
            uac_out.play_prime = 1;
        }
        {
            uint32_t pos = uac_out.play_pos, ip = pos >> 16u, avail = w - ip, frac = pos & 0xFFFFu;
            if (!avail) {
                uac_out.underruns++;
                l = uac_out.last_l;
                r = uac_out.last_r;                     /* repeat the last frame (clock slip / startup) */
            } else {
                uint32_t f = uac_out_ring[ip & (UAC_OUT_N - 1u)];
                int32_t l0 = (int16_t)f, r0 = (int16_t)(f >> 16);
                if (frac && avail >= 2u) {
                    uint32_t f2 = uac_out_ring[(ip + 1u) & (UAC_OUT_N - 1u)];
                    int32_t l1 = (int16_t)f2, r1 = (int16_t)(f2 >> 16);
                    l = l0 + (((l1 - l0) * (int32_t)frac) >> 16);
                    r = r0 + (((r1 - r0) * (int32_t)frac) >> 16);
                } else {
                    l = l0;
                    r = r0;
                }
                uac_out.last_l = (int16_t)l;
                uac_out.last_r = (int16_t)r;
                pos += UAC_OUT_INC;
                ip = pos >> 16u;
                if (w >= ip && w - ip > UAC_OUT_PRIME + 1024u) {   /* too much backlog: resync (~32 ms) */
                    uac_out.skips++;
                    pos = (w - UAC_OUT_PRIME) << 16;
                    ip = w - UAC_OUT_PRIME;
                }
                uac_out.play_pos = pos;
                uac_out.r = ip;
            }
        }
        {
            int32_t sl = (l * mg) >> 12, sr = (r * mg) >> 12;
            int32_t ol = out[2u * i] + sl, or_ = out[2u * i + 1u] + sr;
            out[2u * i] = ol > 32767 ? 32767 : ol < -32768 ? -32768 : ol;
            out[2u * i + 1u] = or_ > 32767 ? 32767 : or_ < -32768 ? -32768 : or_;
        }
    }
}
#endif

static void audio_block(int32_t *out, uint32_t n)       /* mix (fx.c), then Q15 -> 24 bit */
{
    uint32_t i;
    mix_block(out, n);
#if FELUCCA_UAC
    uac_tap(out, n);                                    /* the USB audio input: the same master output */
#endif
    if (fx_usb_fixed)                                   /* USB LEVEL FIXED: USB took the full level, the DAC */
        usb_fixed_dac(out, n);                          /* (speaker, headphones) gets MASTER's (fx.c) */
#if FELUCCA_UAC_OUT
    usb_audio_out_mix(out, n);                          /* control-surface mode: host USB audio -> DAC */
#endif
    if (!scope_mix)                                     /* the HOME scope (SCOPE OUT): the music, before the click */
        for (i = 1; i < n; i += 2u)                     /* (MIX: fx.c mix_block took it) */
            scope_buf[scope_w++ & (SCOPE_N - 1u)] = (int16_t)out[2u * i];
    click_render(out, n);                               /* the metronome (click.c): the DAC only, not USB */
    for (i = 0; i < n; i++) {
        out[2u * i] *= 1 << OUT_SHIFT;
        out[2u * i + 1u] *= 1 << OUT_SHIFT;
    }
}

/* Overload: two halves in a row above 85 % (the render plus TIMER5 nested in it), fade one voice over the
 * next block, and one more each half while it lasts. Keep each part's
 * lowest POLY note and MONO / LEGATO / UNISON lead, as the shared budget does. */
static volatile uint8_t shed_req;
static uint8_t shed_over;                              /* bit k: the half k halves ago was over 85 % */
#define SHED_TICKS ((HALF_FRAMES * 1000000u / FS) * 85u / 100u * FM1_TICKS_PER_US)   /* 85 % of a half */
static uint32_t shed_count;

/* end of a half: all = its ticks, TIMER5 nested in it included -> the render alone in us. The deadline sees
 * both; shed after 2 overloaded halves in a row (out of line: keeps the ISR's render loops as they were) */
static __attribute__((noinline)) uint32_t shed_check(uint32_t all)
{
    shed_over = (uint8_t)(shed_over << 1 | (all > SHED_TICKS));
    if ((shed_over & 3u) == 3u)
        shed_req = 1;
    return (all - t5_nested_ticks) / FM1_TICKS_PER_US;
}

static void shed_voice(void)
{
    uint32_t p, i;
    voice_t *best = 0;
    for (p = 0; p < NPART; p++)
        for (i = 0; i < NVOICE; i++) {
            voice_t *v = &trk[p].v[i];
            if (v->active && !v->gate && v->stage != 4u && (!best || v->env < best->env))
                best = v;
        }
    if (best) {
        voice_kill(best);
        shed_count++;
        return;
    }
    for (p = 0; p < NPART; p++) {
        const track_t *t = &trk[p];
        uint32_t mode = trk_vmode(t), low = mode == V_POLY ? lowest_held(t) : 0u;
        for (i = 0; i < NVOICE; i++) {
            voice_t *v = &trk[p].v[i];
            if (v->active && v->gate && v->stage != 4u &&
                ((mode == V_POLY && i != low) || (mode != V_POLY && i > 0u))) {
                if (!best || v->age < best->age)
                    best = v;
            }
        }
    }
    if (best) {
        voice_kill(best);
        shed_count++;
    }
}

void fm1_alnk0_irq(void)                       /* via isr_alnk0 (hal/fm1_isr.S) */
{
    uint8_t p;
    uint32_t t0;
    felucca_dbg.in_audio = 1;                   /* first: TIMER5 nests from here on (main.c) */
    p = fm1_audio_pending();
    t0 = fm1_ticks();
    t5_nested_ticks = 0;
    fm1_audio_ack_aux(p);
    if (p & FM1_AUDIO_HALF) {
        uint32_t half = fm1_audio_free_half(), b, us;
        int32_t *o = &abuf[half * HALF_WORDS];
        if (shed_req) {
            shed_req = 0;
            shed_voice();
        }
#if FELUCCA_UAC
        uac_render_start();
#endif
        for (b = 0; b < HALF_FRAMES; b += CTL) {
#ifdef FM1_INPUT_LAT
            kb_out_tick = t0 + (HALF_FRAMES + b) * DAC_TICKS;   /* when this block plays (seq.c kb_lat) */
#endif
            audio_block(o + 2u * b, CTL);
        }
        fm1_audio_ack_half();
        audio_halves++;
        us = shed_check(fm1_ticks() - t0);
        if (us > audio_max_us)
            audio_max_us = us;
        {
            uint32_t load = song.cpu_q8 * (CPU_AVG - 1u) + (us * 256u) / (HALF_FRAMES * 1000000u / FS) + audio_cpu_rem;
            song.cpu_q8 = load / CPU_AVG;
            audio_cpu_rem = load % CPU_AVG;
        }
        if (fm1_audio_free_half() != half)
            felucca_dbg.late++;                         /* the DMA moved on while we rendered */
        felucca_dbg.halves++;
        felucca_dbg.last_us = us;
        if (us > felucca_dbg.max_us)
            felucca_dbg.max_us = us;
        felucca_dbg.cpu_q8 = song.cpu_q8;
    }
    felucca_dbg.in_audio = 0;
}
extern void isr_alnk0(void);

static void audio_init(void)                   /* codec and ALNK0 bring-up (fm1_audio.h) */
{
    uint32_t i;
    for (i = 0; i < 2u * HALF_WORDS; i++)
        abuf[i] = 0;
    fm1_audio_init(abuf, HALF_WORDS, isr_alnk0, 3);
}

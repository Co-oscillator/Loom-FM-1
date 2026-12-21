/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Host test of the USB audio OUT pass-through (usb.c UAC OUT ring + audio.c usb_audio_out_mix):
 * the 44.1 -> 44.1176 kHz polyphase FIR resampler's quality and stereo channels, the master-chain
 * routing / sink and mode gating, and the fill controller against a slow host clock. No hardware. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#define FELUCCA_UAC 1
#define FELUCCA_UAC_OUT 1
#define main hostsim_main
#include "hostsim.c"
#undef main

#define FM1_AUDIO_HALF 0x80u
#define FM1_TICKS_PER_US 1u
static uint32_t fm1_ticks(void) { return 0; }
static uint8_t fm1_audio_pending(void) { return 0; }
static void fm1_audio_ack_aux(uint8_t p) { (void)p; }
static uint32_t fm1_audio_free_half(void) { return 0; }
static void fm1_audio_ack_half(void) {}
static void fm1_audio_init(int32_t *b, uint32_t n, void (*isr)(void), uint32_t p)
{ (void)b; (void)n; (void)isr; (void)p; }
void isr_alnk0(void) {}
#include "../firmware/src/audio.c"

static int fails;
static void check(const char *what, int ok)
{
    printf("usb_out: %-76s %s\n", what, ok ? "ok" : "FAIL");
    fails += !ok;
}

#define FS_IN 44100.0
#define FS_OUT (24000000.0 / 544.0)

static int16_t sine16(double freq, uint32_t idx, double amp)
{
    double v = amp * 32767.0 * sin(2.0 * 3.14159265358979323846 * freq * (double)idx / FS_IN);
    return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
}

static void reset_pass(void)
{
    memset(uac_out_ring, 0, sizeof uac_out_ring);
    memset(&uac_out, 0, sizeof uac_out);
    ctl_surface = 1;
    uac_out_sink(2);
    uac_out.alt = 1;
    song.master_q12 = 4096;
    fx_lowcut = 0;
    fx_usb_fixed = 0;
}

/* feed n generated stereo frames through the real UAC OUT packet ring */
static uint32_t g_in_idx;
static void feed_frames(uint32_t n, double freq_l, double freq_r, double amp)
{
    while (n) {
        uint32_t k = n > 32u ? 32u : n, i;
        uint8_t pkt[128];
        for (i = 0; i < k; i++) {
            int16_t l = sine16(freq_l, g_in_idx + i, amp);
            int16_t r = sine16(freq_r, g_in_idx + i, amp);
            pkt[4u * i] = (uint8_t)l;
            pkt[4u * i + 1u] = (uint8_t)((uint16_t)l >> 8);
            pkt[4u * i + 2u] = (uint8_t)r;
            pkt[4u * i + 3u] = (uint8_t)((uint16_t)r >> 8);
        }
        uac_out_take(pkt, 4u * k);
        g_in_idx += k;
        n -= k;
    }
}

static double fir_snr(double freq_l, double freq_r, double amp, double *snr_r)
{
    uint32_t i, k;
    double el = 0.0, rl = 0.0, er = 0.0, rr = 0.0;
    for (i = 0; i < UAC_OUT_N; i++)
        uac_out_ring[i] = (uint32_t)(uint16_t)sine16(freq_l, i, amp) |
                          (uint32_t)(uint16_t)sine16(freq_r, i, amp) << 16;
    {
        uint32_t pos = 32u << 16;
        for (k = 0; k < 1500u; k++) {
            int32_t yl, yr;
            double t = (double)pos / 65536.0 / FS_IN;
            double il = amp * 32767.0 * sin(2.0 * 3.14159265358979323846 * freq_l * t);
            double ir = amp * 32767.0 * sin(2.0 * 3.14159265358979323846 * freq_r * t);
            uac_out_fir(&yl, &yr, pos >> 16, pos & 0xFFFFu);
            if (k >= 64u) {
                double dl = yl - il, dr = yr - ir;
                el += dl * dl; rl += il * il;
                er += dr * dr; rr += ir * ir;
            }
            pos += UAC_OUT_INC;
        }
    }
    if (snr_r) *snr_r = 10.0 * log10(rr / (er + 1e-12));
    return 10.0 * log10(rl / (el + 1e-12));
}

static void test_fir(void)
{
    static const double freqs[] = {1000.0, 5000.0, 10000.0, 15000.0};
    static const double mins[] = {65.0, 55.0, 48.0, 40.0};
    uint32_t i;
    int ok = 1;
    double sr;
    for (i = 0; i < sizeof freqs / sizeof freqs[0]; i++) {
        double snr = fir_snr(freqs[i], freqs[i], 0.5, &sr);
        if (snr < mins[i] || sr < mins[i]) ok = 0;
    }
    check("polyphase FIR resamples 44.1 -> 44.1176 kHz cleanly (1/5/10/15 kHz)", ok);
    {
        double sl = fir_snr(1000.0, 15000.0, 0.8, &sr);
        check("stereo channels resample independently, full-scale peaks do not overflow",
              sl > 50.0 && sr > 35.0);
    }
}

static void test_pass_through(void)
{
    int32_t out[2u * CTL];
    uint32_t b, i;
    double rms = 0.0;
    int nz = 0;
    reset_pass();
    /* prime: 512 frames (16 packets of 32) */
    g_in_idx = 0;
    feed_frames(512, 1000.0, 1000.0, 0.25);
    song.master_q12 = 2048;                             /* -6 dB: input 8192 -> about 4096 pre-softclip */
    for (b = 0; b < 2600u; b++) {                       /* > 65536 input frames (covers the old Q16 wrap) */
        feed_frames(CTL, 1000.0, 1000.0, 0.25);         /* host packets of the last frame slot */
        memset(out, 0, sizeof out);
        usb_audio_out_mix(out, CTL);
        for (i = 0; i < 2u * CTL; i++)
            if (out[i] > 32767 || out[i] < -32768) nz = 1;
        if (b >= 2200u) {
            for (i = 0; i < 2u * CTL; i++) rms += (double)out[i] * out[i];
            for (i = 0; i < 2u * CTL; i++) if (out[i] != 0) { nz |= 2; break; }
        }
    }
    rms = sqrt(rms / (double)(2u * 400u * CTL));
    check("host audio passes through into the DAC path, scaled by MASTER, past 65536 frames",
          nz == 2 && rms > 2300.0 && rms < 3100.0);
    check("pass-through stays locked (no underrun / resync with a nominal host)", uac_out.underruns == 0u && uac_out.skips == 0u);

    /* mode / sink gating */
    reset_pass();
    ctl_surface = 0;
    memset(out, 0, sizeof out);
    uac_out.w = 600u;
    usb_audio_out_mix(out, CTL);
    int silent = 1;
    for (i = 0; i < 2u * CTL; i++) silent &= out[i] == 0;
    check("no pass-through while control-surface mode is off", silent);
    reset_pass();
    uac_out_sink(1u);                                   /* sampling sink */
    uac_out.w = 600u;
    memset(out, 0, sizeof out);
    usb_audio_out_mix(out, CTL);
    silent = 1;
    for (i = 0; i < 2u * CTL; i++) silent &= out[i] == 0;
    check("no pass-through while the sink is not 2", silent);
}

static void test_fill_control(void)
{
    int32_t out[2u * CTL];
    uint32_t b;
    double ratio = FS_IN / FS_OUT * (1.0 - 100e-6);     /* host 100 ppm slow */
    double acc = 0.0;
    reset_pass();
    song.master_q12 = 4096;
    g_in_idx = 0;
    feed_frames(512, 1000.0, 1000.0, 0.2);
    for (b = 0; b < 4000u; b++) {
        acc += ratio * CTL;
        while (acc >= 1.0) {
            feed_frames(1u, 1000.0, 1000.0, 0.2);
            acc -= 1.0;
        }
        memset(out, 0, sizeof out);
        usb_audio_out_mix(out, CTL);
    }
    check("fill controller tracks a 100 ppm slow host without underruns or resync",
          uac_out.underruns == 0u && uac_out.skips == 0u &&
          uac_out.play_adj <= 0 && uac_out.play_adj >= -32 && out[0] != 0);
}

static void test_scope_usb(void)
{
    int32_t out[2u * CTL];
    uint32_t b, i;
    int16_t pk = 0;
    memset(trk, 0, sizeof trk);
    memset(&song, 0, sizeof song);
    memset(&chain, 0, sizeof chain);
    host_tracks_init();
    reset_pass();                                       /* control surface, sink 2, MASTER full */
    scope_mix = 0;
    scope_w = 0;
    memset(scope_buf, 0, sizeof scope_buf);
    g_in_idx = 0;
    feed_frames(512, 440.0, 440.0, 0.5);                /* prime the UAC OUT ring */
    for (b = 0; b < 80u; b++) {
        feed_frames(CTL, 440.0, 440.0, 0.5);
        memset(out, 0, sizeof out);
        audio_block(out, CTL);                          /* local synth muted; pass-through mixed into DAC */
    }
    for (i = 0; i < SCOPE_N; i++) {
        int32_t v = scope_buf[i] < 0 ? -scope_buf[i] : scope_buf[i];
        if (v > pk) pk = (int16_t)v;
    }
    check("USB audio pass-through is captured by the HOME scope buffer (SCOPE OUT)",
          scope_w == 80u * CTL / 2u && pk > 2000);
    scope_mix = 0;
}

int main(void)
{
    memset(uac_out_ring, 0, sizeof uac_out_ring);
    test_fir();
    test_pass_through();
    test_fill_control();
    test_scope_usb();
    printf(fails ? "USB OUT TEST FAILED (%d)\n" : "usb_out: all ok\n", fails);
    return fails != 0;
}

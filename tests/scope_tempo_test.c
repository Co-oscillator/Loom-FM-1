/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of 1.8.9: the mountain-range scope history advances one frame per 1/16 note at the current tempo
 * (global BPM, or the measured external clock) and the fractional recede/fade follows the same step. */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static void scope_reset(uint32_t bpm)
{
    memset(scope_hist, 0, sizeof scope_hist);
    memset(scope_buf, 0, sizeof scope_buf);
    scope_started = 0;
    scope_last_w = 0;
    scope_last_ms = 0;
    scope_frac_q16 = 0;
    song.g[G_CLOCK] = 0;
    song.g[G_BPM] = (int16_t)bpm;
    midi_beat_samples = 0;
    fm1_ms = 1000u;
    scope_w = 16u;
    scope_update();                                   /* first call captures and starts the clock */
}

static int test_scope_tempo(void)
{
    int bad = 0, ok;
    /* 120 BPM: 1/16 = 125 ms. No shift before 125 ms, fractional age advances linearly. */
    scope_reset(120);
    scope_hist[0][0] = 1234;
    fm1_ms += 62u;
    scope_w++;
    scope_update();
    ok = scope_hist[0][0] == 1234 && scope_hist[1][0] == 0;
    ok &= scope_frac_q16 > 30000u && scope_frac_q16 < 35000u;
    fm1_ms += 64u;                                    /* total 126 ms: one 1/16 boundary */
    scope_w++;
    scope_update();
    ok &= scope_hist[1][0] == 1234 && scope_hist[0][0] == 0;   /* shifted one frame, newest captured */
    bad += check("scope tempo 120 BPM: advances one frame every 1/16 (125 ms), fractional progress follows", ok);

    /* 60 BPM: 1/16 = 250 ms; 126 ms is only half a step (no shift, smaller fraction). */
    scope_reset(60);
    scope_hist[0][0] = 4321;
    fm1_ms += 126u;
    scope_w++;
    scope_update();
    ok = scope_hist[0][0] == 4321 && scope_hist[1][0] == 0;
    ok &= scope_frac_q16 > 31000u && scope_frac_q16 < 35000u;   /* 126/250 = 0.504 */
    bad += check("scope tempo 60 BPM: slower recede (no shift at 126 ms; ~half-step fade progress)", ok);

    /* 240 BPM: 1/16 = 62.5 ms; 63 ms shifts a frame (twice as fast as 120). */
    scope_reset(240);
    scope_hist[0][0] = 5678;
    fm1_ms += 63u;
    scope_w++;
    scope_update();
    ok = scope_hist[1][0] == 5678 && scope_hist[0][0] == 0;
    bad += check("scope tempo 240 BPM: advances a frame at ~63 ms (twice the 120 BPM rate)", ok);

    /* external clock: the measured tempo (midi_beat_samples, 100 BPM here) drives the same step */
    memset(scope_hist, 0, sizeof scope_hist);
    scope_started = 0; scope_last_w = 0; scope_frac_q16 = 0;
    song.g[G_CLOCK] = 1;
    song.g[G_BPM] = 120;
    midi_beat_samples = (uint32_t)(FS * 60u / 100u);  /* measured 100 BPM: 1/16 = 150 ms */
    fm1_ms = 2000u; scope_w = 16u;
    scope_update();
    scope_hist[0][0] = 777;
    fm1_ms += 140u; scope_w++; scope_update();
    ok = scope_hist[0][0] == 777 && scope_hist[1][0] == 0;
    fm1_ms += 15u; scope_w++; scope_update();
    ok &= scope_hist[1][0] == 777;
    bad += check("scope tempo follows the measured external MIDI clock when G_CLOCK runs it", ok);

    /* no new audio writes: hold the last picture (the host UI test and a stalled audio ISR). */
    scope_reset(120);
    scope_hist[0][0] = 999;
    fm1_ms += 500u;
    scope_update();
    ok = scope_hist[0][0] == 999 && scope_hist[1][0] == 0;
    bad += check("scope holds when scope_w did not advance", ok);

    /* 1.8.9.1: loud material (incoming USB pass-through, full-level synth) must not flatten the scope.
     * The old Q8 integer scale truncated to 0 above an amplitude of amp*256 (5,376 at HOME's 122 px). */
    {
        int32_t s15000 = scope_scale_q16(122, 15000), px15000 = (15000 * s15000) >> 16;
        int32_t s5377 = scope_scale_q16(122, 5377), s32767 = scope_scale_q16(122, 32767);
        ok = s15000 > 0 && px15000 >= 18 && px15000 <= 24;
        ok &= s5377 >= 255 && ((5377 * s5377) >> 16) >= 18 && ((5377 * s5377) >> 16) <= 24;
        ok &= s32767 > 0 && ((32767 * s32767) >> 16) >= 18;
        ok &= scope_scale_q16(122, 24) == 0 && scope_scale_q16(122, 25) > 0 && scope_scale_q16(56, 15000) > 0;
        bad += check("scope scale stays fractional for loud peaks (loud USB/synth audio stays visible, not flat)", ok);
    }
    return bad;
}

int main(void)
{
    ui_power_on();
    return test_scope_tempo();
}

/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of 1.8.9.1: the tempo minimum is 12 BPM (was 40), including the GLOBAL knob, SELECT, tap tempo and
 * external MIDI clock (6-clock 1/16-note intervals up to 1250 ms and pulse interpolation up to 260 ms). */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static int test_bpm_min(void)
{
    int bad = 0, ok;
    uint32_t i;
    static const uint32_t t12[7] = {1000, 1208, 1417, 1625, 1833, 2042, 2250};   /* 1/16 = 1250 ms = 12 BPM */
    ui_power_on();
    ok = GP[G_BPM].min == 12 && GP[G_BPM].max == 240 && GP[G_BPM].def == 120;
    check("BPM parameter range is 12..240, default 120", ok);

    /* GLOBAL K1 and SELECT clamp at 12 BPM */
    go_title("GLOBAL");
    frame();
    turn(EN_K1, -500);
    ok = song.g[G_BPM] == 12;
    turn(EN_K1, -1);
    ok &= song.g[G_BPM] == 12;
    song.g[G_BPM] = 120; ui.roll_bpm = 120;
    turn(EN_SELECT, -500);
    ok &= song.g[G_BPM] == 12;
    bad += check("GLOBAL K1 and SELECT stop at 12 BPM (further negative turns stay at 12)", ok);

    /* timing at 12 BPM: a quarter is 5 s, a 1/16 step is 1.25 s */
    song.g[G_BPM] = 12; song.g[G_CLOCK] = 0; midi_beat_samples = 0;
    ok = beat_samples() == (uint32_t)FS * 5u;
    ok &= div_samples(2) == ((uint32_t)FS * 5u) / 4u;   /* 1/16: DIV 2 is quarter / 4 */
    bad += check("12 BPM timing: quarter = 5 s (220500 samples), 1/16 = 1.25 s (55125 samples)", ok);

    /* external MIDI clock at 12 BPM (6 clocks/1/16 = 1250 ms; 208..209 ms pulse intervals) */
    memset(&midi_clock, 0, sizeof midi_clock);
    song.g[G_CLOCK] = 1; song.g[G_BPM] = 120; midi_beat_samples = 0; song.playing = 1;
    for (i = 0; i < 7u; i++)
        midi_clock_pulse(t12[i]);
    ok = song.g[G_BPM] == 12;
    ok &= midi_beat_samples == (uint32_t)FS * 5u;
    ok &= midi_clock.interval_ms == 208u && midi_clock.pulse_samples == ((uint32_t)FS * 5u) / 24u;
    song.playing = 0;
    bad += check("external MIDI clock follows 12 BPM (1250 ms / 1/16, 208 ms pulses, beat samples exact)", ok);

    /* tap tempo at 12 BPM: 5 s between taps is inside the reset window */
    song.g[G_CLOCK] = 0; song.g[G_BPM] = 120; lys.ntap = 0; fm1_ms = 0;
    glo_tap(); fm1_ms = 5000; glo_tap(); fm1_ms = 10000; glo_tap();
    ok = song.g[G_BPM] == 12 && lys.ntap == 3u;
    bad += check("GLO tap tempo: three taps 5 s apart set 12 BPM", ok);
    return bad;
}

int main(void)
{
    return test_bpm_min();
}

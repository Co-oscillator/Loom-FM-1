/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of 1.8.8: configurable LFO destinations and cross-track LFO routing (voice.c / params.c), and
 * the Grain / Glitch granular performance FX (perform.c). */
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <math.h>
#include <stdio.h>

static int bad;
static void check(const char *what, int ok)
{
    printf("1.8.8: %-72s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static void reset_fx(void)
{
    uint32_t i;
    memset(&pf, 0, sizeof pf);
    pf.src = pf.next = PF_N;
    pf.lc = PF_TOP;
    for (i = 0; i < NTRK; i++)
        pf.mg[i] = 32768;
    memset(&gc, 0, sizeof gc);
    gc.cur = PF_N;
    perf_held = perf_act = 0;
    perf_latched = 0;
    perf_latch_on = 0;
    perf_solo = 0;
    perf_kill = 0;
    memcpy((void *)perf_map, PF_DEF, sizeof PF_DEF);
    memset((void *)perf_k, 0, sizeof perf_k);
    sl_lent = 0;
    memset(sl, 0, sizeof sl);
    song.playing = 1;
    song.g[G_BPM] = 120;
    perf_start();
}

static int test_lfo_params(void)
{
    int ok = 1;
    ok &= P_COUNT == 122 && P_E0 == 114 && P_LD1DST == P_AWEIRD + 1 && P_LD4DST + 1 == P_LFOTRK &&
          P_LFOTRK + 1 == P_MFILT && P_MFILT + 1 == P_MRES && P_MRES + 1 == P_TPROB && P_TPROB + 1 == P_E0;
    ok &= TP[P_LD1DST].def == LD_PITCH && TP[P_LD2DST].def == LD_CUT && TP[P_LD3DST].def == LD_SHP &&
          TP[P_LD4DST].def == LD_AMP && TP[P_LFOTRK].def == 0 && TP[P_LFOTRK].max == NTRK;
    ok &= TP[P_LD_PIT].min == -64 && TP[P_LD_PIT].max == 63 && TP[P_LD_AMP].min == -64 && TP[P_LD_AMP].max == 63 &&
          str_eq(TP[P_LD_PIT].label, "AMT1") && str_eq(TP[P_LD_AMP].label, "AMT4") &&
          str_eq(TP[P_LD1DST].label, "DEST1") && !strcmp(N_LFOTRK[0], "SELF") && !strcmp(N_LFDST[LD_PAN], "PAN") &&
          !strcmp(N_LFDST[LD_E8], "E8");
    ok &= ld_amp_legacy(0) == 0 && ld_amp_legacy(127) == 63 && ld_amp_legacy(100) == 50;
    check("LFO parameters: 122 total, configurable DEST1..4 + TRACK route, AMT1..4 bipolar, legacy AMP map", ok);
    return ok ? 0 : 1;
}

static int test_lfo_route(void)
{
    int ok = 1;
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    trk[0].lfo_val = 10000; trk[0].lfo_fade = 20000;
    trk[1].lfo_val = -5000; trk[1].lfo_fade = 30000;
    ok &= track_lfo_effective(&trk[0]) == mulq15(10000, 20000) &&
          track_lfo_effective(&trk[1]) == mulq15(-5000, 30000);   /* default self, bit-identical */
    trk[0].p[P_LFOTRK] = 2;                                    /* T1 -> T2 */
    ok &= track_lfo_effective(&trk[0]) == 0 &&
          track_lfo_effective(&trk[1]) == mulq15(-5000, 30000) + mulq15(10000, 20000);
    trk[0].p[P_LFOTRK] = 1; trk[1].p[P_LFOTRK] = 1;            /* both -> T1, combine */
    ok &= track_lfo_effective(&trk[0]) == mulq15(-5000, 30000) + mulq15(10000, 20000) &&
          track_lfo_effective(&trk[1]) == 0;
    trk[2].lfo_val = 32767; trk[2].lfo_fade = 32767; trk[2].p[P_LFOTRK] = 1;
    ok &= track_lfo_effective(&trk[0]) == 32767;               /* clamped sum */
    trk[4].lfo_val = 12345; trk[4].lfo_fade = 32767; trk[4].p[P_LFOTRK] = 5;   /* to DRM (index 4) */
    ok &= track_lfo_target_idx(&trk[4]) == 4 && track_lfo_effective(&trk[4]) == mulq15(12345, 32767);
    check("cross-track routing: default self, redirect, several sources sum (clamped), T5 target", ok);

    /* target applies incoming LFO using its own destination / amount; the source keeps its own mix */
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    trk[0].lfo_val = 32767; trk[0].lfo_fade = 32767; trk[0].p[P_LFOTRK] = 2;   /* T1 -> T2 */
    trk[1].p[P_LD1DST] = LD_PAN; trk[1].p[P_LD_PIT] = 32; trk[1].p[P_PAN] = 0;
    trk[0].p[P_LD1DST] = LD_PAN; trk[0].p[P_LD_PIT] = 32; trk[0].p[P_PAN] = 0;
    lfo_block_begin(&trk[0]);
    ok = trk[0].p[P_PAN] == 0 && trk[1].p[P_PAN] == 0;
    lfo_block_end(&trk[0]);
    lfo_block_begin(&trk[1]);
    ok &= trk[1].p[P_PAN] == 63;
    lfo_block_end(&trk[1]);
    ok &= trk[1].p[P_PAN] == 0;
    check("target applies incoming LFO via its own destination/amount; source itself stays unmodulated", ok);

    /* destination slots: PAN, sends, RATE, E1..E8 (engine or DRUM lanes), sum/clamp and restore */
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    trk[0].lfo_val = 32767; trk[0].lfo_fade = 32767;
    trk[0].p[P_LD1DST] = LD_REV; trk[0].p[P_LD_PIT] = 32;
    trk[0].p[P_LD2DST] = LD_REV; trk[0].p[P_LD_FLT] = 32;
    trk[0].p[P_REV] = 10;
    lfo_block_begin(&trk[0]);
    ok = trk[0].p[P_REV] == 127;
    lfo_block_end(&trk[0]);
    ok &= trk[0].p[P_REV] == 10;
    trk[0].p[P_LD1DST] = LD_RATE; trk[0].p[P_LD_PIT] = -64; trk[0].p[P_LD2DST] = LD_OFF; trk[0].p[P_LD_FLT] = 0;
    trk[0].p[P_LRATE] = 60;
    lfo_block_begin(&trk[0]);
    ok &= trk[0].p[P_LRATE] == 0;
    lfo_block_end(&trk[0]);
    ok &= trk[0].p[P_LRATE] == 60;
    trk[0].p[P_LD1DST] = LD_E5; trk[0].p[P_LD_PIT] = 63; trk[0].p[P_E4] = 60;
    lfo_block_begin(&trk[0]);
    ok &= trk[0].p[P_E4] == 127;
    lfo_block_end(&trk[0]);
    ok &= trk[0].p[P_E4] == 60;
    trk[4].lfo_val = 32767; trk[4].lfo_fade = 32767;
    trk[4].p[P_LD1DST] = LD_E1; trk[4].p[P_LD_PIT] = 63; trk[4].p[P_LN0] = 20;
    lfo_block_begin(&trk[4]);
    ok &= trk[4].p[P_LN0] == 127;
    lfo_block_end(&trk[4]);
    ok &= trk[4].p[P_LN0] == 20;
    check("configurable destinations: PAN/sends/RATE, E1..E8 engine / DRUM lanes, two slots add, restore", ok);
    return bad;
}

static int32_t out_l[CTL], out_r[CTL];
static double block_energy(track_t *t, int high_lfo, int amt)
{
    uint32_t i;
    double e = 0;
    memset(out_l, 0, sizeof out_l);
    memset(out_r, 0, sizeof out_r);
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    host_preset((track_t *)t, 0, 0);
    t->p[P_ATK] = 0; t->p[P_DEC] = 0; t->p[P_SUS] = 127; t->p[P_REL] = 0;
    t->p[P_LD1DST] = LD_AMP; t->p[P_LD_PIT] = (int16_t)amt;
    trk_note_on((track_t *)t, 60, 127);
    t->lfo_val = high_lfo ? 32767 : -32768;
    t->lfo_fade = 32767;
    track_render((track_t *)t, out_l, CTL);
    for (i = 0; i < CTL; i++)
        e += (double)out_l[i] * out_l[i];
    return e;
}

static int32_t zc_count(uint32_t dest)
{
    track_t *t = &trk[0];
    uint32_t b, i, zc = 0;
    int32_t prev = 1;
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    host_preset(t, 0, 0);
    t->p[P_ATK] = 0; t->p[P_DEC] = 0; t->p[P_SUS] = 127; t->p[P_REL] = 0;
    t->p[P_LD1DST] = (int16_t)dest; t->p[P_LD_PIT] = 63;
    trk_note_on(t, 60, 127);
    for (b = 0; b < 100u; b++) {
        t->lfo_val = 32767; t->lfo_fade = 32767;
        track_render(t, out_l, CTL);
        for (i = 0; i < CTL; i++) {
            int32_t sign = out_l[i] >= 0 ? 1 : -1;
            if (sign != prev) { zc++; prev = sign; }
        }
    }
    return (int32_t)zc;
}
static int test_lfo_voice_dest(void)
{
    track_t *t = &trk[0];
    double p_hi = block_energy(t, 1, 63), p_lo = block_energy(t, 0, 63);
    double n_hi = block_energy(t, 1, -63), n_lo = block_energy(t, 0, -63);
    int ok = p_hi < p_lo * 0.01 && n_lo < n_hi * 0.01 && p_lo > 0.0 && n_hi > 0.0;
    check("AMP destination: +AMT ducks on a high LFO, -AMT ducks on a low one (full on the opposite)", ok);
    {
        int32_t off = zc_count(LD_OFF), pit = zc_count(LD_PITCH);
        ok &= off > 20 && pit > off * 3 / 2;
        check("PITCH destination: configured slot bends the target voice up with the incoming LFO", ok);
    }
    return bad;
}

static int32_t in_l[65536], in_r[65536], o_l[65536], o_r[65536];
static void make_sine(void)
{
    uint32_t i;
    for (i = 0; i < 65536u; i++) {
        in_l[i] = (int32_t)lrint(12000.0 * sin(2.0 * M_PI * 220.0 * i / FS));
        in_r[i] = in_l[i] / 2;
    }
}

static int run_grain(uint32_t fxid, uint32_t frames, double *rms_ratio, int *ret_dry, int *bounded,
                     int *glitch_varied)
{
    uint32_t t, n = 0;
    double eo = 0, ei = 0;
    int32_t peak = 0, minlen = 1 << 30, maxlen = 0;
    uint32_t maxinc = 0;
    int rev = 0, j;
    reset_fx();
    perf_k[3] = 0;
    perf_press(fxid, 1);
    for (t = 0; t < frames; t += CTL) {
        memcpy(o_l + t, in_l + t, CTL * 4);
        memcpy(o_r + t, in_r + t, CTL * 4);
        if (perf_begin(CTL))
            perf_block(o_l + t, o_r + t, CTL);
        for (j = 0; j < (int)GC_NG; j++)
            if (gc.g[j].active) {
                int32_t L = (int32_t)gc.g[j].len, I = (int32_t)gc.g[j].inc;
                if (L < minlen) minlen = L;
                if (L > maxlen) maxlen = L;
                if ((uint32_t)I > maxinc) maxinc = (uint32_t)I;
                if (gc.g[j].rev) rev = 1;
                n++;
            }
        for (j = 0; j < (int)CTL; j++) {
            int32_t a = o_l[t + j] < 0 ? -o_l[t + j] : o_l[t + j];
            if (a > peak) peak = a;
            eo += (double)o_l[t + j] * o_l[t + j];
            ei += (double)in_l[t + j] * in_l[t + j];
        }
    }
    *rms_ratio = ei > 0 ? sqrt(eo / ei) : 0;
    *bounded = peak < 32760;
    *ret_dry = -1;
    perf_press(fxid, 0);
    for (t = frames; t + CTL <= 65536u; t += CTL) {
        int diff = 0;
        memcpy(o_l + t, in_l + t, CTL * 4);
        memcpy(o_r + t, in_r + t, CTL * 4);
        if (perf_begin(CTL))
            perf_block(o_l + t, o_r + t, CTL);
        if (!pf.busy) {
            for (j = 0; j < (int)CTL; j++)
                diff |= o_l[t + j] != in_l[t + j] || o_r[t + j] != in_r[t + j];
            *ret_dry = !diff && gc.cur == PF_N && gc.wmix == 0;
            break;
        }
    }
    if (glitch_varied)
        *glitch_varied = n > 100 && (maxinc > 131072u || rev || minlen < 640 || maxlen > 1539);
    return *ret_dry == 1;
}

static int test_grain_fx(void)
{
    double gr = 0, gl = 0;
    int dry_g = 0, dry_l = 0, bound_g = 0, bound_l = 0, varied = 0;
    int ok = PF_DEF[14] == PF_GRN && PF_DEF[15] == PF_GLT && PF_NFX == 16;
    make_sine();
    ok &= run_grain(PF_GRN, 50000, &gr, &dry_g, &bound_g, 0);
    ok &= run_grain(PF_GLT, 50000, &gl, &dry_l, &bound_l, &varied);
    ok &= gr > 0.03 && gr < 1.2 && gl > 0.03 && gl < 1.2 && bound_g && bound_l && fabs(gr - gl) > 0.005;
    check("GRAIN: wet texture, unchanged dry after release, bounded; GLITCH differs and no residue", ok);
    check("GLITCH: high scatter / rapidly varying grain size & speed (wide len, >1x rate or reverse)", varied);
    return bad;
}

int main(void)
{
    int fails = 0;
    fails += test_lfo_params();
    fails += test_lfo_route();
    fails += test_lfo_voice_dest();
    fails += test_grain_fx();
    printf("lfo/fx 1.8.8 test %s\n", fails ? "FAILED" : "passed");
    return fails ? 1 : 0;
}

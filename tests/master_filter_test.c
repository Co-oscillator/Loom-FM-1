/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of 1.8.8.x: the master output filter (LP/HP sweep) and resonance (fx.c, params.c):
 * parameters and their LFO/macro destinations, bypass bit-identity, LP/HP/resonance response, LFO and macro
 * offsets, master mirroring, and the standard MIDI CC map (76 / 77). */
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <math.h>
#include <stdio.h>

static int bad;
static void check(const char *what, int ok)
{
    printf("master: %-74s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static void reset_master(void)
{
    memset(&mf, 0, sizeof mf);
    mf.lc = MF_TOP;
    mf.hc = MF_LOW;
    master_lfo_reset();
    memset(loom_macros, 0, sizeof loom_macros);
}

static void set_buf(double freq, int32_t *l, uint32_t block)
{
    for (uint32_t i = 0; i < CTL; i++) {
        double x = 12000.0 * sin(2.0 * M_PI * freq * (double)(block * CTL + i) / (double)FS);
        l[2u * i] = (int32_t)lrint(x);
        l[2u * i + 1u] = (int32_t)lrint(x * 0.7);
    }
}

static double master_energy(double freq, uint32_t blocks, int32_t *peak)
{
    static int32_t buf[2u * CTL];
    double e = 0;
    int32_t pk = 0;
    uint32_t b, i, pre = 180u;
    for (b = 0; b < pre + blocks; b++) {
        set_buf(freq, buf, b);
        master_filter_block(buf, CTL);
        if (b < pre) continue;
        for (i = 0; i < 2u * CTL; i++) {
            int32_t a = buf[i] < 0 ? -buf[i] : buf[i];
            if (a > pk) pk = a;
            e += (double)buf[i] * (double)buf[i];
        }
    }
    if (peak) *peak = pk;
    return e;
}

static int test_params(void)
{
    int ok = 1;
    ok &= P_COUNT == 122 && P_E0 == 114 && P_LFOTRK + 1 == P_MFILT && P_MFILT + 1 == P_MRES && P_MRES + 1 == P_SPROB &&
          P_SPROB + 1 == P_E0;
    ok &= TP[P_MFILT].fmt == F_BIPCT && TP[P_MFILT].min == -64 && TP[P_MFILT].max == 63 && TP[P_MFILT].def == 0 &&
          TP[P_MRES].fmt == F_PCT && TP[P_MRES].min == 0 && TP[P_MRES].max == 127 && TP[P_MRES].def == 0 &&
          TP[P_SPROB].fmt == F_PCT && TP[P_SPROB].min == 0 && TP[P_SPROB].max == 100 && TP[P_SPROB].def == 100;
    ok &= LD_MFILT == LD_E8 + 1 && LD_MRES == LD_MFILT + 1 && LD_N == 21 &&
          !strcmp(N_LFDST[LD_MFILT], "M.FLT") && !strcmp(N_LFDST[LD_MRES], "M.RES");
    ok &= MACRO_DEST_MFILTER == 15 && MACRO_DEST_MRESO == 16 && MACRO_DEST_N == 17 &&
          !strcmp(macro_dest_name(3, MACRO_DEST_MFILTER), "M.FLT") &&
          !strcmp(macro_dest_name(2, MACRO_DEST_MRESO), "M.RES");
    check("parameters: 122 total, MFILT (-64..63 bipolar) + MRES (0..127) + SPROB (0..100), LFO + macro destinations", ok);
    return ok ? 0 : 1;
}

static int test_bypass_and_response(void)
{
    static int32_t buf[2u * CTL], ref[2u * CTL];
    int ok;
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    reset_master();
    set_buf(220.0, buf, 0);
    for (uint32_t i = 0; i < NELEM(buf); i++) { buf[i] = (buf[i] * 3) / 2; ref[i] = buf[i]; }
    trk[0].p[P_MFILT] = trk[0].p[P_MRES] = 0;
    master_sync_all();
    master_filter_block(buf, CTL);
    ok = !memcmp(buf, ref, sizeof buf);
    check("master 0/0: bypass is bit-identical", ok);

    /* low-pass sweep: 12 kHz is gone, 90 Hz stays */
    trk[0].p[P_MFILT] = -32; trk[0].p[P_MRES] = 0; master_sync_all();
    reset_master();
    { int32_t pk = 0; double lo = master_energy(90.0, 60, &pk); double hi = master_energy(12000.0, 60, &pk);
      ok = lo > 1e7 && hi < lo * 0.25 && pk <= 32767; }
    check("master filter negative: low-pass sweep passes lows, filters highs (bounded)", ok);

    /* high-pass sweep: 12 kHz stays, 90 Hz is gone */
    trk[0].p[P_MFILT] = 32; trk[0].p[P_MRES] = 0; master_sync_all();
    reset_master();
    { int32_t pk2 = 0; double lo = master_energy(90.0, 60, &pk2); double hi = master_energy(12000.0, 60, &pk2);
      ok = hi > 1e7 && hi > lo * 4.0 && pk2 <= 32767; }
    check("master filter positive: high-pass sweep passes highs, filters lows", ok);

    /* resonance: changes the response at the cutoff, still bounded */
    {
        static int32_t b0[2u * CTL], b1[2u * CTL];
        double e0, e1;
        uint32_t i;
        int32_t p0 = 0, p1 = 0;
        trk[0].p[P_MFILT] = -20; trk[0].p[P_MRES] = 0; master_sync_all();
        reset_master();
        for (i = 0; i < 240u; i++) { set_buf(3200.0, b0, i); master_filter_block(b0, CTL); }
        memcpy(b1, b0, sizeof b0);
        for (i = 240u; i < 260u; i++) { set_buf(3200.0, b1, i); master_filter_block(b1, CTL); }
        e0 = 0;
        for (i = 0; i < NELEM(b1); i++) { e0 += (double)b1[i] * b1[i]; if ((b1[i] < 0 ? -b1[i] : b1[i]) > p0) p0 = b1[i] < 0 ? -b1[i] : b1[i]; }
        trk[0].p[P_MRES] = 110; master_sync_all();
        reset_master();
        for (i = 0; i < 240u; i++) { set_buf(3200.0, b0, i); master_filter_block(b0, CTL); }
        memcpy(b1, b0, sizeof b0);
        for (i = 240u; i < 260u; i++) { set_buf(3200.0, b1, i); master_filter_block(b1, CTL); }
        e1 = 0;
        for (i = 0; i < NELEM(b1); i++) { e1 += (double)b1[i] * b1[i]; if ((b1[i] < 0 ? -b1[i] : b1[i]) > p1) p1 = b1[i] < 0 ? -b1[i] : b1[i]; }
        (void)e0;
        ok = fabs(e1 - e0) > e0 * 0.05 && p1 <= 32767;
    }
    check("master resonance: changes the filter response, stays bounded", ok);
    return bad;
}

static int test_lfo_and_macro(void)
{
    int ok;
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    reset_master();
    /* a track LFO routed to the master filter / resonance (any track, any route) */
    trk[1].p[P_LFOTRK] = 2;                    /* LFO 2 -> T2? actually route it to itself/default not relevant */
    trk[1].lfo_val = 32767; trk[1].lfo_fade = 32767;
    trk[1].p[P_LD1DST] = LD_MFILT; trk[1].p[P_LD_PIT] = 63;
    trk[1].p[P_LD2DST] = LD_MRES; trk[1].p[P_LD_FLT] = 63;
    master_lfo_reset();
    lfo_block_begin(&trk[1]);
    lfo_block_end(&trk[1]);
    ok = master_lfo_off[0] > 50 && master_lfo_off[1] > 50;
    check("LFO destinations: LD_MFILT / LD_MRES accumulate in the global master offsets", ok);
    /* the filter responds to them */
    {
        static int32_t b[2u * CTL];
        int32_t base[2u * CTL];
        uint32_t i;
        int diff = 0;
        memset(trk[1].p + P_LD1DST, 0, 4u * sizeof trk[1].p[0]);   /* turn the slots off */
        trk[1].p[P_MRES] = 0; trk[1].p[P_MFILT] = 0; master_sync_all();
        reset_master();
        for (i = 0; i < 4u; i++) { set_buf(2000.0, base, i); master_filter_block(base, CTL); }
        memcpy(b, base, sizeof base);
        trk[1].p[P_LD1DST] = LD_MFILT; trk[1].p[P_LD_PIT] = 32;
        master_lfo_reset();
        lfo_block_begin(&trk[1]);
        lfo_block_end(&trk[1]);
        master_filter_block(b, CTL);
        for (i = 0; i < NELEM(b); i++) diff |= b[i] != base[i];
        ok = diff && master_lfo_off[0] > 30;
    }
    check("  an LFO on the master filter changes the output", ok);

    /* knob macros: destination 15/16 on any track, bipolar filter around knob centre 64 */
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    reset_master();
    memset(loom_macros, 0, sizeof loom_macros);
    loom_macros[0].src = MS_KNOB; loom_macros[0].val = 64;
    loom_macros[0].dest[0] = (macro_dest_t){4, MACRO_DEST_MFILTER, 63};
    loom_macros[0].dest[1] = (macro_dest_t){1, MACRO_DEST_MRESO, 63};
    int32_t fo = 0, ro = 0;
    master_macro_off(&fo, &ro);
    ok = fo == 0 && ro > 40;
    loom_macros[0].val = 127;
    master_macro_off(&fo, &ro);
    ok &= fo > 50 && ro > 100;
    loom_macros[0].val = 0;
    master_macro_off(&fo, &ro);
    ok &= fo < -50 && ro == 0;
    check("knob macros: M.FILT sweeps LP/HP around centre 64, M.RES adds resonance, trk ignored", ok);

    /* per-track mod_begin must ignore the master destination (no per-track parameter write) */
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    macro_init();
    loom_macros[0].src = MS_KNOB; loom_macros[0].val = 127;
    loom_macros[0].dest[0] = (macro_dest_t){0, MACRO_DEST_MFILTER, 63};
    ok = mod_begin(&trk[0]) == 0 && trk[0].p[P_MFILT] == 0;
    check("  mod_begin leaves master destinations to the master stage", ok);
    return bad;
}

static int test_mirror_and_cc(void)
{
    int ok = 1;
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    macro_init();
    master_sync_from(P_MFILT, -19);
    for (uint32_t k = 0; k < NTRK; k++) ok &= trk[k].p[P_MFILT] == -19;
    master_sync_from(P_MRES, 77);
    for (uint32_t k = 0; k < NTRK; k++) ok &= trk[k].p[P_MRES] == 77;
    check("master sync: all tracks' copies equal (audio reads track 1's)", ok);

    memset(trk, 0, sizeof trk);
    host_tracks_init();
    midi_cc_map(&trk[2], 76, 64);              /* centre of -64..63 = 0 */
    ok = trk[0].p[P_MFILT] == 0 && trk[2].p[P_MFILT] == 0 && trk[4].p[P_MFILT] == 0;
    midi_cc_map(&trk[1], 76, 127);
    ok &= trk[0].p[P_MFILT] == 63 && trk[4].p[P_MFILT] == 63;
    midi_cc_map(&trk[3], 77, 127);
    ok &= trk[0].p[P_MRES] == 127 && trk[2].p[P_MRES] == 127;
    check("MIDI CC 76/77 (standard map): master filter/resonance on any track update the global copies", ok);
    return bad;
}

int main(void)
{
    int fails = 0;
    fails += test_params();
    fails += test_bypass_and_response();
    fails += test_lfo_and_macro();
    fails += test_mirror_and_cc();
    printf("master filter/resonance test %s\n", fails ? "FAILED" : "passed");
    return fails ? 1 : 0;
}

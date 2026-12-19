/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test: stereo output and PAN law through mix_block (fx.c -> audio.c DAC path).
 *
 * This pins the output law behind the TRS/mixer report: a centered dry track has identical,
 * in-phase left and right samples (L = R, zero L - R). PAN attenuates only the opposite side,
 * so the difference signal L - R grows from 0 at center to full scale at hard left / right,
 * while the mono sum L + R falls. A balanced mono mixer input (Tip - Ring = L - R) therefore
 * cancels centered tracks and gets louder the further PAN moves from center, with no left /
 * right image; a stereo breakout or unbalanced stereo input keeps the image. Guards against
 * accidental channel-polarity inversion, pan swap, or a center-level change. */
#define main hostsim_main
#include "hostsim.c"
#undef main

#include <math.h>
#include <stdio.h>

static int bad;
static void check(const char *what, int ok)
{
    printf("stereo: %-74s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static void reset_state(void)
{
    uint32_t k;
    memset(dly_buf, 0, sizeof dly_buf);
    memset(cho_buf, 0, sizeof cho_buf);
    memset(rev_comb, 0, sizeof rev_comb);
    memset(rev_ap, 0, sizeof rev_ap);
    memset(&fx, 0, sizeof fx);
    memset(&pf, 0, sizeof pf);
    for (k = 0; k < NTRK; k++)
        pf.mg[k] = 32768;
    perf_held = perf_latched = 0;
    lim_env = LIM_T;
    dc_l = dc_r = dce_l = dce_r = 0;
    memset(trk, 0, sizeof trk);
    memset(&mod, 0, sizeof mod);
    memset(sl, 0, sizeof sl);
    host_tracks_init();
    for (k = 0; k < NPART; k++)
        host_preset(&trk[k], 0, 0);
    song.sel = 0;
}

typedef struct {
    double l2, r2, diff2, sum2, lr;
    int same;
} pan_stat_t;

static pan_stat_t run_pan(int32_t pan)
{
    static int32_t out[2u * CTL];
    pan_stat_t s = {0};
    uint32_t b, i;
    reset_state();
    trk[0].p[P_DIST] = trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
    trk[0].p[P_SPRD] = 0;
    trk[0].p[P_VOICE] = V_MONO;
    trk[0].p[P_ATK] = 0;
    trk[0].p[P_LEVEL] = 64;
    trk[0].p[P_PAN] = (int16_t)pan;
    song.master_q12 = 512;                             /* well below the limiter: linear pan law */
    trk_note_on(&trk[0], 60, 100);
    s.same = 1;
    for (b = 0; b < 120u; b++) {
        mix_block(out, CTL);
        if (b < 8u)
            continue;                                  /* let the attack / DC settle */
        for (i = 0; i < CTL; i++) {
            double l = (double)out[2u * i], r = (double)out[2u * i + 1u];
            if (out[2u * i] != out[2u * i + 1u])
                s.same = 0;
            s.l2 += l * l;
            s.r2 += r * r;
            s.diff2 += (l - r) * (l - r);
            s.sum2 += (l + r) * (l + r);
            s.lr += l * r;
        }
    }
    return s;
}

int main(void)
{
    pan_stat_t c = run_pan(0);
    pan_stat_t l32 = run_pan(-32);
    pan_stat_t r32 = run_pan(32);
    pan_stat_t l64 = run_pan(-64);
    pan_stat_t r63 = run_pan(63);
    double d_l32 = sqrt(l32.diff2 / c.l2);
    double d_r32 = sqrt(r32.diff2 / c.l2);
    double d_l64 = sqrt(l64.diff2 / c.l2);
    double d_r63 = sqrt(r63.diff2 / c.l2);
    double s_l32 = sqrt(l32.sum2) / (2.0 * sqrt(c.l2));
    double s_r32 = sqrt(r32.sum2) / (2.0 * sqrt(c.l2));
    double s_l64 = sqrt(l64.sum2) / (2.0 * sqrt(c.l2));
    double s_r63 = sqrt(r63.sum2) / (2.0 * sqrt(c.l2));
    char msg[220];

    snprintf(msg, sizeof msg,
             "center: dry L == R sample for sample, zero L - R (L energy %.0f, diff %.0f)", c.l2, c.diff2);
    check(msg, c.same && c.diff2 == 0.0 && c.l2 > 1e5 && c.l2 == c.r2);

    snprintf(msg, sizeof msg,
             "pan -32: L = center, R = half (-6 dB), same polarity (image %.3f, corr %.3f)",
             l32.l2 / l32.r2, l32.lr / sqrt(l32.l2 * l32.r2));
    check(msg, fabs(l32.l2 / c.l2 - 1.0) < 0.02 && fabs(l32.r2 / c.l2 - 0.25) < 0.02 && l32.lr > 0.0);

    snprintf(msg, sizeof msg,
             "pan +32: R = center, L = half (-6 dB), same polarity (image %.3f, corr %.3f)",
             r32.r2 / r32.l2, r32.lr / sqrt(r32.l2 * r32.r2));
    check(msg, fabs(r32.r2 / c.l2 - 1.0) < 0.02 && fabs(r32.l2 / c.l2 - 0.25) < 0.02 && r32.lr > 0.0);

    snprintf(msg, sizeof msg,
             "hard left (-64): L = center, R silent (R energy/L %.2e); pan+63: R = center, L heavily cut (L/R energy %.2e)",
             l64.r2 / l64.l2, r63.l2 / r63.r2);
    check(msg, l64.r2 <= 1.0 && r63.l2 > 0.0 && fabs(l64.r2 / l64.l2) < 1e-4 &&
          r63.l2 / r63.r2 < 1e-3 && fabs(r63.r2 / c.l2 - 1.0) < 0.02);

    snprintf(msg, sizeof msg,
             "L - R (balanced mono input) grows with |PAN|: 0 at center, %.3f / %.3f at +-32, %.3f / %.3f at +-64",
             d_l32, d_r32, d_l64, d_r63);
    check(msg, fabs(d_l32 - 0.5) < 0.02 && fabs(d_r32 - 0.5) < 0.02 &&
          fabs(d_l64 - 1.0) < 0.02 && fabs(d_r63 - 63.0 / 64.0) < 0.02 &&
          d_r63 > d_r32 && d_r32 > 0.0);

    snprintf(msg, sizeof msg,
             "L + R (mono sum) falls away from center: 1.0 at center, %.3f / %.3f at +-32, %.3f / %.3f at +-64",
             s_l32, s_r32, s_l64, s_r63);
    check(msg, fabs(s_l32 - 0.75) < 0.02 && fabs(s_r32 - 0.75) < 0.02 &&
          fabs(s_l64 - 0.5) < 0.02 && fabs(s_r63 - 65.0 / 128.0) < 0.02 &&
          s_l32 < 1.0 && s_l64 < s_l32);

    check("PAN direction: negative = left (L > R), positive = right (R > L); no channel swap",
          l32.l2 > l32.r2 && l64.l2 > l64.r2 && r32.r2 > r32.l2 && r63.r2 > r63.l2 && c.l2 == c.r2);

    printf("stereo pan/output test %s\n", bad ? "FAILED" : "passed");
    return bad ? 1 : 0;
}

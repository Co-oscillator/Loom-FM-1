/* SPDX-License-Identifier: GPL-3.0-only */
/* UI / integration test of 1.8.8.x: the MASTER page, mirrored base values, momentary restore,
 * macro destination editing, preset loads keeping the global master settings, and MIDI-learn CC control. */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static int test_master_ui(void)
{
    int bad = 0, ok = 1;
    uint32_t k, i;
    int16_t f0, r0, f1;
    ui_power_on();
    go_title("MASTER");
    frame();
    ok = !ui.home && cur_page()->fam == FAM_FX && cur_page()->id[0] == P_MFILT &&
         cur_page()->id[1] == P_MRES && cur_page()->id[2] == 0xFF;
    for (k = 0; k < NTRK; k++)
        ok &= trk[k].p[P_MFILT] == 0 && trk[k].p[P_MRES] == 0;
    turn(EN_K1, -10);
    f0 = trk[0].p[P_MFILT];
    ok &= f0 == -10;
    for (k = 0; k < NTRK; k++) ok &= trk[k].p[P_MFILT] == f0;
    turn(EN_K2, 20);
    r0 = trk[0].p[P_MRES];
    ok &= r0 == 20;
    for (k = 0; k < NTRK; k++) ok &= trk[k].p[P_MRES] == r0;
    bad += check("MASTER page: K1 filter, K2 resonance edit every track's mirrored global copy", ok);

    /* momentary (LFO held) restores the global value on every track */
    btn_down(B_LFO);
    frame();
    turn(EN_K1, 6);
    f1 = trk[0].p[P_MFILT];
    ok = f1 == f0 + 6 && mom.n == 1u;
    for (k = 0; k < NTRK; k++) ok &= trk[k].p[P_MFILT] == f1;
    btn_up(B_LFO);
    frame();
    ok &= trk[0].p[P_MFILT] == f0 && !mom.n;
    for (k = 0; k < NTRK; k++) ok &= trk[k].p[P_MFILT] == f0;
    bad += check("MOMENTARY on MASTER: all mirrors move together and come back on release", ok);

    /* macro destination cycles through M.FLT / M.RES in the device UI */
    go_title("MACRO 1");
    frame();
    ok = cur_page()->graph == GR_MOD && macro_ui_line == 0u;
    for (i = 0; i < 16u; i++) turn(EN_K3, 1);
    ok &= loom_macros[0].dest[0].dest == MACRO_DEST_MRESO && trk[0].p[P_M2DST] == MACRO_DEST_MRESO;
    ok &= str_eq(macro_dest_name(0, MACRO_DEST_MRESO), "M.RES");
    bad += check("MACRO page: destination reaches M.FILTER (15) and M.RESO (16), stored in the macro", ok);

    /* a sound load (factory preset) keeps the global master settings */
    go_title("MASTER");
    frame();
    f0 = trk[0].p[P_MFILT];
    r0 = trk[0].p[P_MRES];
    apply_preset_to(TSEL, 1);
    frame();
    ok = TSEL->p[P_MFILT] == f0 && TSEL->p[P_MRES] == r0;
    for (k = 0; k < NTRK; k++) ok &= trk[k].p[P_MFILT] == f0 && trk[k].p[P_MRES] == r0;
    bad += check("sound preset load keeps the master filter/resonance (not part of a track's sound)", ok);

    /* a learned CC (the Android XY pad contract, CC20/21) can drive this global parameter from any track */
    memset(favorites.factory[14], 0, 32);
    ok = ml_learn(20, 3, P_MRES) == 1u;
    midi_cc_map(&trk[3], 20, 100);
    ok &= trk[0].p[P_MRES] == 100 && trk[3].p[P_MRES] == 100 && trk[4].p[P_MRES] == 100;
    ok &= ml_learn(21, 0, P_MFILT) == 1u;
    midi_cc_map(&trk[0], 21, 64);              /* centre of the bipolar range: bypass */
    ok &= trk[0].p[P_MFILT] == 0 && trk[1].p[P_MFILT] == 0 && trk[4].p[P_MFILT] == 0;
    memset(favorites.factory[14], 0, 32);
    bad += check("MIDI-learn CC 20/21 mapped to M.RESO / M.FILT: global update from any track", ok);
    return bad;
}

int main(void)
{
    return test_master_ui();
}

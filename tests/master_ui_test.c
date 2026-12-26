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

    /* 1.8.9.3: SEQ PROB - one knob for all tracks' step probability (mirrored like the master settings) */
    ui_power_on();
    for (k = 0; k < NTRK; k++)
        ok &= trk[k].p[P_SPROB] == 100;
    go_title("SEQ PROB");
    frame();
    ok &= !ui.home && cur_page()->fam == FAM_SEQ && cur_page()->scope == SC_TRACK &&
          cur_page()->id[0] == P_SPROB && cur_page()->id[1] == 0xFF;
    turn(EN_K1, -40);                                 /* 100 -> 60 */
    ok &= trk[0].p[P_SPROB] == 60;
    for (k = 0; k < NTRK; k++)
        ok &= trk[k].p[P_SPROB] == 60;
    turn(EN_ALGO, 1);                                 /* another track: the mirror is the same value */
    turn(EN_K1, -10);                                 /* 60 -> 50 */
    for (k = 0; k < NTRK; k++)
        ok &= trk[k].p[P_SPROB] == 50;
    turn(EN_K1, 100);
    ok &= trk[0].p[P_SPROB] == 100;
    bad += check("SEQ PROB: K1 sets one global probability, mirrored to all tracks (including DRUM)", ok);

    /* it multiplies each step's own CHANCE, default 100 % leaves every step's chance untouched */
    {
        step_t s;
        memset(&s, 0, sizeof s);
        s.time = ST_NOTE;
        s.n = 1;
        ok = 1;
        step_set_chance(&s, 50);
        for (k = 0; k < NTRK; k++) trk[k].p[P_SPROB] = 100;
        ok &= seq_chance(&trk[0], &s) == 50;
        for (k = 0; k < NTRK; k++) trk[k].p[P_SPROB] = 50;
        ok &= seq_chance(&trk[0], &s) == 25 && seq_chance(&trk[4], &s) == 25;
        step_set_chance(&s, 100);
        ok &= seq_chance(&trk[0], &s) == 50;
        for (k = 0; k < NTRK; k++) trk[k].p[P_SPROB] = 0;
        ok &= seq_chance(&trk[0], &s) == 0 && seq_chance(&trk[4], &s) == 0;
        step_set_chance(&s, 0);
        for (k = 0; k < NTRK; k++) trk[k].p[P_SPROB] = 100;
        ok &= seq_chance(&trk[0], &s) == 0;
        bad += check("SEQ PROB scales each step's CHANCE across all tracks (step 50 % x 50 % = 25 %; 0 % silent)", ok);
    }

    /* a sound load keeps it; a project save/load restores it */
    for (k = 0; k < NTRK; k++) trk[k].p[P_SPROB] = 35;
    apply_preset_to(TSEL, 1);
    ok = 1;
    for (k = 0; k < NTRK; k++) ok &= trk[k].p[P_SPROB] == 35;
    bad += check("sound preset load keeps the global sequence probability", ok);
    project_save(0);
    for (k = 0; k < NTRK; k++) trk[k].p[P_SPROB] = 70;
    project_load(0);
    ok = 1;
    for (k = 0; k < NTRK; k++) ok &= trk[k].p[P_SPROB] == 35;
    bad += check("project save/load restores the global sequence probability", ok);

    /* loading a blank slot builds the init project: default voices, no FX / LFO / macro / sequences */
    ui_power_on();
    song.g[G_BPM] = 99;
    for (k = 0; k < NTRK; k++) {
        trk[k].p[P_REV] = 80;
        trk[k].p[P_CHOR] = 40;
        trk[k].p[P_ITYPE] = 1;
        trk[k].p[P_LD_PIT] = 30;
        trk[k].step[0] = (step_t){{60}, 1, ST_NOTE, 0, 96, 0, 0};
        if (k < NPART) trk[k].p[P_M2DST] = 2;
    }
    trk[0].p[P_SLCR] = SL_GATE;
    trk[0].p[P_AMODE] = 1;
    trk[0].p[P_MFILT] = 20;
    trk[0].p[P_MRES] = 40;
    song.g[G_SLOT] = 2;
    chain_config.count = 1;
    chain_config.row[0] = chain_row_of(0, 1);
    motion_put(&trk[0], 0, P_REV, 30, 0);
    ui.msg[0] = 0;
    project_load(2);                                  /* blank RAM slot */
    ok = !strcmp(ui.msg, "INIT PROJECT") && !project_used(2) && song.g[G_BPM] == 120 && !chain_config.count &&
         motion.count == 0 && !motion.on;
    for (k = 0; k < NTRK; k++) {
        const track_t *t = &trk[k];
        const engine_t *en = ENGINES[TRK_DEF[k][0]];
        uint32_t j;
        ok &= t->eng_req == TRK_DEF[k][0] && t->engine == TRK_DEF[k][0] &&
              en->npresets && t->preset == (uint8_t)(TRK_DEF[k][1] % en->npresets);
        for (j = 0; j < NSTEP; j++)
            ok &= t->step[j].time == ST_REST && !t->step[j].n && !t->step[j].hit;
        ok &= t->p[P_REV] == 0 && t->p[P_CHOR] == 0 && t->p[P_DLY] == 0 && t->p[P_DIST] == 0 &&
              t->p[P_ITYPE] == 0 && t->p[P_SLCR] == 0 && t->p[P_AMODE] == 0 &&
              t->p[P_LD_PIT] == 0 && t->p[P_LD_FLT] == 0 && t->p[P_LD_SHP] == 0 && t->p[P_LD_AMP] == 0 &&
              t->p[P_LFOTRK] == 0 && t->p[P_MFILT] == 0 && t->p[P_MRES] == 0 && t->p[P_SPROB] == 100;
    }
    for (k = 0; k < NMACROS; k++)
        ok &= !macro_is_assigned(k);
    bad += check("blank project load: INIT PROJECT (default voices; no FX, inserts, LFO, macros, steps or chain)", ok);
    return bad;
}

int main(void)
{
    return test_master_ui();
}

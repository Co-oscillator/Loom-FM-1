/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Control-surface MIDI OUT (seq.c seq_note_on/off, seq_raw_key, panel.c): keys + raw physical-key
 * edges, arpeggiator, sequencer and panic note-offs in control-surface mode (local voices silent),
 * sequencer MIDI OUT in normal mode, and SCL held as the knob shift without opening the local SCL
 * layer. */
#define UI_TEST_NO_MAIN 1
#define FELUCCA_CTL 1
#include "ui_test.c"

static uint32_t pkts[4096];
static uint32_t npkts;
static void drain(void)
{
    while (mo_r != mo_w && npkts < 4096u)
        pkts[npkts++] = midi_out_q[mo_r++ % MQ];
}
static int on_is(uint32_t p, uint32_t ch, uint32_t note, uint32_t vel)
{
    return (p & 0xFFu) == 0x09u && ((p >> 8) & 0xFFu) == (0x90u | ch) &&
           ((p >> 16) & 0xFFu) == note && ((p >> 24) & 0xFFu) == vel;
}
static int off_is(uint32_t p, uint32_t ch, uint32_t note)
{
    return (p & 0xFFu) == 0x08u && ((p >> 8) & 0xFFu) == (0x80u | ch) &&
           ((p >> 16) & 0xFFu) == note;
}
static int raw_is(uint32_t p, uint32_t key, uint32_t down)
{
    return (p & 0xFFu) == 0x0Au && ((p >> 8) & 0xFFu) == 0xAFu &&
           ((p >> 16) & 0xFFu) == (96u + key) && ((p >> 24) & 0xFFu) == (down ? 127u : 0u);
}
static void setup(uint32_t ctl)
{
    ui_power_on();
    ctl_surface = ctl;
    usb.config = 1;
    mo_r = mo_w = 0;
    npkts = 0;
}

static void key_test(void)
{
    static const uint32_t K = 7;                       /* C4 */
    uint32_t expect;
    setup(1);
    expect = kb_map(&trk[0], K);
    key_down(K);
    frame();                                           /* also runs ui_input (the old raw key path) */
    drain();
    check("control surface key: raw physical-key edge first, then one mapped note-on (no duplicate), no local voice",
          npkts == 2u && raw_is(pkts[0], K, 1u) && on_is(pkts[1], trk_midi_ch(0), expect, 100u) && gates() == 0u);
    npkts = 0;
    key_up(K);
    frame();
    drain();
    check("control surface key release: matching raw key edge, then one note-off",
          npkts == 2u && raw_is(pkts[0], K, 0u) && off_is(pkts[1], trk_midi_ch(0), expect));
    setup(0);
    key_down(K);
    frame();
    drain();
    check("normal mode key: mapped note-on only, no raw control-surface key edge",
          npkts >= 1u && on_is(pkts[0], trk_midi_ch(0), expect, 100u) && !raw_is(pkts[0], K, 1u));
    key_up(K);
    frame();
}

static void arp_test(void)
{
    track_t *t = &trk[0];
    uint32_t period, i;
    setup(1);
    t->p[P_AMODE] = AM_UP;
    t->p[P_AOCT] = 1;
    t->p[P_QUANT] = 0;
    t->p[P_AHOLD] = 0;
    period = div_samples((uint32_t)t->p[P_ARATE]);
    key_down(7);                                       /* C4 */
    drain();
    check("ARP on: holding a key sends only its raw key edge (no performance note yet)",
          npkts == 1u && raw_is(pkts[0], 7u, 1u) && t->nheld == 1u && gates() == 0u);
    npkts = 0;
    arp_tick(t, period);
    drain();
    check("ARP on: its generated note goes to MIDI OUT (not the raw key), local synth silent",
          npkts == 1u && on_is(pkts[0], trk_midi_ch(0), t->arp_note, 100u) && on_is(pkts[0], trk_midi_ch(0), 60u, 100u) &&
          gates() == 0u);
    npkts = 0;
    for (i = 0; i < 3u; i++) {
        arp_tick(t, period);
        drain();
    }
    {
        uint32_t on = 0, off = 0;
        for (i = 0; i < npkts; i++) {
            on += on_is(pkts[i], trk_midi_ch(0), 60u, 100u) || on_is(pkts[i], trk_midi_ch(0), 72u, 100u);
            off += off_is(pkts[i], trk_midi_ch(0), 60u) || off_is(pkts[i], trk_midi_ch(0), 72u);
        }
        check("ARP keeps sending its stepped notes and note-offs (octave range)", on >= 2u && off >= 2u);
    }
    npkts = 0;
    key_up(7);
    arp_tick(t, period * 4u);
    drain();
    check("ARP key release sends the raw key-up and ends the note on MIDI OUT",
          npkts >= 2u && raw_is(pkts[0], 7u, 0u) && !t->arp_phys && !t->nheld && gates() == 0u);
}

static void seq_test(uint32_t ctl)
{
    track_t *t = &trk[0];
    setup(ctl);
    t->p[P_SLEN] = 16;
    t->p[P_SDIV] = 2;
    t->step[0] = (step_t){{60}, 1, ST_NOTE, 0, 100};
    seq_start();
    events_block(CTL);
    drain();
    check(ctl ? "control surface: the FM-1 sequencer's recorded step note is ignored (no MIDI OUT, no local voice)"
              : "normal sequencer: step note goes to MIDI OUT and the local synth plays it",
          ctl ? (npkts == 0u && gates() == 0u)
              : (npkts >= 1u && on_is(pkts[0], trk_midi_ch(0), 60u, 100u) && gates() > 0u));
    if (ctl) {
        npkts = 0;
        panic_req = 1u;
        events_block(CTL);
        drain();
        check("control surface: ignored sequencer notes send no stray note-off on panic", npkts == 0u && gates() == 0u);
    } else {
        npkts = 0;
        seq_stop();
        drain();
        check("normal sequencer stop sends the note-off", npkts >= 1u && off_is(pkts[0], trk_midi_ch(0), 60u) && gates() == 0u);
        /* leaving normal mode while a step note is held: the change must release the MIDI note */
        setup(0);
        t->p[P_SLEN] = 16;
        t->p[P_SDIV] = 2;
        t->step[0] = (step_t){{60}, 1, ST_NOTE, 0, 100};
        seq_start();
        events_block(CTL);
        drain();
        ctl_surface = 1;
        npkts = 0;
        panic_req = 1u;
        events_block(CTL);
        drain();
        check("switching normal -> control surface releases the held sequencer note on MIDI OUT",
              npkts >= 1u && off_is(pkts[0], trk_midi_ch(0), 60u) && gates() == 0u);
    }
}

static void scl_shift_test(void)
{
    int16_t before[P_COUNT];
    setup(1);
    memcpy(before, trk[0].p, sizeof before);
    btn_down(B_SCL);
    frames(500);                                       /* beyond HOLD: the local SCL layer must not open */
    check("control surface: holding SCL does not open the local SCL layer", ui.layer == 0u && ui.page == 0u);
    turn(EN_K1, 1);
    drain();
    check("control surface: SCL + K1 sends CC 26 (shifted knob) and leaves FM-1 parameters alone",
          npkts == 1u && (pkts[0] & 0xFFu) == 0x0Bu && ((pkts[0] >> 8) & 0xFFu) == 0xB0u &&
          ((pkts[0] >> 16) & 0x7Fu) == 26u && ((pkts[0] >> 24) & 0x7Fu) > 64u &&
          !memcmp(before, trk[0].p, sizeof before));
    btn_up(B_SCL);
    frame();
    npkts = 0;
    frame();
    drain();
    /* after a shift turn the release does not open the scale page (the turn was a combo) */
    check("control surface: releasing SCL after a shift turn leaves the page as it was", ui.page == 0u);
}

static void encoder_roles_test(void)
{
    static const struct { uint32_t role; uint32_t cc; const char *name; } encs[] = {
        {EN_ALGO, 30u, "ALGO"}, {EN_SELECT, 31u, "SELECT"}, {EN_PRESET, 32u, "PRESETS"}
    };
    uint32_t i;
    setup(1);
    for (i = 0; i < sizeof encs / sizeof encs[0]; i++) {
        drain();
        npkts = 0;
        turn(encs[i].role, 1);
        drain();
        char what[96];
        snprintf(what, sizeof what, "control surface: %s encoder emits relative CC %u (64 + steps) through ui_input",
                 encs[i].name, (unsigned)encs[i].cc);
        check(what, npkts == 1u && (pkts[0] & 0xFFu) == 0x0Bu && ((pkts[0] >> 8) & 0xFFu) == 0xB0u &&
                    ((pkts[0] >> 16) & 0x7Fu) == encs[i].cc && ((pkts[0] >> 24) & 0x7Fu) == 65u);
    }
}

static void seq_scope_test(void)
{
    uint32_t i;
    setup(1);
    open_family(FAM_SEQ);
    for (i = 0; i < SCOPE_N; i++)
        scope_buf[i] = 12000;
    scope_started = 0;
    scope_last_w = 0;
    scope_last_ms = fm1_ms;
    scope_frac_q16 = 0;
    scope_w = SCOPE_N;
    ui.force = 1;
    frame();
    check("control surface: FM-1 Seq pages draw the oscilloscope instead of a duplicate sequencer",
          ctl_scope_page() && scope_started && scope_hist[0][0] != 0);
    open_family(FAM_ENV);
    check("control surface: non-Seq pages keep their own page graph", !ctl_scope_page());
    go_home();
    check("control surface: HOME keeps the oscilloscope / page view (not the Seq override)", !ctl_scope_page());

    setup(1);
    open_family(FAM_SEQ);
    {
        uint32_t expect = kb_map(&trk[0], 7u);
        drain();
        npkts = 0;
        key_down(7);
        frame();
        drain();
        check("control surface: Seq page keys still emit the raw physical-key edge then mapped note",
              npkts == 2u && raw_is(pkts[0], 7u, 1u) && on_is(pkts[1], trk_midi_ch(0), expect, 100u) && gates() == 0u);
        npkts = 0;
        key_up(7);
        frame();
        drain();
        check("control surface: Seq page key release emits raw edge then note-off",
              npkts == 2u && raw_is(pkts[0], 7u, 0u) && off_is(pkts[1], trk_midi_ch(0), expect));
    }

    /* 1.8.9.1: on a DRUM track with the local Seq page open, control-surface keys still emit
     * normal mapped notes (off-Seq Android plays the active track; on-Seq Android ignores notes
     * and uses the raw edges for steps / subtrack selection). */
    setup(1);
    song.sel = 4;
    open_family(FAM_SEQ);
    frame();
    {
        uint32_t expect = kb_map(&trk[4], 7u);
        drain();
        npkts = 0;
        key_down(7);
        frame();
        drain();
        check("control surface: drum-track Seq page keeps keys as a normal keyboard (raw edge + mapped drum note)",
              song.grid == 0u && npkts == 2u && raw_is(pkts[0], 7u, 1u) &&
              on_is(pkts[1], trk_midi_ch(4), expect, 100u));
        npkts = 0;
        key_up(7);
        frame();
        drain();
        check("control surface: drum-track Seq page key release emits raw edge + note-off",
              npkts == 2u && raw_is(pkts[0], 7u, 0u) && off_is(pkts[1], trk_midi_ch(4), expect));
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    key_test();
    arp_test();
    seq_test(1);
    seq_test(0);
    scl_shift_test();
    encoder_roles_test();
    seq_scope_test();
    printf("control-surface MIDI test done\n");
    return 0;
}

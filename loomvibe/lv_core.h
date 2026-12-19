/* SPDX-License-Identifier: GPL-3.0-only
 * LoomVibe core: transport of Loom's sound engine into the VIBE FM SDK.
 * - engine at its native 44.1 kHz / 32-sample control blocks, resampled to the host rate
 * - a single-writer command ring from the control flow (events/draw) to the audio flow
 * - direct note holds for keys/pads/DAW notes, Loom's MIDI channel path for MIDI input
 * - state save/load through vibe_store_* (loomvibe.sav)
 */
#ifndef LV_CORE_H
#define LV_CORE_H

/* ---- small helpers ---- */
static inline int lv_clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline int lv_round(float v) { return (int)(v >= 0.0f ? v + 0.5f : v - 0.5f); }
static int lv_str_len(const char *s) { int n = 0; while (s && s[n]) n++; return n; }
static void lv_str_cat(char *d, int max, const char *s)
{
    int n = lv_str_len(d), i = 0;
    if (!s) return;
    while (n + 1 < max && s[i]) d[n++] = s[i++];
    d[n] = 0;
}
static void lv_str_cpy(char *d, int max, const char *s)
{
    int i = 0;
    if (!d || max <= 0) return;
    if (s) { while (i + 1 < max && s[i]) { d[i] = s[i]; i++; } }
    d[i] = 0;
}
static const char *lv_itoa_s(int v, char *b) { return vg_itoa(v, b); }
static int16_t lv_mfilter;   /* v1.10: master output filter base -100..+100 (0 bypass, <0 LPF, >0 HPF) */
static int16_t lv_mres;      /* v1.10: master filter resonance 0..127 (0 = clean, 127 = resonant) */

/* ---- engine setup (mirrors felucca_init without the FM-1 UI/HAL) ---- */
static int lv_param_kept(uint32_t i)
{
    return i == P_LEVEL || i == P_PAN || i == P_MUTE || (i >= P_AMODE && i <= P_SGATE) ||
           (i >= P_SLCR && i <= P_SLDEPTH) || (i >= P_M1SRC && i <= P_M4AMT) ||
           i == P_CHRD || i == P_VOIC || i == P_SQNT;
}
static uint32_t lv_preset_orig(const engine_t *e, uint32_t k)
{
    if (e->presets == SMP_PRESET_TABLE && k < SMP_NSETS)
        return SMP_SET_ORIG[k];
    return k;
}
static void lv_step_clear(step_t *s)
{
    memset(s, 0, sizeof *s);
    s->time = ST_REST;
}
static void lv_grid_to_step(step_t *s, const uint8_t *note, const uint8_t *flags, uint32_t i, uint32_t n)
{
    lv_step_clear(s);
    uint8_t nt = i < n ? note[i] : 0, fl = i < n ? flags[i] : 0;
    if (!nt) return;
    s->note[0] = nt; s->n = 1;
    s->time = (fl & 4u) ? ST_TIE : ST_NOTE;
    s->flags = (uint8_t)(fl & (SF_ACCENT | SF_SLIDE | SF_RATCH));
    s->vel = 96;
}

/* fill one track's sound (engine, preset index in that engine). new_engine resets engine-only values.
   Does not touch t->engine; the audio flow's engine_block switches (or init sets it directly). */
static void lv_sound_values(track_t *t, uint32_t ei, uint32_t pi, int new_engine)
{
    static const uint8_t FX_DEF[4] = {0, 24, 28, 36};
    uint32_t i;
    if (new_engine)
        ei %= NENGINES;
    else
        ei = (uint32_t)t->eng_req % NENGINES;
    const engine_t *e = ENGINES[ei];
    for (i = 0; i < P_E0; i++)
        if (!lv_param_kept(i))
            t->p[i] = TP[i].def;
    if (!new_engine) {
        /* same engine: keep the tracked parameters only; reset the engine's parameters to the preset */
    }
    t->eng_req = (uint8_t)ei;
    t->user = 0;
    if (!e->npresets) {
        t->preset = 0;
        for (i = 0; i < 8u; i++)
            t->p[P_E0 + i] = e->edit[i].def;
    } else {
        pi %= e->npresets;
        pi = lv_preset_orig(e, pi);
        if (pi >= e->npresets) pi = 0;
        t->preset = (uint8_t)pi;
        const preset_t *pr = &e->presets[pi];
        for (i = 0; i < 8u; i++) t->p[P_E0 + i] = pr->e[i];
        t->p[P_ATK] = pr->env[0]; t->p[P_DEC] = pr->env[1]; t->p[P_SUS] = pr->env[2]; t->p[P_REL] = pr->env[3];
        t->p[P_ED_FLT] = pr->fenv;
        t->p[P_VOICE] = pr->mono ? V_LEGATO : V_POLY;
        for (i = 0; i < 4u; i++) t->p[P_DIST + i] = (int16_t)(pr->fx[i] ? pr->fx[i] - 1 : FX_DEF[i]);
    }
    fm6_track_loaded(t);
}

/* ---- control -> audio command ring ---- */
#define LV_QN 128
enum { LVQ_NOTE = 1, LVQ_MIDI = 2, LVQ_TRANSPORT = 3, LVQ_PANIC = 4 };
typedef struct {
    uint8_t type, a, b, c, d;
    float f;
} lv_qev_t;
static lv_qev_t lv_q[LV_QN];
static volatile uint32_t lv_qw, lv_qr;

static int lv_q_push(uint8_t type, uint8_t a, uint8_t b, uint8_t c, uint8_t d, float f)
{
    uint32_t w = lv_qw;
    if (w - lv_qr >= LV_QN) return 0;
    lv_qev_t *q = &lv_q[w % LV_QN];
    q->type = type; q->a = a; q->b = b; q->c = c; q->d = d; q->f = f;
    VIBE_RELEASE();
    lv_qw = w + 1u;
    return 1;
}
#define LV_TRK_MASK ((1u << NTRK) - 1u)
static void lv_q_panic(uint32_t mask) { lv_q_push(LVQ_PANIC, (uint8_t)(mask & LV_TRK_MASK), 0, 0, 0, 0); }
static void lv_q_note(uint8_t kind, uint8_t src, uint8_t track, uint8_t note, uint8_t down, float vel)
{
    lv_q_push(LVQ_NOTE, (uint8_t)((kind & 3u) | (down ? 4u : 0u)), src, track, note, vel);
}
static void lv_q_midi(uint8_t st, uint8_t d1, uint8_t d2) { lv_q_push(LVQ_MIDI, st, d1, d2, 0, 0); }
static void lv_q_transport(uint8_t what) { lv_q_push(LVQ_TRANSPORT, what, 0, 0, 0, 0); }

/* ---- direct note ownership (keys, pads, DAW/host notes) ---- */
#define LV_HOLDS 48
#define LV_HOLD_NOTES 6
typedef struct {
    uint8_t active, kind, src, track, n, vel, raw;
    uint8_t notes[LV_HOLD_NOTES];
    uint8_t played;        /* bit k: note k has been sent to the engine */
    uint8_t strum;         /* 1 = chord-pad strum still releasing notes across blocks */
    uint8_t strum_next;
    uint32_t strum_t, strum_iv;
} lv_hold_t;
static lv_hold_t lv_holds[LV_HOLDS];

static int lv_hold_other(uint32_t track, uint8_t note, const lv_hold_t *self)
{
    for (int i = 0; i < LV_HOLDS; i++) {
        const lv_hold_t *h = &lv_holds[i];
        if (!h->active || h == self || h->track != track) continue;
        for (int k = 0; k < h->n; k++) if (h->notes[k] == note) return 1;
    }
    return 0;
}
static void lv_hold_send(lv_hold_t *h, uint32_t idx)
{
    if (idx >= h->n) return;
    uint8_t note = h->notes[idx];
    if (!lv_hold_other(h->track, note, h) && !midi_local_held(&trk[h->track], note)) {
        if (h->raw) seq_note_on(&trk[h->track], note, h->vel);
        else input_on(&trk[h->track], note, h->vel);
    }
    h->played |= (uint8_t)(1u << idx);
    h->strum_next = (uint8_t)(idx + 1u);
}
static void lv_hold_release(lv_hold_t *h)
{
    for (uint32_t k = 0; k < h->n; k++)
        if ((h->played & (uint8_t)(1u << k)) &&
            !lv_hold_other(h->track, h->notes[k], h) && !midi_local_held(&trk[h->track], h->notes[k])) {
            if (h->raw) seq_note_off(&trk[h->track], h->notes[k]);
            else input_off(&trk[h->track], h->notes[k]);
        }
    h->active = 0;
}
static void lv_strum_tick(uint32_t frames)
{
    for (int i = 0; i < LV_HOLDS; i++) {
        lv_hold_t *h = &lv_holds[i];
        if (!h->active || !h->strum || h->strum_next >= h->n) continue;
        if (h->strum_t > frames) { h->strum_t -= frames; continue; }
        h->strum_t = h->strum_iv ? h->strum_iv : frames;
        lv_hold_send(h, h->strum_next);
    }
}
static void lv_direct_note_on(uint32_t kind, uint32_t src, uint32_t track, uint32_t note, uint32_t vel)
{
    if (track >= NTRK) track = 0;
    if (note > 127) note = 127;
    if (vel < 1) vel = 1;
    if (vel > 127) vel = 127;
    /* release a duplicate from the same source (lost note-off) */
    for (int i = 0; i < LV_HOLDS; i++) {
        lv_hold_t *h = &lv_holds[i];
        if (h->active && h->kind == kind && h->src == src) lv_hold_release(h);
    }
    lv_hold_t *slot = 0;
    for (int i = 0; i < LV_HOLDS; i++) if (!lv_holds[i].active) { slot = &lv_holds[i]; break; }
    if (!slot) return;
    track_t *t = &trk[track];
    uint8_t nn[LV_HOLD_NOTES];
    uint32_t n = 0, do_strum = 0;
    for (uint32_t i = 0; i < LV_HOLD_NOTES; i++) nn[i] = 0;
    if (kind == 1u && !drum_track(t)) {
        /* Pads 1-8 play the track's generated chord progression 1-8 directly;
           pads 9-16 strum the same 8 chords. The chord follows ARP > CHORD:
           mood, complexity, voicing, root and scale. */
        ensure_track_prog(t);
        uint32_t step = src & 7u;
        const loom_chord_t *ch = &trk_prog[track].chords[step % LOOM_CHORD_STEPS];
        n = ch->count;
        if (n > 4u) n = 4u;
        for (uint32_t i = 0; i < n; i++) nn[i] = (uint8_t)lv_clamp((int)ch->notes[i], 0, 127);
        if (n > 0) {
            trk_prog[track].active_step = (uint8_t)step;
            chord_last[track].step = (uint8_t)step;
            chord_last[track].root = ch->root_note;
            chord_last[track].n = (uint8_t)n;
            uint16_t cmask = 0;
            for (uint32_t i = 0; i < n; i++) {
                chord_last[track].note[i] = nn[i];
                cmask |= (uint16_t)(1u << ((nn[i] + 120u - ch->root_note) % 12u));
            }
            chord_last[track].mask = cmask;
            chord_last[track].gen++;
            do_strum = (src & 8u) != 0;
        }
    }
    if (!n && kind == 3u) { nn[0] = (uint8_t)note; n = 1; }
    if (!n) {
        uint8_t cb[CHORD_MAX];
        n = chord_build(t, note, cb);
        if (n > LV_HOLD_NOTES) n = LV_HOLD_NOTES;
        for (uint32_t i = 0; i < n; i++) nn[i] = cb[i];
    }
    if (!n) return;
    slot->kind = (uint8_t)kind; slot->src = (uint8_t)src; slot->track = (uint8_t)track;
    slot->n = (uint8_t)n; slot->vel = (uint8_t)vel;
    /* Pads (kind 1 chord pads, kind 3 single-pad/sampler/audition) play the engine directly instead of
       feeding the ARP/keyboard path, so chord pads always sound a chord (1-8 unison, 9-16 strummed). */
    slot->raw = (kind == 1u || kind == 3u) ? 1u : 0u;
    slot->played = 0; slot->strum = (uint8_t)do_strum; slot->strum_next = 0;
    slot->strum_iv = 0; slot->strum_t = 0;
    if (do_strum && n > 1u) {
        uint32_t sixteenth = div_samples(2u);   /* one 1/16 note in samples at the current tempo */
        if (sixteenth < 64u) sixteenth = 64u;
        uint32_t iv = sixteenth / (n - 1u);
        if (iv < 16u) iv = 16u;
        slot->strum_iv = iv;
        slot->strum_t = iv;
    } else {
        do_strum = 0; slot->strum = 0;
    }
    for (uint32_t i = 0; i < n; i++) slot->notes[i] = nn[i];
    slot->active = 1;
    if (do_strum) lv_hold_send(slot, 0);
    else for (uint32_t i = 0; i < n; i++) lv_hold_send(slot, i);
}
static void lv_direct_note_off(uint32_t kind, uint32_t src)
{
    for (int i = 0; i < LV_HOLDS; i++) {
        lv_hold_t *h = &lv_holds[i];
        if (!h->active || h->kind != kind || h->src != src) continue;
        lv_hold_release(h);
    }
}

/* ---- process queued control events in the audio flow ---- */
static void lv_process_queue(void)
{
    while (lv_qr != lv_qw) {
        uint32_t r = lv_qr;
        VIBE_ACQUIRE();
        lv_qev_t e = lv_q[r % LV_QN];
        VIBE_RELEASE();
        lv_qr = r + 1u;
        switch (e.type) {
        case LVQ_NOTE: {
            uint32_t kind = e.a & 3u, down = (e.a >> 2) & 1u;
            if (down) {
                uint32_t vel = (uint32_t)(e.f * 127.0f + 0.5f);
                lv_direct_note_on(kind, e.b, e.c, e.d, vel);
            } else {
                lv_direct_note_off(kind, e.b);
            }
            break; }
        case LVQ_MIDI: {
            uint8_t st = e.a;
            if (st >= 0xF8u) {
                if (song.g[G_CLOCK] == 1) {
                    if (st == 0xF8u) midi_clock_pulse(fm1_ms);
                    else midi_clock_transport(st, fm1_ms);
                }
            } else {
                uint32_t kind = (uint32_t)(st & 0xF0u), ch = (uint32_t)(st & 15u);
                midi_event(kind, ch, e.b, e.c);
            }
            break; }
        case LVQ_TRANSPORT:
            if (e.a == 1u) transport_req = 1u;
            else if (e.a == 2u) transport_req = 2u;
            else if (e.a == 3u) transport_req = 3u;
            break;
        case LVQ_PANIC:
            panic_req |= e.a;
            break;
        default: break;
        }
    }
}

/* ---- engine reset / boot ---- */
/* factory patterns at power-on for T1..T7 + DRM (ACID PAD MELODY KEYS BELL PAD KEYS BEAT) */
static const uint8_t LV_BOOT_PAT[NTRK] = {0, 4, 2, 5, 6, 4, 5, 11};
static void lv_track_default(track_t *t, uint32_t k)
{
    for (uint32_t i = 0; i < P_E0; i++) t->p[i] = TP[i].def;
    for (uint32_t i = 0; i < 16u; i++) t->arp_pat[i] = 0x08u;   /* root lane (Rt) on: every step starts with the root note */
    for (uint32_t i = 0; i < 6u; i++) t->arp_ch[i] = 0;
    t->arp_strum = 0;
    t->bypass = 0;
    t->arp_pstep = 0;
    t->arp_mode_seen = 0xFFu;
    motion_reset(t);
    for (uint32_t i = 0; i < NSTEP; i++) lv_step_clear(&t->step[i]);
    lv_sound_values(t, TRK_DEF[k % NTRK][0], TRK_DEF[k % NTRK][1], 1);
    t->p[P_SCALE] = 1;   /* MAJ: Loom's default CHR made generated padtriad chords chromatic clusters */
    uint32_t p = LV_BOOT_PAT[k % NTRK] % NPATTERNS;
    for (uint32_t i = 0; i < NSTEP; i++) {
        lv_grid_to_step(&t->step[i], PATTERNS[p].note, PATTERNS[p].flags, i, 16);
        if (drum_track(t)) step_to_grid(&t->step[i]);
    }
    t->p[P_SLEN] = 16;
}
static void lv_engine_boot(void)
{
    chain_defaults(&chain_config);
    smp_ui_init_all();
    for (uint32_t i = 0; i < G_COUNT; i++) song.g[i] = GP[i].def;
    fm6_init();
    loom_drum_init();
    for (uint32_t k = 0; k < NTRK; k++) {
        track_t *t = &trk[k];
        lv_track_default(t, k);
        t->engine = t->eng_req;
        eng_mem_claim(t);
    }
    macro_init();
    /* reset the live performance FX / patch layer (perform.c): latched toggles off, macro knobs neutral */
    perf_held = 0;
    perf_latched = 0;
    perf_kill = 0;
    perf_latch_on = 1;                   /* UI toggles effects/mutes as latches */
    for (int i = 0; i < 4; i++) perf_k[i] = 0;
    for (int i = 0; i < NTRK; i++) pf.mg[i] = 32768;
    song.sel = 0;
    song.octave = 0;
    song.grid = 0;
    song.rec = 0;
    song.playing = 0;
    song.master_q12 = 4096;
    song.sc[0] = 48; song.sc[1] = 1; song.sc[2] = 64; song.sc[3] = 0;
    click_mode = 0; click_lvl = 1; cin_bars = 0;
    lv_mfilter = 0;
    lv_mres = 0;
    for (uint32_t i = 0; i < NTRK; i++) lfo_trk[i] = (uint8_t)i;
    fm1_in.notes = 0; fm1_in.buttons = 0;
    ctl_surface = 0;
    panic_req = 0; transport_req = 0;
    perf_mask = 0; kb_mask = 0; kb_lock = 0;
    for (int i = 0; i < LV_HOLDS; i++) lv_holds[i].active = 0;
}

/* ---- runtime sound changes from the UI (push a panic so old voices fade cleanly) ---- */
static void lv_apply_preset(track_t *t, uint32_t ei, uint32_t pi, int new_engine)
{
    lv_sound_values(t, ei, pi, new_engine);
    lv_q_panic(1u << (uint32_t)(t - trk));
}
static void lv_cycle_engine(track_t *t, int dir)
{
    uint32_t ti = (uint32_t)(t - trk);
    song.sel = (uint8_t)ti;
    uint32_t e = eng_step(t->eng_req % NENGINES, dir);
    lv_apply_preset(t, e, 0, 1);
}
static int lv_preset_shown(const engine_t *e)
{
    return e->npresets - (e->presets == SMP_PRESET_TABLE ? (int)SMP_NALIAS : 0);
}
static void lv_cycle_preset(track_t *t, int dir)
{
    const engine_t *e = ENGINES[(uint32_t)t->eng_req % NENGINES];
    if (e->npresets < 1u) return;
    uint32_t pi = (uint32_t)t->preset % e->npresets;
    uint32_t count = (uint32_t)e->npresets;
    for (uint32_t tries = 0; tries < count; tries++) {
        if (dir > 0) pi = (pi + 1u) % count; else pi = (pi + count - 1u) % count;
        if (lv_preset_orig(e, pi) == pi) break;
    }
    lv_apply_preset(t, t->eng_req, pi, 0);
}
static int lv_pattern_load(track_t *t, uint32_t n)
{
    if (n >= NPATTERNS) return 0;
    for (uint32_t i = 0; i < NSTEP; i++) {
        lv_grid_to_step(&t->step[i], PATTERNS[n].note, PATTERNS[n].flags, i, 16);
        if (drum_track(t)) step_to_grid(&t->step[i]);
    }
    t->p[P_SLEN] = 16;
    lv_q_panic(1u << (uint32_t)(t - trk));
    return 1;
}

/* ---- master output filter macro contribution (v1.10) ----
 * Macros 1-4 destination MACRO_DEST_MFILTER add a bipolar sweep around the macro's centre value
 * (64 = bypass, below = lowpass, above = highpass); the base filter value is lv_mfilter. */
static int32_t lv_mfilter_macro_off(void)
{
    int32_t off = 0;
    for (uint32_t m = 0; m < NMACRO_LIVE && m < NMACROS; m++) {
        const macro_t *mc = &loom_macros[m];
        if (mc->src != MS_KNOB) continue;
        int32_t sx = (int32_t)mc->val * 258 - 16384;
        for (uint32_t d = 0; d < NMACRO_LIVE_DESTS && d < NMACRO_DESTS; d++) {
            const macro_dest_t *dst = &mc->dest[d];
            if (dst->dest != MACRO_DEST_MFILTER || !dst->amt) continue;
            off += (int32_t)(((int64_t)sx * (int32_t)dst->amt * 100) / (16384 * 63));
        }
    }
    return off;
}
static int32_t lv_mfilter_effective(void)
{
    return lv_clamp((int32_t)lv_mfilter + lv_mfilter_macro_off(), -100, 100);
}

/* ---- live performance FX macros (perform.c perf_k) and Patch macro helpers ---- */
static int lv_perf_k_get(int i)
{
    if (i < 0 || i > 3) return 0;
    int v = (int)perf_k[i];
    if (i == 3 && !perf_harm_on()) return 100 - v;
    return v;
}
static void lv_perf_k_set(int i, int v)
{
    if (i < 0 || i > 3) return;
    if (i == 0) v = clamp(v, -100, 100);
    else v = clamp(v, 0, 100);
    if (i == 3 && !perf_harm_on()) v = 100 - v;
    perf_k[i] = (int8_t)v;
}
static void lv_perf_reset_latched(void)
{
    perf_held = 0;
    perf_latched = 0;
}

/* ---- user sample banks (A..H × 8 slots = 64) + microphone capture ----
 * The eight active-bank slots (USR1..USR8) are RAM-backed 1 MiB FSMP slots in
 * hal/fm1_xip.h; the full library lives in host storage (microSD on the VIBE,
 * IndexedDB in the browser, inside the DAW project in VST) as smp/<bank>/<n>.fsmp.
 * The audio flow captures IN 1 (vibe_request(VIBE_REQ_AUDIO_INPUT)) into a
 * temporary IMA ADPCM buffer at 44.1 kHz; control flow finishes the slot on
 * STOP (or the 45 s cap), selects it, and persists it with vibe_store_write. */
#define LV_USR_BANKS 8u
#define LV_REC_RATE 44100u
#define LV_REC_MAX_SAMPLES (45u * LV_REC_RATE)
#define LV_REC_DATA_BYTES (((LV_REC_MAX_SAMPLES + 1u) / 2u))
static uint8_t lv_rec_adpcm[LV_REC_DATA_BYTES];
static volatile uint32_t lv_rec_go;       /* control: session id to start (0 = none) */
static volatile uint32_t lv_rec_stop_req; /* control: session id asked to stop */
static volatile uint32_t lv_rec_done;     /* audio: session id finished */
static volatile uint32_t lv_rec_n;        /* audio: samples encoded this session */
static volatile uint32_t lv_rec_input_ok; /* audio: input pointer was non-NULL */
static volatile uint32_t lv_rec_level;    /* audio: smoothed input peak 0..32767 (UI meter) */
static uint32_t lv_rec_seq;
static uint8_t lv_rec_target, lv_rec_target_bank, lv_rec_last_bank_v;
static uint8_t lv_rec_ui_state;           /* 0 idle, 1 recording, 2 stopping */
static uint32_t lv_rec_last_n;
static uint8_t lv_smp_bank;               /* active user bank A..H (0..7) */
static uint8_t lv_bank_pending, lv_bank_load;
static uint32_t lv_bank_ms;
/* audio-flow-only encoder state */
static uint32_t lv_rec_seen, lv_rec_running, lv_rec_n_local;
static int32_t lv_rec_pred, lv_rec_idx, lv_rec_sum, lv_rec_cnt;
static float lv_rec_phase;

static const char *const LV_USR_LEGACY[3] = {"usr1.smp", "usr2.smp", "usr3.smp"};

static void lv_usr_path(char *b, uint8_t bank, uint8_t slot)
{
    b[0] = 's'; b[1] = 'm'; b[2] = 'p'; b[3] = '/';
    b[4] = (char)('a' + (int)(bank % LV_USR_BANKS));
    b[5] = '/';
    b[6] = (char)('1' + (int)(slot % SMP_USER_SLOTS));
    b[7] = '.'; b[8] = 'f'; b[9] = 's'; b[10] = 'm'; b[11] = 'p'; b[12] = 0;
}

static void lv_usr_load_bank_now(uint8_t bank)
{
    lv_smp_bank = (uint8_t)(bank % LV_USR_BANKS);
    lv_bank_pending = 0;
    for (uint32_t k = 0; k < SMP_USER_SLOTS && k < FM1_XIP_USER_SLOTS; k++) {
        uint8_t *slot = fm1_user_slot(k);
        if (!slot) continue;
        memset(slot, 0, FM1_XIP_USER_SIZE);
        char path[24];
        lv_usr_path(path, lv_smp_bank, (uint8_t)k);
        int sz = vibe_store_size(path);
        const char *src = path;
        if ((sz <= 0 || sz > (int)FM1_XIP_USER_SIZE) && lv_smp_bank == 0 && k < 3) {
            src = LV_USR_LEGACY[k];
            sz = vibe_store_size(src);
        }
        if (sz > 0 && sz <= (int)FM1_XIP_USER_SIZE) {
            int r = vibe_store_read(src, slot, sz);
            if (r != sz) memset(slot, 0, FM1_XIP_USER_SIZE);
        }
        smp_user_scan(k);
    }
}

static void lv_usr_bank_request(uint8_t bank)
{
    lv_bank_load = (uint8_t)(bank % LV_USR_BANKS);
    lv_smp_bank = lv_bank_load;
    lv_bank_pending = 1;
    lv_bank_ms = fm1_ms;
    lv_q_panic(LV_TRK_MASK);
}

/* called from draw in the control flow: swaps the bank once the panic has been heard */
static int lv_usr_bank_poll(void)
{
    if (!lv_bank_pending) return 0;
    if (fm1_ms - lv_bank_ms < 80u) return 0;
    lv_usr_load_bank_now(lv_bank_load);
    return 1;
}

static int lv_rec_ima_encode(int32_t sample, int32_t *pred, int32_t *idx)
{
    int32_t step = IMA_STEP[(uint32_t)*idx <= 88u ? (uint32_t)*idx : 88u];
    int32_t diff = sample - *pred, vd = step >> 3;
    int code = 0;
    if (diff < 0) { code = 8; diff = -diff; }
    if (diff >= step) { code |= 4; diff -= step; vd += step; }
    if (diff >= (step >> 1)) { code |= 2; diff -= step >> 1; vd += step >> 1; }
    if (diff >= (step >> 2)) { code |= 1; diff -= step >> 2; vd += step >> 2; }
    *pred = clamp(*pred + ((code & 8) ? -vd : vd), -32768, 32767);
    *idx = clamp(*idx + IMA_IDX[code & 7], 0, 88);
    return code;
}

static void lv_rec_start(uint32_t slot, uint32_t bank)
{
    if (lv_rec_ui_state) return;
    uint32_t seq = lv_rec_seq + 1u;
    if (!seq) seq = 1u;
    lv_rec_seq = seq;
    lv_rec_target = (uint8_t)(slot % SMP_USER_SLOTS);
    lv_rec_target_bank = (uint8_t)(bank % LV_USR_BANKS);
    memset(lv_rec_adpcm, 0, sizeof lv_rec_adpcm);
    lv_rec_n = 0;
    lv_rec_input_ok = 0;
    lv_rec_done = 0;
    lv_rec_stop_req = 0;
    lv_rec_ui_state = 1;
    VIBE_RELEASE();
    lv_rec_go = seq;
    vibe_input_mode(0, VIBE_IN_MIC);
    vibe_request(VIBE_REQ_AUDIO_INPUT);
}
static void lv_rec_request_stop(void)
{
    if (lv_rec_ui_state == 1) {
        lv_rec_ui_state = 2;
        VIBE_RELEASE();
        lv_rec_stop_req = lv_rec_seq;
    }
}
static int lv_rec_busy(void) { return lv_rec_ui_state != 0; }
static int lv_rec_recording(void) { return lv_rec_ui_state == 1; }
static int lv_rec_saw_input(void) { return lv_rec_input_ok != 0; }
static uint32_t lv_rec_count(void) { return lv_rec_n; }
static uint32_t lv_rec_last_samples(void) { return lv_rec_last_n; }
static uint8_t lv_rec_last_bank(void) { return lv_rec_last_bank_v; }
static uint32_t lv_rec_level_get(void) { return lv_rec_level; }
static uint8_t lv_rec_last_norm;
static int lv_rec_last_normalized(void) { return lv_rec_last_norm != 0; }

/* Peak-normalize the recorded IMA-ADPCM buffer in control flow (after STOP, before the slot is written and
 * the waveform preview refreshes). Decode pass finds the decoded peak; encode pass rescales to ~-0.8 dBFS
 * in place. Inputs peaking below -60 dBFS are left alone so silence / mic noise is not blown up. */
#define LV_REC_NORM_PEAK 30000
static int lv_rec_normalize(uint32_t n)
{
    if (!n) return 0;
    int32_t dpred = 0, didx = 0, peak = 0;
    for (uint32_t pos = 0; pos < n; pos++) {
        uint32_t b = lv_rec_adpcm[pos >> 1];
        uint32_t code = (pos & 1u) ? (b >> 4) : (b & 15u);
        int32_t step = IMA_STEP[(uint32_t)didx <= 88u ? (uint32_t)didx : 88u], vd = step >> 3;
        if (code & 4u) vd += step;
        if (code & 2u) vd += step >> 1;
        if (code & 1u) vd += step >> 2;
        dpred = lv_clamp(dpred + ((code & 8u) ? -vd : vd), -32768, 32767);
        didx = lv_clamp(didx + IMA_IDX[code & 7u], 0, 88);
        int32_t a = dpred < 0 ? -dpred : dpred;
        if (a > peak) peak = a;
    }
    if (peak < 32) return 0;
    if (peak == LV_REC_NORM_PEAK) return 1;
    dpred = 0; didx = 0;
    int32_t epred = 0, eidx = 0;
    for (uint32_t pos = 0; pos < n; pos++) {
        uint32_t bi = pos >> 1;
        uint32_t b = lv_rec_adpcm[bi];
        uint32_t code = (pos & 1u) ? (b >> 4) : (b & 15u);
        int32_t step = IMA_STEP[(uint32_t)didx <= 88u ? (uint32_t)didx : 88u], vd = step >> 3;
        if (code & 4u) vd += step;
        if (code & 2u) vd += step >> 1;
        if (code & 1u) vd += step >> 2;
        dpred = lv_clamp(dpred + ((code & 8u) ? -vd : vd), -32768, 32767);
        didx = lv_clamp(didx + IMA_IDX[code & 7u], 0, 88);
        int32_t scaled = (int32_t)(((int64_t)dpred * LV_REC_NORM_PEAK) / peak);
        scaled = lv_clamp(scaled, -32768, 32767);
        int ncode = lv_rec_ima_encode(scaled, &epred, &eidx);
        uint8_t cur = lv_rec_adpcm[bi];
        if (pos & 1u) lv_rec_adpcm[bi] = (uint8_t)((cur & 0x0Fu) | ((uint32_t)ncode << 4));
        else lv_rec_adpcm[bi] = (uint8_t)((cur & 0xF0u) | (uint32_t)ncode);
    }
    return 1;
}

/* control flow: returns 0 nothing, slot+1 saved, -1 too short, -2 no input */
static int lv_rec_poll(void)
{
    if (!lv_rec_ui_state) return 0;
    uint32_t seq = lv_rec_seq;
    if (!seq || lv_rec_done != seq) return 0;
    VIBE_ACQUIRE();
    uint32_t n = lv_rec_n;
    int input_ok = lv_rec_input_ok != 0;
    uint32_t k = lv_rec_target % SMP_USER_SLOTS;
    uint8_t bank = lv_rec_target_bank % LV_USR_BANKS;
    lv_rec_go = 0;
    lv_rec_stop_req = 0;
    lv_rec_ui_state = 0;
    VIBE_RELEASE();
    if (!input_ok) return -2;
    if (n < 512u) return -1;
    if (n > LV_REC_MAX_SAMPLES) n = LV_REC_MAX_SAMPLES;
    lv_rec_last_norm = (uint8_t)lv_rec_normalize(n);
    lv_rec_last_n = n;
    lv_rec_last_bank_v = bank;
    uint8_t *slot = fm1_user_slot(k);
    if (!slot) return -1;
    memset(slot, 0, FM1_XIP_USER_SIZE);
    smp_user_hdr_t h;
    memset(&h, 0, sizeof h);
    h.magic = SMP_USER_MAGIC;
    h.version = 1;
    h.nz = 1;
    h.name[0] = 'U'; h.name[1] = 'S'; h.name[2] = 'R'; h.name[3] = (char)('1' + (int)k); h.name[4] = 0;
    h.data_len = (n + 1u) / 2u;
    h.zone[0].off = 0;
    h.zone[0].n = n;
    h.zone[0].ls = 0;
    h.zone[0].le = n - 1u;
    h.zone[0].rate = 65536u;         /* 44100 / 44100, Q16 */
    h.zone[0].root16 = 960;          /* middle C */
    h.zone[0].pred = 0;
    h.zone[0].idx = 0;
    h.zone[0].lo = 0;
    h.zone[0].hi = 127;
    h.zone[0].looped = 1;
    memcpy(slot, &h, sizeof h);
    memcpy(slot + SMP_USER_DATA, lv_rec_adpcm, h.data_len);
    lv_q_panic(LV_TRK_MASK);
    smp_user_scan(k);
    char path[24];
    lv_usr_path(path, bank, (uint8_t)k);
    vibe_store_write(path, slot, (int)(SMP_USER_DATA + h.data_len));
    return (int)k + 1;
}

/* X/Y pad learned parameter binding (any knob parameter, not only DAW params) */
enum {
    LVXY_NONE = 0, LVXY_TRACK, LVXY_GLOBAL, LVXY_SC, LVXY_MASTER, LVXY_CLICK, LVXY_COUNTIN,
    LVXY_MACRO_VAL, LVXY_PERF_K, LVXY_SMP_SLICES, LVXY_SMP_SCRUB, LVXY_ARP_STRUM, LVXY_MFILTER, LVXY_MRESO
};
typedef struct { int16_t kind, trk, id; } lv_xy_bind_t;
static lv_xy_bind_t lv_xy_bind[2];

/* ---- state file (vibe_store_*) ---- */
#define LV_SAVE_MAGIC 0x4C564231u   /* "LVB1" */
#define LV_SAVE_VER   8u            /* v8: LFO track routing; v7: XY pad learned target indices; v6: free tracks + bypass */
#define LV_SAVE_TRK_OLD 5u          /* v2/v3: T1..T4 + DRM */
#define LV_LEGACY_DRUM_TRK (NTRK - 1u)  /* index 7: old v2..v5 DRM slot (now track 8) */
typedef struct {
    int16_t p[P_COUNT];
    uint8_t eng_req, preset;
    uint8_t rsv[2];
    uint8_t arp_pat[16];
    step_t step[NSTEP];
} lv_save_trk_t;
typedef struct {
    uint32_t magic, ver;
    int16_t g[G_COUNT];
    int16_t sc[4];
    uint16_t master_q12;
    int8_t sel, octave;
    uint8_t solo, arm, click_mode_v, click_lvl_v, cin_bars_v;
    uint8_t rsv[5];
    lv_save_trk_t t[NTRK];
    macro_t macros[NMACROS];
    smp_ui_t smpui[NTRK];
    lv_xy_bind_t xy[2];         /* v7: learned parameter binding per X/Y axis */
    uint8_t lfo_trk[NTRK];      /* v8: per-track LFO target track (0..7; default self) */
} lv_save_t;
static lv_save_t lv_save;
static uint8_t lv_solo_mask, lv_arm_mask;

static void lv_store_save(void)
{
    memset(&lv_save, 0, sizeof lv_save);
    lv_save.magic = LV_SAVE_MAGIC; lv_save.ver = LV_SAVE_VER;
    for (uint32_t i = 0; i < G_COUNT; i++) lv_save.g[i] = song.g[i];
    for (uint32_t i = 0; i < 4u; i++) lv_save.sc[i] = song.sc[i];
    lv_save.master_q12 = (uint16_t)song.master_q12;
    lv_save.sel = (int8_t)song.sel;
    lv_save.octave = (int8_t)song.octave;
    lv_save.solo = lv_solo_mask; lv_save.arm = lv_arm_mask;
    lv_save.click_mode_v = click_mode; lv_save.click_lvl_v = click_lvl; lv_save.cin_bars_v = cin_bars;
    lv_save.rsv[2] = lv_smp_bank;
    lv_save.rsv[3] = (uint8_t)(int8_t)lv_clamp((int)lv_mfilter, -100, 100);
    lv_save.rsv[4] = (uint8_t)lv_clamp((int)lv_mres, 0, 127);
    for (uint32_t k = 0; k < NTRK; k++) {
        lv_save_trk_t *st = &lv_save.t[k];
        track_t *t = &trk[k];
        for (uint32_t i = 0; i < P_COUNT; i++) st->p[i] = t->p[i];
        st->eng_req = t->eng_req; st->preset = t->preset;
        st->rsv[0] = t->arp_strum; st->rsv[1] = t->bypass ? 1u : 0u;
        for (uint32_t i = 0; i < 16u; i++) st->arp_pat[i] = (uint8_t)(t->arp_pat[i] & 0x7Fu);
        for (uint32_t i = 0; i < NSTEP; i++) st->step[i] = t->step[i];
    }
    memcpy(lv_save.macros, loom_macros, sizeof lv_save.macros);
    memcpy(lv_save.smpui, smp_ui, sizeof lv_save.smpui);
    lv_save.xy[0] = lv_xy_bind[0];
    lv_save.xy[1] = lv_xy_bind[1];
    for (uint32_t i = 0; i < NTRK; i++) lv_save.lfo_trk[i] = (uint8_t)(lfo_trk[i] % NTRK);
    vibe_store_write("loomvibe.sav", &lv_save, (int)sizeof lv_save);
}
static uint8_t lv_remap_old_mask(uint8_t m)
{
    /* old tracks 0..3 stay, old track 4 (DRM) moves to index 7 (track 8) */
    uint8_t out = (uint8_t)(m & 0x0Fu);
    if (m & 0x10u) out |= (uint8_t)(1u << LV_LEGACY_DRUM_TRK);
    return out;
}
static void lv_load_track(lv_save_trk_t *st, uint32_t k, int legacy_arp)
{
    track_t *t = &trk[k];
    for (uint32_t i = 0; i < P_COUNT; i++) t->p[i] = st->p[i];
    t->eng_req = st->eng_req < NENGINES ? st->eng_req : (uint8_t)TRK_DEF[k % NTRK][0];
    t->preset = st->preset;
    if (!legacy_arp) {
        /* old single-note offset pattern (bit 7 = plays): map played steps to the root lane */
        for (uint32_t i = 0; i < 16u; i++) if (st->arp_pat[i] & 0x80u) legacy_arp = 1;
    }
    for (uint32_t i = 0; i < 16u; i++) {
        if (legacy_arp) t->arp_pat[i] = (uint8_t)((st->arp_pat[i] & 0x80u) ? 0x08u : 0u);
        else t->arp_pat[i] = (uint8_t)(st->arp_pat[i] & 0x7Fu);
    }
    t->arp_strum = st->rsv[0] <= 100u ? st->rsv[0] : 0u;
    t->bypass = st->rsv[1] ? 1u : 0u;
    for (uint32_t i = 0; i < NSTEP; i++) t->step[i] = st->step[i];
    for (uint32_t i = 0; i < P_COUNT; i++) {
        const param_desc_t *d = track_desc(t, i);
        if (d) t->p[i] = (int16_t)clamp(t->p[i], d->min, d->max);
    }
    fm6_track_loaded(t);
}
static int lv_store_load(int boot)
{
    memset(&lv_save, 0, sizeof lv_save);
    int r = vibe_store_read("loomvibe.sav", &lv_save, (int)sizeof lv_save);
    if (lv_save.magic != LV_SAVE_MAGIC) return 0;
    const int old_size = (int)(offsetof(lv_save_t, t) + LV_SAVE_TRK_OLD * sizeof(lv_save_trk_t));
    const int v4_size = (int)offsetof(lv_save_t, smpui);
    const int v5_size = (int)(((offsetof(lv_save_t, smpui) + 7u * sizeof(smp_ui_t)) + 3u) & ~(size_t)3u);
    const int v6_size = (int)offsetof(lv_save_t, xy);
    const int v7_size = (int)offsetof(lv_save_t, lfo_trk);
    int is_old = (lv_save.ver == 2u || lv_save.ver == 3u) && r == old_size;
    int is_v4 = lv_save.ver == 4u && r == v4_size;
    int is_v5 = lv_save.ver == 5u && r == v5_size;
    int is_v6 = lv_save.ver == 6u && r == v6_size;
    int is_v7 = lv_save.ver == 7u && r == v7_size;
    int is_v8 = lv_save.ver == LV_SAVE_VER && r == (int)sizeof lv_save;
    if (!is_old && !is_v4 && !is_v5 && !is_v6 && !is_v7 && !is_v8) return 0;
    int is_new = is_v4 || is_v5 || is_v6 || is_v7 || is_v8;

    if (is_old) {
        /* v2/v3 stored T1..T4 + DRM (index 4). Move old DRM to track 8 (index 7) and fill T5..T7 defaults;
         * the macro block is absent, so start from the factory macros. */
        static lv_save_trk_t moved;
        moved = lv_save.t[4];
        for (uint32_t k = 0; k < 3u; k++) lv_track_default(&trk[4u + k], 4u + k);
        lv_save.t[LV_LEGACY_DRUM_TRK] = moved;
        for (uint32_t k = 0; k < 4u; k++) lv_track_default(&trk[k], k); /* defaults for safety, overwritten below */
        macro_init();
        if (lv_save.sel == 4) lv_save.sel = (int8_t)LV_LEGACY_DRUM_TRK;
    }
    if (is_old && lv_save.ver == 2u) {
        /* draft v2 stored Loom's default CHR scale; use MAJ so generated pad chords are triads */
        for (uint32_t k = 0; k < LV_SAVE_TRK_OLD; k++)
            if (lv_save.t[k].p[P_SCALE] == 0) lv_save.t[k].p[P_SCALE] = 1;
    }
    for (uint32_t i = 0; i < G_COUNT; i++) song.g[i] = lv_save.g[i];
    for (uint32_t i = 0; i < 4u; i++) song.sc[i] = lv_save.sc[i];
    song.master_q12 = lv_save.master_q12 <= 4096 ? lv_save.master_q12 : 4096;
    song.sel = (uint8_t)(lv_save.sel >= 0 && lv_save.sel < NTRK ? lv_save.sel : 0);
    song.octave = (int8_t)clamp(lv_save.octave, -3, 3);
    if (is_old) {
        lv_solo_mask = lv_remap_old_mask(lv_save.solo);
        lv_arm_mask = lv_remap_old_mask(lv_save.arm);
    } else {
        lv_solo_mask = lv_save.solo & LV_TRK_MASK;
        lv_arm_mask = lv_save.arm & LV_TRK_MASK;
    }
    perf_solo = lv_solo_mask;
    click_mode = lv_save.click_mode_v <= 2u ? lv_save.click_mode_v : 0;
    click_lvl = lv_save.click_lvl_v <= 2u ? lv_save.click_lvl_v : 1;
    cin_bars = lv_save.cin_bars_v <= 2u ? lv_save.cin_bars_v : 0;
    song.rec = lv_arm_mask;
    for (uint32_t k = 0; k < NTRK; k++) {
        if (is_old && k >= 4u && k < LV_LEGACY_DRUM_TRK) continue;   /* T5..T7 already defaulted */
        if (is_old && k == 4u) continue;                   /* old DRM lives at t[4], now copied to track 8 */
        lv_load_track(&lv_save.t[k], k, is_old || is_v4);
        if (boot) { trk[k].engine = trk[k].eng_req; eng_mem_claim(&trk[k]); }
    }
    if (is_new) {
        memcpy(loom_macros, lv_save.macros, sizeof loom_macros);
        for (uint32_t m = 0; m < NMACROS; m++) {
            loom_macros[m].src = (uint8_t)clamp(loom_macros[m].src, 0, MS_N - 1);
            loom_macros[m].val = (uint8_t)clamp(loom_macros[m].val, 0, 127);
            for (uint32_t d = 0; d < NMACRO_DESTS; d++) {
                macro_dest_t *dc = &loom_macros[m].dest[d];
                dc->trk = (uint8_t)clamp(dc->trk, 0, NTRK - 1);
                dc->dest = (uint8_t)clamp(dc->dest, 0, MACRO_DEST_MFILTER);
                dc->amt = (int8_t)clamp(dc->amt, -64, 63);
            }
        }
    }
    /* v1.9 PATCH: 4 knob-driven macros (1-4) with two destinations each; macros 5-8 are
     * kept in the struct/state for DAW/parameter compatibility but no longer route. */
    for (uint32_t m = 0; m < NMACROS; m++) {
        if (m < 4u) {
            loom_macros[m].src = MS_KNOB;
            loom_macros[m].dest[2].dest = 0;
            loom_macros[m].dest[2].amt = 0;
        } else {
            loom_macros[m].src = MS_OFF;
            for (uint32_t d = 0; d < NMACRO_DESTS; d++) {
                loom_macros[m].dest[d].dest = 0;
                loom_macros[m].dest[d].amt = 0;
            }
        }
    }
    if (is_v8 || is_v7 || is_v6) {
        memcpy(smp_ui, lv_save.smpui, sizeof smp_ui);
    } else if (is_v5) {
        smp_ui_init_all();
        memcpy(smp_ui, lv_save.smpui, 7u * sizeof(smp_ui_t));
    } else {
        smp_ui_init_all();
    }
    lv_mfilter = 0; lv_mres = 0;
    if (is_v8 || is_v7) {
        lv_xy_bind[0] = lv_save.xy[0];
        lv_xy_bind[1] = lv_save.xy[1];
        lv_smp_bank = lv_save.rsv[2] < LV_USR_BANKS ? lv_save.rsv[2] : 0u;   /* v1.8: bank in reserved byte (0 = bank A for v1.7 saves) */
        lv_mfilter = (int16_t)lv_clamp((int)(int8_t)lv_save.rsv[3], -100, 100);   /* v1.10: master filter */
        lv_mres = (int16_t)lv_clamp((int)lv_save.rsv[4], 0, 127);                 /* v1.10: master resonance */
    } else {
        lv_xy_bind[0] = lv_xy_bind[1] = (lv_xy_bind_t){0, 0, 0};
        lv_smp_bank = 0;
    }
    for (uint32_t i = 0; i < NTRK; i++)
        lfo_trk[i] = (is_v8 && lv_save.lfo_trk[i] < NTRK) ? lv_save.lfo_trk[i] : (uint8_t)i;
    for (uint32_t p = 0; p < NTRK; p++) smp_ui_sanitize(&smp_ui[p]);
    vibe_tempo_set((float)song.g[G_BPM]);
    if (!boot) lv_usr_bank_request(lv_smp_bank);
    return 1;
}

/* ---- audio: internal 44.1 kHz blocks resampled to the host rate ---- */
static float lv_sr = 48000.0f;
static int32_t lv_mix32[2 * CTL];
static float lv_pipe_l[CTL], lv_pipe_r[CTL];
static int lv_pipe_i = CTL;
static uint32_t lv_ms_acc;
static double lv_phase;
static float lv_prev_l, lv_prev_r, lv_next_l, lv_next_r;
static int lv_rs_init;
static uint32_t lv_mo_frame;

static void lv_rec_audio_block(const float *in1, const float *in2, int frames)
{
    uint32_t go = lv_rec_go;
    if (go && go != lv_rec_seen) {
        VIBE_ACQUIRE();
        lv_rec_seen = go;
        lv_rec_running = 1;
        lv_rec_n_local = 0;
        lv_rec_pred = 0;
        lv_rec_idx = 0;
        lv_rec_sum = 0;
        lv_rec_cnt = 0;
        lv_rec_phase = 0.0f;
        lv_rec_input_ok = 0;
        lv_rec_level = 0;
        lv_rec_n = 0;
    }
    if (!lv_rec_running) return;
    if (in1 || in2) {
        lv_rec_input_ok = 1;
        float step = (float)LV_REC_RATE / (lv_sr > 1000.0f ? lv_sr : 48000.0f);
        int32_t pk = 0;
        for (int i = 0; i < frames && lv_rec_n_local < LV_REC_MAX_SAMPLES; i++) {
            float x;
            if (in1 && in2) x = (in1[i] + in2[i]) * 0.5f;
            else x = in1 ? in1[i] : in2[i];
            if (!(x == x)) x = 0.0f;
            if (x > 1.0f) x = 1.0f; else if (x < -1.0f) x = -1.0f;
            int32_t s = (int32_t)(x * 32767.0f);
            int32_t a = s < 0 ? -s : s;
            if (a > pk) pk = a;
            lv_rec_sum += s;
            lv_rec_cnt++;
            lv_rec_phase += step;
            while (lv_rec_phase >= 1.0f && lv_rec_n_local < LV_REC_MAX_SAMPLES) {
                lv_rec_phase -= 1.0f;
                int32_t smp = lv_rec_cnt ? lv_rec_sum / lv_rec_cnt : 0;
                lv_rec_sum = 0;
                lv_rec_cnt = 0;
                if (smp < -32768) smp = -32768; else if (smp > 32767) smp = 32767;
                int code = lv_rec_ima_encode(smp, &lv_rec_pred, &lv_rec_idx);
                uint32_t n = lv_rec_n_local;
                if ((n & 1u) == 0u) lv_rec_adpcm[n >> 1] = (uint8_t)code;
                else lv_rec_adpcm[n >> 1] |= (uint8_t)(code << 4);
                lv_rec_n_local = n + 1u;
            }
        }
        lv_rec_n = lv_rec_n_local;
        int32_t old = (int32_t)lv_rec_level;
        int32_t lvl = pk > old ? pk : old - old / 4;
        lv_rec_level = (uint32_t)(lvl > 0 ? lvl : 0);
    } else {
        int32_t old = (int32_t)lv_rec_level;
        lv_rec_level = (uint32_t)(old - old / 4);
    }
    if (lv_rec_n_local >= LV_REC_MAX_SAMPLES || lv_rec_stop_req == lv_rec_seen) {
        lv_rec_n = lv_rec_n_local;
        lv_rec_running = 0;
        VIBE_RELEASE();
        lv_rec_done = lv_rec_seen;
    }
}

/* ---- live oscilloscope ring (master mix, written by audio flow; read in draw) ---- */
#define LV_SCOPE_RING 2048u
#define LV_SCOPE_FRAMES 9u
#define LV_SCOPE_PTS 64u
#define LV_SCOPE_WIN 1024u
static int16_t lv_scope_ring[LV_SCOPE_RING];
static volatile uint32_t lv_scope_wr;
static int16_t lv_scope_hist[LV_SCOPE_FRAMES][LV_SCOPE_PTS];
#define LV_SCOPE_TICK 15000u   /* phase units (ms x BPM) of one 1/16 note: 60000 / (4 * BPM) ms */
static uint32_t lv_scope_phase = LV_SCOPE_TICK;   /* 0..LV_SCOPE_TICK-1; drives smooth recede/fade */
static uint32_t lv_scope_last_ms;

static void lv_scope_update(void)
{
    uint32_t now = fm1_ms;
    uint32_t dt = now - lv_scope_last_ms;
    lv_scope_last_ms = now;
    uint32_t bpm = (uint32_t)clamp((int)song.g[G_BPM], 40, 240);
    uint64_t ph = (uint64_t)lv_scope_phase + (uint64_t)dt * bpm;
    uint32_t steps = (uint32_t)(ph / LV_SCOPE_TICK);
    lv_scope_phase = (uint32_t)(ph % LV_SCOPE_TICK);
    if (!steps) return;
    /* History advances one trace per 1/16 note at the current BPM; the fractional phase moves and
     * fades the old traces smoothly between ticks (lv_draw_scope). */
    uint32_t wr = lv_scope_wr;
    VIBE_ACQUIRE();
    if (steps >= LV_SCOPE_FRAMES) {
        memset(lv_scope_hist, 0, sizeof lv_scope_hist);
    } else {
        for (uint32_t f = LV_SCOPE_FRAMES - 1u; f >= steps; f--)
            memcpy(lv_scope_hist[f], lv_scope_hist[f - steps], sizeof lv_scope_hist[0]);
        for (uint32_t f = 0; f < steps; f++)
            memset(lv_scope_hist[f], 0, sizeof lv_scope_hist[0]);
    }
    uint32_t avail = wr < LV_SCOPE_RING ? wr : LV_SCOPE_RING;
    uint32_t win = LV_SCOPE_WIN;
    if (win > avail) win = avail;
    if (win < 2u) { memset(lv_scope_hist[0], 0, sizeof lv_scope_hist[0]); return; }
    uint32_t base = wr - win;
    for (uint32_t p = 0; p < LV_SCOPE_PTS; p++) {
        uint32_t a = base + (uint32_t)(((uint64_t)p * win) / LV_SCOPE_PTS);
        uint32_t b = base + (uint32_t)(((uint64_t)(p + 1u) * win) / LV_SCOPE_PTS);
        if (b <= a) b = a + 1u;
        int32_t sum = 0, cnt = 0;
        for (uint32_t k = a; k < b && k < wr; k++) { sum += lv_scope_ring[k & (LV_SCOPE_RING - 1u)]; cnt++; }
        lv_scope_hist[0][p] = (int16_t)(cnt ? clamp(sum / cnt, -32768, 32767) : 0);
    }
}

/* v1.10 master output lowpass/highpass sweep + resonance: processed after the master chain and click,
 * before the scope/output. Uses the engine's trapezoidal SVF (dsp.c, 0..127<<8 cutoff, damping Q12);
 * 0 cutoff + 0 resonance = bypass and bit-identical. */
#define LV_MF_LOW (28 << 8)    /* ~114 Hz at the low end of the sweep */
#define LV_MF_TOP (126 << 8)   /* ~15 kHz when open */
static struct {
    int32_t lc, hc, la, ha, reso;
    tsvf_t lp, hp;
    int32_t lz[4], hz[4];
} lv_mf = { .lc = LV_MF_TOP, .hc = LV_MF_LOW };
static inline int32_t lv_tsvf(int32_t x, int32_t *ic1, int32_t *ic2, const tsvf_t *c, int32_t kd, int hp)
{
    int32_t v3 = x - *ic2;
    int32_t v1 = (c->a1 * *ic1 + c->a2 * v3) >> 13;
    int32_t v2 = *ic2 + ((c->a2 * *ic1 + c->a3 * v3) >> 13);
    *ic1 = lv_clamp(2 * v1 - *ic1, -150000, 150000);
    *ic2 = lv_clamp(2 * v2 - *ic2, -150000, 150000);
    return hp ? x - ((kd * v1) >> 12) - v2 : v2;
}
static void lv_master_filter_block(int32_t *buf, uint32_t n)
{
    int32_t v = lv_mfilter_effective();
    int32_t res = lv_clamp((int)lv_mres, 0, 127);
    lv_mf.reso += lv_clamp(res - lv_mf.reso, -4, 4);
    int32_t lt = LV_MF_TOP, ht = LV_MF_LOW;
    if (v < 0) lt = LV_MF_TOP + (v * (LV_MF_TOP - LV_MF_LOW)) / 100;
    else if (v > 0) ht = LV_MF_LOW + (v * (LV_MF_TOP - LV_MF_LOW)) / 100;
    lv_mf.lc += lv_clamp(lt - lv_mf.lc, -384, 384);
    lv_mf.hc += lv_clamp(ht - lv_mf.hc, -384, 384);
    int32_t lon = (v < 0 || lv_mf.lc < LV_MF_TOP) ? 32768 : 0;
    int32_t hon = (v > 0 || lv_mf.hc > LV_MF_LOW) ? 32768 : 0;
    lv_mf.la += lv_clamp(lon - lv_mf.la, -SL_SLOPE, SL_SLOPE);
    lv_mf.ha += lv_clamp(hon - lv_mf.ha, -SL_SLOPE, SL_SLOPE);
    if (!lv_mf.la && !lv_mf.ha) {
        lv_mf.lz[0] = lv_mf.lz[1] = lv_mf.lz[2] = lv_mf.lz[3] = 0;
        lv_mf.hz[0] = lv_mf.hz[1] = lv_mf.hz[2] = lv_mf.hz[3] = 0;
        return;
    }
    int32_t kd = 4096 - lv_mf.reso * 3504 / 127;   /* damping Q12: 1.0 (clean) .. 0.145 (resonant) */
    tsvf_coef_k(&lv_mf.lp, lv_mf.lc, kd);
    tsvf_coef_k(&lv_mf.hp, lv_mf.hc, kd);
    for (uint32_t i = 0; i < n; i++) {
        int32_t l = buf[2u * i], r = buf[2u * i + 1u];
        if (lv_mf.la) {
            int32_t fl = lv_tsvf(l, &lv_mf.lz[0], &lv_mf.lz[1], &lv_mf.lp, kd, 0);
            int32_t fr = lv_tsvf(r, &lv_mf.lz[2], &lv_mf.lz[3], &lv_mf.lp, kd, 0);
            l = pf_mix(l, fl, lv_mf.la);
            r = pf_mix(r, fr, lv_mf.la);
        }
        if (lv_mf.ha) {
            int32_t fl = lv_tsvf(l, &lv_mf.hz[0], &lv_mf.hz[1], &lv_mf.hp, kd, 1);
            int32_t fr = lv_tsvf(r, &lv_mf.hz[2], &lv_mf.hz[3], &lv_mf.hp, kd, 1);
            l = pf_mix(l, fl, lv_mf.ha);
            r = pf_mix(r, fr, lv_mf.ha);
        }
        buf[2u * i] = softclip(l);
        buf[2u * i + 1u] = softclip(r);
    }
}

static void lv_render_block(void)
{
    lv_process_queue();
    lv_strum_tick(CTL);
    mix_block(lv_mix32, CTL);
    click_render(lv_mix32, CTL);
    lv_master_filter_block(lv_mix32, CTL);
    uint32_t sw = lv_scope_wr;
    for (uint32_t i = 0; i < CTL; i++) {
        int32_t l = lv_mix32[2u * i], r = lv_mix32[2u * i + 1u];
        if (l > 32767) l = 32767; else if (l < -32768) l = -32768;
        if (r > 32767) r = 32767; else if (r < -32768) r = -32768;
        lv_pipe_l[i] = (float)l * (1.0f / 32768.0f);
        lv_pipe_r[i] = (float)r * (1.0f / 32768.0f);
        lv_scope_ring[(sw + i) & (LV_SCOPE_RING - 1u)] = (int16_t)((l + r) >> 1);
    }
    VIBE_RELEASE();
    lv_scope_wr = sw + CTL;
    lv_pipe_i = 0;
    lv_ms_acc += CTL * 1000u;
    while (lv_ms_acc >= (uint32_t)FS) { lv_ms_acc -= (uint32_t)FS; fm1_ms++; }
}
static inline void lv_internal_frame(float *l, float *r)
{
    if (lv_pipe_i >= CTL) lv_render_block();
    *l = lv_pipe_l[lv_pipe_i];
    *r = lv_pipe_r[lv_pipe_i];
    lv_pipe_i++;
}

#endif /* LV_CORE_H */

/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Felucca UI drawing: the header, the four knob cards, the footer (steps + engine / preset / page)
 * and the frame; the panel between the cards and the footer is ui_graph.c. The layout:
 * flat SURF cards and panels on BG,
 * rounded corners, no rules (MENU > STYLE LINE: no SURF, 1 px rules between the areas instead: draw_gaps), colours from the theme tokens only (gfx.c T_*).
 * Type, by role: M (15 px) what is read: values, titles, messages, every list's rows, the
 * selected item's detail; S (12 px) what describes it: labels, units, key hints (a keycap's word), the footer, map
 * and layer cells, graph annotations, document text; L (28 px) the one big readout of a screen. Where M cannot fit
 * (a card value with its unit wider than the card, a dialog question or a header message too long) it is set in S;
 * free text (names) is ellipsised at its size. */
static void draw_menu(void);
static int name_on(void);                              /* NAME (ui_name.c) */
static uint64_t lock_held(void);                       /* parameter locks: the steps held on STEP (ui_input.c) */
static void name_draw(void);
#include "ui_help.c"                                   /* 1.5: HELP's hints (draw_foot, ui_layer.c draw_layer) */

/* --------------------------------------------------------- drawing --- */
#define COL_W CARD_W                                  /* a card: 57 x 44 at x 3 + 59 c, y 28 */
#define COL_H CARD_H

static int32_t batt_level(void)                         /* thresholds 531 / 561 / 591 on ADC ch3 */
{
    return song.batt_raw >= 591 ? 3 : song.batt_raw >= 561 ? 2 : song.batt_raw >= 531 ? 1 : 0;
}
/* A USB host powers us; there is no separate charger status line.
 * 4 means external power (a steady bolt inside the battery), otherwise its level. */
static int32_t batt_shown(void)
{
    if (usb.config && !usb.suspended)
        return 4;
    return batt_level();
}

/* REC: filled, the selected track armed; outlined, another track armed */
static void draw_rec_mark(int32_t x, uint16_t bg)
{
    if (song.rec)
        cv_icon_mid(x, H_HEAD / 2, 16, (song.rec >> song.sel) & 1u ? ICON_X_REC : ICON_X_REC_O, T_REC, bg);
}

/* the battery: a 16 px Fukiai icon. The stock thresholds give 0..3 bars of 3; the font has 0..4 bars of 4:
 * each level takes the nearest share, 0 -> battery_0 (empty), 1 (1/3) -> battery_1 (1/4), 2 (2/3) ->
 * battery_3 (3/4), 3 (full) -> battery_4 (battery_2 is not used); USB power: battery_charging.
 * Colours as the drawn battery had them: one bar left the accent, empty MID (its outline), else THEME */
static uint32_t batt_icon(int32_t lvl)
{
    static const uint8_t I[5] = {ICON_X_BAT0, ICON_X_BAT1, ICON_X_BAT3, ICON_X_BAT4, ICON_X_BAT_CHG};
    return I[clamp(lvl, 0, 4)];
}
static void draw_battery(int32_t bx)
{
    int32_t lvl = batt_shown();
    cv_icon_mid(bx, H_HEAD / 2, 24, batt_icon(lvl), lvl == 1 ? T_ACCENT : lvl == 0 ? T_MID : T_THEME, T_BG);   /* 24 px: the glyph is wide and short */
}

/* ---------------------------------------------------- rolling digits --- */
/* A number that changes rolls its changed digits like a slot machine; only the drawing: the value, the gauge,
 * the hot colour and the sound change at once. Up: the old digit leaves upward and the new one comes from below;
 * down: the reverse. ROLL_FRAMES UI frames (ui.frame, ~135 ms) on an integer ease-out (ROLL_EASE: cubic, over
 * half-way in a quarter of the time, no overshoot); the ones digit first, each place one frame later, all ending
 * together on a frame equal to the static render. Clipped to the value strip, which alone is redrawn while it
 * rolls (a card: rows ROLL_Y.., the header: the BPM's columns). Characters other than digits never roll.
 * A change during a roll retargets it: it restarts from the value it was going to. Shown at once (no roll):
 * a change within ROLL_SNAP frames of the last one (a fast turn reads better as plain numbers), another
 * shape (length, sign, a non-digit, a name or an enum, a value set in S), another label or unit, a track /
 * engine / palette change (ui.roll[].sig), ui.force (a page change), a card's first draw; MENU > ANIM OFF (#46). */
#define ROLL_FRAMES 9u
#define ROLL_SNAP 3u                                    /* frames (~45 ms) */
#define ROLL_BPM 4u                                     /* ui.roll[]: the four cards, then the header BPM */
#define ROLL_Y 18                                       /* a card's value strip: rows 18..34, its figures (21..31) in the middle, */
#define ROLL_H 17                                       /* the label (MONO's chip: to row 17) above it, the gauge (38) below */
static const uint8_t ROLL_EASE[17] = {0, 45, 84, 118, 147, 172, 193, 210, 223, 234, 242, 247, 251, 253, 254, 255, 255};

static int roll_digit(char c) { return c >= '0' && c <= '9'; }
/* +1 / -1: b rolls in from a (same length, digits where a has digits, the rest equal and one of + - .),
 * the sign of b - a; 0: b is shown at once */
static int roll_dir(const char *a, const char *b)
{
    uint32_t i;
    int d = 0, neg = 0;
    for (i = 0; a[i] || b[i]; i++) {
        if (i + 1u >= sizeof ui.roll[0].from || roll_digit(a[i]) != roll_digit(b[i]))
            return 0;
        if (!roll_digit(a[i]) && (a[i] != b[i] || (a[i] != '-' && a[i] != '+' && a[i] != '.')))
            return 0;
        neg |= a[i] == '-';
        if (!d && a[i] != b[i])
            d = b[i] > a[i] ? 1 : -1;
    }
    return neg ? -d : d;
}
/* field k now shows b instead of a: roll (a retarget mid-roll), or snap */
static void roll_note(uint32_t k, const char *a, const char *b, int snap)
{
    uint32_t el = (uint8_t)(ui.frame - ui.roll[k].t0);
    int d = roll_dir(a, b);
    ui.roll[k].t0 = (uint8_t)ui.frame;
    ui.roll[k].from[0] = 0;
    if (snap || !d || el < ROLL_SNAP || (ui_prefs & PREF_ANIM_OFF))
        return;
    str_cpy(ui.roll[k].from, a, sizeof ui.roll[k].from);
    ui.roll[k].dir = (int8_t)d;
}
/* s (M) at x, y with field k's roll: each character at its pen in s (the digits are tabular and never kerned,
 * so the old value has the same pens); a rolling digit has moved o of the strip's h rows (ROLL_EASE, one frame
 * later per place from the right), clipped to the strip. The roll's last frame clears it: the static text. */
static int32_t roll_text(uint32_t k, int32_t x, int32_t y, const char *s, uint16_t fg)
{
    const aafont_t *f = &AF_M;
    uint32_t e = (uint8_t)(ui.frame - ui.roll[k].t0) + 1u, i, p = 0;
    const char *a = ui.roll[k].from;
    int32_t cy = k < ROLL_BPM ? ROLL_Y : 0, h = k < ROLL_BPM ? ROLL_H : H_HEAD;
    uint16_t bg = k < ROLL_BPM ? T_SURF : T_BG;
    char t[8], ch[2] = {0, 0};
    if (e >= ROLL_FRAMES)
        ui.roll[k].from[0] = 0;
    if (!a[0])
        return cv_text_on(x, y, f, s, fg, bg);
    str_cpy(t, s, sizeof t);
    for (i = 0; s[i]; i++)
        p += (uint32_t)roll_digit(s[i]);
    cv_cy0 = (int16_t)(cy + cv_oy);                     /* the strip (the static characters lie inside it) */
    cv_cy1 = (int16_t)(cy + cv_oy + h);
    cv_scroll = 1;                                      /* (the lint: rolling digits are cut on purpose) */
    for (i = 0; s[i]; i++) {
        int32_t px, ny = y;
        t[i] = 0;
        px = x + text_w(f, t);                          /* (its pen: no digit kerns) */
        t[i] = s[i];
        p -= (uint32_t)roll_digit(s[i]);
        if (s[i] != a[i]) {                             /* p: the places right of it */
            int32_t o = 0, dir = ui.roll[k].dir;
            if (e > p)                                  /* (e < ROLL_FRAMES: the LUT index stays in 1..16) */
                o = (int32_t)((ROLL_EASE[((e - p) * 32u / (ROLL_FRAMES - p) + 1u) >> 1] * (uint32_t)h + 128u) >> 8);
            ch[0] = a[i];
            cv_text_on(px, y - dir * o, f, ch, fg, bg);
            ny = y + dir * (h - o);
        }
        ch[0] = s[i];
        cv_text_on(px, ny, f, ch, fg, bg);
    }
    cv_cy0 = 0;
    cv_cy1 = (int16_t)cv_h;
    cv_scroll = 0;
    return x + text_w(f, s);
}

/* the header (y 0..24), three calm slots (1.2):
 *   left    the selected track's cushion (ink 4..20), the PROJECT slot letter of its pattern ("1 A", head_slot), the REC
 *           mark attached (filled: it is armed; outlined: another). A message centred hides the letter (its room)
 *   centre  the play state (stop, play, the song's disc), the metronome and the BPM, its ink centred on x 120 (BPM
 *           LOCK ON: a lock right of it). The metronome swings on the click's beats (seq.c click_beat_now): mirrored
 *           on the bar's 2nd and 4th, the accent's on its 1st; stopped, still and MID
 *   right   the octave, or the song row while a song plays (ending at 208), and the battery (ink 216..236; its bolt
 *           says USB power: no separate USB icon)
 * A message or a layer's label replaces the centre and the octave, centred on x 120, up to
 * 166 px; while the BPM is being changed (a SELECT turn: bpm_t) or in the GLO layer the centre stays and the message
 * goes right of the BPM (over the right slot). Every element's ink centred on row 12 (H_HEAD / 2; ui_test.c
 * test_head_centres): icons by cv_icon_mid, text by its capitals' band (CAP_IN; the odd row left over above it, as
 * everywhere): M (BPM, the song row, the octave, a message: capitals rows 6..16) from y 2, S (OCT, a key hint: rows 7..15)
 * from y 4 */
#define HEAD_SY CAP_IN(S, H_HEAD)
#define HEAD_MY CAP_IN(M, H_HEAD)
#define HEAD_TRK_X 4                                   /* the track cushion's cell */
#define HEAD_REC_X 20                                  /* the REC mark's cell (ink 23..33), after the slot letter if any */
#define HEAD_SLOT_X 23                                 /* the slot letter's pen (ui_draw.c head_slot) */
#define HEAD_BAT_X 214                                 /* the battery's cell */
#define HEAD_GRP_R 208                                 /* the octave / song row ends here */
#define HEAD_MSG_W 166                                 /* a message centred on x 120: 37..203 (after the REC mark) */
#define HEAD_GAP 4                                     /* ink to ink: the metronome -> the BPM -> the lock */
#define HEAD_PLAY_GAP 6                                /* the play state -> the metronome */
/* the header's centre: the pen of the BPM, its ink, the metronome's ink (x0 .. x1), the BPM's rolling strip (sx0 ..
 * sx1: between the metronome's cell, either way round, and the lock's). Placed by as many 0s as the BPM has digits
 * (tabular figures: the same advance), so nothing moves while the tempo changes, only with a digit more or less; the
 * BPM's ink then sits within a pixel or so of x 120 */
typedef struct { int32_t bx, b[4], mx0, mx1, sx0, sx1; } head_geo_t;
static void head_geo(head_geo_t *g, const char *bpm)
{
    int32_t ib[4], lb[4], c = 16;
    uint32_t sz = 16;
    char z[8] = "0000000";
    z[str_len(bpm) < 7u ? str_len(bpm) : 7u] = 0;
    g->bx = ink_in(&AF_M, z, 240);
    text_ink(&AF_M, z, g->b);
    icon_ink(16, ICON_TEMPO, ib);
    if (icon_cell(&sz, ICON_TEMPO) >= 0)
        c = (int32_t)sz;
    g->mx1 = g->bx + g->b[0] - HEAD_GAP;
    g->mx0 = g->mx1 - (ib[2] - ib[0]);
    g->sx0 = g->mx1 + (ib[0] > c - ib[2] ? ib[0] : c - ib[2]);
    icon_ink(16, ICON_X_LOCK, lb);
    g->sx1 = g->bx + g->b[2] + HEAD_GAP - lb[0];
}
/* the metronome with its ink at x0 (beat: click_beat_now; the 2nd and 4th mirrored, the same ink box; the 1st the
 * accent's). Mirrored by cv_flip: the cell's alpha drawn right to left, no second glyph */
static void head_metro(int32_t x0, int32_t beat)
{
    int32_t ib[4], c = 16;
    uint32_t sz = 16;
    icon_ink(16, ICON_TEMPO, ib);
    if (icon_cell(&sz, ICON_TEMPO) >= 0)
        c = (int32_t)sz;
    cv_flip = (uint8_t)(beat > 0 && (beat & 1));
    cv_icon_mid(x0 - (cv_flip ? c - ib[2] : ib[0]), H_HEAD / 2, 16, ICON_TEMPO, beat == 0 ? T_ACCENT : T_MID, T_BG);
    cv_flip = 0;
}
/* the width cv_free_hint(x, .., s, .., maxw) draws (its word, keycap and the ellipsised rest) */
static int32_t head_hint_w(const char *s, int32_t maxw)
{
    uint32_t n, i;
    int32_t id = kc_tag(s, &n), w = 0;
    char b[48];
    for (i = 0; id < 0 && i < 7u && s[i] && s[i] != ' '; i++)
        ;
    if (id < 0 && i && s[i] == ' ' && (id = kc_tag(s + i + 1u, &n)) >= 0) {
        char wd[8] = {0};
        uint32_t j;
        for (j = 0; j < i; j++)
            wd[j] = s[j];
        w = text_w(&AF_S, wd) + KH_GAP;
        s += i + 1u;
    }
    if (id >= 0 && kc_w((uint32_t)id) + KH_GAP < maxw - w) {
        w += kc_w((uint32_t)id) + KH_GAP;
        s += n;
        while (*s == ' ')
            s++;
        if (!*s)
            return w - KH_GAP;
    }
    text_fit(b, sizeof b, s, &AF_S, maxw - w);
    return w + text_w(&AF_S, b);
}
/* a key hint: a keycap first, or after the first word ("[SAVE] HOLD TO UNDO", "HOLD [GLO] QUICK"; cv_free_hint) */
static int head_is_hint(const char *s)
{
    uint32_t n, i;
    if (kc_tag(s, &n) >= 0)
        return 1;
    for (i = 0; i < 7u && s[i] && s[i] != ' '; i++)
        ;
    return i && s[i] == ' ' && kc_tag(s + i + 1u, &n) >= 0;
}
/* a message / a layer's label at x, or centred on x 120 (x < 0), at most maxw px with its
 * icon (ui.c MSG_NOFILE: the accent's) and a locked layer's lock. A message in M (as the panel's titles), a key hint
 * (a layer's label, "[SAVE] HOLD TO UNDO") in S as every keycap's word; a message M cannot hold in maxw (right of the
 * BPM; a long name) in S, ellipsised there if it must be */
static void head_msg(int32_t x, int32_t maxw)
{
    const char *m = ui.msg_t ? ui.msg : layer_head();
    int lock = !ui.msg_t && layer_locked();   /* #83: locked open (a double tap): the lock after its name */
    int icon = m[0] == MSG_NOFILE[0];
    int32_t lw = lock ? 15 : 0, iw = icon ? 16 + KH_GAP : 0;   /* the lock: its cell 6 px on, its ink to 15 */
    int big = !head_is_hint(m + icon) && text_w(&AF_M, m + icon) <= maxw - lw - iw;
    if (x < 0)
        x = 120 - HALF_UP(iw + (big ? text_w(&AF_M, m + icon) : head_hint_w(m + icon, maxw - lw - iw)) + lw);
    if (icon)
        x += cv_icon_mid(x, H_HEAD / 2, 16, ICON_X_NOFILE, T_ACCENT, T_BG) + KH_GAP;
    if (big) {
        GFX_HOOK_ALIGN(0, 0, 0, H_HEAD, AL_V, "header text on its middle");
        x = cv_text(x, HEAD_MY, &AF_M, m + icon, T_TEXT);
    } else {
        x = cv_free_hint(x, HEAD_SY, m + icon, T_TEXT, T_BG, maxw - lw - iw);   /* (may start with a keycap) */
    }
    if (lock)
        cv_icon_mid(x + 6, H_HEAD / 2, 16, ICON_X_LOCK, T_THEME, T_BG);
}
/* the slot letter after the track's cushion (1.2): the PROJECT slot of the pattern the selected track plays or edits.
 * A song playing: its section's slot for the track ("-" silent there); else the slot the working pattern came from
 * (ui.c pat_from: the last PROJECT load or save), with a mark ("A*") once it was edited since (its steps, LEN DIV SWING
 * GATE, QUANTIZE or automation: ui.c pat_from_sig); none at power-on, after a PHRASES pattern or the editor's restore.
 * b: the letter (b[1] '*' or 0); 0 = none */
static int head_slot(char *b)
{
    uint32_t k = song.sel % NTRK, s;
    b[1] = b[2] = 0;
    if (chain.running) {
        s = chain.lane[k];
        b[0] = s < 4u ? (char)('A' + s) : '-';
        return 1;
    }
    if (!pat_from[k] || pat_from[k] > 4u)
        return 0;
    b[0] = (char)('A' + pat_from[k] - 1u);
    if (pat_from_sig(TSEL) != pat_from_h[k])
        b[1] = '*';
    return 1;
}
/* the octave, or the song row while a song plays, its right end at HEAD_GRP_R */
static void head_group(void)
{
    char b[8];
    int32_t x;
    if (chain.running) {
        fmt_int(b, (int32_t)chain.row + 1);
        x = HEAD_GRP_R - (16 + 4 + text_w(&AF_M, b));
        x += cv_icon_mid(x, H_HEAD / 2, 16, ICON_X_SONG, T_MID, T_BG);   /* SONG: the disc */
    } else {
        str_cpy(b, song.octave > 0 ? "+" : "", sizeof b);
        fmt_int(b + str_len(b), song.octave);
        x = HEAD_GRP_R - (text_w(&AF_S, "OCT") + 4 + text_w(&AF_M, b));
        GFX_HOOK_ALIGN(0, 0, 0, H_HEAD, AL_V, "header text on its middle");
        x = cv_text(x, HEAD_SY, &AF_S, "OCT", T_MID);
    }
    GFX_HOOK_ALIGN(0, 0, 0, H_HEAD, AL_V, "header text on its middle");
    cv_text(x + 4, HEAD_MY, &AF_M, b, T_THEME);
}
static void draw_head(void)
{
    static int16_t metro_x = -1;                       /* the metronome's ink as drawn (-1: hidden), its beat */
    static int8_t metro_beat;
    char b[16];
    head_geo_t g;
    int32_t beat = -1;                                 /* the metronome stands still (its swing removed in 1.1.5) */
    uint32_t rec = (song.rec >> song.sel) & 1u ? 2u : song.rec != 0u;   /* 2 the selected track armed, 1 another */
    char sl[3];
    int slot = head_slot(sl);
    uint32_t sig = (uint32_t)song.playing * 3u + rec * 5u + (uint32_t)(song.octave + 8) * 11u + song.sel * 13131u +
                   (ui.msg_t ? str_hash(7u, ui.msg) : ui.layer * 7919u + (uint32_t)layer_locked() * 3u) + (uint32_t)song.g[G_BPM] * 101u + (ui.bpm_t != 0) * 31u +
                   (uint32_t)seq_counting() * 7u + (ui_prefs & PREF_BPM_LOCK) * 4099u +
                   (uint32_t)batt_shown() * 7777u + (chain.running ? (chain.row + 1u) * 104729u : 0u) +
                   (slot ? str_hash(11u, sl) : 0u);
    int msg = ui.msg_t || ui.layer;
    int centre = !msg || ui.bpm_t || ui.layer == LAYER_GLO;   /* the BPM being changed: it stays, the message right */
    int32_t rx = HEAD_REC_X;
    if (song.g[G_BPM] != ui.roll_bpm) {
        char a[8];
        fmt_int(a, ui.roll_bpm);
        fmt_int(b, song.g[G_BPM]);
        roll_note(ROLL_BPM, a, b, ui.force);
        ui.roll_bpm = song.g[G_BPM];
    } else if (ui.force) {
        ui.roll[ROLL_BPM].from[0] = 0;
    }
    if (!centre)                                       /* (a message over the BPM: no roll there to finish; CLOCK's */
        ui.roll[ROLL_BPM].from[0] = 0;                 /* BPM knob turned while one shows) */
    fmt_int(b, song.g[G_BPM]);
    head_geo(&g, b);
    if (!ui.force && sig == ui.head_sig) {
        if (ui.roll[ROLL_BPM].from[0] && centre) {     /* rolling: the BPM's strip only */
            cv_begin((uint32_t)(g.sx1 - g.sx0), H_HEAD, T_BG);
            roll_text(ROLL_BPM, g.bx - g.sx0, HEAD_MY, b, ui.bpm_t ? T_ACCENT : T_THEME);
            cv_blit((uint32_t)g.sx0, Y_HEAD);
        }
        if (metro_x >= 0 && beat != metro_beat) {      /* a beat: the metronome's cell only (either way round) */
            int32_t cx = g.mx0 - (g.sx0 - g.mx1);
            metro_beat = (int8_t)beat;
            cv_begin((uint32_t)(g.sx0 - cx), H_HEAD, T_BG);
            head_metro(g.mx0 - cx, beat);
            cv_blit((uint32_t)cx, Y_HEAD);
        }
        return;
    }
    ui.head_sig = sig;
    metro_x = -1;
    cv_begin(240, H_HEAD, T_BG);
    cv_icon_mid(HEAD_TRK_X, H_HEAD / 2, 16, trk_icon(song.sel, 1), T_THEME, T_BG);
    if (slot && (centre || !msg)) {                    /* the slot letter (not under a message centred: its room) */
        char l[2] = {sl[0], 0};
        GFX_HOOK_ALIGN(0, 0, 0, H_HEAD, AL_V, "header text on its middle");
        rx = cv_text(HEAD_SLOT_X, HEAD_MY, &AF_M, l, sl[0] == '-' ? T_MID : T_THEME);
        if (sl[1])                                     /* edited since: the mark, up by the letter's top */
            rx = cv_text(rx, HEAD_MY, &AF_M, "*", T_MID);
        rx += 1;                                       /* (the REC mark's cell after it, its ink 3 px on) */
    }
    draw_rec_mark(rx, T_BG);
    if (centre) {
        int32_t ib[4], lx = g.bx + g.b[2];             /* lx: the right end of the BPM (and its lock) */
        uint32_t id = song.playing ? (chain.running ? ICON_X_SONG : ICON_X_PLAY) : seq_counting() ? ICON_X_PLAY : ICON_X_STOP;
        icon_ink(16, id, ib);                          /* the play state: the song's disc, play (counting in: the
                                                        * accent's, about to play), stop */
        cv_icon_mid(g.mx0 - HEAD_PLAY_GAP - ib[2], H_HEAD / 2, 16, id,
                    song.playing ? T_THEME : seq_counting() ? T_ACCENT : T_MID, T_BG);
        head_metro(g.mx0, beat);
        metro_x = (int16_t)g.mx0;
        metro_beat = (int8_t)beat;
        if (!ui.roll[ROLL_BPM].from[0])
            GFX_HOOK_ALIGN(0, 0, 0, H_HEAD, AL_V, "header text on its middle");
        roll_text(ROLL_BPM, g.bx, HEAD_MY, b, ui.bpm_t ? T_ACCENT : T_THEME);
        if (ui_prefs & PREF_BPM_LOCK) {                /* BPM LOCK ON (#58): the lock right of the BPM */
            icon_ink(16, ICON_X_LOCK, ib);
            cv_icon_mid(lx + HEAD_GAP - ib[0], H_HEAD / 2, 16, ICON_X_LOCK, T_MID, T_BG);
            lx += HEAD_GAP + ib[2] - ib[0];
        }
        if (msg) {                                     /* right of the BPM, over the right slot */
            int32_t x = lx + 9 > 142 ? lx + 9 : 142;
            head_msg(x, 236 - x);
        }
    } else {
        head_msg(-1, HEAD_MSG_W);
    }
    if (!msg && (chain.running || song.octave))
        head_group();
    if (!(msg && centre))
        draw_battery(HEAD_BAT_X);
    cv_blit(0, Y_HEAD);
}
/* LINE: 1 px dividers in the BG gaps between the strips, not around them: under the header, above and
 * below the panel, and between the four columns over rows y .. y + h (the cards; the mixer's strips too) */
#define RULE_X0 CARD_X(0)
#define RULE_W (CARD_X(3) + CARD_W - CARD_X(0))
static void lcd_rule(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    lcd_fill(x, y, w, h, T_RULE);
    GFX_HOOK_RULE(x, y, w, h);
}
/* The gaps are filled around the rules, never over them (#181: a rule filled BG, then drawn again, flashed on every
 * redraw). Rows y0 .. y1 - 1 across the screen; LINE: the rule on its middle row */
static void gap_rows(uint32_t y0, uint32_t y1)
{
    uint32_t r = (y0 + y1) / 2u;
    if (!ux.style) {
        lcd_fill(0, y0, 240, y1 - y0, T_BG);
        return;
    }
    lcd_fill(0, y0, 240, r - y0, T_BG);
    lcd_fill(0, r, RULE_X0, 1, T_BG);
    lcd_rule(RULE_X0, r, RULE_W, 1);
    lcd_fill(RULE_X0 + RULE_W, r, 240u - RULE_X0 - RULE_W, 1, T_BG);
    lcd_fill(0, r + 1u, 240, y1 - r - 1u, T_BG);
}
/* the BG beside the four columns (the cards; MIXER's strips) over rows y .. y + h - 1; LINE: the dividers */
static void draw_gaps(uint32_t y, uint32_t h)
{
    uint32_t i;
    lcd_fill(0, y, (uint32_t)CARD_X(0), h, T_BG);
    for (i = 0; i < 4u; i++) {                          /* right of each column */
        uint32_t x = (uint32_t)(CARD_X(i) + CARD_W), w = i < 3u ? (uint32_t)CARD_X(i + 1u) - x : 240u - x;
        if (ux.style && i < 3u) {
            lcd_rule(x, y, 1, h);
            lcd_fill(x + 1u, y, w - 1u, h, T_BG);
        } else {
            lcd_fill(x, y, w, h, T_BG);
        }
    }
}
/* full redraw: the strips (header, cards, panel, footer) cover the rest; only the BG between them is filled */
static void draw_frame(void)
{
    uint32_t ch = card_h(), gy = graph_y(), gh = graph_h();   /* (MENU > LARGE: tall cards, a strip) */
    gap_rows(H_HEAD, Y_LABEL);
    gap_rows(Y_LABEL + ch, gy);
    gap_rows(gy + gh, Y_FOOT);
    draw_gaps(Y_LABEL, ch);
}

#ifndef CARD_HOOK
#define CARD_HOOK(v, u) ((void)0)                       /* host: a card value set in S (M too wide with its unit) */
#endif
/* MOTION on the cards (#63: values that move on their own): the selected track's motion-driven parameters
 * (motion.c motion_mask: PLAY ON and an event for the id), once per draw_columns; card_mot_next is set just
 * before a draw_column of a track parameter (card_mot_of) and taken by it; card_mot: the cards drawn with it. */
static uint32_t card_mot_mask[(P_COUNT + 31u) / 32u];
static uint8_t card_mot_next, card_mot;
static void card_mot_of(const int16_t *vp)
{
    uintptr_t id = ((uintptr_t)vp - (uintptr_t)TSEL->p) / sizeof *vp;   /* (not the track's: huge) */
    card_mot_next = (uint8_t)(id < P_COUNT && ((card_mot_mask[id / 32u] >> (id % 32u)) & 1u));
}

/* MENU > LARGE, a tall card (ui.c LK_TALL; 57 x LG_CARD_H): which knob it is (a "K1" pill in M, the keycap's colours,
 * the accent while it turns, DIM when the knob does nothing here) and the icon at the right of it; the label in M
 * centred (S when M is too wide); the value centred in L, its figures twice the height of M (M, then S, when L is too
 * wide or the sparse L face lacks a glyph: gen_aa_font.py L_CHARS); the unit (S) centred under it; the gauge. The
 * value snaps (no rolling digits). MONO, the knob just turned: the label inverted as on the small cards. */
#ifndef LARGE_HOOK
#define LARGE_HOOK(s, why) ((void)0)                    /* host: a tall card's value and its face (0 L, 1 M: a glyph not
                                                         * in L, 2 M: L too wide, 3 S) */
#endif
#define LG_MY 4                                         /* the K pill: rows 4..21 */
#define LG_MH 18
#define LG_LY 24                                        /* the label's line: M capitals rows 28..38 */
#define LG_VB 49                                        /* the value's band: L capitals rows 49..69 */
#define LG_UY 73                                        /* the unit's line (S capitals rows 76..84) */
#define LG_GY 92                                        /* the gauge, 3 px */
static void draw_column_tall(uint32_t c, const char *label, const char *val, const char *unit, uint16_t vc, int32_t ratio,
                             uint32_t icon, int hot, int mot, int32_t kid)
{
    uint16_t lc = hot ? T_ACCENT : mot ? T_THEME : T_MID;
    const aafont_t *lf = &AF_M, *vf = &AF_L;
    int32_t ly = LG_LY, vy, lw = 0, mw;
    char k[3] = {'K', (char)('1' + c), 0};
    uint32_t ic = mot ? ICON_X_MOTION : icon, isz = 16u;
    cv_begin(COL_W, LG_CARD_H, T_BG);
    cv_rrect(0, 0, COL_W, LG_CARD_H, 4, T_SURF, T_BG);
    {   /* the knob: "K1" .. "K4" on a pill */
        uint16_t fill = hot ? T_ACCENT : label[0] || val[0] ? T_KEY : T_DIM;
        mw = ink_w(&AF_M, k) + 10;
        cv_rrect(5, LG_MY, mw, LG_MH, 5, fill, T_SURF);
        GFX_HOOK_ALIGN(5, LG_MY, 5 + mw, LG_MY + LG_MH, AL_HV, "large card knob pill");
        cv_text_in(5, LG_MY + CAP_IN(M, LG_MH), mw, &AF_M, k, T_INK, fill);
    }
    if (!label[0] && !val[0]) {                         /* a knob that does nothing on this page */
        cv_blit((uint32_t)CARD_X(c), Y_LABEL);
        return;
    }
    if (FELUCCA_ICONS && ic != ICON_NONE && label[0] && (ic - ICON_TRK < NTRK || icon_cell(&isz, ic) >= 0)) {
        GFX_HOOK_ALIGN(0, LG_MY, 0, LG_MY + LG_MH, AL_V, "large card icon on its pill's line");
        cv_icon_in(COL_W - 5 - 16, LG_MY, 16, LG_MH, 16, ic, mot ? (hot ? T_ACCENT : T_THEME) : lc, T_SURF);
    }
    if (label[0]) {
        if ((lw = ink_w(lf, label)) > COL_W - 6) {      /* M too wide: S, on the same capitals' middle */
            lf = &AF_S;
            ly = LG_LY + AF_M_CAP_Y + HALF_UP(AF_M_CAP_H - AF_S_CAP_H) - AF_S_CAP_Y;
            lw = ink_w(lf, label);
        }
        if (hot && T_ACCENT == T_MID) {                 /* MONO: the label inverted, the chip 2 px round its ink */
            int32_t cy = ly + (lf == &AF_M ? AF_M_CAP_Y : AF_S_CAP_Y), chh = lf == &AF_M ? AF_M_CAP_H : AF_S_CAP_H;
            int32_t x0 = HALF_UP(COL_W - lw) - 2;
            cv_rrect(x0, cy - 3, lw + 4, chh + 6, 3, T_ACCENT, T_SURF);
            GFX_HOOK_ALIGN(x0, cy - 3, x0 + lw + 4, cy + chh + 3, AL_HV, "large card label chip (MONO hot)");
            cv_text_in(0, ly, COL_W, lf, label, T_INK, T_ACCENT);
        } else {
            GFX_HOOK_ALIGN(0, 0, COL_W, 0, AL_H, "large card label centred");
            cv_text_in(0, ly, COL_W, lf, label, lc, T_SURF);
        }
    }
    if (kid >= 0) {                                     /* "[OCT+]": the keycap, centred */
        GFX_HOOK_ALIGN(0, LG_VB, COL_W, LG_VB + AF_L_CAP_H, AL_HV, "large card keycap centred");
        cv_keycap(HALF_UP(COL_W - kc_w((uint32_t)kid)), LG_VB + HALF_UP(AF_L_CAP_H - KC_H), (uint32_t)kid,
                  vc == T_ACCENT || vc == T_DIM ? vc : T_KEY, T_INK, T_SURF);
    } else if (val[0]) {
        int why = !large_face_has(val) ? 1 : ink_w(vf, val) > COL_W - 6 ? 2 : 0;
        if (why)
            vf = &AF_M;
        if (vf == &AF_M && ink_w(vf, val) > COL_W - 6)
            vf = &AF_S, why = 3;
        LARGE_HOOK(val, why);
        vy = vf == &AF_L ? LG_VB - AF_L_CAP_Y : vf == &AF_M ? LG_VB + HALF_UP(AF_L_CAP_H - AF_M_CAP_H) - AF_M_CAP_Y
                                                          : LG_VB + HALF_UP(AF_L_CAP_H - AF_S_CAP_H) - AF_S_CAP_Y;
        if (vf == &AF_S && ink_w(vf, val) > COL_W - 4) {   /* (a value always fits: the lint reports one cut) */
            cv_text_fit(2, vy, vf, val, vc, T_SURF, COL_W - 4);
        } else {
            GFX_HOOK_ALIGN(0, LG_VB, COL_W, LG_VB + AF_L_CAP_H, AL_HV, "large card value centred");
            cv_text_in(0, vy, COL_W, vf, val, vc, T_SURF);
        }
    }
    if (unit[0]) {
        GFX_HOOK_ALIGN(0, 0, COL_W, 0, AL_H, "large card unit centred");
        cv_text_in(0, LG_UY, COL_W, &AF_S, unit, T_MID, T_SURF);
    }
    if (ratio >= 0) {
        int32_t gw = COL_W - 10, fx = ratio * gw / 1000;
        cv_rrect(5, LG_GY, gw, 3, 1, ux.style ? T_LINE : T_BG, T_SURF);
        cv_rrect(5, LG_GY, fx < 3 ? 3 : fx, 3, 1, hot ? T_ACCENT : vc == T_DIM ? T_DIM : T_THEME, T_BG);
    }
    cv_blit((uint32_t)CARD_X(c), Y_LABEL);
}

/* one card = one knob: [icon] LABEL / value unit / gauge on a SURF card, redrawn only when it changed.
 * The value is M, or S when M is too wide (engine names, long ENUMs); the unit S after it. The gauge is
 * a 3 px rounded bar: BG track, THEME fill. The knob just turned (hot): icon, label, value and gauge in
 * the accent. ratio: 0..1000 for the gauge, -1 = no gauge. icon: ICON_* (icons.c), ICON_AUTO = by label;
 * a label too long to share the card with its icon goes without it. A parameter MOTION drives (card_mot_next):
 * the motion icon in place of its own, in the theme colour; a long label moves it left, up to the card's edge;
 * a label with no room for it at all (or FELUCCA_ICONS=0): the label in the theme colour.
 * vc: the value's colour (T_THEME, T_DIM inactive, T_ACCENT the knob just turned) */
static void draw_column(uint32_t c, const char *label, const char *val, const char *unit, uint16_t vc,
                        int32_t ratio, uint32_t icon)
{
    char key[48];
    int hot = c == ui.hot_col && ui.hot_t, named = fmt_named, mot = card_mot_next && label[0], strip, snap;
    uint32_t kind = large_kind();                       /* MENU > LARGE: tall (draw_column_tall), or the label in M */
    uint8_t sig;
    uint16_t lc = hot ? T_ACCENT : T_MID;
    int32_t x, lx = 5, uw, room = COL_W - 8;
    const aafont_t *vf = &AF_M;
    uint32_t n, kn;
    int32_t kid = kc_tag(val, &kn);
    fmt_named = 0;                                      /* (params.c: a name, for this card only) */
    card_mot_next = 0;                                  /* (the same: MOTION, this card only) */
    card_mot = (uint8_t)((card_mot & ~(1u << c)) | (uint32_t)mot << c);
    if (str_eq(unit, label))
        unit = "";                                      /* "BPM 124 BPM", "USB OFF USB": the label says it */
    if (icon == ICON_AUTO)
        icon = icon_for_label(label);
    str_cpy(key, label, 12);                            /* cache key: texts + colour + gauge */
    str_cpy(key + str_len(key), "|", 2);
    str_cpy(key + str_len(key), val, 14);
    str_cpy(key + str_len(key), "|", 2);
    str_cpy(key + str_len(key), unit, 8);
    n = str_len(key);
    /* every RGB565 bit: status colours can change with identical text */
    key[n] = (char)('A' + (vc & 15u));
    key[n + 1] = (char)('A' + ((vc >> 4) & 15u));
    key[n + 2] = (char)('A' + ((vc >> 8) & 15u));
    key[n + 3] = (char)('A' + (vc >> 12));
    key[n + 4] = (char)(' ' + (ratio < 0 ? 0 : 1 + ratio * (COL_W - 10) / 1000));   /* the gauge's own pixel (as
                                                        * drawn: gw; ratio / 20 missed a pixel inside a step, #63 soak) */
    key[n + 5] = (char)(icon == ICON_NONE ? '~' : '!' + icon % 90u);
    key[n + 6] = (char)('0' + hot + 2 * mot + 4 * (int)kind);
    key[n + 7] = 0;
    uw = unit[0] ? text_w(&AF_S, unit) + 3 : 0;
    if (text_w(vf, val) + uw > room) {
        vf = &AF_S;
        CARD_HOOK(val, unit);                           /* (host: the values set in S) */
    }
    sig = (uint8_t)str_hash(str_hash(song.sel + TSEL->eng_req * 4u + ux.gen * 64u, label), unit);
    snap = ui.force || sig != ui.roll[c].sig;           /* what the value is of: label, unit, track, engine, palette */
    if (kind == LK_TALL)
        ui.roll[c].from[0] = 0;                         /* (a tall card: no rolling digits) */
    strip = !snap && str_eq(key, ui.col[c]);
    if (strip && !ui.roll[c].from[0])
        return;
    if (strip) {                                        /* rolling: the value strip only */
        cv_begin(COL_W, ROLL_H, T_SURF);
        cv_oy = -ROLL_Y;
    } else {
        char ov[16];                                    /* the value drawn before (in the cache key) */
        const char *k = ui.col[c];
        uint32_t i = 0;
        while (*k && *k != '|')
            k++;
        while (*k && k[1] && k[1] != '|' && i + 1u < sizeof ov)
            ov[i++] = *++k;
        ov[i] = 0;
        ui.roll[c].sig = sig;
        if (!str_eq(ov, val))
            roll_note(c, ov, val, snap || named || vf != &AF_M || kid >= 0 || kind == LK_TALL);
        else if (snap)
            ui.roll[c].from[0] = 0;
        str_cpy(ui.col[c], key, sizeof ui.col[c]);
        if (kind == LK_TALL) {
            draw_column_tall(c, label, val, unit, vc, ratio, icon, hot, mot, kid);
            return;
        }
        cv_begin(COL_W, COL_H, T_BG);
        cv_rrect(0, 0, COL_W, COL_H, 4, T_SURF, T_BG);
    }
    if (label[0] || val[0]) {
        if (!strip && label[0]) {
            /* MENU > LARGE on a list / graph page or a layer (LK_LABEL): the label in M where it fits the card (its
             * capitals rows 5..15, the icon on them when it fits too), else in S as without LARGE */
            const aafont_t *lf = kind == LK_LABEL && 5 + text_w(&AF_M, label) <= COL_W - 2 ? &AF_M : &AF_S;
            int32_t lw = text_w(lf, label), ix = 5, ly = lf == &AF_M ? 1 : 3;
            int32_t cy = ly + (lf == &AF_M ? AF_M_CAP_Y : AF_S_CAP_Y), chh = lf == &AF_M ? AF_M_CAP_H : AF_S_CAP_H;
            uint32_t ic = mot ? ICON_X_MOTION : icon;
            if (mot && ix + ICON_CELL + ICON_GAP + lw > COL_W - 2)
                ix = COL_W - 2 - lw - ICON_GAP - ICON_CELL;   /* a long label: MOTION's icon moves left */
            if (FELUCCA_ICONS && ic != ICON_NONE && ix >= 1 && ix + ICON_CELL + ICON_GAP + lw <= COL_W - 2) {
                GFX_HOOK_ALIGN(ix, cy, ix, cy + chh, AL_V, "card icon on its label's line");
                lx = ix + cv_icon_in(ix, cy, 0, chh, ICON_CELL, ic,   /* its ink on the label's line */
                                     mot ? (hot ? T_ACCENT : T_THEME) : lc, T_SURF) + ICON_GAP;
            }
            else if (mot)                               /* the label from x 19 (5 + 12 + 2) */
                lc = hot ? T_ACCENT : T_THEME;          /* no room for MOTION's icon: the label says it */
            if (hot && T_ACCENT == T_MID) {             /* MONO: no colour tells the hot knob: its label inverted, */
                int32_t b[4], w;                        /* the chip 2 px round its ink (M: 3 above, 2 below) */
                text_ink(lf, label, b);
                w = b[2] - b[0] + 4;
                if (w > COL_W + 1 - lx - b[0]) w = COL_W + 1 - lx - b[0];
                cv_rrect(lx + b[0] - 2, cy - 3, w, lf == &AF_M ? chh + 5 : 15, 3, T_ACCENT, T_SURF);
                GFX_HOOK_ALIGN(lx + b[0] - 2, cy - 3, lx + b[0] - 2 + w, lf == &AF_M ? cy + chh + 2 : 18, AL_HV,
                               "card label chip (MONO hot)");
                cv_text_fit(lx, ly, lf, label, T_INK, T_ACCENT, COL_W - 2 - lx);
            } else
                cv_text_fit(lx, ly, lf, label, lc, T_SURF, COL_W - 2 - lx);
        }
        if (kid >= 0)                                   /* "[OCT+]": the keycap (accent: it would act; DIM: it would not) */
            x = cv_keycap(5, 20, (uint32_t)kid, vc == T_ACCENT || vc == T_DIM ? vc : T_KEY, T_INK, T_SURF);
        else if (vf == &AF_M) {
            if (!ui.roll[c].from[0] && val[0])
                GFX_HOOK_ALIGN(0, ROLL_Y, COL_W, ROLL_Y + ROLL_H, AL_V, "card value in its roll window");
            x = roll_text(c, 5, 17, val, vc);
        } else
            x = cv_text_fit(5, 20, vf, val, vc, T_SURF, room - uw);
        if (unit[0]) {
            GFX_HOOK_ALIGN(0, 0, 0, vf == &AF_M ? 17 + AF_M.asc : 20 + AF_S.asc, AL_B, "card unit on its value's baseline");
            cv_text_on(x + 3, 20, &AF_S, unit, T_MID, T_SURF);     /* on the value's baseline (S) */
        }
        if (!strip && ratio >= 0) {
            int32_t gw = COL_W - 10, fx = ratio * gw / 1000;
            cv_rrect(5, 38, gw, 3, 1, ux.style ? T_LINE : T_BG, T_SURF);   /* (LINE: no card to cut it from) */
            cv_rrect(5, 38, fx < 3 ? 3 : fx, 3, 1, hot ? T_ACCENT : vc == T_DIM ? T_DIM : T_THEME, T_BG);
        }
    }
    cv_oy = 0;
    cv_blit((uint32_t)CARD_X(c), Y_LABEL + (strip ? ROLL_Y : 0));
}

/* an action's column (act_cols): picked, the OCT+ keycap (accent while it would do something); else "--" */
static void draw_act_column(uint32_t c, const char *label, uint16_t vc, uint32_t icon)   /* icon: ICON_AUTO = by label */
{
    int picked = act_col() == c + 1u;
    draw_column(c, label, picked ? "[OCT+]" : "--", "", picked ? (act_ready() ? T_ACCENT : T_DIM) : vc, -1, icon);
}

/* action pages: the footer's first row says what OCT+ and OCT- do ("OCT+ LOAD   OCT- BACK") */
static void foot_hint(char *a, char *b)
{
    uint32_t c = act_col();
    str_cpy(a, "OCT+ ", 8);
    str_cpy(a + 5, c ? act_name(c - 1u) : "--", 8);
    str_cpy(b, ui.act && cur_page()->graph != GR_PATS ? "OCT- CANCEL" : "OCT- BACK", 16);
}

/* SAVE > USER / PROJECT: EDIT renames the selected slot (ui_name.c); SEQ > AUTOMATION: EDIT deletes the row's
 * record (ui_events.c); 0 = not such a page, 1 an empty slot (PLAY, QUANTIZE, + ADD), 2 used */
static uint32_t foot_rename(void)
{
    uint32_t g = ui.home ? GR_NONE : cur_page()->graph;
    if (g == GR_EVENTS) {
        uint16_t rw[EV_ROWS];
        uint32_t k = ev_cur(rw, 0) >> 8;
        return k == EVK_TOP || k == EVK_QNT || k == EVK_ADD ? 1u : 2u;
    }
    if (g == GR_USER)
        return 1u + (uint32_t)up_used(ui.uslot);
    if (g == GR_SLOTS)
        return 1u + (uint32_t)graph_project_used((uint32_t)song.g[G_SLOT] - 1u);
    return 0;
}

/* the sound's name on the track: a user preset or the engine's preset (b holds 16) */
static void sound_name(const track_t *t, char *b)
{
    const engine_t *e = ENGINES[t->eng_req % NENGINES];
    b[0] = 0;
    if (user_of(t) < UP_SLOTS)
        up_name(user_of(t), b);
    else if (e->npresets)
        str_cpy(b, e->presets[t->preset % e->npresets].name, 16);
}

static void draw_foot(void)
{
    char s[48], pn[16], ti[20], ln[24];
    const track_t *t = TSEL;
    uint32_t sig;
    const page_t *pg = cur_page();
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    const char *ename = e->name, *help;
    int32_t x;
    sound_name(t, pn);
    if (ui.home)
        str_cpy(ti, "HOME", sizeof ti);
    else                                               /* page title + number in its family: "ENV DEST 2/2" */
        page_title(ti);
    str_cpy(s, ename, sizeof s);
    s[str_len(s) + 1u] = 0;
    s[str_len(s)] = (char)(song.sel < 4u ? ('1' + song.sel) : 'D');
    str_cpy(s + str_len(s), pn, 16);
    str_cpy(s + str_len(s), ti, sizeof ti);
    {   /* step markers: the playhead only when it is in the shown bank, the cursor only in SEQ */
        uint32_t ph = song.playing && (cur_page()->graph == GR_STEPS || t->seq_idx / 16u == ui.bank) ? t->seq_idx : 0xFFu;
        sig = str_hash(0x9E3779B9u, s) + ph * 97u + (song.seq_mode ? ui.cursor : 0xFFu) * 3001u + steps_hash(t) +
              (ui.home ? 0u : page_icon(pg)) * 7121u +
              ui.bank * 7u + (uint32_t)t->p[P_SLEN] * 13u;
    }
    if (act_cols()) {                                  /* the hint, and whether OCT+ would act */
        char ha[16], hb[16];
        foot_hint(ha, hb);
        sig += str_hash(str_hash(act_ready() ? 7u : 3u, ha), hb) + foot_rename() * 7717u;
    }
    if (grid_on())
        sig += 0x51EDu + (uint32_t)black_held(GK_ACC) * 977u;
    help = ui.help_t && !ui.ml.on ? help_page() : 0;   /* 1.5, HELP ON: the page's hint for ~2 s after it was entered
                                                       * (not while MIDI LEARN shows its line) */
    if (help)
        sig = str_hash(sig + 0x4E1Bu, help);
    if (ui.ml.on && !act_cols()) {                        /* MIDI LEARN (midi_learn.c): what is picked, its CC */
        ml_line(ln);
        sig += str_hash(0x1EA2u, ln);
    }
    if (!ui.force && sig == ui.foot_sig)
        return;
    ui.foot_sig = sig;
    cv_begin(240, H_FOOT, T_BG);
    if (help) {                                       /* row 1: the hint in place of the steps or the OCT+ / OCT- hint */
        help_row(help, 2);
    } else if (act_cols()) {                          /* row 1: the OCT+ / OCT- hint in place of the steps */
        char ha[16], hb[16];
        khint_t kh[3];
        uint32_t rn = foot_rename();
        foot_hint(ha, hb);                            /* "OCT+ LOAD", "OCT- BACK": keycaps and their words */
        kh[0] = (khint_t){KC_OCTUP, ha + 5};
        kh[1] = (khint_t){KC_OCTDN, hb + 5};
        if (rn) {                                     /* USER / PROJECT: "EDIT NAME" between them */
            kh[2] = kh[1];
            kh[1] = (khint_t){KC_EDIT, cur_page()->graph == GR_EVENTS ? "DELETE" : "NAME"};
            cv_key_row(8, 232, 2, kh, 3, (act_ready() ? 1u : 0u) | (rn == 2u ? 2u : 0u) | 4u, T_BG);
        } else {
            cv_key_row(8, 232, 2, kh, 2, act_ready() ? 3u : 2u, T_BG);
        }
    } else if (ui.ml.on) {                               /* row 1: MIDI LEARN's line, OCT+ DONE at the right */
        khint_t kh = {KC_OCTUP, "DONE"};
        int32_t kw = kh_w(KC_OCTUP, "DONE");
        cv_free_text(8, 2, &AF_S, ln, T_ACCENT, T_BG, 232 - kw - 8 - 8);
        cv_key_row(232 - kw, 232, 2, &kh, 1, 1u, T_BG);
    } else if (pg->fam == FAM_SEQ) {
        /* Sequencer screens (4x4 STEP, 4x4 PAT, 8x8 STEP, 8x8 PAT):
         * The step grid above already displays the steps; omit duplicate 16-step bars */
    } else if (grid_on() && !detail_on()) {          /* row 1: the page, and what the keys do (DETAIL: the steps) */
        char b[16];
        uint32_t len = (uint32_t)t->p[P_SLEN];
        str_cpy(b, "PAGE ", sizeof b);
        fmt_int(b + 5, (int32_t)ui.bank + 1);
        str_cpy(b + str_len(b), "/", 4);
        fmt_int(b + str_len(b), (int32_t)((len + 15u) / 16u));
        cv_text(8, 2, &AF_S, b, T_THEME);
        if (black_held(GK_ACC))
            cv_text_r(232, 2, &AF_S, "ACCENT", T_ACCENT, T_BG);
        else
            cv_key_hint(232 - kh_w(KC_KEYS, "STEPS"), 2, KC_KEYS, "STEPS", 1, T_BG);   /* the keys are the steps */
    } else {
        uint32_t i;
        if ((ui.bank + 1u) * 16u <= (uint32_t)t->p[P_SLEN])
            GFX_HOOK_ALIGN(0, 0, 240, 0, AL_H | AL_CELLS | AL_N(16), "footer step bars centred");
        for (i = 0; i < 16u; i++) {                   /* row 1: the cursor's bank, 16 bars in 4 groups */
            uint32_t si = ui.bank * 16u + i;
            int32_t sx = bar_x(i);                    /* (centred: x 12 .. 228) */
            const step_t *st = &seq_steps(t)[si];
            if (si >= (uint32_t)t->p[P_SLEN])
                continue;
            if (step_on(st))                          /* a note: a bar (accented: the accent) */
                cv_rrect(sx, 1, 9, 11, 2, (st->flags & SF_ACCENT) ? T_ACCENT : T_THEME, T_BG);
            else                                      /* empty: a stub (a tie: brighter) */
                cv_rrect(sx, 9, 9, 3, 1, st->time == ST_TIE ? T_MID : T_RAISE, T_BG);
            if (song.seq_mode && si == ui.cursor)
                cv_rect(sx, 14, 9, 2, T_ACCENT);        /* the step edited */
            else if (song.playing && si == t->seq_idx)
                cv_rect(sx, 14, 9, 2, T_TEXT);          /* the step sounding */
        }
    }
    {   /* row 2: engine icon + name, sound, page title at the right with its icon before it (MIXER, PHRASES, SONG,
         * AUTOMATION); icons: their ink on the names' capitals */
        uint32_t pi = ui.home ? ICON_NONE : page_icon(pg), ei = FELUCCA_ICONS ? engine_icon(ename) : ICON_NONE;
        int32_t r = 232, tx, ex, need = text_w(&AF_S, pn), ew = text_w(&AF_S, ename);
        ex = 8 + (FELUCCA_ICONS ? 12 + 5 : 0) + (ew < 80 ? ew : 80);   /* (where the engine's name ends) */
        tx = r - text_w(&AF_S, ti) - (pi != ICON_NONE ? 16 : 0);
        if (!ui.home && pg->graph == GR_EVENTS && tx - 12 - (ex + 10) < need) {
            str_cpy(ti + 4, ti + 10, sizeof ti - 4);    /* #93: "AUTOMATION 6/6" -> "AUTO 6/6" where the sound's name */
            tx = r - text_w(&AF_S, ti) - (pi != ICON_NONE ? 16 : 0);   /* would be cut (MENU > LARGE) */
        } else if (!ui.home && str_eq(pg->title, "TAPE DELAY") && tx - 12 - (ex + 10) < need) {
            ti[7] = 'Y';
            str_cpy(ti + 8, ti + 10, sizeof ti - 8);    /* "TAPE DELAY 5/7" -> "TAPE DLY 5/7" */
            tx = r - text_w(&AF_S, ti) - (pi != ICON_NONE ? 16 : 0);
        }
        x = 8;
        if (FELUCCA_ICONS) {
            if (ei != ICON_NONE)
                GFX_HOOK_ALIGN(0, 19 + AF_S_CAP_Y, 0, 19 + AF_S_CAP_Y + AF_S_CAP_H, AL_V,
                               "footer icons on the names' line");
            x += cv_icon_in(x, 19 + AF_S_CAP_Y, 0, AF_S_CAP_H, 12, ei, T_MID, T_BG) + 5;
        }
        x = cv_text_fit(x, 19, &AF_S, ename, T_THEME, T_BG, 80);
        cv_free_text(x + 10, 19, &AF_S, pn, T_TEXT, T_BG, tx - 12 - (x + 10));
        if (pi != ICON_NONE) {
            GFX_HOOK_ALIGN(0, 19 + AF_S_CAP_Y, 0, 19 + AF_S_CAP_Y + AF_S_CAP_H, AL_V,
                           "footer icons on the names' line");
            cv_icon_in(tx, 19 + AF_S_CAP_Y, 0, AF_S_CAP_H, 12, pi, T_MID, T_BG);
        }
        cv_text_r(r, 19, &AF_S, ti, T_MID, T_BG);
    }
    cv_blit(0, Y_FOOT);
}
/* the EDIT layer's cards (ui_layer.c): ENG (the engine), No. (its sounds: KNOB 2's list), FAV, an empty card */
static void engine_columns(void)
{
    uint32_t total, cur = eng_list_pos(&total), e = TSEL->eng_req % NENGINES;
    char val[8], u[8];
    fmt_int(val, (int32_t)cur + 1);
    str_cpy(u, "/", 8);
    fmt_int(u + 1, (int32_t)total);
    draw_column(0, "ENG", ENGINES[e]->name, "", VAL(0u), (int32_t)eng_rank(e) * 1000 / (NENG_SHOWN > 1 ? NENG_SHOWN - 1 : 1),
                engine_icon(ENGINES[e]->name));
    draw_column(1, "No.", val, u, VAL(1u), total > 1u ? (int32_t)(cur * 1000u / (total - 1u)) : 0, ICON_NONE);
    draw_column(2, "FAV", preset_favorite() ? "ON" : "OFF", "", VAL(2u), -1, ICON_X_STAR);
    draw_column(3, "", "", "", T_THEME, -1, ICON_NONE);
}

static void sub_draw_columns(void)
{
    sub_part_t *sp = sub_of(TSEL);
    const page_t *pg = cur_page();
    int is_page2 = (pg->id[0] == P_E4);
    uint32_t o = sp->sel_osc % 4u;
    char val[16];

    /* Card 0: OSC (1, 2, 3, SUB) */
    if (o == 3u) {
        str_cpy(val, "SUB", sizeof val);
    } else {
        val[0] = (char)('1' + o);
        val[1] = 0;
    }
    draw_column(0, "OSC", val, "", VAL(0u), (int32_t)o * 1000 / 3, ICON_AUTO);

    if (!is_page2) {
        /* Page 1 (OSC): [K2] WAVE, [K3] FOLD, [K4] MIX */
        uint8_t wv = sp->osc[o].wave;
        const char *wname = "SINE";
        if (wv == 0) wname = "SINE";
        else if (wv < 42) wname = "SIN>TRI";
        else if (wv == 42) wname = "TRI";
        else if (wv < 85) wname = "TRI>SAW";
        else if (wv == 85) wname = "SAW";
        else if (wv < 127) wname = "SAW>SQR";
        else wname = "SQR";

        draw_column(1, "WAVE", wname, "", VAL(1u), (int32_t)wv * 1000 / 127, ICON_AUTO);

        /* Card 2: FOLD */
        uint8_t fd = sp->osc[o].fold;
        fmt_int(val, (int32_t)fd * 100 / 127);
        draw_column(2, "FOLD", val, "%", fd ? VAL(2u) : T_DIM, (int32_t)fd * 1000 / 127, ICON_AUTO);

        /* Card 3: MIX */
        uint8_t mx = sp->osc[o].mix;
        if (!mx) {
            draw_column(3, "MIX", "OFF", "", T_DIM, -1, ICON_AUTO);
        } else {
            fmt_int(val, (int32_t)mx * 100 / 127);
            draw_column(3, "MIX", val, "%", VAL(3u), (int32_t)mx * 1000 / 127, ICON_AUTO);
        }
    } else {
        /* Page 2 (TUNE): [K2] PTCH, [K3] DRV, [K4] GLID */
        int8_t pt = sp->osc[o].pitch;
        if (pt > 0) {
            val[0] = '+';
            fmt_int(val + 1, pt);
        } else {
            fmt_int(val, pt);
        }
        draw_column(1, "PTCH", val, "ST", VAL(1u), (int32_t)(pt + 24) * 1000 / 48, ICON_AUTO);

        /* Card 2: DRV */
        uint8_t drv = sp->osc[o].drive;
        if (!drv) {
            draw_column(2, "DRV", "OFF", "", T_DIM, -1, ICON_AUTO);
        } else {
            fmt_int(val, (int32_t)drv * 100 / 127);
            draw_column(2, "DRV", val, "%", VAL(2u), (int32_t)drv * 1000 / 127, ICON_AUTO);
        }

        /* Card 3: GLID */
        uint8_t gl = sp->osc[o].glide;
        if (!gl) {
            draw_column(3, "GLID", "OFF", "", T_DIM, -1, ICON_AUTO);
        } else {
            fmt_int(val, (int32_t)gl * 100 / 127);
            draw_column(3, "GLID", val, "%", VAL(3u), (int32_t)gl * 1000 / 127, ICON_AUTO);
        }
    }
}

static void draw_columns(void)
{
    uint32_t c;
    char val[12];
    const char *unit;
    (void)motion_mask(song.sel, card_mot_mask);       /* (PLAY OFF: no scan) */
    if (ui.home) {
        for (c = 0; c < 4u; c++) {
            int16_t *vp;
            const param_desc_t *d = home_param(c, &vp);
            param_format(d, *vp, val, &unit);
            card_mot_of(vp);
            if (home_levels()) {                        /* 1.5: T1..T4 LEVEL, the track's cushion, muted: DIM */
                uint8_t heng = eng_idx(trk[c].eng_req);
                uint16_t htc = (!ux.mono && !ux.light && heng < NENGINES) ? ENG_NEON[heng].theme : T_THEME;
                uint16_t hvc = trk[c].p[P_MUTE] ? T_DIM : (c == ui.hot_col && ui.hot_t ? T_ACCENT : htc);
                draw_column(c, "LEVEL", val, unit, hvc, RATIO(d, *vp), trk_icon(c, 1));
            } else
                draw_column(c, d->label, val, unit, VAL(c), RATIO(d, enum_rank(d, *vp)), param_icon(d, *vp));
        }
        return;
    }
    if (cur_page()->graph == GR_SONG) {             /* SECTION, TRACK, its PAT (A..D, -), REPS (the section's) */
        uint32_t row = ui.song_row < CHAIN_ROWS ? ui.song_row : CHAIN_ROWS - 1u, k = ui.song_trk % CHAIN_NTRK, sl;
        int used = row < chain_config.count;
        fmt_int(val, (int32_t)row + 1);
        draw_column(0, "SEC", val, "", VAL(0u), -1, ICON_X_SONG);
        val[0] = 'T';
        val[1] = (char)('1' + k);
        val[2] = 0;
        draw_column(1, "TRACK", val, "", VAL(1u), -1, trk_icon(k, 1));
        sl = used ? chain_config.row[row].slot[k] : CHAIN_SILENT;
        if (used) { val[0] = sl < 4u ? (char)('A' + sl) : '-'; val[1] = 0; }
        else str_cpy(val, "--", sizeof val);
        draw_column(2, "PAT", val, "", used ? VAL(2u) : T_DIM, -1, ICON_X_PATTERN);
        if (used) fmt_int(val, chain_config.row[row].repeat);
        else str_cpy(val, "--", sizeof val);
        draw_column(3, "REPS", val, "", used ? VAL(3u) : T_DIM, -1, ICON_AUTO);
        return;
    }
    if (cur_page()->graph == GR_EVENTS) {              /* AUTOMATION (ui_events.c): ROW STEP PARAM VALUE */
        const track_t *t = TSEL;
        uint16_t rw[EV_ROWS];
        uint32_t n, c = ev_cur(rw, &n), r = ev_row(n), k = c >> 8, step, id;
        int16_t v;
        char nm[12];
        const param_desc_t *d;
        if (k == EVK_TOP) {                            /* PLAY: the counts, PLAY ON / OFF (OCT+: CLEAR) */
            draw_column(0, "ROW", "ALL", "", VAL(0u), -1, ICON_AUTO);
            fmt_int(val, (int32_t)(motion_count(t) - motion_lock_count(t)));
            draw_column(1, "EVENT", val, "", T_MID, -1, ICON_NONE);
            fmt_int(val, (int32_t)motion_lock_count(t));   /* parameter locks (SEQ > STEP: a step held, a knob) */
            draw_column(2, "LOCK", val, "", T_MID, -1, ICON_NONE);
            draw_column(3, "PLAY", motion_enabled(t) ? "ON" : "OFF", "", VAL(3u), -1, motion_icon());
            return;
        }
        if (k == EVK_QNT) {                            /* QUANTIZE (1.2): the steps with a NUDGE, QNTZ ON / OFF */
            draw_column(0, "ROW", "ALL", "", VAL(0u), -1, ICON_AUTO);
            fmt_int(val, (int32_t)ev_nudged(t));
            draw_column(1, "NUDGED", val, "", T_MID, -1, ICON_NONE);
            draw_column(2, "", "", "", T_THEME, -1, ICON_NONE);
            draw_column(3, "QNTZ", t->p[P_SQNT] ? "ON" : "OFF", "", VAL(3u), -1, ICON_QUANTIZE);
            return;
        }
        if (k == EVK_ADD) {
            ev_fix();
            str_cpy(val, "ADD", sizeof val);
        } else {                                       /* "3/7": the rows between QUANTIZE and + ADD */
            fmt_int(val, (int32_t)r - 1);
            str_cpy(val + str_len(val), "/", 4);
            fmt_int(val + str_len(val), (int32_t)n - 3);
        }
        step = ev_step_of(c);
        id = k == EVK_REC ? MOTION_ID(&motion.event[c & 0xFFu]) : k == EVK_ADD ? ui.ev_id :
             k == EVK_CHANCE ? EV_CHANCE : k == EVK_RATCH ? EV_RATCH : k == EVK_VEL ? EV_VEL : EV_NUDGE;
        draw_column(0, "ROW", val, "", VAL(0u), -1, ICON_AUTO);
        fmt_int(val, (int32_t)step + 1);
        draw_column(1, "STEP", val, "", k != EVK_ADD || step < (uint32_t)t->p[P_SLEN] ? VAL(1u) : T_DIM, -1, ICON_AUTO);
        if (!ev_id_ok(t, id)) {
            draw_column(2, "PARAM", "--", "", T_DIM, -1, ICON_AUTO);
            draw_column(3, "VALUE", "--", "", T_DIM, -1, ICON_AUTO);
            return;
        }
        ev_name(t, id, nm);
        draw_column(2, "PARAM", nm, "", k == EVK_REC || k == EVK_ADD ? VAL(2u) : T_MID, -1, ICON_AUTO);
        if (id == EV_NUDGE) {                          /* a step's NUDGE (1.2): "+3 /16", DIM where it does not play */
            const step_t *cs = &t->step[step % NSTEP];
            int32_t sv = k == EVK_ADD ? ev_sadd(EVK_NUDGE) : step_nudge(cs);
            ev_nudge_fmt(val, sv);
            draw_column(3, "VALUE", val, "/16", k != EVK_ADD && ev_nudge_plays(t, cs) ? VAL(3u) : T_DIM, (sv + 8) * 66,
                        ICON_AUTO);
            return;
        }
        if (id == EV_VEL) {                            /* a step's VEL (1.5): 1..127, DIM where it does not play; */
            const step_t *cs = &t->step[step % NSTEP];  /* + ADD: the rows shown or not */
            int32_t sv = ev_sval(cs, EVK_VEL);
            if (k == EVK_ADD) {
                draw_column(3, "ROWS", ui.ev_vel ? "SHOWN" : "HIDDEN", "", T_DIM, -1, ICON_AUTO);
                return;
            }
            fmt_int(val, sv);
            draw_column(3, "VALUE", val, "", ev_vel_plays(cs) ? VAL(3u) : T_DIM, sv * 1000 / 127, ICON_LEVEL);
            return;
        }
        if (id == EV_CHANCE || id == EV_RATCH) {       /* a step's CHANCE (the die) / RATCH; + ADD: what it adds */
            const step_t *cs = &t->step[step % NSTEP];
            uint32_t sk = ev_skind(id), sv = (uint32_t)(k == EVK_ADD ? ev_sadd(sk) : ev_sval(cs, sk));
            int plays = sk == EVK_CHANCE || (cs->time == ST_NOTE && (cs->n || cs->hit));   /* (RATCH does nothing on a
                                                                                            * REST, a TIE, empty: DIM) */
            if (sk == EVK_CHANCE) {
                fmt_int(val, (int32_t)sv);
            } else {
                val[0] = 'x';                          /* x1 .. x4 */
                val[1] = (char)('0' + sv);
                val[2] = 0;
            }
            draw_column(3, "VALUE", val, sk == EVK_CHANCE ? "%" : "", k != EVK_ADD && plays ? VAL(3u) : T_DIM,
                        sk == EVK_CHANCE ? (int32_t)sv * 10 : ((int32_t)sv - 1) * 333, sk == EVK_CHANCE ? ICON_PROB : ICON_X_REPEAT);
            return;
        }
        v = k == EVK_REC ? motion.event[c & 0xFFu].value : motion_base_value(t, id);
        d = track_desc(t, id);
        param_format(d, v, val, &unit);
        draw_column(3, k == EVK_ADD ? "VALUE" : (motion.event[c & 0xFFu].param & MOTION_LOCK) ? "LOCK" : "AUTO", val, unit,
                    k != EVK_ADD ? VAL(3u) : T_DIM, RATIO(d, enum_rank(d, v)), param_icon(d, v));
        return;
    }
    if (cur_page()->graph == GR_TOOLS) {
        static const char *const labels[] = {"CLR SQ", "INIT SND", "SAVE INIT", "RST INIT"};
        static const uint8_t icons[] = {ICON_CLEAR, ICON_CLEAR, ICON_X_STAR, ICON_X_WARN};
        for (c = 0; c < 4u; c++) draw_act_column(c, labels[c], VAL(c), icons[c]);
        return;
    }
    if (cur_page()->scope == SC_TRK) {                 /* LEVEL PAN REV MUTE of the selected track */
        const track_t *t = TSEL;
        uint32_t lvl = trk_level(song.sel);
        param_format(&TP[P_LEVEL], (int32_t)lvl, val, &unit);   /* (0: OFF) */
        card_mot_of(&TSEL->p[P_LEVEL]);
        draw_column(0, "LEVEL", val, unit, lvl && !t->p[P_MUTE] ? VAL(0u) : T_DIM, (int32_t)lvl * 1000 / 127, ICON_AUTO);
        param_format(&TP[P_PAN], t->p[P_PAN], val, &unit);
        card_mot_of(&TSEL->p[P_PAN]);
        draw_column(1, "PAN", val, unit, VAL(1u), RATIO(&TP[P_PAN], t->p[P_PAN]), param_icon(&TP[P_PAN], t->p[P_PAN]));
        param_format(&TP[P_REV], t->p[P_REV], val, &unit);
        card_mot_of(&TSEL->p[P_REV]);
        draw_column(2, "REV", val, unit, VAL(2u), RATIO(&TP[P_REV], t->p[P_REV]), ICON_AUTO);
        draw_column(3, "MUTE", t->p[P_MUTE] ? "ON" : "OFF", "", t->p[P_MUTE] ? T_ACCENT : VAL(3u), -1, ICON_AUTO);
        return;
    }
    if (cur_page()->graph == GR_BROWSE) {
        uint32_t total, cur = preset_pos(&total);
        char u[8];
        if (cur < total) fmt_int(val, (int32_t)cur + 1);
        else str_cpy(val, "--", 8);
        str_cpy(u, "/", 8);
        fmt_int(u + 1, (int32_t)total);
        draw_column(0, "No.", val, u, VAL(0u), -1, ICON_NONE);
        draw_column(1, "ENG", ENGINES[TSEL->eng_req]->name, "", VAL(1u), -1, engine_icon(ENGINES[TSEL->eng_req]->name));
        draw_column(2, "FAV", preset_favorite() ? "ON" : "OFF", "", VAL(2u), -1, ICON_X_STAR);
        draw_column(3, "LIST", list_name(list_mode()), "", VAL(3u), -1, ICON_X_FOLDER);
        return;
    }
    if (cur_page()->graph == GR_PATS) {                  /* PAT, then LOAD (a GO button) */
        uint32_t n = pat_count(), k = pat_pick();
        char tag[4], nm[13];
        pat_label(k, tag, nm);
        draw_column(0, "PAT", tag, "", VAL(0u), (int32_t)k * 1000 / (int32_t)(n > 1u ? n - 1u : 1u), ICON_X_PATTERN);
        draw_act_column(1, "LOAD", T_THEME, ICON_AUTO);
        draw_column(2, "", "", "", T_THEME, -1, ICON_AUTO);
        draw_column(3, "", "", "", T_THEME, -1, ICON_AUTO);
        return;
    }
    if (cur_page()->graph == GR_USER) {                  /* SLOT, then three GO buttons */
        int used = up_used(ui.uslot);
        up_slot_label(val, ui.uslot);
        draw_column(0, "SLOT", val, "", VAL(0u), (int32_t)ui.uslot * 1000 / (int32_t)(UP_SLOTS - 1u), ICON_AUTO);
        draw_act_column(1, "LOAD", used ? T_THEME : T_DIM, ICON_AUTO);
        draw_act_column(2, "ERASE", used ? T_THEME : T_DIM, ICON_AUTO);
        draw_act_column(3, "SAVE", T_THEME, ICON_AUTO);
        return;
    }
#if FELUCCA_SLICE
    if (cur_page()->graph == GR_SLICES) {                /* SLICE POS, then SPLIT JOIN (ui_slice.c) */
        uint32_t n = slice_count(), j = slice_sel(), src, div, ok = slice_src(&src, &div) && src;
        char u[8];
        if (j < n) {
            fmt_int(val, (int32_t)j + 1);
            str_cpy(u, "/", 8);
            fmt_int(u + 1, (int32_t)n);
        } else {
            str_cpy(val, n ? "END" : "--", sizeof val);
            u[0] = 0;
        }
        draw_column(0, "SLICE", val, u, VAL(0u), -1, ICON_SLICE);
        slice_time(val, slice_mark(j));
        draw_column(1, "POS", val, "S", ok ? VAL(1u) : T_DIM, -1, ICON_AUTO);
        draw_act_column(2, "SPLIT", ok ? T_THEME : T_DIM, ICON_AUTO);
        draw_act_column(3, "JOIN", ok ? T_THEME : T_DIM, ICON_AUTO);
        return;
    }
#endif
    if (fop_page(cur_page()->graph)) {                   /* FM6: OP, then three of its bytes (ui_fm6op.c) */
        for (c = 0; c < 4u; c++) {
            const char *lb, *u;
            int32_t r;
            uint32_t ic;
            int on;
            if (!fop_ok()) {                             /* (the engine changed before ui_draw left the page) */
                draw_column(c, "", "", "", T_THEME, -1, ICON_NONE);
                continue;
            }
            on = fop_card(c, &lb, val, &u, &r, &ic);
            draw_column(c, lb, val, u, on ? VAL(c) : T_DIM, r, ic);
        }
        return;
    }
    if (is_sub_edit_page(cur_page())) {
        sub_draw_columns();
        return;
    }
    if (cur_page()->graph == GR_MOD) {
        uint32_t m = cur_page()->id[0] % NMACROS;
        macro_t *mc = &loom_macros[m];
        uint8_t line = macro_ui_line % NMACRO_DESTS;
        macro_dest_t *dst = &mc->dest[line];

        /* Card 0: PARAM (which parameter in the macro: 1/3 .. 3/3) */
        char pnum[8], ubuf[8];
        fmt_int(pnum, (int32_t)line + 1);
        str_cpy(ubuf, "/", sizeof ubuf);
        fmt_int(ubuf + 1, NMACRO_DESTS);
        draw_column(0, "PARAM", pnum, ubuf, VAL(0u), (int32_t)line * 1000 / (NMACRO_DESTS - 1), ICON_AUTO);

        /* Card 1: TRK */
        draw_column(1, "TRK", macro_trk_name(dst->trk), "", VAL(1u), (int32_t)dst->trk * 1000 / 4, trk_icon(dst->trk < 4 ? dst->trk : 0, 0));

        /* Card 2: DEST */
        draw_column(2, "DEST", macro_dest_name(dst->trk, dst->dest), "", dst->dest ? VAL(2u) : T_DIM, (int32_t)dst->dest * 1000 / (MACRO_DEST_N - 1u), macro_dest_icon(dst->trk, dst->dest));

        /* Card 3: AMT */
        int32_t pct = (int32_t)dst->amt * 100 / 63;
        if (dst->amt > 0) {
            val[0] = '+';
            fmt_int(val + 1, pct);
        } else {
            fmt_int(val, pct);
        }
        draw_column(3, "AMT", val, "%", dst->amt ? (dst->amt > 0 ? VAL(3u) : T_REC) : T_DIM, (int32_t)(dst->amt + 64) * 1000 / 127, ICON_AUTO);
        return;
    }
    if (cur_page()->graph == GR_MACRO) {
        for (c = 0; c < 4u; c++) {
            char mlabel[8];
            mlabel[0] = 'M';
            mlabel[1] = (char)('1' + c);
            mlabel[2] = 0;
            if (macro_is_assigned(c)) {
                const macro_t *mc = &loom_macros[c];
                fmt_int(val, mc->val);
                draw_column(c, mlabel, val, "", VAL(c), (int32_t)mc->val * 1000 / 127, ICON_CUTOFF);
            } else {
                draw_column(c, mlabel, "--", "", T_DIM, -1, ICON_NONE);
            }
        }
        return;
    }
    if (detail_on()) {                                  /* DETAIL (1.5.1, #199): the cursor step's CHANCE RATCH NUDGE VEL;
                                                         * DIM where they do not play (ui_input.c sd_turn) */
        static const char *const SD_LABEL[4] = {"CHANCE", "RATCH", "NUDGE", "VEL"};
        const step_t *st = &seq_steps(TSEL)[ui.cursor];
        for (c = 0; c < 4u; c++) {
            uint32_t k = SD_KIND[c];
            int32_t v = ev_sval(st, k), r;
            int on = sd_takes(st, k);
            const char *u = "";
            if (k == EVK_CHANCE) {
                fmt_int(val, v);
                u = "%";
                r = v * 10;
            } else if (k == EVK_RATCH) {
                val[0] = 'x';
                fmt_int(val + 1, v);
                r = (v - 1) * 1000 / 3;
            } else if (k == EVK_NUDGE) {
                ev_nudge_fmt(val, v);
                u = v ? "/16" : "";
                r = (v + 8) * 1000 / 15;
                on &= ev_nudge_plays(TSEL, st);
            } else {
                fmt_int(val, v);
                u = st->flags & SF_ACCENT ? "ACC" : "";
                r = v * 1000 / 127;
                on &= !(st->flags & SF_ACCENT);
            }
            draw_column(c, SD_LABEL[c], val, u, on ? VAL(c) : T_DIM, r, ICON_AUTO);
        }
        return;
    }
    if (cur_page()->graph == GR_ROLL && lock_held()) {   /* a step held: what KNOB 1..4 lock (ui_input.c lock_turn) */
        uint64_t held = lock_held();
        uint32_t st = 0;
        while (!((held >> st) & 1u))
            st++;                                       /* (the first step held: its values) */
        for (c = 0; c < 4u; c++) {
            uint32_t id = lock_id(c);
            const param_desc_t *d;
            int16_t v;
            int on;
            if (id == 0xFFu) {
                draw_column(c, "", "", "", T_THEME, -1, ICON_AUTO);
                continue;
            }
            d = track_desc(TSEL, id);
            on = motion_lock_get(TSEL, st, id, &v);
            if (!on)
                v = motion_base_value(TSEL, id);      /* not locked: the sound's own, DIM */
            param_format(d, v, val, &unit);
            draw_column(c, d->label, val, unit, on ? VAL(c) : T_DIM, RATIO(d, enum_rank(d, v)), param_icon(d, v));
        }
        return;
    }
    if (cur_page()->scope == SC_STEP) {                       /* Loom 4x4 STEP and 8x8 STEP */
        const step_t *st = &seq_steps(TSEL)[ui.cursor];
        char sn[8], sl[8], bn[8];
        const char *opt_name = "OFF";
        int active = 0;
        int is_8x8 = (cur_page()->graph == GR_STEPS);

        fmt_int(sn, (int32_t)ui.cursor + 1);
        str_cpy(sl, "/", 8);
        fmt_int(sl + 1, TSEL->p[P_SLEN]);

        if (drum_track(TSEL)) {
            uint32_t b = 1u << ui.lane;
            int on = (step_lanes(st) & b) != 0u;
            int ac = (step_accents(st) & b) != 0u;
            uint32_t ratch = step_ratchet(st);
            active = on;
            if (on) {
                if (ac && ratch > 1u) opt_name = "P+RATCH";
                else if (ratch == 4u) opt_name = "RATCH 4";
                else if (ratch == 3u) opt_name = "RATCH 3";
                else if (ratch == 2u) opt_name = "RATCH 2";
                else if (ac) opt_name = "PUNCH";
                else opt_name = "HIT";
            }
        } else {
            if (st->time == ST_TIE) {
                opt_name = "TIE";
                active = 1;
            } else if (st->time == ST_NOTE && st->n > 0) {
                uint32_t ratch = step_ratchet(st);
                int acc = (st->flags & SF_ACCENT) != 0;
                active = 1;
                if (acc && ratch > 1u) opt_name = "P+RATCH";
                else if (ratch == 4u) opt_name = "RATCH 4";
                else if (ratch == 3u) opt_name = "RATCH 3";
                else if (ratch == 2u) opt_name = "RATCH 2";
                else if (acc) opt_name = "PUNCH";
                else opt_name = "PLAY";
            }
        }

        const char *tgt_label = "NOTE";
        char tgt_val[12];
        int tgt_active = 0;
        str_cpy(tgt_val, "--", sizeof(tgt_val));

        if (ENGINES[eng_idx(TSEL->eng_req)] == &ENG_SLICE) {
            tgt_label = "SLICE";
            uint32_t max_slc = (uint32_t)clamp(TSEL->p[P_E1], 1, 16);
            if (st->time == ST_NOTE && st->n > 0) {
                int32_t j = ((int32_t)st->note[0] - SLC_BASE - TSEL->p[P_ROOT]) % (int32_t)max_slc;
                if (j < 0) j += max_slc;
                {   /* no snprintf in the firmware's libc: "SLC n" by hand */
                    char slc_n[6];
                    unsigned n = 0, k = 0;
                    fmt_int(slc_n, (int32_t)(j + 1));
                    while ("SLC "[n]) { tgt_val[n] = "SLC "[n]; n++; }
                    while (slc_n[k] && n + 1 < sizeof(tgt_val)) tgt_val[n++] = slc_n[k++];
                    tgt_val[n] = 0;
                }
                tgt_active = 1;
            }
        } else if (drum_track(TSEL)) {
            tgt_label = "INST";
            uint32_t l = ui.lane;
            if (st->hit & (1u << ui.lane)) {
                l = ui.lane;
                tgt_active = 1;
            } else if (st->hit != 0) {
                l = (uint32_t)__builtin_ctz(st->hit);
                tgt_active = 1;
            }
            if (tgt_active) {
                str_cpy(tgt_val, drum_lane_name(TSEL, l), sizeof(tgt_val));
            }
        } else {
            tgt_label = "NOTE";
            if (st->time == ST_NOTE && st->n > 0) {
                note_name(tgt_val, st->note[0]);
                tgt_active = 1;
            }
        }

        if (is_8x8) {
            /* 8x8 STEP: [K1] STEP, [K2] SLICE/INST/NOTE, [K3] OPT, [K4] CLEAR */
            int has_seq = motion_lock_steps(song.sel) != 0;
            uint32_t si;
            for (si = 0; !has_seq && si < NSTEP; si++) {
                const step_t *s = &TSEL->step[si];
                if (s->n || s->time != ST_REST || s->hit || s->acc || s->flags)
                    has_seq = 1;
            }
            draw_column(0, "STEP", sn, sl, VAL(0u), -1, ICON_AUTO);
            draw_column(1, tgt_label, tgt_val, "", tgt_active ? VAL(1u) : T_DIM, -1, ICON_AUTO);
            draw_column(2, "OPT", opt_name, "", active ? VAL(2u) : T_DIM, -1, ICON_AUTO);
            draw_column(3, "CLEAR", "--", "", has_seq ? VAL(3u) : T_DIM, -1, ICON_AUTO);
        } else {
            /* 4x4 STEP: [K1] STEP, [K2] BANK, [K3] SLICE/INST/NOTE, [K4] OPT */
            draw_column(0, "STEP", sn, sl, VAL(0u), -1, ICON_AUTO);
            fmt_int(bn, (int32_t)ui.bank + 1);
            draw_column(1, "BANK", bn, "/4", VAL(1u), -1, ICON_AUTO);
            draw_column(2, tgt_label, tgt_val, "", tgt_active ? VAL(2u) : T_DIM, -1, ICON_AUTO);
            draw_column(3, "OPT", opt_name, "", active ? VAL(3u) : T_DIM, -1, ICON_AUTO);
        }
        return;
    }
    if (cur_page()->graph == GR_ARP_PAT) {              /* Loom: the pattern page's four cards, with no parameters
                                                         * behind them (the step, its offset, play/rest, reset) */
        uint8_t cc = TSEL->arp_pat[ui.apat & 15u];
        char b[8];
        unsigned k, m;
        m = 0;
        fmt_int(b, (int32_t)(ui.apat & 15u) + 1);
        k = str_len(b);
        b[k++] = '/'; b[k++] = '1'; b[k++] = '6'; b[k] = 0;
        draw_column(0, "STEP", b, "", T_THEME, (int32_t)(ui.apat & 15u) * 1000 / 15, ICON_AUTO);
        k = (cc & 15u) >= 8u ? 1u : 0u;
        b[0] = '+';
        fmt_int(b + k, (int32_t)(cc & 15u) - 8);
        (void)m;
        draw_column(1, "OFFSET", b, "", T_THEME, (int32_t)(cc & 15u) * 1000 / 15, ICON_AUTO);
        draw_column(2, "STATE", (cc & 0x80u) ? "PLAY" : "REST", "", T_THEME, -1, ICON_AUTO);
        draw_column(3, "RESET", "ALL", "", T_THEME, -1, ICON_AUTO);
        return;
    }
    for (c = 0; c < 4u; c++) {
        int16_t *vp;
        const param_desc_t *d = page_desc(cur_page(), c, &vp);
        if (!d || !d->label || d->label[0] == '-') {
            draw_column(c, "", "", "", T_THEME, -1, ICON_AUTO);
            continue;
        }
        if ((act_cols() >> c) & 1u) {
            draw_act_column(c, d->label, T_THEME, ICON_AUTO);
            continue;
        }
        param_format(d, *vp, val, &unit);
        card_mot_of(vp);                                /* (a global: never) */
        if (vp == &TSEL->p[P_LRATE] && TSEL->p[P_LSYNC]) {   /* LFO 2 SYNC on: RATE does nothing, DIM (1.2) */
            draw_column(c, d->label, val, unit, T_DIM, RATIO(d, *vp), param_icon(d, *vp));
            continue;
        }
        draw_column(c, d->label, val, unit, VAL(c), d->fmt == F_ENUM && d->max < 2 ? -1 : RATIO(d, enum_rank(d, *vp)),
                    param_icon(d, *vp));
    }
}


/* The power-on splash (main.c fm1_main, web/emu felucca_web.c; 1.1.5): a RAISE square centred on the screen, square
 * corners (in every style; LINE too: RAISE from the palette's SURF), in it in AF_M, the ink SPL_PAD in from the left:
 * at the top the name and the version, the first line's capitals' top SPL_PAD down; at the bottom the maker and
 * "with community", the last line's capitals' bottom (its baseline) SPL_PAD up from the square's bottom. Both
 * margins are measured to the capitals (the descender of "community" hangs into the bottom one, as off a baseline).
 * The square (176 x 176) is more than the canvas (CV_MAX, 240 x 124): it is filled straight on the screen and its
 * two text bands drawn on it as canvases, the top one from the square's top edge, the bottom one to its bottom edge.
 * In the saved palette (settings_init before it) */
/* LOOM splash screen: woven textile grid with 6-color neon spectrum,
 * wavy sinusoidal yarn threads, glowing Loom Orange accent bar, and typography. */
static const uint16_t LOOM_SPLASH_COLORS[6] = {
    RGB(0x00, 0xE5, 0xFF), /* 0: Cyan */
    RGB(0xBD, 0x00, 0xFF), /* 1: Purple */
    RGB(0xFF, 0x00, 0x7F), /* 2: Magenta / Pink */
    RGB(0x39, 0xFF, 0x14), /* 3: Lime Green */
    RGB(0xFF, 0xD7, 0x00), /* 4: Gold */
    RGB(0xFF, 0x33, 0x00)  /* 5: Orange / Red */
};

/* 1.8.8: LoomVibe 2.0-inspired woven patch-cable splash (240 x 120 top band): six rainbow warp cables and
 * four rainbow-gradient weft cables, each a rounded neon cable with a glow, highlight, woven over/under
 * bridges and metal-tipped patch plugs on every free end, over a soft dark halo and stars; the Loom FM-1
 * typography and accent bar stay in the bottom band. */
#define SP_VY0 18
#define SP_VY1 102
#define SP_HX0 40
#define SP_HX1 200
static int32_t sp_vx(uint32_t c, int32_t y)          /* vertical cable c at y (18 .. 102) */
{
    int32_t t = clamp((y - SP_VY0) * 32768 / (SP_VY1 - SP_VY0), 0, 32768), u8, dir, wob, flare;
    u8 = (t >> 7) - 128;                             /* -128 .. 128 */
    dir = (c & 1u) ? 1 : -1;
    wob = (sine_i((uint32_t)t * 170u + c * 0x23000000u) * 3) >> 15;
    flare = dir * ((u8 * u8) >> 12);
    return 80 + (int32_t)c * 16 + wob + flare;
}
static int32_t sp_hy(uint32_t j, int32_t x)          /* horizontal cable j at x (40 .. 200) */
{
    int32_t t = clamp((x - SP_HX0) * 32768 / (SP_HX1 - SP_HX0), 0, 32768), u8, dir, wob, flare;
    u8 = (t >> 7) - 128;
    dir = (j & 1u) ? 1 : -1;
    wob = (sine_i((uint32_t)t * 210u + j * 0x2A000000u) * 3) >> 15;
    flare = dir * ((u8 * u8) >> 12);
    return 36 + (int32_t)j * 18 + wob + flare;
}
static uint16_t sp_grad(int32_t x)                   /* six-colour rainbow along the horizontal cables */
{
    int32_t p = clamp((x - SP_HX0) * 5 * 256 / (SP_HX1 - SP_HX0), 0, 5 * 256 - 1), seg = p >> 8;
    return ux_mix(LOOM_SPLASH_COLORS[seg], LOOM_SPLASH_COLORS[seg + 1], ((p & 255) * 100) >> 8);
}
static void sp_disc(int32_t cx, int32_t cy, int32_t r, uint16_t col)
{
    int32_t dy, dx;
    for (dy = -r; dy <= r; dy++) {
        int32_t rem = r * r - dy * dy;
        dx = 0;
        while ((dx + 1) * (dx + 1) <= rem)
            dx++;
        cv_line(cx - dx, cy + dy, cx + dx, cy + dy, col);
    }
}
static void sp_plug(int32_t x, int32_t y, uint32_t dir, uint16_t col)
{
    const uint16_t body = RGB(27, 26, 36), body_hi = RGB(52, 50, 66), tip = RGB(201, 199, 216), white = RGB(255, 255, 255);
    uint16_t halo = ux_mix(T_BG, col, 28), hi = ux_mix(col, white, 50);
    if (dir < 2u) {                                  /* top / bottom vertical plug */
        int32_t by = dir == 0u ? y - 8 : y + 2, ty = dir == 0u ? y - 13 : y + 8, cy = dir == 0u ? y - 4 : y - 1;
        sp_disc(x, y, 4, halo);
        cv_rrect(x - 4, by, 8, 7, 2, body, T_BG);
        cv_rect(x - 3, by + 1, 6, 1, body_hi);
        cv_rect(x - 2, ty, 4, 5, tip);
        cv_rect(x - 1, ty + 1, 2, 1, white);
        cv_rrect(x - 4, cy, 8, 5, 2, col, T_BG);
        cv_rect(x - 2, cy + 1, 4, 1, hi);
    } else {                                         /* left / right horizontal plug */
        int32_t bx = dir == 2u ? x - 8 : x + 2, tx = dir == 2u ? x - 13 : x + 8, cx = dir == 2u ? x - 4 : x - 1;
        sp_disc(x, y, 4, halo);
        cv_rrect(bx, y - 4, 7, 8, 2, body, T_BG);
        cv_rect(bx + 1, y - 3, 1, 6, body_hi);
        cv_rect(tx, y - 2, 5, 4, tip);
        cv_rect(tx + 1, y - 1, 1, 2, white);
        cv_rrect(cx, y - 4, 5, 8, 2, col, T_BG);
        cv_rect(cx + 1, y - 2, 1, 4, hi);
    }
}
static void draw_splash(void)
{
    int32_t i, j, x, y, dx, dy;
    static const uint16_t STAR_C[3] = {RGB(143, 138, 200), RGB(91, 86, 138), RGB(58, 54, 92)};

    /* Band 0 (rows 0..119): halo, stars, woven neon patch cables, plugs */
    cv_begin(240, 120, T_BG);
    sp_disc(120, 60, 57, ux_mix(T_BG, RGB(43, 35, 80), 22));
    sp_disc(120, 60, 49, ux_mix(T_BG, RGB(30, 24, 54), 45));
    sp_disc(120, 60, 40, ux_mix(T_BG, RGB(15, 13, 29), 70));
    for (i = 0; i < 44; i++) {
        uint32_t h = (uint32_t)i * 2654435761u + 17u;
        int32_t sx, sy, sdx, sdy;
        h ^= h >> 13; h *= 0x5BD1E995u; h ^= h >> 15;
        sx = 4 + (int32_t)(h % 232u);
        sy = 4 + (int32_t)((h >> 11) % 112u);
        sdx = sx - 120; sdy = sy - 60;
        if (sdx * sdx + sdy * sdy > 56 * 56)
            continue;
        cv_rect(sx, sy, (i % 9 == 0) ? 2 : 1, (i % 9 == 0) ? 2 : 1, ux_mix(T_BG, STAR_C[i % 3u], 55));
    }

    /* 1. vertical warp cables (solid neon colours): glow, body, highlight */
    for (i = 0; i < 6; i++) {
        uint16_t col = LOOM_SPLASH_COLORS[i], glow = ux_mix(T_BG, col, 19), hi = ux_mix(col, RGB(255, 255, 255), 58);
        for (y = SP_VY0; y < SP_VY1; y++) {
            int32_t x0 = sp_vx((uint32_t)i, y), x1 = sp_vx((uint32_t)i, y + 1);
            for (dx = -3; dx <= 3; dx++)
                cv_line(x0 + dx, y, x1 + dx, y + 1, glow);
        }
        for (y = SP_VY0; y < SP_VY1; y++) {
            int32_t x0 = sp_vx((uint32_t)i, y), x1 = sp_vx((uint32_t)i, y + 1);
            for (dx = -1; dx <= 1; dx++)
                cv_line(x0 + dx, y, x1 + dx, y + 1, col);
            cv_line(x0 - 1, y, x1 - 1, y + 1, hi);
        }
    }

    /* 2. horizontal weft cables (rainbow gradient): glow, body, highlight */
    for (j = 0; j < 4; j++) {
        for (x = SP_HX0; x < SP_HX1; x++) {
            int32_t y0 = sp_hy((uint32_t)j, x), y1 = sp_hy((uint32_t)j, x + 1);
            uint16_t glow = ux_mix(T_BG, sp_grad(x), 19);
            for (dy = -3; dy <= 3; dy++)
                cv_line(x, y0 + dy, x + 1, y1 + dy, glow);
        }
        for (x = SP_HX0; x < SP_HX1; x++) {
            int32_t y0 = sp_hy((uint32_t)j, x), y1 = sp_hy((uint32_t)j, x + 1);
            uint16_t col = sp_grad(x), hi = ux_mix(col, RGB(255, 255, 255), 58);
            for (dy = -1; dy <= 1; dy++)
                cv_line(x, y0 + dy, x + 1, y1 + dy, col);
            cv_line(x, y0 - 1, x + 1, y1 - 1, hi);
        }
    }

    /* 3. woven over/under: vertical bridges back over the horizontal cables on alternating crossings */
    for (i = 0; i < 6; i++)
        for (j = 0; j < 4; j++) {
            uint16_t col, hi, mid;
            int32_t bx, by, it, yy;
            if (((i + j) & 1) == 0)
                continue;
            bx = 80 + i * 16; by = 36 + j * 18;
            for (it = 0; it < 5; it++) {
                bx = sp_vx((uint32_t)i, by);
                by = sp_hy((uint32_t)j, bx);
            }
            col = LOOM_SPLASH_COLORS[i];
            hi = ux_mix(col, RGB(255, 255, 255), 58);
            mid = ux_mix(RGB(5, 5, 10), col, 22);
            for (yy = by - 6; yy <= by + 6; yy++) {
                int32_t xx = sp_vx((uint32_t)i, yy);
                for (dx = -4; dx <= 4; dx++)
                    cv_pset(xx + dx, yy, RGB(5, 5, 10));
            }
            for (yy = by - 5; yy <= by + 5; yy++) {
                int32_t xx = sp_vx((uint32_t)i, yy);
                for (dx = -3; dx <= 3; dx++)
                    cv_pset(xx + dx, yy, mid);
            }
            for (yy = by - 4; yy <= by + 4; yy++) {
                int32_t xx = sp_vx((uint32_t)i, yy);
                cv_pset(xx - 1, yy, hi);
                cv_pset(xx, yy, col);
                cv_pset(xx + 1, yy, col);
            }
        }

    /* 4. metal-tipped patch plugs on every free cable end */
    for (i = 0; i < 6; i++) {
        sp_plug(sp_vx((uint32_t)i, SP_VY0), SP_VY0, 0, LOOM_SPLASH_COLORS[i]);
        sp_plug(sp_vx((uint32_t)i, SP_VY1), SP_VY1, 1, LOOM_SPLASH_COLORS[i]);
    }
    for (j = 0; j < 4; j++) {
        sp_plug(SP_HX0, sp_hy((uint32_t)j, SP_HX0), 2, LOOM_SPLASH_COLORS[0]);
        sp_plug(SP_HX1, sp_hy((uint32_t)j, SP_HX1), 3, LOOM_SPLASH_COLORS[5]);
    }
    cv_blit(0, 0);

    /* Band 1 (rows 120..239): typography and glowing Loom accent bar */
    cv_begin(240, 120, T_BG);

    /* Glowing Loom Orange accent bar */
    cv_rect(90, 5, 60, 1, RGB(120, 25, 0));
    cv_rect(90, 9, 60, 1, RGB(120, 25, 0));
    cv_rrect(80, 6, 80, 3, 1, RGB(255, 69, 0), T_BG);

    /* "L O O M" wide letter-spaced title in AF_L */
    {
        char s[2] = {0, 0};
        s[0] = 'L'; cv_text_on(74, 22, &AF_L, s, 0xFFFF, T_BG);
        s[0] = 'O'; cv_text_on(100, 22, &AF_L, s, 0xFFFF, T_BG);
        s[0] = 'O'; cv_text_on(126, 22, &AF_L, s, 0xFFFF, T_BG);
        s[0] = 'M'; cv_text_on(152, 22, &AF_L, s, 0xFFFF, T_BG);
    }

    /* Subtitle in AF_S */
    cv_text_in(0, 56, 240, &AF_S, "G R O O V E B O X", RGB(160, 165, 175), T_BG);

    /* Device tagline: the build's version, so --release shows on the splash too */
    cv_text_in(0, 78, 240, &AF_S, "Loom " FELUCCA_VERSION "  -  FM-1", RGB(85, 90, 100), T_BG);

    cv_blit(0, 120);
    lcd_sync();
}

/* UPDATE MODE countdown (main.c: OCT- + OCT+ held): over everything, the menu and the dialogs too */
static void draw_uboot(void)
{
    static uint8_t shown;
    char d[4] = {(char)('0' + ui.uboot % 10u), 0, 0, 0};
    if (!ui.force && shown == ui.uboot)
        return;
    shown = ui.uboot;
    lcd_fill(0, H_HEAD, 240, 240 - H_HEAD, T_BG);
    ui.head_sig = ~0u;
    draw_text_box(0, 76, 240, &AF_M, "UPDATE MODE IN", T_TEXT, 1);
    draw_text_box(0, 102, 240, &AF_L, d, T_THEME, 1);
    {   /* the two keycaps held, and what letting go does */
        int32_t w = kc_w(KC_OCTDN) + 3 + kh_ink(KC_OCTUP, "LET GO TO CANCEL"), x = HALF_UP(240 - w);
        cv_begin(240, KC_H + 2, T_BG);
        GFX_HOOK_ALIGN(0, 0, 240, 0, AL_H | AL_N(3), "update-mode keys centred");
        x = cv_keycap(x, 1, KC_OCTDN, T_KEY, T_INK, T_BG) + 3;
        cv_key_hint(x, 1, KC_OCTUP, "LET GO TO CANCEL", 1, T_BG);
        cv_blit(0, 149);
        lcd_sync();
    }
    ui.force = 0;
}

/* the count-in (seq.c, MENU > COUNT-IN; 1.1, Discussion #131): over the page until the sequencer starts. Its bar's four
 * beats counted down, 4 3 2 1, in four cells (the beat now filled THEME, those gone dim), with 2 BARS which bar it is;
 * PLAY stops it. Drawn again on each beat (seq.c's state; the header stays live) */
#define CI_Y 88                                       /* the cells: 4 x 48 px, 8 px apart, 72 tall */
#define CI_H 72
static void draw_countin(void)
{
    static uint32_t shown;
    uint32_t total = cin_total, e = total - cin_left, j, sig = total * 64u + e + 1u;
    char sub[16];
    if (!ui.force && shown == sig)
        return;
    shown = sig;
    lcd_fill(0, H_HEAD, 240, 240 - H_HEAD, T_BG);
    ui.head_sig = ~0u;
    draw_text_box(0, 44, 240, &AF_M, "COUNT-IN", T_TEXT, 1);
    if (total > 4u) {
        str_cpy(sub, "BAR 1 OF 2", sizeof sub);
        sub[4] = (char)('1' + e / 4u % 9u);
        sub[9] = (char)('0' + total / 4u % 10u);
    } else
        str_cpy(sub, "1 BAR", sizeof sub);
    draw_text_box(0, 66, 240, &AF_S, sub, T_MID, 1);
    cv_begin(216, CI_H, T_BG);
    for (j = 0; j < 4u; j++) {
        int32_t x = (int32_t)j * 56;
        char d[2] = {(char)('4' - j), 0};
        int now = j == e % 4u, gone = j < e % 4u;
        uint16_t fill = now ? T_THEME : T_SURF;
        if (ux.style && !now) {                       /* LINE: no SURF card, a 1 px rule round it */
            cv_rrect(x, 0, 48, CI_H, 8, T_RULE, T_BG);
            cv_rrect(x + 1, 1, 46, CI_H - 2, 7, T_BG, T_RULE);
        } else
            cv_rrect(x, 0, 48, CI_H, 8, fill, T_BG);
        GFX_HOOK_ALIGN(x, 0, x + 48, CI_H, AL_HV, "count-in beat centred in its cell");
        cv_text_in(x, CAP_IN(L, CI_H), 48, &AF_L, d, now ? T_INK : gone ? T_DIM : T_TEXT, fill);
    }
    cv_blit(12, CI_Y);
    draw_text_box(0, CI_Y + CI_H + 14, 240, &AF_S, "RECORDING STARTS AFTER 1", T_MID, 1);
    {   /* PLAY stops it */
        int32_t x = HALF_UP(240 - kh_ink(KC_PLAY, "STOP"));
        cv_begin(240, KC_H + 2, T_BG);
        GFX_HOOK_ALIGN(0, 0, 240, 0, AL_H | AL_N(2), "count-in key centred");
        cv_key_hint(x, 1, KC_PLAY, "STOP", 1, T_BG);
        cv_blit(0, 206);
        lcd_sync();
    }
    ui.force = 0;
}

/* the OCT- / OCT+ dialog: what it does (ui.confirm, ui.confirm_trk) on two lines, on a surface */
#define DLG_X 16
#define DLG_Y 62
#define DLG_W 208
#define DLG_H 116
static void confirm_text(char *a, char *b)
{
    uint32_t k = ui.confirm_trk;
    b[0] = 0;
    switch (ui.confirm) {
    case CF_CLEAR_TRK:
        str_cpy(a, "CLEAR TRACK 1?", 24);
        a[12] = (char)('1' + k % NTRK);
        break;
    case CF_OVR_PROJ:
        str_cpy(a, "OVERWRITE PROJECT A?", 24);
        a[18] = (char)('A' + (k & 3u));
        if (!project_name(k & 3u, b) || !b[0])          /* the project's name, else what SONG plays from it */
            str_cpy(b, "SONG PATTERN CHANGES", 24);
        break;
    case CF_DEL_ROW:
        str_cpy(a, "DELETE SECTION?", 24);
        break;
    case CF_CLEAR_SONG:
        str_cpy(a, "CLEAR SONG ORDER?", 24);
        break;
    case CF_INIT_SOUND:
        str_cpy(a, "INITIALIZE SOUND?", 24);
        break;
    case CF_SAVE_INIT:
        str_cpy(a, "SAVE AS BOOT INIT?", 24);
        str_cpy(b, "BOOTS WITH THIS STATE", 24);
        break;
    case CF_RESET_INIT:
        str_cpy(a, "RESET TO FACTORY?", 24);
        str_cpy(b, "RESTORE STOCK INIT", 24);
        break;
    case CF_CLEAR_MOTION:
        str_cpy(a, "CLEAR T1 AUTOMATION?", 24); a[7] = (char)('1' + k % NTRK);
        break;
    case CF_OVR_USER:
        str_cpy(a, "OVERWRITE ", 24);
        up_slot_label(a + str_len(a), k);
        str_cpy(a + str_len(a), "?", 2);
        up_name(k, b);                               /* the sound stored there */
        break;
    case CF_ERASE_USER:
        str_cpy(a, "ERASE ", 24);
        up_slot_label(a + str_len(a), k);
        str_cpy(a + str_len(a), "?", 2);
        up_name(k, b);
        break;
    case CF_LOAD_PAT: {
        char tag[4];
        str_cpy(a, "REPLACE T1 SEQUENCE?", 24);
        a[9] = (char)('1' + k % NTRK);
        pat_label(pat_pick(), tag, b);               /* with the pattern picked */
        break;
    }
    default:
        str_cpy(a, "CLEAR T1 SEQUENCE?", 24);     /* the header (T1..T4) is hidden */
        a[7] = (char)('1' + k % NTRK);
        break;
    }
}
static void draw_confirm(void)
{
    char a[24], b[24];
    const aafont_t *tf = &AF_M;
    confirm_text(a, b);
    lcd_fill(0, H_HEAD, 240, 240 - H_HEAD, T_BG);
    ui.head_sig = ~0u;
    cv_begin(DLG_W, DLG_H, T_BG);                     /* a SURF card: warning, the question, the detail, two buttons */
    if (ux.style)                                     /* LINE: no card, a 1 px rule round it */
        cv_rrect(0, 0, DLG_W, DLG_H, 8, T_RULE, T_BG);
    cv_rrect(!!ux.style, !!ux.style, DLG_W - 2 * !!ux.style, DLG_H - 2 * !!ux.style, 8 - !!ux.style, T_SURF,
             ux.style ? T_RULE : T_BG);
    GFX_HOOK_ALIGN(0, 0, DLG_W, 0, AL_H, "dialog icon centred");
    cv_icon_in(0, 12, DLG_W, 0, 16, ui.confirm == CF_CLEAR_MOTION ? ICON_X_MOTION_DEL : ICON_X_WARN, T_ACCENT, T_SURF);
    if (text_w(tf, a) > DLG_W - 16)
        tf = &AF_S;
    GFX_HOOK_ALIGN(0, 0, DLG_W, 0, AL_H, "dialog question centred");
    cv_text_in(0, 34, DLG_W, tf, a, T_TEXT, T_SURF);
    if (b[0]) {
        char f[32];
        text_fit(f, sizeof f, b, &AF_M, DLG_W - 16);    /* a name: free text (M: what is selected, as the question) */
        GFX_HOOK_ALIGN(0, 0, DLG_W, 0, AL_H, "dialog detail centred");
        cv_text_flags(ink_in(&AF_M, f, DLG_W), 55, &AF_M, f, T_MID, T_SURF, 8u | (f[str_len(f) - 1u] == ELLIPSIS));
    }
    cv_rrect(10, 80, 90, 26, 6, T_RAISE, T_SURF);     /* OCT-: NO */
    GFX_HOOK_ALIGN(10, 80, 100, 106, AL_HV | AL_N(2), "dialog button NO");
    cv_key_hint(10 + HALF_UP(90 - kh_ink(KC_OCTDN, "NO")), 80 + HALF_UP(26 - KC_H), KC_OCTDN, "NO", 1, T_RAISE);   /* (ink centred) */
    cv_rrect(108, 80, 90, 26, 6, T_THEME, T_SURF);    /* OCT+: YES (on the THEME fill: an INK keycap, THEME label) */
    {
        int32_t x = 108 + HALF_UP(90 - kh_ink(KC_OCTUP, "YES"));
        GFX_HOOK_ALIGN(108, 80, 198, 106, AL_HV | AL_N(2), "dialog button YES");
        x = cv_keycap(x, 80 + HALF_UP(26 - KC_H), KC_OCTUP, T_INK, T_THEME, T_THEME);
        cv_text_on(x + KH_GAP, 80 + HALF_UP(26 - KC_H) - 1, &AF_S, "YES", T_INK, T_THEME);
    }
    cv_blit(DLG_X, DLG_Y);
}

/* the stored STYLE (ui_style: the menu, a settings import, a restore) into gfx.c's copy: the tokens again, all redrawn */
static void style_apply(void)
{
    if (ui_style > ST_LINE)                             /* 2, the retired PIXEL: LINE; unknown: FLAT */
        ui_style = ui_style == 2u ? ST_LINE : ST_FLAT;
    if (ux.style != ui_style) {
        ux.style = ui_style;
        palette_set(settings.palette);
        ui.force = 1;
    }
}

#ifdef FELUCCA_CTL
/* Control-surface mode: Loom Android owns the knobs, so the top cards show K1..K4 (K1S..K4S while
 * SCL is held) in Loom's knob-label colours, and the footer keeps the mapping hint. The middle
 * panel is still the current page's graph (draw_graph), so local pages remain readable; the
 * local MENU / dialogs / NAME / count-in still draw over it (ui_draw_page checks those first). */
#define CTL_CYAN RGB(0, 229, 255)                   /* Loom Android K1..K4 knob-label cyan */
#define CTL_LAVENDER RGB(179, 136, 255)             /* Loom Android K1S..K4S shift-label lavender */
static void draw_ctl_surface(void)
{
    static uint32_t last_sig;
    uint32_t shift = (fm1_in.buttons >> panel.btn[B_SCL]) & 1u;
    uint32_t sig = shift * 3u + (uint32_t)ui_style * 17u + (uint32_t)settings.palette * 131u +
                   (uint32_t)ux.mono * 5u + (uint32_t)ux.light * 7u;
    uint8_t prefs_save = ui_prefs;
    uint16_t kc;
    uint32_t c;
    if (ui.force || sig != last_sig) {
        draw_frame();
        last_sig = sig;
        kc = shift ? CTL_LAVENDER : CTL_CYAN;
        /* header */
        ui.head_sig = ~0u;
        ui.foot_sig = ~0u;
        cv_begin(240, H_HEAD, T_BG);
        GFX_HOOK_ALIGN(0, 0, 240, 0, AL_H, "control-surface header centred");
        cv_text_in(0, HEAD_MY, 240, &AF_M, "LOOM CONTROL", T_THEME, T_BG);
        cv_blit(0, Y_HEAD);
        /* four knob cards: K1..K4, or K1S..K4S while SCL (shift) is held */
        for (c = 0; c < 4u; c++) {
            char k[4] = {'K', (char)('1' + c), 0, 0};
            if (shift)
                k[2] = 'S';
            cv_begin(COL_W, COL_H, T_BG);
            if (ux.style) {
                cv_rrect(0, 0, COL_W, COL_H, 4, T_RULE, T_BG);
                cv_rrect(1, 1, COL_W - 2, COL_H - 2, 3, T_SURF, T_RULE);
            } else
                cv_rrect(0, 0, COL_W, COL_H, 4, T_SURF, T_BG);
            GFX_HOOK_ALIGN(0, 0, COL_W, COL_H, AL_HV, "control-surface knob label centred");
            cv_text_in(0, CAP_IN(L, COL_H), COL_W, &AF_L, k, kc, T_SURF);
            cv_blit((uint32_t)CARD_X(c), Y_LABEL);
        }
        /* footer: the active knob mapping, then the ALGO / SELECT / PRESETS encoder roles */
        cv_begin(240, H_FOOT, T_BG);
        GFX_HOOK_ALIGN(0, 0, 240, 0, AL_H, "control-surface footer line 1 centered");
        cv_text_in(0, 3, 240, &AF_S, shift ? "K1S-K4S = LOOM SHIFT KNOBS" : "K1-K4 = LOOM KNOBS", kc, T_BG);
        GFX_HOOK_ALIGN(0, 0, 240, 0, AL_H, "control-surface footer line 2 centered");
        cv_text_in(0, 19, 240, &AF_S, "ALGO=TRACK SEL=BANK PRE=STEPS", T_MID, T_BG);
        cv_blit(0, Y_FOOT);
    }
    /* middle: the current page's own graph/panel, in the standard card layout */
    ui_prefs &= (uint8_t)~PREF_LARGE;
    draw_graph();
    ui_prefs = prefs_save;
    if (ui.msg_t && !--ui.msg_t && ui.msg2[0]) {
        str_cpy(ui.msg, ui.msg2, sizeof ui.msg);
        ui.msg2[0] = 0;
        ui.msg_t = 60;
    }
    if (ui.bpm_t)
        ui.bpm_t--;
    if (ui.hot_t)
        ui.hot_t--;
    if (ui.help_t)
        ui.help_t--;
}
#endif

static void ui_draw_page(uint32_t counting);
#if FELUCCA_UAC_OUT
static void usb_ui_draw(void);
#endif
static void ui_draw(void)
{
    static uint8_t counting;
    style_apply();
    ui.frame++;
    if (counting != (uint8_t)seq_counting()) {          /* a count-in began or ended: the page drawn again after it */
        counting = (uint8_t)seq_counting();
        ui.force = 1;
    }
    if (!scr_frame())                                   /* MENU > SCREEN OFF: dark (or waking), nothing drawn */
        return;
    ui_draw_page(counting);
    scr_shown();
}
static void ui_draw_page(uint32_t counting)
{
    if (ui.uboot) {
        draw_uboot();
        draw_head();
        return;
    }
#if FELUCCA_UAC_OUT
    if (usb_rec_view()) {
        usb_ui_draw();
        return;
    }
#endif
    if (ui.menu) {
        if (!ux.mono && !ux.light)
            ux_theme_engine(0xFA20, 0x07FF); /* Loom Orange in settings menu */
        draw_menu();
        ui.force = 0;
        return;
    }
    if (counting && !ui.confirm && !name_on()) {        /* the count-in: over the page (and a layer) */
        draw_countin();
        draw_head();
        return;
    }
    if (ui.confirm) {                                   /* the OCT- / OCT+ dialog */
        if (ui.force) {
            draw_confirm();
            ui.force = 0;
        }
        draw_head();                                    /* recording remains visible over confirmations */
        return;
    }
    if (name_on()) {                                    /* NAME: a user preset's or a project's (ui_name.c) */
        name_draw();
        return;
    }
    /* Apply Loom engine-themed neon colors */
    if (!ux.mono && !ux.light) {
        uint8_t cur_eng = eng_idx(TSEL->eng_req);
        uint16_t eth = (cur_eng < NENGINES) ? ENG_NEON[cur_eng].theme : 0xFA20;
        uint16_t eacc = (cur_eng < NENGINES) ? ENG_NEON[cur_eng].accent : 0x07FF;
        if (ui.layer == LAYER_GLO) {
            eth = 0xFA20;  /* Loom Orange for Global / System */
            eacc = 0x07FF; /* Cyan accent */
        }
        if (ux.theme != eth || ux.accent != eacc) {
            ux_theme_engine(eth, eacc);
            ui.force = 1;
        }
    }
#ifdef FELUCCA_CTL
    if (ctl_surface) {                                  /* Loom control surface owns the knobs */
        if (!ui.home && !page_visible(ui.page)) {
            ui.page = (uint8_t)page_first(FAM_EDIT);
            page_entered();
        }
        cursor_fix();
        draw_ctl_surface();
        ui.force = 0;
        return;
    }
#endif
    if (ui.layer) {                                     /* a layer's map over the page (ui_layer.c) */
        if (ui.force)
            draw_frame();
        draw_head();
        draw_layer();
        if (ui.msg_t && !--ui.msg_t && ui.msg2[0]) {
            str_cpy(ui.msg, ui.msg2, sizeof ui.msg);
            ui.msg2[0] = 0;
            ui.msg_t = 60;
        }
        if (ui.hot_t)
            ui.hot_t--;
        if (ui.bpm_t)
            ui.bpm_t--;
        ui.force = 0;
        return;
    }
    if (!ui.home && !page_visible(ui.page)) {          /* an OP page of a track that is not DIGITAL (without
                                                         * FELUCCA_FM4: any track): EDIT 1 */
        ui.page = (uint8_t)page_first(FAM_EDIT);
        page_entered();
    }
    cursor_fix();
    if (ui.force)
        draw_frame();
    felucca_dbg.stage = 3;
    draw_head();
    felucca_dbg.stage = 4;
    draw_columns();
    felucca_dbg.stage = 5;
    draw_graph();
    if (ui.msg_t && !--ui.msg_t && ui.msg2[0]) {     /* the second message (ui_notices) */
        str_cpy(ui.msg, ui.msg2, sizeof ui.msg);
        ui.msg2[0] = 0;
        ui.msg_t = 60;
    }
    if (ui.bpm_t)
        ui.bpm_t--;
    if (ui.hot_t)
        ui.hot_t--;
    if (ui.help_t)
        ui.help_t--;
    felucca_dbg.stage = 6;
    draw_foot();
    ui.force = 0;
}

/* SPDX-License-Identifier: GPL-3.0-only
 * LoomVibe display, controls, touch and FOCUS (480 x 320, house layout).
 */
#ifndef LV_UI_H
#define LV_UI_H

#define UBG    0x030306
#define UFG    0xF4F6FF
#define UDIM   0xA6A3C2
#define UMUTED 0x56536E
#define UCELL  0x0B0A13
#define UCELL2 0x1C1633
#define USEP   0x151024
#define URED   0xFF2A55
#define UGREEN 0x39FF88
#define UACC   0x00E5FF
#define UYELLOW 0xFFE600
#define UTROUGH 0x050509

/* layout: left rail 0..60 · compact top status 0..18 · knob cards y 20..62 · creative cell y 66..284 · soft keys y 288..320 */
#define RAIL_W 60
#define VX0 64
#define VY0 66
#define VW0 410
#define VH0 218
#define VCX (VX0 + VW0 / 2)
#define VY1 (VY0 + VH0)
#define CARD_Y 20
#define CARD_H 42
#define CARD_X(i) (64 + (i) * 102)
#define CARD_W 100
#define SOFT_Y 290
#define MIX_Y0 104
#define MIX_STEP 22
#define MIX_H 20
#define MIX_MUTE_X 396
#define MIX_SOLO_X 432
#define MIX_BTN_W 30
#define PAT_Y0 102
#define PAT_RH 23
#define XY_BTN_X 238
#define XY_BTN_Y 1
#define XY_BTN_W 50
#define XY_BTN_H 16

enum {
    PG_START = 0, PG_SOUND, PG_ENV, PG_LFO, PG_ARP, PG_FX, PG_SEQ,
    PG_PATCH, PG_PERF, PG_MIX, PG_GLOBAL, PG_PAT
};
static uint8_t lv_page = PG_START, lv_sub, lv_prev_page = PG_START, lv_prev_sub;
static uint8_t lv_help, lv_shift;
static uint8_t lv_cursor, lv_drum_lane = 0;
static uint8_t lv_pat_sel, lv_pat_list_sel;
#define LV_PATCH_MACROS 4
#define LV_PATCH_DESTS 2
#define LV_MACRO_CAT_PER_TRK 14u
#define LV_MACRO_CAT_N (1u + (uint32_t)NTRK * LV_MACRO_CAT_PER_TRK + 1u)
static uint8_t lv_patch_edit = 0;   /* PATCH overview (K1-K4 = macro 1-4 values) or edit view */
static uint8_t lv_macro_edit = 0;   /* macro 0..3 open in the PATCH edit view */
static uint8_t lv_macro_line = 0;   /* focused destination slot 0..1 in the edit view */
static char lv_toast_buf[48];
static uint32_t lv_toast_ms;
static float lv_enc_acc[24];
static vibe_device_info lv_dev;
static uint8_t lv_pad_kind[VIBE_PADS_MAX];
static uint8_t lv_nav_open, lv_nav_auto;
static uint32_t lv_nav_t;

/* modals: track settings dropdown, LIVE FX pad mirror, X/Y performance pad, LONG-PRESS state */
static uint8_t lv_track_modal = 0;
static uint8_t lv_perf_modal = 0, lv_perf_bank = 0;
static uint8_t lv_perf_prev_page = PG_START, lv_perf_prev_sub = 0;
static uint8_t lv_xy_modal = 0, lv_xy_learn = 0, lv_xy_drag = 0;
static uint8_t lv_xy_x = 128, lv_xy_y = 128;
static uint8_t lv_smp_rec_slot = 0;
static uint8_t lv_rec_ui_track = 0;
static uint8_t lv_lp_id = 0, lv_lp_fired = 0;
static uint32_t lv_lp_t = 0;

/* sampler waveform editor gesture state */
enum { SMP_DRAG_NONE = 0, SMP_DRAG_TRIM0, SMP_DRAG_TRIM1, SMP_DRAG_SLICE, SMP_DRAG_SCRUB, SMP_DRAG_PAN };
static uint8_t lv_smp_drag, lv_smp_drag_idx;
static int lv_smp_drag_x, lv_smp_view0, lv_smp_span0;
/* touch contacts for drag + two-finger pinch */
static uint8_t lv_touch_contacts;
static int lv_tp_x[2], lv_tp_y[2];
static int lv_pinch_last, lv_pinch_center_x;
static uint32_t lv_pinch_t;

static const char *const LV_KEY_NAME[6] = {"SOUND", "ENV", "LFO", "ARP", "FX", "SEQ"};
static const uint32_t LV_KEY_RGB[6] = {0xB388FF, 0xFFE600, 0x39FF14, 0xFF9100, 0x00E5FF, 0xFF2BD6};
static const uint32_t LV_TRK_RGB[NTRK] = {0x00E5FF, 0xFF9100, 0x39FF14, 0xFF2E93,
                                          0xB388FF, 0x00FFD1, 0xCCFF00, 0xFFD700};
#define LV_NSEC 8
static const uint8_t LV_NAV_PAGES[LV_NSEC] = {PG_SOUND, PG_ENV, PG_LFO, PG_ARP, PG_FX, PG_SEQ, PG_PATCH, PG_PERF};
static const char *const LV_NAV_NAMES[LV_NSEC] = {"SOUND", "ENV", "LFO", "ARP", "FX", "SEQ", "PATCH", "PERF"};
static const char *const LV_RAIL_NAMES[LV_NSEC] = {"SND", "ENV", "LFO", "ARP", "FX", "SEQ", "PCH", "LIV"};
static const uint32_t LV_NAV_RGB[LV_NSEC] = {0xB388FF, 0xFFE600, 0x39FF14, 0xFF9100, 0x00E5FF, 0xFF2BD6,
                                             0xD946FF, 0x00FFD1};
#define LV_PATCH_RGB 0xD946FF
#define LV_PERF_RGB  0x00FFD1
static const char *const LV_SOFT[6] = {"MIX", "PAT", "PREV", "NEXT", "SAVE", "GLOB"};
static const char *const LV_SOFT_SH[6] = {"MIX", "PAT", "ENG-", "ENG+", "LOAD", "GLOB"};
static const char *const LV_HELP[] = {
    "TITLE", "tap header title for sections/sub-pages (or K1-K6)",
    "K1-K6", "SOUND ENV LFO ARP FX SEQ; again: next sub-page; HOLD: TRACK/ENV SYNC/LFO SYNC/CHORD/LIVE FX/PAT",
    "RAIL", "left border: 8 sections + 8 tracks; tap track number selects, tap arrow opens VOL/PAN/ENGINE/MUTE/SOLO",
    "PATCH", "PCH on the left rail: K1-K4 are macros 1-4; tap a destination to edit 2 dests from one track-coloured list",
    "M.FILTER", "GLOBAL > MASTER K1/K2: master lowpass/highpass sweep + resonance on the final output (left LP, right HP, 0 bypass); X/Y pad defaults to X=FILTER Y=RESO, RETURN restores those defaults",
    "BYPASS", "TRACK modal: completely turns the track off (greyed) and frees voices/FX CPU",
    "LIVE FX", "LIV or hold FX: pad modal mirrors the 16 pads; pads 1-15 = FX incl. GRAIN, pad 16 bank, OFF resets; mutes on bank 2",
    "FX MOD", "motion LFO + pad velocity / MIDI aftertouch modulate filter, grain number/scatter and flanger/phaser rate",
    "F1-F6", "MIX (again: FX-levels page) PAT PREV NEXT SAVE GLOB; hold F1/F3/F4/F5/F6 for MIX FX/engine/load/SYSTEM",
    "1-4", "the four values in the cards above the display (near the hardware knobs)",
    "A / B", "track / sound; ARP: STRUM / PROB; SEQ: step / note",
    "DATA", "FOCUS cursor: turn to walk controls, push/ENTER to press or edit; use F2/PAT for patterns",
    "SHIFT", "fine; +F3/F4 engine; F5 loads state; +REC clears",
    "KEYS", "play the selected track (OCT -/+ moves them)",
    "PADS", "chords 1-8, 9-16 strummed; SEQ: steps; MIX: mute/solo; LIVE FX: 4x4 pad mirror; SAMPLER: slices",
    "X/Y PAD", "top X/Y button: default X=master filter, Y=master resonance; LEARN X/Y then turn any knob to reassign; RETURN restores defaults",
    "SAMPLER REC", "SAMPLE track SOUND>SAMPLER: BANK A-H + SLOT 1-8, REC captures IN 1 mic up to 45s, STOP saves, green PLAY auditions",
    "SCOPE / ENV", "SOUND EDIT live engine-coloured scope, recedes/fades at 1/16 note of BPM; ENV graph lines use engine colour",
    "ARP PAGES", "PATTERN: MODE/ROOT/SCALE/TRANS + mode-linked piano roll; ARP 2: SWING/PROB/WEIRD/QNT; LANES: RATE/OCT/GATE/HOLD; CHORD",
    "LFO TRACK", "LFO 2 K4 TRACK routes this track's LFO to another track's LFO destinations; several LFOs combine on one target",
    "REC STOP PLAY", "transport and live recording",
    "HOME", "this overview (hold 1 s: firmware library)",
};

static void lv_toast(const char *s)
{
    lv_str_cpy(lv_toast_buf, sizeof lv_toast_buf, s);
    lv_toast_ms = fm1_ms;
}
static void lv_toast2(const char *a, const char *b)
{
    char t[48];
    t[0] = 0;
    lv_str_cat(t, sizeof t, a);
    lv_str_cat(t, sizeof t, b);
    lv_toast(t);
}
static int lv_blink(void) { return (int)((fm1_ms / 300u) & 1u); }
static int lv_colx(int i) { return CARD_X(i) + CARD_W / 2; }

/* engine identity colours: track numbers and badges are coloured by the loaded engine */
static uint32_t lv_eng_col(uint32_t e)
{
    switch (e % NENGINES) {
    case 0: return 0x00E5FF;   /* ANALOG   Loom Android cyan */
    case 12: return 0x00FF00;  /* FM6      neon green */
    case 2: return 0x00FFD1;   /* PHASE    aqua */
    case 3: return 0xFFB300;   /* LOFI     amber */
    case 14: return 0x2979FF;  /* WAVETABLE electric blue */
    case 4: return 0xFFD700;   /* SAMPLE   gold */
    case 13: return 0xFF2BD6;  /* SLICE    magenta */
    case 6: return 0xFF4080;   /* SCRUB    hot pink */
    case 8: return 0xFF00FF;   /* GRAIN    fuchsia */
    case 5: return 0xFF6EC7;   /* VOICE    pink */
    case 7: return 0xFF9100;   /* WHEEL    neon orange */
    case 9: return 0x7C4DFF;   /* PHYS     violet */
    case 11: return 0x80FFFF;  /* NOISE    ice */
    case 10: return 0xFF3B30;  /* DRUM     neon red */
    default: return 0xD0D4E8;
    }
}
static const char *lv_eng_short(uint32_t e)
{
    static const char *const S[NENGINES] = {"ANA", "DIG", "PHS", "LOF", "SMP", "VOX", "SCR", "WHL",
                                            "GRN", "PHY", "DRM", "NOI", "FM6", "SLC", "WAV"};
    return S[e % NENGINES];
}
static uint8_t lv_eng_of(int t) { return trk[t % NTRK].eng_req % NENGINES; }
static int lv_is_sampler_track(void) { return (TSEL->eng_req % NENGINES) == ENGI_SAMPLE; }
static int lv_is_chop_mode(void)
{
    int m = TSEL->p[P_E1];
    return lv_is_sampler_track() && m >= 5 && m <= 7;
}

/* ---- page / sub-page metadata ---- */
static const char *lv_page_title(void)
{
    switch (lv_page) {
    case PG_SOUND: return "SOUND";
    case PG_ENV: return "ENV";
    case PG_LFO: return "LFO";
    case PG_ARP: return "ARP";
    case PG_FX: return "FX";
    case PG_SEQ: return "SEQ";
    case PG_PATCH: return "PATCH";
    case PG_PERF: return "LIVE FX";
    case PG_MIX: return "MIXER";
    case PG_GLOBAL: return "GLOBAL";
    case PG_PAT: return "PATTERNS";
    default: return "PERFORM";
    }
}
static uint32_t lv_page_col(void)
{
    if (lv_page >= PG_SOUND && lv_page <= PG_SEQ) return LV_KEY_RGB[lv_page - 1];
    if (lv_page == PG_PATCH) return LV_PATCH_RGB;
    if (lv_page == PG_PERF) return LV_PERF_RGB;
    if (lv_page == PG_MIX || lv_page == PG_GLOBAL) return UACC;
    if (lv_page == PG_PAT) return LV_KEY_RGB[5];
    return lv_eng_col(lv_eng_of((int)song.sel));
}
static int lv_sub_count(void)
{
    switch (lv_page) {
    case PG_SOUND: return lv_is_sampler_track() ? 5 : 4;
    case PG_ENV: return 4;
    case PG_LFO: return 3;
    case PG_ARP: return 4;
    case PG_FX: return 8;
    case PG_SEQ: return 2;
    case PG_PATCH: return 1;
    case PG_PERF: return 1;
    case PG_MIX: return 2;
    case PG_GLOBAL: return 3;
    default: return 1;
    }
}
static const char *lv_sub_title(int i)
{
    static const char *const ENV_T[4] = {"AMP ENV", "FLT ENV", "ENV MOD", "SYNC"};
    static const char *const LFO_T[3] = {"LFO", "DEST", "LFO 2"};
    static const char *const ARP_T[4] = {"PATTERN", "ARP 2", "LANES", "CHORD"};
    static const char *const FX_T[8] = {"FX", "SLICER", "INSERT", "INS 2", "TAPE", "REVERB", "CHORUS", "SIDE"};
    static const char *const SEQ_T[2] = {"GRID", "TRACK"};
    static const char *const MIX_T[2] = {"LEVELS", "FX LEVELS"};
    static const char *const GLO_T[3] = {"TEMPO", "SYS", "MASTER"};
    if (lv_page == PG_SOUND) {
        if (i == 2) return "VOICE";
        if (i == 3) return "OUTPUT";
        if (i == 4) return "SAMPLER";
        const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
        if (e->page_title[i] && e->page_title[i][0]) return e->page_title[i];
        return i ? "EDIT 2" : "EDIT 1";
    }
    switch (lv_page) {
    case PG_ENV: return ENV_T[i % 4];
    case PG_LFO: return LFO_T[i % 3];
    case PG_ARP: return ARP_T[i % 4];
    case PG_FX: return FX_T[i % 8];
    case PG_SEQ: return SEQ_T[i % 2];
    case PG_MIX: return MIX_T[i & 1];
    case PG_PATCH: return "MACROS";
    case PG_GLOBAL: return GLO_T[i % 3];
    default: return "";
    }
}

/* ---- shared geometry ---- */
static int lv_header_page_w(void) { return vg_text_width(lv_page_title(), VG_MED) + 18; }
static int lv_header_page_hit(int x, int y)
{
    return y >= 0 && y < 18 && x >= 68 && x < 68 + lv_header_page_w();
}
static int lv_pat_open_at(int x, int y) { return y >= 0 && y < 18 && x >= 300 && x < 358; }
static int lv_xy_btn_hit(int x, int y)
{
    return x >= XY_BTN_X && x < XY_BTN_X + XY_BTN_W && y >= XY_BTN_Y && y < XY_BTN_Y + XY_BTN_H;
}
static void lv_pat_row_rect(int i, int *x, int *y, int *w, int *h)
{
    int col = i < 7 ? 0 : 1, row = i < 7 ? i : i - 7;
    *x = 70 + col * 206; *y = PAT_Y0 + row * PAT_RH; *w = 198; *h = 20;
}

/* left rail: 8 section buttons (2 x 4) over 8 track buttons with dropdown arrows */
static void lv_rail_sec_rect(int i, int *x, int *y, int *w, int *h)
{
    int c = i & 1, r = i >> 1;
    *x = 2 + c * 29; *y = 4 + r * 23; *w = 27; *h = 21;
}
static void lv_rail_track_rect(int t, int *x, int *y, int *w, int *h)
{
    *x = 2; *y = 99 + t * 23; *w = 56; *h = 21;
}
static int lv_rail_sec_at(int x, int y)
{
    for (int i = 0; i < LV_NSEC; i++) {
        int rx, ry, rw, rh; lv_rail_sec_rect(i, &rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) return i;
    }
    return -1;
}
static int lv_rail_track_at(int x, int y, int *arrow)
{
    for (int t = 0; t < NTRK; t++) {
        int rx, ry, rw, rh; lv_rail_track_rect(t, &rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw + 2 && y >= ry && y < ry + rh) {
            if (arrow) *arrow = x >= rx + 40;
            return t;
        }
    }
    return -1;
}

/* PATCH (macro) page geometry: 4 macros on K1-K4, 2 destinations each */
static macro_t *lv_patch_macro(int m) { return &loom_macros[(uint32_t)(m % LV_PATCH_MACROS)]; }
static uint32_t lv_macro_cat_index(uint8_t trk, uint8_t dest)
{
    if (!dest) return 0u;
    if (dest == MACRO_DEST_MFILTER) return LV_MACRO_CAT_N - 1u;
    if (dest > LV_MACRO_CAT_PER_TRK) dest = (uint8_t)LV_MACRO_CAT_PER_TRK;
    return 1u + (uint32_t)(trk % NTRK) * LV_MACRO_CAT_PER_TRK + (uint32_t)(dest - 1u);
}
static void lv_macro_cat_unpack(uint32_t idx, uint8_t *trk, uint8_t *dest)
{
    if (idx >= LV_MACRO_CAT_N - 1u) { *trk = 0; *dest = (uint8_t)MACRO_DEST_MFILTER; return; }
    if (!idx) { *trk = 0; *dest = 0; return; }
    idx--;
    *trk = (uint8_t)((idx / LV_MACRO_CAT_PER_TRK) % (uint32_t)NTRK);
    *dest = (uint8_t)((idx % LV_MACRO_CAT_PER_TRK) + 1u);
}
static uint32_t lv_macro_dest_sel(const macro_dest_t *dst)
{
    return (dst && dst->dest) ? lv_macro_cat_index(dst->trk, dst->dest) : 0u;
}
static uint32_t lv_macro_list_first(uint32_t sel)
{
    const uint32_t vis = 8u;
    if (sel <= 3u) return 0u;
    uint32_t first = sel - 3u;
    if (first + vis > LV_MACRO_CAT_N) first = LV_MACRO_CAT_N - vis;
    return first;
}
static void lv_macro_card_rect(int m, int *x, int *y, int *w, int *h)
{
    int col = m & 1, row = (m >> 1) & 1;
    *x = VX0 + 10 + col * 198; *y = VY0 + 24 + row * 80; *w = 192; *h = 74;
}
static void lv_macro_row_rect(int m, int slot, int *x, int *y, int *w, int *h)
{
    int cx, cy, cw, ch; lv_macro_card_rect(m, &cx, &cy, &cw, &ch);
    *x = cx + 4; *y = cy + 24 + (slot & 1) * 25; *w = cw - 8; *h = 22;
}
static void lv_macro_back_rect(int *x, int *y, int *w, int *h)
{
    *x = VX0 + VW0 - 58; *y = VY0 + 3; *w = 48; *h = 18;
}
static void lv_macro_slot_rect(int slot, int *x, int *y, int *w, int *h)
{
    *x = VX0 + 10; *y = VY0 + 26 + (slot & 1) * 24; *w = VW0 - 20; *h = 21;
}
static void lv_macro_list_rect(int *x, int *y, int *w, int *h)
{
    *x = VX0 + 10; *y = VY0 + 86; *w = VW0 - 20; *h = 104;
}
static void lv_macro_list_row_rect(int vis, int *x, int *y, int *w, int *h)
{
    int lx, ly, lw, lh; lv_macro_list_rect(&lx, &ly, &lw, &lh);
    *x = lx; *y = ly + (vis & 7) * 13; *w = lw; *h = 13;
}
static void lv_patch_enter_edit(int m, int slot)
{
    lv_macro_edit = (uint8_t)(((m % LV_PATCH_MACROS) + LV_PATCH_MACROS) % LV_PATCH_MACROS);
    lv_macro_line = (uint8_t)(slot & 1);
    lv_patch_edit = 1;
    lv_patch_macro(lv_macro_edit)->src = MS_KNOB;
    lv_nav_open = 0; lv_nav_auto = 0;
}
static void lv_patch_back(void) { lv_patch_edit = 0; }
static void lv_macro_set_catalog(uint32_t idx)
{
    if (idx >= LV_MACRO_CAT_N) idx = LV_MACRO_CAT_N - 1u;
    macro_t *mc = lv_patch_macro(lv_macro_edit);
    macro_dest_t *dst = &mc->dest[lv_macro_line & 1];
    uint8_t trk = 0, dest = 0;
    lv_macro_cat_unpack(idx, &trk, &dest);
    if (dest) { dst->trk = trk; dst->dest = dest; }
    else dst->dest = 0;
    mc->src = MS_KNOB;
}

/* track dropdown modal geometry */
#define TM_X 80
#define TM_Y 56
#define TM_W 320
#define TM_H 212
static void lv_tm_vol_rect(int *x, int *y, int *w, int *h) { *x = TM_X + 54; *y = TM_Y + 34; *w = TM_W - 112; *h = 18; }
static void lv_tm_pan_rect(int *x, int *y, int *w, int *h) { *x = TM_X + 54; *y = TM_Y + 62; *w = TM_W - 112; *h = 18; }
static void lv_tm_prev_rect(int *x, int *y, int *w, int *h) { *x = TM_X + 14; *y = TM_Y + 92; *w = 34; *h = 28; }
static void lv_tm_next_rect(int *x, int *y, int *w, int *h) { *x = TM_X + TM_W - 48; *y = TM_Y + 92; *w = 34; *h = 28; }
static void lv_tm_bypass_rect(int *x, int *y, int *w, int *h) { *x = TM_X + 14; *y = TM_Y + 134; *w = 74; *h = 28; }
static void lv_tm_mute_rect(int *x, int *y, int *w, int *h) { *x = TM_X + 93; *y = TM_Y + 134; *w = 58; *h = 28; }
static void lv_tm_solo_rect(int *x, int *y, int *w, int *h) { *x = TM_X + 156; *y = TM_Y + 134; *w = 58; *h = 28; }
static void lv_tm_close_rect(int *x, int *y, int *w, int *h) { *x = TM_X + 219; *y = TM_Y + 134; *w = 87; *h = 28; }

/* LIVE FX modal: 4 x 4 pad mirror of the 16 hardware pads */
#define PM_X 92
#define PM_Y 44
#define PM_W 296
#define PM_H 236
static void lv_perf_pad_rect(int p, int *x, int *y, int *w, int *h)
{
    int col = p & 3, row = (p >> 2) & 3;
    *x = PM_X + 14 + col * 68; *y = PM_Y + 42 + row * 42; *w = 64; *h = 38;
}
static void lv_perf_close_rect(int *x, int *y, int *w, int *h)
{
    *x = PM_X + PM_W - 31; *y = PM_Y + 6; *w = 23; *h = 20;
}
static void lv_perf_off_rect(int *x, int *y, int *w, int *h)
{
    *x = PM_X + PM_W - 74; *y = PM_Y + 6; *w = 38; *h = 20;
}
static int lv_perf_pad_hit(int x, int y)
{
    for (int p = 0; p < 16; p++) {
        int rx, ry, rw, rh; lv_perf_pad_rect(p, &rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) return p;
    }
    return -1;
}

/* transient navigation modal: the old persistent section + sub-page strips live here for 500 ms */
#define NAV_X 24
#define NAV_Y 40
#define NAV_W 432
#define NAV_H 70
#define NAV_CX 32
#define NAV_CW 416
static void lv_nav_sec_rect(int i, int *x, int *y, int *w, int *h)
{
    int gap = 3, cw = (NAV_CW - gap * (LV_NSEC - 1)) / LV_NSEC;
    *x = NAV_CX + i * (cw + gap); *y = 48; *w = cw; *h = 22;
}
static void lv_nav_sub_rect(int i, int *x, int *y, int *w, int *h)
{
    int n = lv_sub_count(); if (n < 1) n = 1; if (n > 8) n = 8;
    int gap = 3, cw = (NAV_CW - gap * (n - 1)) / n;
    if (cw < 20) cw = 20;
    *x = NAV_CX + i * (cw + gap); *y = 78; *w = cw; *h = 22;
}
static const char *lv_sub_label(int i)
{
    const char *t = lv_sub_title(i);
    if (t && t[0]) return t;
    return i == 0 ? lv_page_title() : "";
}
static int lv_nav_hit(int x, int y, int *row, int *idx)
{
    if (!lv_nav_open) return 0;
    for (int i = 0; i < LV_NSEC; i++) {
        int rx, ry, rw, rh; lv_nav_sec_rect(i, &rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { *row = 1; *idx = i; return 1; }
    }
    int n = lv_sub_count(); if (n > 8) n = 8;
    for (int i = 0; i < n; i++) {
        int rx, ry, rw, rh; lv_nav_sub_rect(i, &rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { *row = 2; *idx = i; return 1; }
    }
    return 0;
}
static void lv_nav_expire(void)
{
    if (lv_nav_open && lv_nav_auto && fm1_ms - lv_nav_t > 500u) { lv_nav_open = 0; lv_nav_auto = 0; }
}
static void lv_nav_flash(void) { lv_nav_open = 1; lv_nav_auto = 1; lv_nav_t = fm1_ms; }
static void lv_nav_manual(int on) { lv_nav_open = on ? 1 : 0; lv_nav_auto = 0; lv_nav_t = fm1_ms; }

/* ---- page actions ---- */
static void lv_open_perf_modal(void)
{
    if (lv_page != PG_PERF) {
        lv_perf_prev_page = lv_page; lv_perf_prev_sub = lv_sub;
    }
    lv_perf_modal = 1; lv_perf_bank = 0;
    lv_xy_modal = 0; lv_xy_drag = 0;
    lv_page = PG_PERF; lv_sub = 0;
    lv_nav_open = 0; lv_nav_auto = 0; lv_track_modal = 0;
}
static void lv_close_perf_modal(void)
{
    if (!lv_perf_modal) return;
    lv_perf_modal = 0;
    lv_page = lv_perf_prev_page; lv_sub = lv_perf_prev_sub;
    if (lv_page == PG_PERF) { lv_page = PG_START; lv_sub = 0; }
}
static void lv_track_modal_open(int t)
{
    if (t < 0) t = 0;
    if (t >= NTRK) t = NTRK - 1;
    song.sel = (uint8_t)t;
    lv_track_modal = 1;
    lv_xy_modal = 0; lv_xy_drag = 0;
    lv_nav_open = 0; lv_nav_auto = 0;
}
static void lv_track_modal_close(void) { lv_track_modal = 0; }
static void lv_set_page(uint8_t p, uint8_t sub)
{
    if (p == PG_PERF) { lv_open_perf_modal(); return; }
    if (p == PG_PATCH) lv_patch_edit = 0;
    lv_page = p; lv_sub = sub;
    lv_nav_open = 0; lv_nav_auto = 0;
    lv_track_modal = 0;
    lv_perf_modal = 0;
    lv_xy_modal = 0; lv_xy_drag = 0;
    if (p == PG_PAT) lv_pat_list_sel = lv_pat_sel;
}
static void lv_tab_press(int tab)
{
    if (tab < 0 || tab >= 6) return;
    lv_xy_modal = 0; lv_xy_drag = 0;
    uint8_t target = (uint8_t)(PG_SOUND + tab);
    if (lv_page == target && !lv_perf_modal) lv_sub = (uint8_t)((lv_sub + 1u) % (uint32_t)lv_sub_count());
    else lv_set_page(target, 0);
    lv_nav_flash();
}
static void lv_nav_choose_section(int i)
{
    if (i < 0 || i >= LV_NSEC) return;
    uint8_t target = LV_NAV_PAGES[i];
    if (target == PG_PERF) { lv_open_perf_modal(); return; }
    if (lv_page != target) lv_set_page(target, 0);
    lv_nav_manual(1);
}
static void lv_nav_choose_sub(int i)
{
    int n = lv_sub_count();
    if (i < 0) i = 0;
    if (i >= n) i = n - 1;
    lv_sub = (uint8_t)i;
    if (lv_page == PG_PATCH) lv_patch_edit = 0;
    lv_nav_manual(0);
}
static void lv_open_pat(void)
{
    if (lv_page == PG_PAT) return;
    lv_prev_page = lv_page; lv_prev_sub = lv_sub;
    lv_set_page(PG_PAT, 0);
}
static void lv_close_pat(void)
{
    if (lv_page != PG_PAT) return;
    lv_page = lv_prev_page; lv_sub = lv_prev_sub;
}
static void lv_pat_load_row(int i, int close_after)
{
    if (i < 0) i = 0;
    if (i >= (int)NPATTERNS) i = (int)NPATTERNS - 1;
    lv_pat_list_sel = (uint8_t)i;
    lv_pat_sel = (uint8_t)i;
    if (lv_pattern_load(TSEL, (uint32_t)i)) {
        char b[48]; b[0] = 0;
        lv_str_cat(b, sizeof b, "LOADED ");
        lv_str_cat(b, sizeof b, PATTERNS[i].name);
        lv_str_cat(b, sizeof b, " → TRACK ");
        char t[4]; vg_itoa((int)song.sel + 1, t); lv_str_cat(b, sizeof b, t);
        lv_toast(b);
    }
    if (close_after) lv_close_pat();
}
static void lv_select_track(int t)
{
    if (t < 0) t = 0;
    if (t >= NTRK) t = NTRK - 1;
    song.sel = (uint8_t)t;
}
static void lv_track_bypass_toggle(int t)
{
    if (t < 0 || t >= NTRK) return;
    trk[t].bypass = trk[t].bypass ? 0u : 1u;
    if (trk[t].bypass) lv_q_panic(1u << (uint32_t)t);
    lv_toast(trk[t].bypass ? "TRACK BYPASSED" : "TRACK ACTIVE");
}
static void lv_macro_select_row(int i) { lv_macro_line = (uint8_t)(i & 1); }
static void lv_cycle_track_engine(int t, int dir)
{
    lv_select_track(t);
    lv_cycle_engine(&trk[t], dir);
    lv_toast2("ENGINE ", ENGINES[trk[t].eng_req % NENGINES]->name);
}

/* long-press secondary actions: K1-K6 / rail sections / soft keys */
static void lv_long_action(int id)
{
    if (id >= VB_K1 && id < VB_K1 + 6) {
        int sec = id - VB_K1;
        switch (sec) {
        case 0: lv_track_modal_open(song.sel); lv_toast("TRACK SETTINGS"); break;
        case 1: TSEL->p[P_ESYNC] = (int16_t)!TSEL->p[P_ESYNC]; lv_toast(TSEL->p[P_ESYNC] ? "ENV SYNC ON" : "ENV SYNC OFF"); break;
        case 2: TSEL->p[P_LSYNC] = TSEL->p[P_LSYNC] ? 0 : 5; lv_toast(TSEL->p[P_LSYNC] ? "LFO SYNC 1/4" : "LFO SYNC OFF"); break;
        case 3: lv_set_page(PG_ARP, 3); lv_toast("ARP CHORD PROGRESSION"); break;
        case 4: lv_open_perf_modal(); lv_toast("LIVE FX PADS"); break;
        case 5: lv_open_pat(); lv_toast("PATTERNS"); break;
        default: break;
        }
        return;
    }
    if (id >= VB_F1 && id < VB_F1 + 6) {
        switch (id) {
        case VB_F1: lv_set_page(PG_MIX, 1); lv_toast("MIX FX LEVELS"); break;
        case VB_F2: lv_open_pat(); break;
        case VB_F3: lv_cycle_track_engine(song.sel, -1); break;
        case VB_F4: lv_cycle_track_engine(song.sel, 1); break;
        case VB_F5: if (lv_store_load(0)) lv_toast("STATE LOADED"); else lv_toast("NO SAVED STATE"); break;
        case VB_F6: lv_set_page(PG_GLOBAL, 1); lv_toast("GLOBAL SYSTEM"); break;
        default: break;
        }
        return;
    }
    if (id >= 100 && id < 100 + LV_NSEC) {
        int sec = id - 100;
        if (sec < 6) { lv_long_action(VB_K1 + sec); return; }
        if (sec == 6) { lv_set_page(PG_PATCH, 0); lv_toast("PATCH MACROS"); }
        if (sec == 7) lv_open_perf_modal();
    }
}
static void lv_lp_track(int id)
{
    lv_lp_id = (uint8_t)id; lv_lp_fired = 0; lv_lp_t = fm1_ms;
}
static void lv_lp_release(int id)
{
    if (lv_lp_id == (uint8_t)id) { lv_lp_id = 0; lv_lp_fired = 0; }
}
static void lv_lp_poll(void)
{
    if (!lv_lp_id || lv_lp_fired) return;
    if (fm1_ms - lv_lp_t >= 600u) {
        lv_lp_fired = 1;
        lv_long_action(lv_lp_id);
    }
}

/* ---- knob descriptors ---- */
enum {
    KK_TRACK = 1, KK_GLOBAL, KK_SC, KK_MASTER, KK_CLICK, KK_COUNTIN,
    KK_STEP_NOTE, KK_STEP_VEL, KK_STEP_CHANCE, KK_STEP_RATCH, KK_STEP_NUDGE,
    KK_MACRO_VAL, KK_MACRO_DEST, KK_MACRO_AMT, KK_PERF_K,
    KK_SMP_SLICES, KK_SMP_SCRUB, KK_MFILTER, KK_MRESO, KK_LFO_TRK
};
static uint32_t lv_smp_part(void)
{
    uint32_t pi = (uint32_t)(TSEL - trk);
    return pi < NPART ? pi : 0u;
}
static void lv_smp_set_slices(int n)
{
    uint32_t pi = lv_smp_part();
    smp_ui_t *u = &smp_ui[pi];
    n = lv_clamp(n, 1, (int)SMP_UI_SLICES);
    u->nsl = (uint8_t)n;
    for (uint32_t i = 0; i <= SMP_UI_SLICES; i++)
        u->cut[i] = (uint16_t)(i == 0 ? 0 : (int)i >= n ? 65535 : (uint32_t)i * 65535u / (uint32_t)n);
    smp_ui_sanitize(u);
}
typedef struct {
    uint8_t kind;
    uint16_t id;
    const param_desc_t *desc;
    const char *label;
    char value[20];
    char unit[8];
    int min, max, val;
    int bipolar;
    float norm;
} lv_knob_t;

static void lv_knob_param(lv_knob_t *k, uint8_t kind, uint16_t id)
{
    memset(k, 0, sizeof *k);
    k->kind = kind; k->id = id;
    const param_desc_t *d = kind == KK_SC ? &SC_DESC[id & 3u]
                          : kind == KK_TRACK ? track_desc(TSEL, id) : &GP[id];
    if (!d) return;
    k->desc = d;
    k->label = d->label ? d->label : "";
    int v = kind == KK_SC ? song.sc[id & 3u]
          : kind == KK_TRACK ? TSEL->p[id] : song.g[id];
    k->min = d->min; k->max = d->max; k->val = v;
    const char *u = "";
    param_format(d, v, k->value, &u);
    lv_str_cpy(k->unit, sizeof k->unit, u ? u : "");
    k->bipolar = (d->fmt == F_BIPCT || (d->min < 0 && d->max > 0));
    k->norm = d->max > d->min ? (float)(v - d->min) / (float)(d->max - d->min) : 0.0f;
}
static void lv_knob_note_name(int n, char *b)
{
    static const char *const NN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    n = lv_clamp(n, 0, 127);
    b[0] = 0;
    lv_str_cat(b, 8, NN[n % 12]);
    char t[4]; vg_itoa(n / 12 - 1, t);
    lv_str_cat(b, 8, t);
}
static void lv_knob_step(lv_knob_t *k, int kind)
{
    memset(k, 0, sizeof *k);
    k->kind = (uint8_t)kind;
    step_t *s = &TSEL->step[lv_cursor % NSTEP];
    int drum = drum_track(TSEL);
    if (!drum) {
        int note = (s->n && (s->time == ST_NOTE || s->time == ST_TIE)) ? s->note[0] : 60;
        switch (kind) {
        case KK_STEP_NOTE:
            k->label = "NOTE"; lv_knob_note_name(note, k->value);
            k->min = 0; k->max = 127; k->val = note; k->norm = note / 127.0f; break;
        case KK_STEP_VEL: {
            int v = s->time == ST_NOTE && s->vel ? s->vel : 96;
            k->label = "VEL"; vg_itoa(v, k->value); k->min = 1; k->max = 127; k->val = v; k->norm = v / 127.0f; break; }
        case KK_STEP_CHANCE: {
            int v = (int)step_chance(s);
            k->label = "CHANCE"; vg_itoa(v, k->value); lv_str_cpy(k->unit, sizeof k->unit, "%");
            k->min = 0; k->max = 100; k->val = v; k->norm = v / 100.0f; break; }
        case KK_STEP_RATCH: {
            int v = (int)step_ratchet(s);
            k->label = "RATCH"; k->value[0] = 'x'; vg_itoa(v, k->value + 1);
            k->min = 1; k->max = 4; k->val = v; k->norm = (v - 1) / 3.0f; break; }
        default: break;
        }
    } else {
        switch (kind) {
        case KK_STEP_VEL: {
            int v = s->time == ST_NOTE && s->vel ? s->vel : 96;
            k->label = "VEL"; vg_itoa(v, k->value); k->min = 1; k->max = 127; k->val = v; k->norm = v / 127.0f; break; }
        case KK_STEP_CHANCE: {
            int v = (int)step_chance(s);
            k->label = "CHANCE"; vg_itoa(v, k->value); lv_str_cpy(k->unit, sizeof k->unit, "%");
            k->min = 0; k->max = 100; k->val = v; k->norm = v / 100.0f; break; }
        case KK_STEP_RATCH: {
            int v = (int)step_ratchet(s);
            k->label = "RATCH"; k->value[0] = 'x'; vg_itoa(v, k->value + 1);
            k->min = 1; k->max = 4; k->val = v; k->norm = (v - 1) / 3.0f; break; }
        case KK_STEP_NUDGE: {
            int v = step_nudge(s);
            k->label = "NUDGE";
            if (v > 0) { k->value[0] = '+'; vg_itoa(v, k->value + 1); } else vg_itoa(v, k->value);
            k->min = -8; k->max = 7; k->val = v; k->norm = (v + 8) / 15.0f; break; }
        default: break;
        }
    }
    if (k->norm < 0) k->norm = 0;
    if (k->norm > 1) k->norm = 1;
}
static void lv_knob_custom(lv_knob_t *k, int kind, int arg)
{
    memset(k, 0, sizeof *k);
    k->kind = (uint8_t)kind;
    k->id = (uint16_t)arg;
    if (kind == KK_MASTER) {
        k->label = "MASTER";
        int v = (int)((song.master_q12 * 100u + 2048u) / 4096u);
        vg_itoa(v, k->value); lv_str_cpy(k->unit, sizeof k->unit, "%");
        k->min = 0; k->max = 100; k->val = v; k->norm = v / 100.0f;
    } else if (kind == KK_CLICK) {
        static const char *const NM[3] = {"OFF", "REC", "ON"};
        k->label = "CLICK";
        int v = lv_clamp(click_mode, 0, 2);
        lv_str_cpy(k->value, sizeof k->value, NM[v]);
        k->min = 0; k->max = 2; k->val = v; k->norm = v / 2.0f;
    } else if (kind == KK_COUNTIN) {
        static const char *const NM[3] = {"OFF", "1 BAR", "2 BAR"};
        k->label = "COUNT-IN";
        int v = lv_clamp(cin_bars, 0, 2);
        lv_str_cpy(k->value, sizeof k->value, NM[v]);
        k->min = 0; k->max = 2; k->val = v; k->norm = v / 2.0f;
    } else if (kind == KK_MFILTER) {
        k->label = "M.FILTER";
        int v = lv_clamp((int)lv_mfilter, -100, 100);
        if (v == 0) lv_str_cpy(k->value, sizeof k->value, "THRU");
        else {
            if (v > 0) { k->value[0] = '+'; vg_itoa(v, k->value + 1); }
            else { k->value[0] = '-'; vg_itoa(-v, k->value + 1); }
            lv_str_cat(k->value, sizeof k->value, "%");
        }
        k->min = -100; k->max = 100; k->val = v;
        k->norm = (v + 100) / 200.0f; k->bipolar = 1;
    } else if (kind == KK_MRESO) {
        k->label = "M.RESO";
        int v = lv_clamp((int)lv_mres, 0, 127);
        vg_itoa(v, k->value);
        k->min = 0; k->max = 127; k->val = v;
        k->norm = v / 127.0f;
    } else if (kind == KK_LFO_TRK) {
        int self = (int)(TSEL - trk);
        int v = lv_clamp((int)lfo_trk[self], 0, NTRK - 1);
        k->label = "TRACK";
        k->value[0] = 'T';
        k->value[1] = (char)('1' + v);
        k->value[2] = 0;
        k->min = 0; k->max = NTRK - 1; k->val = v;
        k->norm = (float)v / (float)(NTRK - 1);
    } else if (kind == KK_MACRO_VAL) {
        int m = lv_clamp(arg, 0, LV_PATCH_MACROS - 1);
        static const char *const ML[LV_PATCH_MACROS] = {"MACRO 1", "MACRO 2", "MACRO 3", "MACRO 4"};
        macro_t *mc = &loom_macros[m];
        k->label = ML[m];
        int v = lv_clamp(mc->val, 0, 127);
        vg_itoa(v, k->value);
        k->min = 0; k->max = 127; k->val = v; k->norm = v / 127.0f;
    } else if (kind == KK_MACRO_DEST) {
        int slot = arg & 1;
        macro_t *mc = lv_patch_macro(lv_macro_edit);
        macro_dest_t *dst = &mc->dest[slot];
        static char dl[2][24];
        dl[slot][0] = 0;
        lv_str_cat(dl[slot], sizeof dl[slot], slot ? "D2 " : "D1 ");
        if (dst->dest) {
            if (dst->dest == MACRO_DEST_MFILTER) {
                lv_str_cat(dl[slot], sizeof dl[slot], "MASTER");
                lv_str_cpy(k->value, sizeof k->value, "FILTER");
            } else {
                lv_str_cat(dl[slot], sizeof dl[slot], macro_trk_name(dst->trk));
                lv_str_cat(dl[slot], sizeof dl[slot], " ");
                lv_str_cat(dl[slot], sizeof dl[slot], lv_eng_short(lv_eng_of(dst->trk)));
                lv_str_cpy(k->value, sizeof k->value, macro_dest_name(dst->trk, dst->dest));
            }
        } else {
            lv_str_cat(dl[slot], sizeof dl[slot], "OFF");
            lv_str_cpy(k->value, sizeof k->value, "OFF");
        }
        k->label = dl[slot];
        uint32_t sel = lv_macro_dest_sel(dst);
        k->min = 0; k->max = (int)LV_MACRO_CAT_N - 1; k->val = (int)sel;
        k->norm = (float)sel / (float)(LV_MACRO_CAT_N - 1u);
    } else if (kind == KK_MACRO_AMT) {
        int slot = arg & 1;
        macro_t *mc = lv_patch_macro(lv_macro_edit);
        macro_dest_t *dst = &mc->dest[slot];
        k->label = slot ? "AMT 2" : "AMT 1";
        int pct = (int)dst->amt * 100 / 63;
        if (dst->amt > 0) { k->value[0] = '+'; vg_itoa(pct, k->value + 1); }
        else vg_itoa(pct, k->value);
        lv_str_cat(k->value, sizeof k->value, "%");
        k->min = -64; k->max = 63; k->val = dst->amt;
        k->norm = (dst->amt + 64) / 127.0f; k->bipolar = 1;
    } else if (kind == KK_PERF_K) {
        static const char *const NM[4] = {"FILTER", "CRUSH", "THROW", "DEPTH"};
        int idx = lv_clamp(arg, 0, 3);
        int v = lv_perf_k_get(idx);
        k->label = NM[idx];
        if (idx == 3 && ((perf_latched | perf_held | perf_act) & PF_BIT(PF_GRN))) k->label = "GRAIN";
        if (idx == 0) {
            if (v > 0) { k->value[0] = '+'; vg_itoa(v, k->value + 1); }
            else vg_itoa(v, k->value);
            k->min = -100; k->max = 100; k->norm = (v + 100) / 200.0f; k->bipolar = 1;
        } else {
            vg_itoa(v, k->value);
            lv_str_cpy(k->unit, sizeof k->unit, "%");
            k->min = 0; k->max = 100; k->norm = v / 100.0f;
        }
        k->val = v;
    } else if (kind == KK_SMP_SLICES) {
        smp_ui_t *u = &smp_ui[lv_smp_part()];
        k->label = "SLICES";
        int v = lv_clamp((int)u->nsl, 1, (int)SMP_UI_SLICES);
        vg_itoa(v, k->value);
        k->min = 1; k->max = (int)SMP_UI_SLICES; k->val = v; k->norm = (float)(v - 1) / (float)(SMP_UI_SLICES - 1u);
    } else if (kind == KK_SMP_SCRUB) {
        smp_ui_t *u = &smp_ui[lv_smp_part()];
        k->label = "SCRUB";
        int v = lv_clamp((int)u->scrub, 0, 100);
        vg_itoa(v, k->value);
        lv_str_cpy(k->unit, sizeof k->unit, "%");
        k->min = 0; k->max = 100; k->val = v; k->norm = v / 100.0f;
    }
}
static void lv_get_knobs(lv_knob_t k[4])
{
    for (int i = 0; i < 4; i++) memset(&k[i], 0, sizeof k[i]);
    switch (lv_page) {
    case PG_START: {
        const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
        for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, e->knob[i]);
        break; }
    case PG_SOUND:
        if (lv_sub < 2) {
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, (uint16_t)(P_E0 + (lv_sub ? 4 : 0) + i));
        } else if (lv_sub == 2) {
            static const uint16_t IDs[4] = {P_VOICE, P_GLIDE, P_GLMODE, P_PRIO};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 3) {
            static const uint16_t IDs[4] = {P_ALLOC, P_DETUNE, P_SPRD, P_FTYPE};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else {
            /* unified SAMPLER waveform page: MODE / SLICES / SCRUB / SPEED */
            lv_knob_param(&k[0], KK_TRACK, P_E1);
            lv_knob_custom(&k[1], KK_SMP_SLICES, 0);
            lv_knob_custom(&k[2], KK_SMP_SCRUB, 0);
            lv_knob_param(&k[3], KK_TRACK, P_E3);
        }
        break;
    case PG_ENV:
        if (lv_sub == 0) {
            static const uint16_t IDs[4] = {P_ATK, P_DEC, P_SUS, P_REL};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 1) {
            static const uint16_t IDs[4] = {P_FATK, P_FDEC, P_FSUS, P_FREL};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 2) {
            static const uint16_t IDs[4] = {P_FAMT, P_ED_FLT, P_ED_PIT, P_ED_SHP};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else {
            lv_knob_param(&k[0], KK_TRACK, P_ESYNC);
        }
        break;
    case PG_LFO:
        if (lv_sub == 0) {
            static const uint16_t IDs[4] = {P_LRATE, P_LWAVE, P_LPHASE, P_LFADE};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 1) {
            static const uint16_t IDs[4] = {P_LD_PIT, P_LD_FLT, P_LD_SHP, P_LD_AMP};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else {
            static const uint16_t IDs[3] = {P_LSYNC, P_LTRIG, P_LPOL};
            for (int i = 0; i < 3; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
            lv_knob_custom(&k[3], KK_LFO_TRK, 0);
        }
        break;
    case PG_ARP:
        if (lv_sub == 0) {
            static const uint16_t IDs[4] = {P_AMODE, P_ROOT, P_SCALE, P_TRANS};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 1) {
            static const uint16_t IDs[4] = {P_ASWING, P_APROB, P_AWEIRD, P_QUANT};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 2) {
            static const uint16_t IDs[4] = {P_ARATE, P_AOCT, P_AGATE, P_AHOLD};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else {
            static const uint16_t IDs[4] = {P_CHRD, P_VOIC, P_CMOOD, P_CCMPX};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        }
        break;
    case PG_FX:
        if (lv_sub == 0) {                 /* FX: per-track send levels (FM-1 FX page) */
            static const uint16_t IDs[4] = {P_DUCK, P_CHOR, P_DLY, P_REV};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 1) {          /* SLICER */
            static const uint16_t IDs[4] = {P_SLCR, P_SLPAT, P_SLRATE, P_SLDEPTH};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 2) {          /* INSERT */
            static const uint16_t IDs[4] = {P_ITYPE, P_IA, P_IB, P_IC};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 3) {          /* INSERT 2: DRY/WET MIX */
            lv_knob_param(&k[0], KK_TRACK, P_IMIX);
        } else if (lv_sub == 4) {          /* TAPE DELAY (global) */
            static const uint16_t GS[4] = {G_DTIME, G_DFDBK, G_DCOLOR, G_DMIX};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_GLOBAL, GS[i]);
        } else if (lv_sub == 5) {          /* REVERB (global) */
            static const uint16_t GS[4] = {G_RTYPE, G_RSIZE, G_RDAMP, G_RTONE};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_GLOBAL, GS[i]);
        } else if (lv_sub == 6) {          /* CHORUS (global) */
            static const uint16_t GS[4] = {G_CRATE, G_CDEPTH, G_CTONE, G_CVOICE};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_GLOBAL, GS[i]);
        } else {                           /* SIDECHAIN (global sc[]) */
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_SC, (uint16_t)i);
        }
        break;
    case PG_SEQ:
        if (lv_sub == 0) {
            if (!drum_track(TSEL)) {
                lv_knob_step(&k[0], KK_STEP_NOTE);
                lv_knob_step(&k[1], KK_STEP_VEL);
                lv_knob_step(&k[2], KK_STEP_CHANCE);
                lv_knob_step(&k[3], KK_STEP_RATCH);
            } else {
                lv_knob_step(&k[0], KK_STEP_VEL);
                lv_knob_step(&k[1], KK_STEP_CHANCE);
                lv_knob_step(&k[2], KK_STEP_RATCH);
                lv_knob_step(&k[3], KK_STEP_NUDGE);
            }
        } else {
            static const uint16_t IDs[4] = {P_SLEN, P_SDIV, P_SSWING, P_SGATE};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        }
        break;
    case PG_PATCH:
        if (lv_patch_edit) {
            lv_knob_custom(&k[0], KK_MACRO_DEST, 0);
            lv_knob_custom(&k[1], KK_MACRO_AMT, 0);
            lv_knob_custom(&k[2], KK_MACRO_DEST, 1);
            lv_knob_custom(&k[3], KK_MACRO_AMT, 1);
        } else {
            for (int i = 0; i < 4; i++) lv_knob_custom(&k[i], KK_MACRO_VAL, i);
        }
        break;
    case PG_PERF:
        for (int i = 0; i < 4; i++) lv_knob_custom(&k[i], KK_PERF_K, i);
        break;
    case PG_MIX: {
        static const uint16_t IDS0[4] = {P_LEVEL, P_PAN, P_REV, P_DLY};
        static const uint16_t IDS1[4] = {P_DUCK, P_CHOR, P_DLY, P_REV};
        const uint16_t *ids = (lv_sub & 1) ? IDS1 : IDS0;
        for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, ids[i]);
        break; }
    case PG_GLOBAL:
        if (lv_sub == 0) {
            lv_knob_param(&k[0], KK_GLOBAL, G_BPM);
            lv_knob_param(&k[1], KK_GLOBAL, G_SWING);
            lv_knob_custom(&k[2], KK_MASTER, 0);
            lv_knob_param(&k[3], KK_GLOBAL, G_TUNE);
        } else if (lv_sub == 1) {
            lv_knob_custom(&k[0], KK_CLICK, 0);
            lv_knob_custom(&k[1], KK_COUNTIN, 0);
            lv_knob_param(&k[2], KK_GLOBAL, G_ROUTE);
            lv_knob_param(&k[3], KK_GLOBAL, G_CLOCK);
        } else {
            lv_knob_custom(&k[0], KK_MFILTER, 0);
            lv_knob_custom(&k[1], KK_MRESO, 0);
            lv_knob_custom(&k[2], KK_MASTER, 0);
            lv_knob_param(&k[3], KK_GLOBAL, G_TUNE);
        }
        break;
    default: break;
    }
}

static void lv_step_make_note(step_t *s)
{
    if (s->time == ST_NOTE || s->time == ST_TIE) return;
    lv_step_clear(s);
    s->time = ST_NOTE; s->n = 1; s->note[0] = 60; s->vel = 96;
}
static void lv_knob_set_value(int i, int v)
{
    lv_knob_t k[4];
    lv_get_knobs(k);
    lv_knob_t *q = &k[i];
    switch (q->kind) {
    case KK_TRACK: {
        const param_desc_t *d = track_desc(TSEL, q->id);
        if (!d) return;
        v = lv_clamp(v, d->min, d->max);
        TSEL->p[q->id] = (int16_t)v;
        if (q->id == P_E7 && TSEL->eng_req == ENGI_FM6) fm6_poll();
        break; }
    case KK_GLOBAL: {
        const param_desc_t *d = &GP[q->id];
        v = lv_clamp(v, d->min, d->max);
        song.g[q->id] = (int16_t)v;
        if (q->id == G_BPM) {
            vibe_tempo_set((float)v);
            if (vibe_transport()->has) vibe_transport_ask_tempo((float)v);
        }
        break; }
    case KK_SC: {
        uint32_t sc = q->id & 3u;
        const param_desc_t *d = &SC_DESC[sc];
        v = lv_clamp(v, d->min, d->max);
        song.sc[sc] = (int16_t)v;
        break; }
    case KK_MASTER:
        v = lv_clamp(v, 0, 100);
        song.master_q12 = (uint32_t)((v * 4096 + 50) / 100);
        break;
    case KK_MFILTER:
        lv_mfilter = (int16_t)lv_clamp(v, -100, 100);
        break;
    case KK_MRESO:
        lv_mres = (int16_t)lv_clamp(v, 0, 127);
        break;
    case KK_LFO_TRK: {
        int self = (int)(TSEL - trk);
        lfo_trk[self] = (uint8_t)(((v % NTRK) + NTRK) % NTRK);
        break; }
    case KK_CLICK: click_mode = (uint8_t)lv_clamp(v, 0, 2); break;
    case KK_COUNTIN: cin_bars = (uint8_t)lv_clamp(v, 0, 2); break;
    case KK_STEP_NOTE: {
        step_t *s = &TSEL->step[lv_cursor % NSTEP];
        lv_step_make_note(s);
        if (s->time == ST_TIE) s->time = ST_NOTE;
        if (!s->n) s->n = 1;
        s->note[0] = (uint8_t)lv_clamp(v, 0, 127);
        s->time = ST_NOTE;
        break; }
    case KK_STEP_VEL: {
        step_t *s = &TSEL->step[lv_cursor % NSTEP];
        if (!drum_track(TSEL)) lv_step_make_note(s);
        if (s->time == ST_REST) { s->time = ST_NOTE; }
        s->vel = (uint8_t)lv_clamp(v, 1, 127);
        break; }
    case KK_STEP_CHANCE: {
        step_t *s = &TSEL->step[lv_cursor % NSTEP];
        step_set_chance(s, (uint32_t)lv_clamp(v, 0, 100));
        break; }
    case KK_STEP_RATCH: {
        step_t *s = &TSEL->step[lv_cursor % NSTEP];
        step_set_ratchet(s, (uint32_t)lv_clamp(v, 1, 4));
        break; }
    case KK_STEP_NUDGE: {
        step_t *s = &TSEL->step[lv_cursor % NSTEP];
        step_set_nudge(s, lv_clamp(v, -8, 7));
        break; }
    case KK_MACRO_VAL: {
        macro_t *mc = &loom_macros[(int)q->id % LV_PATCH_MACROS];
        mc->src = MS_KNOB;
        mc->val = (uint8_t)lv_clamp(v, 0, 127);
        break; }
    case KK_MACRO_DEST: {
        lv_macro_line = (uint8_t)(q->id & 1);
        lv_macro_set_catalog((uint32_t)lv_clamp(v, 0, (int)LV_MACRO_CAT_N - 1));
        break; }
    case KK_MACRO_AMT: {
        int slot = q->id & 1;
        macro_t *mc = lv_patch_macro(lv_macro_edit);
        lv_macro_line = (uint8_t)slot;
        mc->src = MS_KNOB;
        mc->dest[slot].amt = (int8_t)lv_clamp(v, -64, 63);
        break; }
    case KK_PERF_K:
        lv_perf_k_set((int)q->id, v);
        break;
    case KK_SMP_SLICES:
        lv_smp_set_slices(v);
        break;
    case KK_SMP_SCRUB: {
        smp_ui_t *u = &smp_ui[lv_smp_part()];
        u->scrub = (uint8_t)lv_clamp(v, 0, 100);
        u->scrub_hold = 70;
        break; }
    default: break;
    }
}
static void lv_knob_turn(int i, int steps)
{
    if (steps == 0) return;
    lv_knob_t k[4];
    lv_get_knobs(k);
    lv_knob_t *q = &k[i];
    int nv = q->val;
    switch (q->kind) {
    case KK_TRACK:
    case KK_GLOBAL:
    case KK_SC:
        if (q->desc && q->desc->fmt == F_ENUM) nv = param_turn(q->desc, q->val, steps);
        else if (q->desc && (q->desc->names || q->desc->fmt == F_ONOFF || q->desc->fmt == F_NOTE)) nv = param_turn(q->desc, q->val, steps);
        else {
            int mult = (q->max - q->min) > 15 ? (lv_shift ? 1 : 2) : 1;
            nv = q->val + steps * mult;
        }
        break;
    case KK_MASTER: nv = q->val + steps * 2; break;
    case KK_MFILTER: nv = q->val + steps * (lv_shift ? 1 : 4); break;
    case KK_MRESO: nv = q->val + steps * (lv_shift ? 1 : 4); break;
    case KK_LFO_TRK: nv = ((q->val + steps) % NTRK + NTRK) % NTRK; break;
    case KK_CLICK: nv = (q->val + (steps > 0 ? 1 : -1) + 3) % 3; break;
    case KK_COUNTIN: nv = (q->val + (steps > 0 ? 1 : -1) + 3) % 3; break;
    case KK_STEP_NOTE: nv = q->val + steps; break;
    case KK_STEP_VEL: nv = q->val + steps * (lv_shift ? 1 : 2); break;
    case KK_STEP_CHANCE: nv = q->val + steps * (lv_shift ? 1 : 2); break;
    case KK_STEP_RATCH: nv = q->val + (steps > 0 ? 1 : -1); break;
    case KK_STEP_NUDGE: nv = q->val + steps; break;
    case KK_MACRO_VAL: nv = q->val + steps * (lv_shift ? 1 : 2); break;
    case KK_MACRO_DEST: {
        int n = (int)LV_MACRO_CAT_N;
        int st = steps * (lv_shift ? (int)LV_MACRO_CAT_PER_TRK : 1);
        nv = ((q->val + st) % n + n) % n;
        break; }
    case KK_MACRO_AMT: nv = q->val + steps * (lv_shift ? 1 : 2); break;
    case KK_PERF_K:
        nv = q->val + steps * ((q->id == 0) ? (lv_shift ? 1 : 4) : (lv_shift ? 1 : 2));
        break;
    case KK_SMP_SLICES: nv = q->val + steps; break;
    case KK_SMP_SCRUB: nv = q->val + steps * (lv_shift ? 1 : 2); break;
    default: break;
    }
    lv_knob_set_value(i, nv);
}
static void lv_knob_reset(int i)
{
    lv_knob_t k[4];
    lv_get_knobs(k);
    lv_knob_t *q = &k[i];
    if ((q->kind == KK_TRACK || q->kind == KK_GLOBAL || q->kind == KK_SC) && q->desc) lv_knob_set_value(i, q->desc->def);
    else if (q->kind == KK_MASTER) lv_knob_set_value(i, 100);
    else if (q->kind == KK_MFILTER) lv_knob_set_value(i, 0);
    else if (q->kind == KK_MRESO) lv_knob_set_value(i, 0);
    else if (q->kind == KK_LFO_TRK) lv_knob_set_value(i, (int)(TSEL - trk));
    else if (q->kind == KK_CLICK || q->kind == KK_COUNTIN) lv_knob_set_value(i, 0);
    else if (q->kind == KK_STEP_NOTE) lv_knob_set_value(i, 60);
    else if (q->kind == KK_STEP_VEL) lv_knob_set_value(i, 96);
    else if (q->kind == KK_STEP_CHANCE) lv_knob_set_value(i, 100);
    else if (q->kind == KK_STEP_RATCH) lv_knob_set_value(i, 1);
    else if (q->kind == KK_STEP_NUDGE) lv_knob_set_value(i, 0);
    else if (q->kind == KK_MACRO_VAL) lv_knob_set_value(i, 64);
    else if (q->kind == KK_MACRO_DEST) lv_knob_set_value(i, 0);
    else if (q->kind == KK_MACRO_AMT) lv_knob_set_value(i, 0);
    else if (q->kind == KK_PERF_K) lv_knob_set_value(i, q->id == 3 ? 100 : 0);
    else if (q->kind == KK_SMP_SLICES) lv_knob_set_value(i, 8);
    else if (q->kind == KK_SMP_SCRUB) lv_knob_set_value(i, 0);
}

/* ---- X/Y performance pad modal + knob-turn learn ---- */
#define XY_PAD_X 12
#define XY_PAD_Y 34
#define XY_PAD_W 456
#define XY_PAD_H 198
static void lv_xy_pad_rect(int *x, int *y, int *w, int *h)
{
    *x = XY_PAD_X; *y = XY_PAD_Y; *w = XY_PAD_W; *h = XY_PAD_H;
}
static void lv_xy_close_rect(int *x, int *y, int *w, int *h)
{
    *x = 444; *y = 4; *w = 28; *h = 22;
}
static void lv_xy_learn_x_rect(int *x, int *y, int *w, int *h)
{
    *x = 12; *y = 258; *w = 126; *h = 22;   /* above the soft-key strip (y >= 282 is host F1-F6) */
}
static void lv_xy_learn_y_rect(int *x, int *y, int *w, int *h)
{
    *x = 342; *y = 258; *w = 126; *h = 22;
}
static int lv_xy_valid(const lv_xy_bind_t *b)
{
    if (!b || b->kind <= LVXY_NONE || b->kind > LVXY_MRESO) return 0;
    switch (b->kind) {
    case LVXY_TRACK: return b->trk >= 0 && b->trk < NTRK && b->id >= 0 && b->id < P_COUNT &&
                             track_desc(&trk[b->trk], (uint32_t)b->id) != 0;
    case LVXY_GLOBAL: return b->id >= 0 && b->id < G_COUNT;
    case LVXY_SC: return b->id >= 0 && b->id < 4;
    case LVXY_MASTER: case LVXY_CLICK: case LVXY_COUNTIN: case LVXY_MFILTER: case LVXY_MRESO: return 1;
    case LVXY_MACRO_VAL: return b->id >= 0 && b->id < NMACROS;
    case LVXY_PERF_K: return b->id >= 0 && b->id < 4;
    case LVXY_SMP_SLICES: case LVXY_SMP_SCRUB: case LVXY_ARP_STRUM:
        return b->trk >= 0 && b->trk < NTRK;
    default: return 0;
    }
}
static const param_desc_t *lv_xy_desc(const lv_xy_bind_t *b)
{
    if (!lv_xy_valid(b)) return 0;
    switch (b->kind) {
    case LVXY_TRACK: return track_desc(&trk[b->trk], (uint32_t)b->id);
    case LVXY_GLOBAL: return &GP[b->id];
    case LVXY_SC: return &SC_DESC[b->id];
    default: return 0;
    }
}
static int lv_xy_range(const lv_xy_bind_t *b, float *mn, float *mx)
{
    *mn = *mx = 0.0f;
    if (!lv_xy_valid(b)) return 0;
    const param_desc_t *d = lv_xy_desc(b);
    if (d) { *mn = (float)d->min; *mx = (float)d->max; return 1; }
    switch (b->kind) {
    case LVXY_MASTER: *mn = 0.0f; *mx = 100.0f; break;
    case LVXY_MFILTER: *mn = -100.0f; *mx = 100.0f; break;
    case LVXY_MRESO: *mn = 0.0f; *mx = 127.0f; break;
    case LVXY_CLICK: case LVXY_COUNTIN: *mn = 0.0f; *mx = 2.0f; break;
    case LVXY_MACRO_VAL: *mn = 0.0f; *mx = 127.0f; break;
    case LVXY_PERF_K: *mn = b->id == 0 ? -100.0f : 0.0f; *mx = 100.0f; break;
    case LVXY_SMP_SLICES: *mn = 1.0f; *mx = (float)SMP_UI_SLICES; break;
    case LVXY_SMP_SCRUB: case LVXY_ARP_STRUM: *mn = 0.0f; *mx = 100.0f; break;
    default: return 0;
    }
    return 1;
}
static float lv_xy_get(const lv_xy_bind_t *b)
{
    if (!lv_xy_valid(b)) return 0.0f;
    switch (b->kind) {
    case LVXY_TRACK: return (float)trk[b->trk].p[b->id];
    case LVXY_GLOBAL: return (float)song.g[b->id];
    case LVXY_SC: return (float)song.sc[b->id];
    case LVXY_MASTER: return (float)((song.master_q12 * 100u + 2048u) / 4096u);
    case LVXY_MFILTER: return (float)lv_mfilter;
    case LVXY_MRESO: return (float)lv_mres;
    case LVXY_CLICK: return (float)click_mode;
    case LVXY_COUNTIN: return (float)cin_bars;
    case LVXY_MACRO_VAL: return (float)loom_macros[b->id % NMACROS].val;
    case LVXY_PERF_K: return (float)lv_perf_k_get((int)b->id);
    case LVXY_SMP_SLICES: return (float)smp_ui[b->trk].nsl;
    case LVXY_SMP_SCRUB: return (float)smp_ui[b->trk].scrub;
    case LVXY_ARP_STRUM: return (float)trk[b->trk].arp_strum;
    default: return 0.0f;
    }
}
static void lv_xy_set(const lv_xy_bind_t *b, float v)
{
    if (!lv_xy_valid(b)) return;
    const param_desc_t *d = lv_xy_desc(b);
    if (d) {
        int nv = lv_clamp(lv_round(v), d->min, d->max);
        if (b->kind == LVXY_TRACK) {
            trk[b->trk].p[b->id] = (int16_t)nv;
            if (b->id == P_E7 && trk[b->trk].eng_req == ENGI_FM6) fm6_poll();
        } else if (b->kind == LVXY_GLOBAL) {
            song.g[b->id] = (int16_t)nv;
            if (b->id == G_BPM) {
                vibe_tempo_set((float)nv);
                if (vibe_transport()->has) vibe_transport_ask_tempo((float)nv);
            }
        } else {
            song.sc[b->id] = (int16_t)nv;
        }
        return;
    }
    switch (b->kind) {
    case LVXY_MASTER: {
        int nv = lv_clamp(lv_round(v), 0, 100);
        song.master_q12 = (uint32_t)((nv * 4096 + 50) / 100);
        break; }
    case LVXY_MFILTER: lv_mfilter = (int16_t)lv_clamp(lv_round(v), -100, 100); break;
    case LVXY_MRESO: lv_mres = (int16_t)lv_clamp(lv_round(v), 0, 127); break;
    case LVXY_CLICK: click_mode = (uint8_t)lv_clamp(lv_round(v), 0, 2); break;
    case LVXY_COUNTIN: cin_bars = (uint8_t)lv_clamp(lv_round(v), 0, 2); break;
    case LVXY_MACRO_VAL:
        loom_macros[b->id % NMACROS].val = (uint8_t)lv_clamp(lv_round(v), 0, 127); break;
    case LVXY_PERF_K: lv_perf_k_set((int)b->id, lv_round(v)); break;
    case LVXY_SMP_SLICES: lv_smp_set_slices(lv_round(v)); break;
    case LVXY_SMP_SCRUB: {
        smp_ui_t *u = &smp_ui[b->trk];
        u->scrub = (uint8_t)lv_clamp(lv_round(v), 0, 100);
        u->scrub_hold = 70;
        break; }
    case LVXY_ARP_STRUM: trk[b->trk].arp_strum = (uint8_t)lv_clamp(lv_round(v), 0, 100); break;
    default: break;
    }
}
static void lv_xy_bind_name(const lv_xy_bind_t *b, char *out, int max)
{
    if (!out || max <= 0) return;
    out[0] = 0;
    if (!lv_xy_valid(b)) { lv_str_cat(out, max, "UNASSIGNED"); return; }
    const param_desc_t *d = lv_xy_desc(b);
    switch (b->kind) {
    case LVXY_TRACK:
        out[0] = 'T'; out[1] = (char)('1' + b->trk); out[2] = ' '; out[3] = 0;
        lv_str_cat(out, max, d && d->label ? d->label : "PARAM");
        break;
    case LVXY_GLOBAL:
        lv_str_cat(out, max, "G:");
        lv_str_cat(out, max, d && d->label ? d->label : "PARAM");
        break;
    case LVXY_SC:
        lv_str_cat(out, max, "SC:");
        lv_str_cat(out, max, d && d->label ? d->label : "PARAM");
        break;
    case LVXY_MASTER: lv_str_cat(out, max, "MASTER"); break;
    case LVXY_MFILTER: lv_str_cat(out, max, "M.FILTER"); break;
    case LVXY_MRESO: lv_str_cat(out, max, "M.RESO"); break;
    case LVXY_CLICK: lv_str_cat(out, max, "CLICK"); break;
    case LVXY_COUNTIN: lv_str_cat(out, max, "COUNT-IN"); break;
    case LVXY_MACRO_VAL:
        lv_str_cat(out, max, "MACRO ");
        { char t[4]; vg_itoa((int)b->id + 1, t); lv_str_cat(out, max, t); }
        break;
    case LVXY_PERF_K: {
        static const char *const PN[4] = {"FILTER", "CRUSH", "THROW", "DEPTH"};
        lv_str_cat(out, max, "PERF ");
        lv_str_cat(out, max, PN[b->id & 3]);
        break; }
    case LVXY_SMP_SLICES: lv_str_cat(out, max, "SMP SLICES"); break;
    case LVXY_SMP_SCRUB: lv_str_cat(out, max, "SMP SCRUB"); break;
    case LVXY_ARP_STRUM:
        out[0] = 'T'; out[1] = (char)('1' + b->trk); out[2] = ' '; out[3] = 0;
        lv_str_cat(out, max, "STRUM");
        break;
    default: break;
    }
}
static void lv_xy_bind_value(const lv_xy_bind_t *b, char *out, int max)
{
    if (!out || max <= 0) return;
    out[0] = 0;
    if (!lv_xy_valid(b)) return;
    const param_desc_t *d = lv_xy_desc(b);
    if (d) {
        char val[20]; const char *u = "";
        param_format(d, lv_round(lv_xy_get(b)), val, &u);
        lv_str_cat(out, max, val);
        if (u && u[0]) lv_str_cat(out, max, u);
        return;
    }
    vg_itoa(lv_round(lv_xy_get(b)), out);
    if (b->kind == LVXY_MASTER || b->kind == LVXY_MFILTER || b->kind == LVXY_SMP_SCRUB || b->kind == LVXY_ARP_STRUM)
        lv_str_cat(out, max, "%");
}
static int lv_xy_bind_from_knob(const lv_knob_t *q, lv_xy_bind_t *b)
{
    if (!q || !b) return 0;
    b->kind = LVXY_NONE; b->trk = 0; b->id = 0;
    switch (q->kind) {
    case KK_TRACK: b->kind = LVXY_TRACK; b->trk = (int16_t)song.sel; b->id = (int16_t)q->id; return 1;
    case KK_GLOBAL: b->kind = LVXY_GLOBAL; b->id = (int16_t)q->id; return 1;
    case KK_SC: b->kind = LVXY_SC; b->id = (int16_t)(q->id & 3u); return 1;
    case KK_MASTER: b->kind = LVXY_MASTER; return 1;
    case KK_MFILTER: b->kind = LVXY_MFILTER; return 1;
    case KK_MRESO: b->kind = LVXY_MRESO; return 1;
    case KK_CLICK: b->kind = LVXY_CLICK; return 1;
    case KK_COUNTIN: b->kind = LVXY_COUNTIN; return 1;
    case KK_MACRO_VAL: b->kind = LVXY_MACRO_VAL; b->id = (int16_t)(q->id % LV_PATCH_MACROS); return 1;
    case KK_PERF_K: b->kind = LVXY_PERF_K; b->id = (int16_t)q->id; return 1;
    case KK_SMP_SLICES: b->kind = LVXY_SMP_SLICES; b->trk = (int16_t)(TSEL - trk); return 1;
    case KK_SMP_SCRUB: b->kind = LVXY_SMP_SCRUB; b->trk = (int16_t)(TSEL - trk); return 1;
    default: return 0;
    }
}
static void lv_xy_sync_axis(int axis);
static void lv_xy_sanitize(void)
{
    for (int a = 0; a < 2; a++) {
        if (!lv_xy_valid(&lv_xy_bind[a])) {
            lv_xy_bind[a].kind = a ? LVXY_MRESO : LVXY_MFILTER;   /* default: X = master filter, Y = master resonance */
            lv_xy_bind[a].trk = lv_xy_bind[a].id = 0;
        }
    }
    lv_xy_x = 128; lv_xy_y = 128;
    lv_xy_modal = lv_xy_learn = lv_xy_drag = 0;
    lv_smp_rec_slot = 0;
    lv_rec_ui_track = 0;
    lv_patch_edit = 0; lv_macro_edit = 0; lv_macro_line = 0;
    lv_xy_sync_axis(0);
    lv_xy_sync_axis(1);
}
static void lv_xy_sync_axis(int axis)
{
    const lv_xy_bind_t *b = &lv_xy_bind[axis & 1];
    float mn, mx;
    if (!lv_xy_range(b, &mn, &mx)) return;
    float f = mx > mn ? (lv_xy_get(b) - mn) / (mx - mn) : 0.0f;
    if (f < 0.0f) f = 0.0f; if (f > 1.0f) f = 1.0f;
    int pos = lv_clamp(lv_round(f * 255.0f), 0, 255);
    if (axis) lv_xy_y = (uint8_t)pos; else lv_xy_x = (uint8_t)pos;
}
static void lv_xy_apply(void)
{
    for (int a = 0; a < 2; a++) {
        float mn, mx;
        if (!lv_xy_range(&lv_xy_bind[a], &mn, &mx)) continue;
        float f = (float)(a ? lv_xy_y : lv_xy_x) / 255.0f;
        lv_xy_set(&lv_xy_bind[a], mn + (mx - mn) * f);
    }
}
static void lv_xy_touch_set(int x, int y)
{
    int px, py, pw, ph; lv_xy_pad_rect(&px, &py, &pw, &ph);
    int nx = lv_clamp((x - px) * 255 / (pw > 1 ? pw - 1 : 1), 0, 255);
    int ny = lv_clamp((py + ph - 1 - y) * 255 / (ph > 1 ? ph - 1 : 1), 0, 255);
    lv_xy_x = (uint8_t)nx;
    lv_xy_y = (uint8_t)ny;
    lv_xy_apply();
}
static void lv_xy_open(void)
{
    lv_xy_modal = 1;
    lv_xy_learn = 0;
    lv_xy_drag = 0;
    lv_track_modal = 0;
    lv_perf_modal = 0;
    lv_nav_open = 0; lv_nav_auto = 0;
    lv_xy_sync_axis(0);
    lv_xy_sync_axis(1);
}
static void lv_xy_begin_learn(int axis)
{
    if (axis < 1 || axis > 2) return;
    lv_xy_learn = (uint8_t)axis;
    lv_xy_modal = 0;
    lv_xy_drag = 0;
}
static void lv_xy_learn_capture(const lv_xy_bind_t *b)
{
    if (!lv_xy_learn || !lv_xy_valid(b)) return;
    int axis = (int)lv_xy_learn - 1;
    lv_xy_bind[axis] = *b;
    lv_xy_learn = 0;
    lv_xy_sync_axis(axis);
    lv_xy_modal = 1;
    lv_xy_drag = 0;
    char nb[32]; lv_xy_bind_name(b, nb, sizeof nb);
    lv_toast2(axis ? "Y = " : "X = ", nb);
}
static void lv_xy_restore_defaults(void)
{
    lv_xy_bind[0] = (lv_xy_bind_t){LVXY_MFILTER, 0, 0};
    lv_xy_bind[1] = (lv_xy_bind_t){LVXY_MRESO, 0, 0};
    lv_xy_learn = 0;
    lv_xy_modal = 1;
    lv_xy_drag = 0;
    lv_xy_sync_axis(0);
    lv_xy_sync_axis(1);
    lv_toast("X/Y DEFAULTS: FILTER + RESO");
}
static void lv_xy_target_text(int axis, char *b, int max)
{
    if (!b || max <= 0) return;
    b[0] = 0;
    lv_str_cat(b, max, axis ? "Y  " : "X  ");
    const lv_xy_bind_t *bd = &lv_xy_bind[axis & 1];
    lv_xy_bind_name(bd, b + lv_str_len(b), max - lv_str_len(b));
    if (!lv_xy_valid(bd)) return;
    lv_str_cat(b, max, " ");
    char vb[20]; vb[0] = 0;
    lv_xy_bind_value(bd, vb, sizeof vb);
    lv_str_cat(b, max, vb);
}
static void lv_draw_xy_modal(void)
{
    vg_rect(0, 0, 480, 320, 0x030306);
    vg_text("X/Y PERFORMANCE PAD", 12, 6, VG_MED, UACC, VG_LEFT);
    vg_text("DRAG: X + Y MODULATE THEIR LEARNED PARAMETERS", 432, 8, VG_SMALL, UMUTED, VG_RIGHT);
    int cx, cy, cw, ch; lv_xy_close_rect(&cx, &cy, &cw, &ch);
    vg_round(cx, cy, cw, ch, 5, UCELL2);
    vg_frame(cx, cy, cw, ch, 1, URED);
    vg_text("X", cx + cw / 2, cy + 2, VG_MED, URED, VG_CENTER);
    int px, py, pw, ph; lv_xy_pad_rect(&px, &py, &pw, &ph);
    vg_round(px, py, pw, ph, 10, UCELL);
    vg_frame(px, py, pw, ph, 2, (lv_xy_valid(&lv_xy_bind[0]) || lv_xy_valid(&lv_xy_bind[1])) ? UACC : USEP);
    for (int i = 1; i < 8; i++) vg_rect(px + (pw * i) / 8, py + 2, 1, ph - 4, 0x17132A);
    for (int j = 1; j < 4; j++) vg_rect(px + 2, py + (ph * j) / 4, pw - 4, 1, 0x17132A);
    vg_text("Y", px + 10, py + 7, VG_SMALL, 0xD946FF, VG_LEFT);
    vg_text("X", px + pw - 18, py + ph - 20, VG_SMALL, UACC, VG_RIGHT);
    int hx = px + (int)lv_xy_x * (pw - 1) / 255;
    int hy = py + ph - 1 - (int)lv_xy_y * (ph - 1) / 255;
    vg_rect(hx, py + 2, 1, ph - 4, 0x5ADFFF);
    vg_rect(px + 2, hy, pw - 4, 1, 0xD946FF);
    vg_circle((float)hx, (float)hy, 11.0f, UACC);
    vg_circle((float)hx, (float)hy, 8.0f, 0x05050A);
    vg_circle((float)hx, (float)hy, 3.2f, 0xFFFFFF);
    if (!lv_xy_valid(&lv_xy_bind[0]) || !lv_xy_valid(&lv_xy_bind[1])) {
        vg_text("LEARN X / Y REASSIGNS · RETURN RESTORES DEFAULTS", px + pw / 2, py + ph - 22, VG_SMALL, UDIM, VG_CENTER);
    }
    {
        char b[48];
        lv_xy_target_text(0, b, sizeof b);
        vg_text(b, 12, 236, VG_MED, UACC, VG_LEFT);
        lv_xy_target_text(1, b, sizeof b);
        vg_text(b, 246, 236, VG_MED, 0xD946FF, VG_LEFT);
    }
    int lx, ly, lw, lh;
    lv_xy_learn_x_rect(&lx, &ly, &lw, &lh);
    vg_round(lx, ly, lw, lh, 6, UACC);
    vg_text("LEARN X", lx + lw / 2, ly + 3, VG_MED, 0x05050A, VG_CENTER);
    lv_xy_learn_y_rect(&lx, &ly, &lw, &lh);
    vg_round(lx, ly, lw, lh, 6, 0xD946FF);
    vg_text("LEARN Y", lx + lw / 2, ly + 3, VG_MED, 0x05050A, VG_CENTER);
    vg_text("RETURN: RESTORE DEFAULTS (FILTER + RESO) · SOFT KEYS PAUSED", VCX, 293, VG_SMALL, UMUTED, VG_CENTER);
}
static void lv_draw_xy_learn_overlay(void)
{
    static const uint32_t C[6] = {0x00E5FF, 0xD946FF, 0xFFE600, 0x39FF88, 0xFF2A55, 0x2979FF};
    int t = (int)(fm1_ms / 90u);
    int t6 = t % 6;
    int th = 5;
    for (int x = 0; x < 480; x += 16) {
        int k6 = (x / 16) % 6;
        vg_rect(x, 0, 16, th, C[(k6 + t6) % 6]);
        vg_rect(x, 320 - th, 16, th, C[(k6 - t6 + 6) % 6]);
    }
    for (int y = 0; y < 320; y += 16) {
        int k6 = (y / 16) % 6;
        vg_rect(0, y, th, 16, C[(k6 + t6 + 2) % 6]);
        vg_rect(480 - th, y, th, 16, C[(k6 - t6 + 9) % 6]);
    }
    const char *msg = lv_xy_learn == 1 ? "LEARN X - TURN A KNOB · RETURN: RESTORE DEFAULTS"
                                       : "LEARN Y - TURN A KNOB · RETURN: RESTORE DEFAULTS";
    int w = vg_text_width(msg, VG_SMALL) + 24;
    if (w > 464) w = 464;
    vg_round(240 - w / 2, 266, w, 22, 6, 0x0A0812);
    vg_frame(240 - w / 2, 266, w, 22, 1, C[t % 6]);
    vg_text(msg, 240, 270, VG_SMALL, 0xFFFFFF, VG_CENTER);
}

/* ---- step editing ---- */
static int lv_step_active(const step_t *s)
{
    return (s->time == ST_NOTE && (s->n || s->hit)) || s->time == ST_TIE;
}
static void lv_step_toggle(int track, int idx, int lane)
{
    if (track < 0 || track >= NTRK) return;
    if (idx < 0 || idx >= NSTEP) return;
    track_t *t = &trk[track];
    step_t *s = &t->step[idx];
    if (drum_track(t)) {
        if (s->time != ST_NOTE) {
            lv_step_clear(s);
            s->time = ST_NOTE;
        }
        s->hit ^= (uint8_t)(1u << (lane & 7));
        if (!s->hit && !s->n) s->time = ST_REST;
    } else {
        if (lv_step_active(s)) lv_step_clear(s);
        else {
            lv_step_clear(s);
            s->time = ST_NOTE; s->n = 1; s->note[0] = 60; s->vel = 96;
        }
    }
}
static void lv_step_toggle_cursor(int track, int lane)
{
    lv_step_toggle(track, lv_cursor % NSTEP, lane);
}
static void lv_step_note_edit(int steps)
{
    lv_knob_t k[4];
    lv_get_knobs(k);
    int idx = drum_track(TSEL) ? 3 : 0;
    if (drum_track(TSEL)) {
        int d = steps > 0 ? 1 : -1;
        lv_drum_lane = (uint8_t)((lv_drum_lane + d + NLANE) % NLANE);
        return;
    }
    lv_knob_turn(idx, steps);
    (void)k;
}

/* ---- drawing helpers ---- */
static void lv_draw_bg(void) { vg_clear(UBG); }

static void lv_draw_header(void)
{
    char b[24];
    uint32_t pc = lv_page_col();
    int bw = lv_header_page_w();
    vg_round(66, 1, bw, 16, 4, lv_nav_open ? UCELL2 : UCELL);
    vg_text(lv_page_title(), 72, 1, VG_MED, pc, VG_LEFT);
    vg_tri(66 + bw - 11, 6, 66 + bw - 7, 11, 66 + bw - 3, 6, pc);
    {
        int hot = lv_xy_modal || lv_xy_learn;
        uint32_t bg = lv_xy_learn ? UYELLOW : hot ? UACC : UCELL;
        vg_round(XY_BTN_X, XY_BTN_Y, XY_BTN_W, XY_BTN_H, 4, bg);
        if (!hot) vg_frame(XY_BTN_X, XY_BTN_Y, XY_BTN_W, XY_BTN_H, 1, UACC);
        vg_text("X/Y", XY_BTN_X + XY_BTN_W / 2, 1, VG_MED, hot ? 0x05050A : UACC, VG_CENTER);
    }
    b[0] = 'P'; vg_itoa((int)(lv_pat_sel % NPATTERNS) + 1, b + 1);
    vg_round(300, 1, 58, 16, 4, (lv_page == PG_PAT) ? UCELL2 : UCELL);
    vg_text(b, 307, 1, VG_MED, (lv_page == PG_PAT) ? pc : UDIM, VG_LEFT);
    if (lv_perf_modal) vg_text("FX PAD", 372, 2, VG_SMALL, LV_PERF_RGB, VG_LEFT);
    vg_itoa(song.g[G_BPM], b);
    vg_text(b, 452, 1, VG_MED, UDIM, VG_RIGHT);
    if (song.playing) vg_tri(458, 4, 469, 9, 458, 14, UGREEN);
    else vg_rect(458, 5, 10, 9, UMUTED);
}

static void lv_draw_rail(void)
{
    vg_rect(0, 0, RAIL_W, VY1 + 2, 0x05050A);
    vg_rect(RAIL_W - 1, 0, 1, VY1 + 2, USEP);
    int active_sec = -1;
    for (int i = 0; i < LV_NSEC; i++) {
        if (LV_NAV_PAGES[i] == lv_page) active_sec = i;
    }
    if (lv_track_modal) {
        int am = lv_page == PG_MIX ? -1 : active_sec;
        active_sec = am;
    }
    for (int i = 0; i < LV_NSEC; i++) {
        int x, y, w, h; lv_rail_sec_rect(i, &x, &y, &w, &h);
        int on = i == active_sec;
        vg_round(x, y, w, h, 4, on ? LV_NAV_RGB[i] : UCELL);
        vg_text(LV_RAIL_NAMES[i], x + w / 2, y + 3, VG_BOLD, on ? 0x05050A : UDIM, VG_CENTER);
    }
    for (int t = 0; t < NTRK; t++) {
        int x, y, w, h; lv_rail_track_rect(t, &x, &y, &w, &h);
        int on = t == (int)song.sel, mu = trk[t].p[P_MUTE] != 0, byp = trk[t].bypass != 0;
        uint32_t tc = byp ? UMUTED : LV_TRK_RGB[t], ec = byp ? UMUTED : lv_eng_col(lv_eng_of(t));
        vg_round(x, y, w, h, 4, on ? UCELL2 : (byp ? 0x06060A : UCELL));
        if (on) vg_frame(x, y, w, h, 1, tc);
        char l[2];
        if (t == NPART) { l[0] = 'D'; l[1] = 0; } else { l[0] = (char)('1' + t); l[1] = 0; }
        vg_text(l, x + 10, y + 2, VG_MED, byp ? UMUTED : (mu ? URED : ec), VG_CENTER);
        if (mu) vg_rect(x + 4, y + 9, 2, 3, byp ? UMUTED : URED);
        vg_text(lv_eng_short(lv_eng_of(t)), x + 30, y + 5, VG_SMALL, (mu || byp) ? UMUTED : UDIM, VG_CENTER);
        vg_tri(x + 47, y + 8, x + 51, y + 13, x + 55, y + 8, on ? ec : UDIM);
        if (byp) vg_rect(x + 4, y + 10, 47, 1, UMUTED);
    }
}

/* transient navigation popup: sections row + sub-page row; vanishes 500 ms after a K-key press,
   stays until a choice / outside tap when opened by tapping the title chip */
static void lv_draw_nav_popup(void)
{
    if (!lv_nav_open) return;
    vg_round(NAV_X, NAV_Y, NAV_W, NAV_H, 10, 0x05050A);
    vg_frame(NAV_X, NAV_Y, NAV_W, NAV_H, 2, UCELL2);
    int active_sec = -1;
    for (int i = 0; i < LV_NSEC; i++) if (lv_page == LV_NAV_PAGES[i]) active_sec = i;
    for (int i = 0; i < LV_NSEC; i++) {
        int x, y, w, h; lv_nav_sec_rect(i, &x, &y, &w, &h);
        int on = i == active_sec;
        vg_round(x, y, w, h, 5, on ? LV_NAV_RGB[i] : UCELL);
        vg_text(LV_NAV_NAMES[i], x + w / 2, y + 4, VG_BOLD, on ? 0x05050A : UDIM, VG_CENTER);
    }
    int n = lv_sub_count(); if (n > 8) n = 8;
    uint32_t pc = lv_page_col();
    for (int i = 0; i < n; i++) {
        int x, y, w, h; lv_nav_sub_rect(i, &x, &y, &w, &h);
        int on = i == (int)lv_sub;
        vg_round(x, y, w, h, 5, on ? pc : UCELL);
        vg_text(lv_sub_label(i), x + w / 2, y + 4, w >= 60 ? VG_MED : VG_BOLD, on ? 0x05050A : UDIM, VG_CENTER);
    }
}

static void lv_draw_meters(const lv_knob_t k[4], uint32_t col)
{
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    int colw = VW0 / 4;
    for (int i = 0; i < 4; i++) {
        int cx = VX0 + i * colw + colw / 2;
        if (k[i].label && k[i].label[0]) vg_text(k[i].label, cx, VY0 + 8, VG_MED, UDIM, VG_CENTER);
        int x = VX0 + i * colw + (colw - 64) / 2, w = 64, y = VY0 + 32, h = VH0 - 52;
        int fh = (int)(k[i].norm * (float)h + 0.5f);
        if (fh < 0) fh = 0; if (fh > h) fh = h;
        int fx = x, fy = y + h - fh, fw = w, fhh = fh;
        if (k[i].bipolar) {
            float d = k[i].norm - 0.5f; if (d < 0) d = -d;
            int half = (int)(d * (float)h + 0.5f);
            if (half > h / 2) half = h / 2;
            fhh = half;
            fy = k[i].norm >= 0.5f ? y + h / 2 - half : y + h / 2;
        }
        vg_round(x, y, w, h, 6, UTROUGH);
        if (fhh > 0) {
            int rr = fhh < 7 ? fhh / 2 : 5;
            vg_round(fx, fy, fw, fhh, rr, col);
        }
    }
}

static void lv_draw_env_graph(void)
{
    const int16_t *p = TSEL->p;
    int a = lv_sub == 0 ? P_ATK : P_FATK;
    int d = lv_sub == 0 ? P_DEC : P_FDEC;
    int s = lv_sub == 0 ? P_SUS : P_FSUS;
    int r = lv_sub == 0 ? P_REL : P_FREL;
    float x0 = VX0 + 18, y0 = VY1 - 16, h = VH0 - 44, w = VW0 - 36;
    float ta = (float)lv_clamp(p[a], 0, 127) / 127.0f;
    float td = (float)lv_clamp(p[d], 0, 127) / 127.0f;
    float sv = (float)lv_clamp(p[s], 0, 127) / 127.0f;
    float tr = (float)lv_clamp(p[r], 0, 127) / 127.0f;
    float tot = ta + td + 0.35f + tr + 0.01f, k = w / tot;
    float xa = x0 + ta * k, xd = xa + td * k, xs = xd + 0.35f * k, xr = xs + tr * k;
    uint32_t col = lv_eng_col(lv_eng_of((int)song.sel));
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    vg_text(lv_sub == 0 ? "AMP ENVELOPE" : "FILTER ENVELOPE", VX0 + 12, VY0 + 8, VG_SMALL, UDIM, VG_LEFT);
    vg_line(x0, y0, x0 + w, y0, 1.2f, USEP);
    vg_line(x0, y0, xa, y0 - h, 3.4f, col);
    vg_line(xa, y0 - h, xd, y0 - h * sv, 3.4f, col);
    vg_line(xd, y0 - h * sv, xs, y0 - h * sv, 3.4f, col);
    vg_line(xs, y0 - h * sv, xr, y0, 3.4f, col);
    vg_circle(xa, y0 - h, 4.0f, col);
    vg_circle(xd, y0 - h * sv, 4.0f, col);
    vg_circle(xs, y0 - h * sv, 4.0f, col);
}
static void lv_draw_lfo_graph(void)
{
    uint32_t col = LV_KEY_RGB[2];
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    vg_text("LFO WAVE", VX0 + 12, VY0 + 8, VG_SMALL, UDIM, VG_LEFT);
    {
        int self = (int)(TSEL - trk);
        int dst = (int)(lfo_trk[self] % NTRK);
        char rb[24];
        rb[0] = 'T'; rb[1] = (char)('1' + self);
        rb[2] = ' '; rb[3] = '-'; rb[4] = '>'; rb[5] = ' ';
        rb[6] = 'T'; rb[7] = (char)('1' + dst); rb[8] = 0;
        vg_text(rb, VX0 + VW0 - 12, VY0 + 8, VG_SMALL, dst == self ? UDIM : UACC, VG_RIGHT);
    }
    int wave = TSEL->p[P_LWAVE];
    float ph = (float)(TSEL->p[P_LPHASE] & 127) / 127.0f;
    int xa = VX0 + 12, xb = VX0 + VW0 - 12;
    float yc = (float)(VY0 + VH0 / 2 + 4), amp = (float)(VH0 / 2 - 26);
    vg_line((float)xa, yc, (float)xb, yc, 1.2f, USEP);
    float px = (float)xa, py = yc;
    for (int x = xa; x <= xb; x += 2) {
        float t = (float)(x - xa) / (float)(xb - xa);
        float a = t * 2.0f + ph; a -= (int)a;
        float y;
        if (wave == 1) { float s = a < 0.5f ? a * 4.0f - 1.0f : 3.0f - a * 4.0f; y = s; }
        else if (wave == 2) { y = a * 2.0f - 1.0f; }
        else if (wave == 3) { y = a < 0.5f ? 1.0f : -1.0f; }
        else if (wave == 4) { y = ((x / 18) & 1) ? 0.5f : -0.5f; }
        else y = vd_sin(a);
        float yy = yc - y * amp;
        vg_line(px, py, (float)x, yy, 3.2f, col);
        px = (float)x; py = yy;
    }
}

static void lv_grid_geom(int *x0, int *y0, int *cw, int *ch, int *rows)
{
    if (drum_track(TSEL)) {
        *x0 = VX0 + 32; *y0 = VY0 + 14; *cw = (VW0 - 38) / 16; *ch = (VH0 - 22) / 8; *rows = 8;
    } else {
        *x0 = VX0 + 8; *y0 = VY0 + 14; *cw = (VW0 - 16) / 16; *ch = (VH0 - 22) / 4; *rows = 4;
    }
}
static int lv_grid_hit(int x, int y, int *idx, int *lane)
{
    int x0, y0, cw, ch, rows;
    lv_grid_geom(&x0, &y0, &cw, &ch, &rows);
    if (x < x0 || y < y0) return 0;
    int col = (x - x0) / cw, row = (y - y0) / ch;
    if (col < 0 || col >= 16 || row < 0 || row >= rows) return 0;
    if (drum_track(TSEL)) {
        int bank = (lv_cursor / 16) * 16;
        *idx = bank + col; *lane = row;
    } else {
        *idx = row * 16 + col; *lane = 0;
    }
    return 1;
}
static void lv_draw_seq_grid(void)
{
    track_t *t = TSEL;
    int x0, y0, cw, ch, rows;
    lv_grid_geom(&x0, &y0, &cw, &ch, &rows);
    uint32_t tcol = lv_eng_col(lv_eng_of((int)song.sel));
    int drum = drum_track(t);
    int bank = drum ? (lv_cursor / 16) * 16 : 0;
    int play_idx = (int)(t->seq_idx % NSTEP);
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    for (int r = 0; r < rows; r++) {
        if (drum) {
            static const char *const AB[8] = {"BD", "SD", "CP", "CH", "OH", "TM", "RS", "CB"};
            vg_text(AB[r], VX0 + 8, y0 + r * ch + 3, VG_SMALL, lv_drum_lane == r ? tcol : UDIM, VG_LEFT);
        }
        for (int c = 0; c < 16; c++) {
            int idx = drum ? bank + c : r * 16 + c;
            step_t *s = &t->step[idx];
            int on, cur = idx == (int)lv_cursor, pl = song.playing && idx == play_idx;
            uint32_t col = UCELL2;
            if (drum) {
                on = (s->hit & (1u << r)) != 0;
                if (on) col = tcol;
                if (pl && on) col = 0xFFFFFF;
            } else {
                on = lv_step_active(s);
                if (s->time == ST_NOTE && s->n) col = (s->flags & SF_ACCENT) ? vg_mix(tcol, 0xFFFFFF, 0.35f) : tcol;
                else if (s->time == ST_TIE) col = vg_mix(UBG, tcol, 0.45f);
                else col = UCELL2;
                if (pl && on) col = 0xFFFFFF;
            }
            vg_round(x0 + c * cw + 2, y0 + r * ch + 2, cw - 4, ch - 4, 3, col);
            if (cur) vg_frame(x0 + c * cw + 1, y0 + r * ch + 1, cw - 2, ch - 2, 2, 0xFFFFFF);
            if (!drum && on && (s->flags & SF_SLIDE))
                vg_rect(x0 + c * cw + 5, y0 + r * ch + ch - 8, cw - 10, 3, UYELLOW);
        }
    }
}

static const char *const LV_PAT_INFO[14] = {
    "BASS ACID LINE", "OFFBEAT BASS", "PLUCK MELODY", "LEAD PHRASE", "LONG PAD CHORDS",
    "OFFBEAT STABS", "SPARSE BELLS", "LOW HELD BASS", "REORDERED SLICES", "8-SLICE REPEATS",
    "16 SLICES IN ORDER", "DRUM BEAT", "C-MINOR ARP 16THS", ""
};
static void lv_draw_pat_list(void)
{
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    uint32_t ec = TSEL->bypass ? UMUTED : lv_eng_col(lv_eng_of((int)song.sel));
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    vg_text("STEP PATTERNS", VX0 + 8, VY0 + 4, VG_MED, LV_KEY_RGB[5], VG_LEFT);
    {
        char b[40]; b[0] = 0;
        lv_str_cat(b, sizeof b, "LOAD TO: TRACK ");
        char t[4]; vg_itoa((int)song.sel + 1, t); lv_str_cat(b, sizeof b, t);
        lv_str_cat(b, sizeof b, " · ");
        lv_str_cat(b, sizeof b, e->name);
        vg_text(b, VX0 + VW0 - 8, VY0 + 5, VG_SMALL, ec, VG_RIGHT);
    }
    vg_text("SEQUENCE ONLY — SOUND / VOICE UNCHANGED", VX0 + 8, VY0 + 22, VG_SMALL, UDIM, VG_LEFT);
    vg_text("TAP ROW: LOAD NOW", VX0 + VW0 - 8, VY0 + 22, VG_SMALL, UACC, VG_RIGHT);
    for (int i = 0; i < (int)NPATTERNS && i < 14; i++) {
        int x, y, w, h; lv_pat_row_rect(i, &x, &y, &w, &h);
        int on = i == (int)lv_pat_list_sel;
        vg_round(x, y, w, h, 5, on ? LV_KEY_RGB[5] : UCELL);
        char b[24]; b[0] = (char)('0' + (i + 1) / 10);
        b[1] = (char)('0' + (i + 1) % 10);
        b[2] = ' '; b[3] = 0;
        lv_str_cat(b, sizeof b, PATTERNS[i].name);
        vg_text(b, x + 8, y + 2, VG_MED, on ? 0x05050A : UFG, VG_LEFT);
        vg_text(LV_PAT_INFO[i], x + w - 7, y + 4, VG_SMALL, on ? 0x05050A : UDIM, VG_RIGHT);
    }
    {
        char b[48]; b[0] = 0;
        lv_str_cat(b, sizeof b, "TAP ROW = LOAD INTO TRACK ");
        char t[4]; vg_itoa((int)song.sel + 1, t); lv_str_cat(b, sizeof b, t);
        lv_str_cat(b, sizeof b, " NOW");
        vg_text(b, VX0 + 8, VY1 - 15, VG_SMALL, UMUTED, VG_LEFT);
    }
    vg_text("Pxx / F2 / RETURN: BACK", VX0 + VW0 - 8, VY1 - 15, VG_SMALL, UDIM, VG_RIGHT);
}

/* ---- sampler waveform helpers (shared by the drawing and touch code) ---- */
static void lv_smp_wave_rect(int *x, int *y, int *w, int *h)
{
    *x = VX0 + 10; *y = VY0 + 42; *w = VW0 - 20; *h = 112;
}
static void lv_smp_zoom_rect(int *x, int *y, int *w, int *h)
{
    *x = VX0 + VW0 - 82; *y = VY0 + 19; *w = 72; *h = 17;
}
static void lv_smp_play_rect(int *x, int *y, int *w, int *h)
{
    *x = VX0 + VW0 - 82 - 4 - 50; *y = VY0 + 19; *w = 50; *h = 17;
}
static void lv_smp_rec_rect(int *x, int *y, int *w, int *h)
{
    *x = VX0 + VW0 - 82 - 4 - 50 - 4 - 62; *y = VY0 + 19; *w = 62; *h = 17;
}
static void lv_smp_slot_rect(int *x, int *y, int *w, int *h)
{
    *x = VX0 + VW0 - 82 - 4 - 50 - 4 - 62 - 4 - 52; *y = VY0 + 19; *w = 52; *h = 17;
}
static void lv_smp_bank_rect(int *x, int *y, int *w, int *h)
{
    *x = VX0 + VW0 - 82 - 4 - 50 - 4 - 62 - 4 - 52 - 4 - 64; *y = VY0 + 19; *w = 64; *h = 17;
}
static void lv_smp_bank_slot_label(char *b, int max, uint8_t bank, uint8_t slot)
{
    b[0] = (char)('A' + (int)(bank % LV_USR_BANKS));
    b[1] = (char)('1' + (int)(slot % SMP_USER_SLOTS));
    b[2] = 0;
    (void)max;
}
static uint32_t lv_smp_view_span(void)
{
    uint32_t z = smp_ui[lv_smp_part()].zoom;
    if (z < 16u) z = 16u;
    if (z > 256u) z = 256u;
    uint32_t span = (65535u * 16u) / z;
    if (span < 4095u) span = 4095u;
    if (span > 65535u) span = 65535u;
    return span;
}
static uint32_t lv_smp_view_start(void)
{
    uint32_t span = lv_smp_view_span();
    uint32_t view = smp_ui[lv_smp_part()].view;
    if (view > 65535u - span) view = 65535u - span;
    return view;
}
static int lv_smp_norm_x(uint32_t norm, uint32_t view, uint32_t span)
{
    int wx, wy, ww, wh; lv_smp_wave_rect(&wx, &wy, &ww, &wh);
    if (norm <= view) return wx;
    if (norm >= view + span) return wx + ww - 1;
    return wx + (int)(((uint64_t)(norm - view) * (uint32_t)(ww - 1)) / span);
}
static uint32_t lv_smp_x_norm(int x)
{
    int wx, wy, ww, wh; lv_smp_wave_rect(&wx, &wy, &ww, &wh);
    uint32_t span = lv_smp_view_span(), view = lv_smp_view_start();
    if (x <= wx) return view;
    if (x >= wx + ww - 1) return view + span;
    return view + (uint32_t)(((uint64_t)(x - wx) * span) / (uint32_t)(ww - 1));
}
static uint32_t lv_smp_show_zone(void)
{
    uint32_t si = (uint32_t)TSEL->p[P_E0] % SMP_NALL;
    if (lv_is_chop_mode()) return smp_zone_first(si);
    return smp_zone_for_note(si, 60u);
}
static int32_t lv_wave_zi = -2;
static int16_t lv_wave_mn[128], lv_wave_mx[128];

static void lv_fmt_seconds(char *b, int max, uint32_t samples)
{
    uint32_t ds = (samples * 10u + LV_REC_RATE / 2u) / LV_REC_RATE;
    char t[12]; t[0] = 0;
    vg_itoa((int)(ds / 10u), t);
    lv_str_cat(b, max, t);
    char d[4] = {'.', (char)('0' + (int)(ds % 10u)), 's', 0};
    lv_str_cat(b, max, d);
}

static void lv_smp_slot_cycle(void)
{
    if (lv_rec_busy()) return;
    lv_smp_rec_slot = (uint8_t)((lv_smp_rec_slot + 1u) % SMP_USER_SLOTS);
    char b[24], t[4]; b[0] = 0;
    lv_str_cat(b, sizeof b, "REC TARGET ");
    lv_smp_bank_slot_label(t, sizeof t, lv_smp_bank, lv_smp_rec_slot);
    lv_str_cat(b, sizeof b, t);
    lv_toast(b);
}
static uint8_t lv_smp_audition, lv_smp_audition_track;
static uint32_t lv_smp_audition_until;

static void lv_smp_audition_stop(void)
{
    if (!lv_smp_audition) return;
    lv_q_note(3u, 250u, lv_smp_audition_track, 60, 0, 0.0f);
    lv_smp_audition = 0;
}
static uint32_t lv_smp_audition_ms(void)
{
    uint32_t zi = lv_smp_show_zone();
    if (zi == 0xFFFFu) return 600u;
    const smp_zone_t *z = smp_zone(zi);
    if (!z || !z->n || !z->rate) return 600u;
    uint64_t ms = (uint64_t)z->n * 1000u * 65536u / ((uint64_t)44100u * (uint64_t)z->rate);
    if (ms < 200u) ms = 200u;
    if (ms > 10000u) ms = 10000u;
    return (uint32_t)ms;
}
static void lv_smp_audition_toggle(void)
{
    if (lv_rec_busy() || lv_bank_pending) return;
    if (lv_smp_audition) {
        int same = lv_smp_audition_track == song.sel;
        lv_smp_audition_stop();
        if (same) return;
    }
    lv_smp_audition_track = (uint8_t)song.sel;
    lv_q_note(3u, 250u, lv_smp_audition_track, 60, 1, 0.9f);
    lv_smp_audition = 1;
    lv_smp_audition_until = fm1_ms + lv_smp_audition_ms();
}
static void lv_smp_audition_poll(void)
{
    if (lv_smp_audition && (int32_t)(fm1_ms - lv_smp_audition_until) >= 0) lv_smp_audition_stop();
}
static void lv_smp_bank_cycle(void)
{
    if (lv_rec_busy()) return;
    lv_smp_audition_stop();
    uint8_t nb = (uint8_t)((lv_smp_bank + 1u) % LV_USR_BANKS);
    lv_usr_bank_request(nb);
    lv_wave_zi = -2;
    char b[24]; b[0] = 'B'; b[1] = 'A'; b[2] = 'N'; b[3] = 'K'; b[4] = ' ';
    b[5] = (char)('A' + nb); b[6] = 0;
    lv_toast(b);
}
static void lv_smp_rec_toggle(void)
{
    if (lv_bank_pending) { lv_toast("BANK LOADING - WAIT"); return; }
    if (lv_rec_busy()) {
        lv_rec_request_stop();
        lv_toast("STOPPING RECORDING");
        return;
    }
    lv_smp_audition_stop();
    lv_rec_ui_track = (uint8_t)song.sel;
    lv_rec_start(lv_smp_rec_slot, lv_smp_bank);
    char b[32], t[4]; b[0] = 0;
    lv_str_cat(b, sizeof b, "REC ");
    lv_smp_bank_slot_label(t, sizeof t, lv_smp_bank, lv_smp_rec_slot);
    lv_str_cat(b, sizeof b, t);
    lv_str_cat(b, sizeof b, " - TAP STOP");
    lv_toast(b);
}
static int lv_rec_ui_poll(void)
{
    int r = lv_rec_poll();
    if (r > 0) {
        int slot = r - 1;
        lv_wave_zi = -2;
        if (lv_rec_ui_track < NTRK && (trk[lv_rec_ui_track].eng_req % NENGINES) == ENGI_SAMPLE) {
            trk[lv_rec_ui_track].p[P_E0] = (int16_t)(SMP_NSETS + slot);
            trk[lv_rec_ui_track].p[P_E5] = 0;
            trk[lv_rec_ui_track].p[P_E6] = 100;
            smp_ui_reset(&smp_ui[lv_rec_ui_track]);
        }
        char b[40], t[4]; b[0] = 0;
        lv_str_cat(b, sizeof b, "SAVED ");
        lv_smp_bank_slot_label(t, sizeof t, lv_rec_last_bank(), (uint8_t)slot);
        lv_str_cat(b, sizeof b, t);
        lv_str_cat(b, sizeof b, " ");
        lv_fmt_seconds(b, sizeof b, lv_rec_last_samples());
        if (lv_rec_last_normalized()) lv_str_cat(b, sizeof b, " · NORM");
        lv_toast(b);
    } else if (r == -1) lv_toast("REC TOO SHORT - DISCARDED");
    else if (r == -2) lv_toast("NO INPUT - ALLOW MIC / AUDIO INPUT");
    return r;
}

static void lv_wave_load(uint32_t zi)
{
    if (lv_wave_zi == (int32_t)zi) return;
    lv_wave_zi = (int32_t)zi;
    for (int i = 0; i < 128; i++) { lv_wave_mn[i] = 0; lv_wave_mx[i] = 0; }
    if (zi == 0xFFFFu) return;
    const smp_zone_t *z = smp_zone(zi);
    if (!z || !z->n) return;
    for (int i = 0; i < 128; i++) { lv_wave_mn[i] = 32767; lv_wave_mx[i] = -32768; }
    int32_t pred = 0, idx = 0;
    for (uint32_t pos = 0; pos < z->n; pos++) {
        uint32_t b = SMP_DATA[z->off + (pos >> 1)];
        uint32_t code = (pos & 1u) ? (b >> 4) : (b & 15u);
        int32_t step = IMA_STEP[(uint32_t)idx <= 88u ? (uint32_t)idx : 88u], vd = step >> 3;
        if (code & 4u) vd += step;
        if (code & 2u) vd += step >> 1;
        if (code & 1u) vd += step >> 2;
        pred = lv_clamp(pred + ((code & 8u) ? -vd : vd), -32768, 32767);
        idx = lv_clamp(idx + IMA_IDX[code & 7u], 0, 88);
        uint32_t bi = (uint32_t)(((uint64_t)pos << 7) / z->n);
        if (bi >= 128u) bi = 127u;
        int16_t v = (int16_t)pred;
        if (v < lv_wave_mn[bi]) lv_wave_mn[bi] = v;
        if (v > lv_wave_mx[bi]) lv_wave_mx[bi] = v;
    }
    for (int i = 0; i < 128; i++) if (lv_wave_mn[i] == 32767) { lv_wave_mn[i] = 0; lv_wave_mx[i] = 0; }
}

static void lv_draw_sampler_ui(void)
{
    uint32_t pi = lv_smp_part();
    smp_ui_t *u = &smp_ui[pi];
    uint32_t si = (uint32_t)TSEL->p[P_E0] % SMP_NALL;
    uint32_t mode = (uint32_t)lv_clamp(TSEL->p[P_E1], 0, SMP_NMODE - 1);
    uint32_t ecol = lv_eng_col(ENGI_SAMPLE);
    uint32_t col = LV_KEY_RGB[0];
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    vg_text("SAMPLER", VX0 + 10, VY0 + 4, VG_MED, ecol, VG_LEFT);
    {
        char sb[16];
        if (si >= SMP_NSETS) lv_smp_bank_slot_label(sb, sizeof sb, lv_smp_bank, (uint8_t)((si - SMP_NSETS) % SMP_USER_SLOTS));
        else lv_str_cpy(sb, sizeof sb, SMP_ALL_NAMES[si % SMP_NALL]);
        vg_text(sb, VX0 + 86, VY0 + 4, VG_MED, UFG, VG_LEFT);
    }
    vg_text(N_SMP_MODE[mode % SMP_NMODE], VX0 + VW0 - 10, VY0 + 4, VG_MED, col, VG_RIGHT);
    vg_text("DRAG/PINCH", VX0 + 10, VY0 + 22, VG_SMALL, UMUTED, VG_LEFT);
    {
        int sx, sy, sw, sh; lv_smp_bank_rect(&sx, &sy, &sw, &sh);
        int busy = lv_rec_busy();
        vg_round(sx, sy, sw, sh, 4, (busy || lv_bank_pending) ? USEP : UCELL2);
        if (!busy && !lv_bank_pending) vg_frame(sx, sy, sw, sh, 1, UYELLOW);
        char b[16]; b[0] = 'B'; b[1] = 'A'; b[2] = 'N'; b[3] = 'K'; b[4] = ' ';
        b[5] = (char)('A' + lv_smp_bank); b[6] = 0;
        vg_text(b, sx + sw / 2, sy + 2, VG_SMALL, (busy || lv_bank_pending) ? UMUTED : UFG, VG_CENTER);
        lv_smp_slot_rect(&sx, &sy, &sw, &sh);
        vg_round(sx, sy, sw, sh, 4, busy ? USEP : UCELL2);
        if (!busy) vg_frame(sx, sy, sw, sh, 1, UACC);
        b[0] = 'S'; b[1] = 'L'; b[2] = 'O'; b[3] = 'T'; b[4] = ' ';
        b[5] = (char)('1' + (int)lv_smp_rec_slot); b[6] = 0;
        vg_text(b, sx + sw / 2, sy + 2, VG_SMALL, busy ? UMUTED : UFG, VG_CENTER);
        int rx, ry, rw, rh; lv_smp_rec_rect(&rx, &ry, &rw, &rh);
        int recording = lv_rec_recording();
        vg_round(rx, ry, rw, rh, 4, recording ? UYELLOW : URED);
        if (recording) {
            vg_circle((float)(rx + 9), (float)(ry + 8), 3.2f, 0x05050A);
            vg_text("STOP", rx + 35, ry + 2, VG_SMALL, 0x05050A, VG_CENTER);
        } else if (lv_rec_busy()) {
            vg_text("SAVE", rx + rw / 2, ry + 2, VG_SMALL, 0x05050A, VG_CENTER);
        } else {
            vg_circle((float)(rx + 9), (float)(ry + 8), 3.2f, 0x05050A);
            vg_text("REC", rx + 35, ry + 2, VG_SMALL, 0x05050A, VG_CENTER);
        }
        int px, py, pw, ph; lv_smp_play_rect(&px, &py, &pw, &ph);
        int pdim = busy || lv_bank_pending;
        vg_round(px, py, pw, ph, 4, pdim ? USEP : UGREEN);
        if (lv_smp_audition) vg_frame(px, py, pw, ph, 1, 0xFFFFFF);
        vg_tri((float)(px + 9), (float)(py + 5), (float)(px + 9), (float)(py + 12), (float)(px + 15), (float)(py + 8.5f),
               pdim ? UMUTED : 0x05050A);
        vg_text("PLAY", px + 32, py + 2, VG_SMALL, pdim ? UMUTED : 0x05050A, VG_CENTER);
    }
    int zx, zy, zw, zh; lv_smp_zoom_rect(&zx, &zy, &zw, &zh);
    vg_round(zx, zy, zw, zh, 4, UCELL2);
    {
        int zz = lv_clamp((int)(u->zoom + 8u) / 16, 1, 16);
        char zb[16]; zb[0] = 0; lv_str_cat(zb, sizeof zb, "ZOOM "); char t[6]; vg_itoa(zz, t); lv_str_cat(zb, sizeof zb, t); lv_str_cat(zb, sizeof zb, "x");
        vg_text(zb, zx + zw / 2, zy + 2, VG_SMALL, UFG, VG_CENTER);
    }
    int wx, wy, ww, wh; lv_smp_wave_rect(&wx, &wy, &ww, &wh);
    vg_round(wx, wy, ww, wh, 6, UTROUGH);
    uint32_t view = lv_smp_view_start(), span = lv_smp_view_span();
    uint32_t t0 = (uint32_t)lv_clamp(TSEL->p[P_E5], 0, 100) * 65535u / 100u;
    uint32_t t1 = (uint32_t)lv_clamp(TSEL->p[P_E6], 0, 100) * 65535u / 100u;
    if (t1 <= t0) t1 = 65535u;
    uint32_t zi = lv_smp_show_zone();
    lv_wave_load(zi);
    int mid = wy + wh / 2;
    vg_line((float)wx, (float)mid, (float)(wx + ww - 1), (float)mid, 1.0f, USEP);
    uint32_t cols = 128u;
    int bw = (ww - 2) / (int)cols;
    if (bw < 1) bw = 1;
    for (uint32_t c = 0; c < cols; c++) {
        uint32_t n0 = view + (uint32_t)(((uint64_t)c * span) / cols);
        uint32_t n1 = view + (uint32_t)(((uint64_t)(c + 1u) * span) / cols);
        int b0 = (int)(((uint64_t)n0 * 128u) >> 16);
        int b1 = (int)(((uint64_t)n1 * 128u) >> 16);
        if (b0 > 127) b0 = 127;
        if (b1 <= b0) b1 = b0 + 1;
        if (b1 > 128) b1 = 128;
        int16_t mn = 32767, mx = -32768;
        for (int b = b0; b < b1; b++) {
            if (lv_wave_mn[b] < mn) mn = lv_wave_mn[b];
            if (lv_wave_mx[b] > mx) mx = lv_wave_mx[b];
        }
        if (mn == 32767) { mn = 0; mx = 0; }
        int y0 = mid - (int)((int32_t)mx * ((wh / 2 - 9)) / 32768);
        int y1 = mid - (int)((int32_t)mn * ((wh / 2 - 9)) / 32768);
        int hh = y1 - y0; if (hh < 1) hh = 1;
        if (y0 < wy) y0 = wy; if (y0 + hh > wy + wh) hh = wy + wh - y0;
        uint32_t bc = (n1 > t0 && n0 < t1) ? ecol : vg_mix(UBG, ecol, 0.34f);
        int xx = wx + 1 + (int)c * bw;
        vg_rect(xx, y0, bw > 1 ? bw - 1 : 1, hh, bc);
    }
    /* dim regions outside trim */
    int x0 = lv_smp_norm_x(t0, view, span), x1 = lv_smp_norm_x(t1, view, span);
    if (t0 > view) {
        int lw = x0 - wx > 0 ? lv_clamp(x0 - wx, 0, ww) : 0;
        if (lw > 0) vg_rect_a(wx, wy, lw, wh, 0x000000, 0.48f);
    }
    if (t1 < view + span) {
        int rx = lv_clamp(x1 - wx, 0, ww);
        if (rx < ww) vg_rect_a(wx + rx, wy, ww - rx, wh, 0x000000, 0.48f);
    }
    /* slice markers + drag handles (cyan) */
    int ns = lv_clamp((int)u->nsl, 1, (int)SMP_UI_SLICES);
    for (int i = 1; i < ns; i++) {
        uint32_t cut = u->cut[i];
        if (cut < view || cut > view + span) continue;
        int sx = lv_smp_norm_x(cut, view, span);
        vg_line((float)sx, (float)wy, (float)sx, (float)(wy + wh), 1.6f, 0x00E5FF);
        vg_round(sx - 4, wy + wh - 9, 8, 8, 2, 0x00E5FF);
        vg_frame(sx - 4, wy + wh - 9, 8, 8, 1, 0xFFFFFF);
    }
    /* trim handles (yellow) */
    if (t0 >= view && t0 <= view + span) {
        vg_line((float)x0, (float)wy, (float)x0, (float)(wy + wh), 3.0f, UYELLOW);
        vg_tri((float)(x0 - 5), (float)wy, (float)(x0 + 5), (float)wy, (float)x0, (float)(wy + 8), UYELLOW);
    }
    if (t1 >= view && t1 <= view + span) {
        vg_line((float)x1, (float)wy, (float)x1, (float)(wy + wh), 3.0f, UYELLOW);
        vg_tri((float)(x1 - 5), (float)wy, (float)(x1 + 5), (float)wy, (float)x1, (float)(wy + 8), UYELLOW);
    }
    /* scrub playhead handle (SCRUB mode) */
    if (mode == SMP_SCRUB) {
        uint32_t sp = (uint32_t)lv_clamp((int)u->scrub, 0, 100);
        uint32_t sn = t0 + (uint32_t)(((uint64_t)(t1 - t0) * sp) / 100u);
        int hx = lv_smp_norm_x(sn, view, span);
        if (hx < wx + 8) hx = wx + 8;
        if (hx > wx + ww - 9) hx = wx + ww - 9;
        int hy = wy + wh - 12;
        vg_line((float)hx, (float)wy, (float)hx, (float)(wy + wh), 1.6f, 0xFFFFFF);
        vg_circle((float)hx, (float)hy, 7.5f, 0xFFFFFF);
        vg_circle((float)hx, (float)hy, 5.0f, col);
    }
    vg_frame(wx, wy, ww, wh, 1, USEP);
    if (lv_rec_busy()) {
        uint32_t cnt = lv_rec_count();
        int by = wy + wh - 18;
        vg_round(wx + 2, by, ww - 4, 16, 3, 0x0A0812);
        int fw = (int)((uint64_t)cnt * (uint32_t)(ww - 6) / LV_REC_MAX_SAMPLES);
        if (fw > 0) vg_round(wx + 3, by + 1, fw > ww - 6 ? ww - 6 : fw, 14, 3, 0x5A1030);
        {
            char b[48]; b[0] = 0;
            if (!lv_rec_saw_input()) lv_str_cat(b, sizeof b, "WAITING FOR INPUT - TAP AUDIO INPUT TOP BAR");
            else {
                lv_str_cat(b, sizeof b, lv_rec_recording() ? "REC " : "STOPPING ");
                char t[4]; lv_smp_bank_slot_label(t, sizeof t, lv_smp_bank, lv_smp_rec_slot);
                lv_str_cat(b, sizeof b, t);
                lv_str_cat(b, sizeof b, " ");
                lv_fmt_seconds(b, sizeof b, cnt);
                lv_str_cat(b, sizeof b, " / 45s");
            }
            vg_text(b, wx + ww / 2, by + 1, VG_SMALL, lv_rec_saw_input() ? 0xFFFFFF : UYELLOW, VG_CENTER);
            if (lv_rec_saw_input()) {
                uint32_t lvl = lv_rec_level_get();
                int lit = (int)((lvl * 8u) / 32767u);
                if (lit > 8) lit = 8;
                int mx0 = wx + ww - 64;
                for (int k = 0; k < 8; k++) {
                    uint32_t c = k < 5 ? 0x39FF88 : (k < 7 ? 0xFFE600 : 0xFF2A55);
                    vg_round(mx0 + k * 7, by + 2, 5, 12, 1, k < lit ? c : UCELL2);
                }
            }
        }
    }
    /* footer: values + hints */
    {
        char b[48], t[8]; b[0] = 0;
        lv_str_cat(b, sizeof b, "TRIM "); vg_itoa(TSEL->p[P_E5], t); lv_str_cat(b, sizeof b, t);
        lv_str_cat(b, sizeof b, "-"); vg_itoa(TSEL->p[P_E6], t); lv_str_cat(b, sizeof b, t); lv_str_cat(b, sizeof b, "%");
        lv_str_cat(b, sizeof b, "  SLICES "); vg_itoa(ns, t); lv_str_cat(b, sizeof b, t);
        lv_str_cat(b, sizeof b, "  SCRUB "); vg_itoa(u->scrub, t); lv_str_cat(b, sizeof b, t); lv_str_cat(b, sizeof b, "%");
        vg_text(b, VX0 + 10, VY0 + 160, VG_SMALL, UFG, VG_LEFT);
        vg_text(lv_is_chop_mode() ? "KEYS: SLICE" : "KEYS: PITCH",
                VX0 + VW0 - 10, VY0 + 160, VG_SMALL, UDIM, VG_RIGHT);
        vg_text("DRAG TRIM / SLICE / SCRUB HANDLES · PAN BODY · PINCH ZOOM",
                VCX, VY0 + 180, VG_SMALL, UMUTED, VG_CENTER);
        vg_text(lv_is_chop_mode() ? "PADS PLAY SLICES 1-16 · REC MIC / PLAY AUDITION"
                                  : "PADS PLAY SLICES · REC MIC / PLAY AUDITION",
                VCX, VY0 + 198, VG_SMALL, UMUTED, VG_CENTER);
    }
}

/* ---- FM-1 FX visualisations, adapted to the 410 x 218 visual cell ---- */
static uint32_t lv_rgb(int r, int g, int b)
{
    r = lv_clamp(r, 0, 255); g = lv_clamp(g, 0, 255); b = lv_clamp(b, 0, 255);
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}
static uint32_t lv_tone_rgb(uint32_t base, int32_t tone)
{
    int r = (int)((base >> 16) & 255u), g = (int)((base >> 8) & 255u), b = (int)(base & 255u);
    if (tone < 0) {
        int num = 64 + (tone * 36) / 64;
        if (num < 18) num = 18;
        r = r * num / 64; g = g * num / 64; b = b * num / 64;
    } else if (tone > 0) {
        r += (255 - r) * tone / 64;
        g += (255 - g) * tone / 64;
        b += (255 - b) * tone / 64;
    }
    return lv_rgb(r, g, b);
}
static uint32_t lv_isqrt_u32(uint32_t n)
{
    uint32_t root = 0, bit = 1u << 30;
    while (bit > n) bit >>= 2;
    while (bit) {
        if (n >= root + bit) { n -= root + bit; root = (root >> 1) + bit; }
        else root >>= 1;
        bit >>= 2;
    }
    return root;
}

/* REVERB: the FM-1 cave – roof scales with SIZE, stalactites with DAMP, colour with TONE/type,
   twinkling crystals in SPACE, type badge in the corner. */
static void lv_draw_fx_reverb(void)
{
    int32_t rtype = lv_clamp(song.g[G_RTYPE], 0, 3);
    int32_t size = lv_clamp(song.g[G_RSIZE], 0, 127);
    int32_t damp = lv_clamp(song.g[G_RDAMP], 0, 127);
    int32_t tone = lv_clamp(song.g[G_RTONE], -64, 63);
    static const uint32_t BASE[4] = { 0xFFB300, 0x00FFD1, 0xFF2A55, 0xD946FF };
    uint32_t col = lv_tone_rgb(BASE[rtype], tone);
    uint32_t dim_col = lv_tone_rgb(BASE[rtype], -50);
    uint32_t dark_fill = lv_tone_rgb(BASE[rtype], -60);
    const int32_t xc = VCX, y_floor = VY1 - 12;
    const int32_t r_cave = 64 + (size * 136) / 127;
    const int32_t h_cave = 32 + (size * 108) / 127;
    const int32_t y_min = VY0 + 16;
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    int32_t prev_x = xc - r_cave, prev_y = y_floor;
    for (int32_t x = xc - r_cave; x <= xc + r_cave; x += 2) {
        int32_t dx = x - xc, num = r_cave * r_cave - dx * dx;
        if (num < 0) num = 0;
        int32_t arch_h = (int32_t)lv_isqrt_u32((uint32_t)num) * h_cave / r_cave;
        int32_t rough = ((((x * 37) ^ 0x55) & 7) - 3) * 3 / 4;
        int32_t y_roof = y_floor - arch_h + rough;
        if (y_roof < y_min) y_roof = y_min;
        if (y_roof > y_floor) y_roof = y_floor;
        if (y_floor > y_roof) vg_rect(x, y_roof, 2, y_floor - y_roof, dark_fill);
        if (x > xc - r_cave) vg_line((float)prev_x, (float)prev_y, (float)x, (float)y_roof, 3.0f, col);
        prev_x = x; prev_y = y_roof;
    }
    vg_line((float)(xc - r_cave - 4), (float)y_floor, (float)(xc + r_cave + 4), (float)y_floor, 2.2f, dim_col);
    for (int32_t rx = xc - r_cave + 14; rx <= xc + r_cave - 14; rx += 26) {
        vg_line((float)(rx - 4), (float)y_floor, (float)rx, (float)(y_floor - 4), 1.8f, dim_col);
        vg_line((float)rx, (float)(y_floor - 4), (float)(rx + 4), (float)y_floor, 1.8f, dim_col);
    }
    int32_t nstals = 2 + (damp * 11) / 127;
    int32_t span = (r_cave * 15) / 10;
    int32_t step = span / (nstals + 1);
    for (int32_t s = 0; s < nstals; s++) {
        int32_t sx = xc - span / 2 + (s + 1) * step;
        int32_t dx = sx - xc, num = r_cave * r_cave - dx * dx;
        if (num < 0) num = 0;
        int32_t arch_h = (int32_t)lv_isqrt_u32((uint32_t)num) * h_cave / r_cave;
        int32_t sy = y_floor - arch_h;
        if (sy < y_min + 6) sy = y_min + 6;
        int32_t slen = 10 + ((s * 7 + 13) % 16);
        if (sy + slen > y_floor - 4) slen = y_floor - 4 - sy;
        if (slen < 3) slen = 3;
        vg_line((float)(sx - 3), (float)sy, (float)sx, (float)(sy + slen), 2.2f, col);
        vg_line((float)(sx + 3), (float)sy, (float)sx, (float)(sy + slen), 2.2f, col);
        vg_line((float)(sx - 2), (float)sy, (float)(sx + 2), (float)sy, 1.8f, col);
    }
    if (rtype == 3) {
        static const int8_t CX_OFF[10] = {-38, -25, -15, -6, 4, 12, 22, 32, -45, 42};
        static const int8_t CY_OFF[10] = {18, 12, 22, 14, 20, 15, 24, 18, 30, 28};
        uint32_t frame = fm1_ms / 50u;
        uint32_t c_cyan = lv_rgb(0, 240, 255), c_white = 0xFFFFFF;
        for (int32_t k = 0; k < 10; k++) {
            int32_t kx = xc + (CX_OFF[k] * r_cave) / 60;
            int32_t ky = y_floor - h_cave + CY_OFF[k] * 2;
            if (ky >= y_floor - 4) ky = y_floor - 6;
            if (ky < y_min + 2) ky = y_min + 2;
            uint32_t tw = (frame / 4u + (uint32_t)k * 3u) & 7u;
            uint32_t cc = (tw == 0 || tw == 1) ? c_white : (tw == 2 || tw == 3) ? c_cyan : dim_col;
            vg_rect(kx - 2, ky, 5, 1, cc);
            vg_rect(kx, ky - 2, 1, 5, cc);
        }
    }
    const char *tname = N_RTYPE[rtype];
    vg_round(VX0 + 10, VY0 + 10, 56, 20, 4, col);
    vg_text(tname, VX0 + 38, VY0 + 12, VG_MED, 0x05050A, VG_CENTER);
}

/* CHORUS: FM-1 singing face(s) and animated sine wave */
static void lv_draw_fx_chorus(void)
{
    int32_t rate = lv_clamp(song.g[G_CRATE], 0, 127);
    int32_t depth = lv_clamp(song.g[G_CDEPTH], 0, 127);
    int32_t tone = lv_clamp(song.g[G_CTONE], -64, 63);
    int32_t voices = lv_clamp(song.g[G_CVOICE], 0, 3) + 1;
    int32_t u = lv_clamp(tone + 64, 0, 127);
    int32_t r = 248 - (u * 200) / 127;
    int32_t g = (u < 64) ? 24 + (u * 40) / 64 : 64 + ((u - 64) * 80) / 63;
    int32_t b = 48 + (u * 200) / 127;
    uint32_t col = lv_rgb(r, g, b);
    uint32_t dim_col = lv_tone_rgb(col, -40);
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    const int32_t x0 = VX0 + 74, y0 = VY0 + 106, R = 44;
    for (int32_t v = voices - 1; v >= 1; v--) {
        int32_t vx = x0 - v * 18, vy = y0 - v * 8;
        uint32_t vcol = lv_tone_rgb(col, -25 - v * 14);
        int32_t prev_vx = 0, prev_vy = 0;
        for (int32_t a = 0; a <= 360; a += 10) {
            uint32_t ph = (uint32_t)a * 0x01249249u;
            int32_t px = vx + (osc_sine(ph) * R >> 15);
            int32_t py = vy + (osc_sine(ph + 0x40000000u) * R >> 15);
            if (a > 0) vg_line((float)prev_vx, (float)prev_vy, (float)px, (float)py, 2.4f, vcol);
            prev_vx = px; prev_vy = py;
        }
    }
    vg_circle((float)x0, (float)y0, (float)R, UCELL);
    int32_t prev_fx = 0, prev_fy = 0;
    for (int32_t a = 0; a <= 360; a += 10) {
        uint32_t ph = (uint32_t)a * 0x01249249u;
        int32_t px = x0 + (osc_sine(ph) * R >> 15);
        int32_t py = y0 + (osc_sine(ph + 0x40000000u) * R >> 15);
        if (a > 0) vg_line((float)prev_fx, (float)prev_fy, (float)px, (float)py, 3.4f, col);
        prev_fx = px; prev_fy = py;
    }
    int32_t ex1 = x0 - 17, ex2 = x0 + 17, ey = y0 - 13;
    vg_line((float)(ex1 - 8), (float)(ey + 4), (float)ex1, (float)(ey - 4), 3.0f, col);
    vg_line((float)ex1, (float)(ey - 4), (float)(ex1 + 8), (float)(ey + 4), 3.0f, col);
    vg_line((float)(ex2 - 8), (float)(ey + 4), (float)ex2, (float)(ey - 4), 3.0f, col);
    vg_line((float)ex2, (float)(ey - 4), (float)(ex2 + 8), (float)(ey + 4), 3.0f, col);
    int32_t mx0 = x0, my0 = y0 + 12, mrx = 10, mry = 16;
    for (int32_t my = -mry; my <= mry; my++) {
        int32_t num = mry * mry - my * my;
        if (num < 0) continue;
        int32_t mw = (int32_t)lv_isqrt_u32((uint32_t)num) * mrx / mry;
        vg_line((float)(mx0 - mw), (float)(my0 + my), (float)(mx0 + mw), (float)(my0 + my), 1.2f, UCELL);
    }
    int32_t prev_mx = 0, prev_my = 0;
    for (int32_t a = 0; a <= 360; a += 15) {
        uint32_t ph = (uint32_t)a * 0x01249249u;
        int32_t px = mx0 + (osc_sine(ph) * mrx >> 15);
        int32_t py = my0 + (osc_sine(ph + 0x40000000u) * mry >> 15);
        if (a > 0) vg_line((float)prev_mx, (float)prev_my, (float)px, (float)py, 3.0f, col);
        prev_mx = px; prev_my = py;
    }
    vg_line((float)(mx0 - 5), (float)(my0 + 10), (float)(mx0 + 5), (float)(my0 + 10), 2.4f, dim_col);
    int32_t x_start = VX0 + 160, x_end = VX0 + VW0 - 12;
    int32_t wave_w = x_end - x_start;
    int32_t amp = 7 + (depth * 58) / 127;
    uint32_t step_min = 0xFFFFFFFFu / (uint32_t)wave_w;
    uint32_t step_max = step_min * 10u;
    uint32_t lfo_inc = step_min + (uint32_t)(((uint64_t)(step_max - step_min) * (uint32_t)rate) / 127u);
    uint32_t ph_anim = (uint32_t)fm1_ms * 0x00800000u;
    int32_t prev_wx = x_start, prev_wy = y0;
    for (int32_t x = x_start; x <= x_end; x++) {
        uint32_t ph = ph_anim + (uint32_t)(x - x_start) * lfo_inc;
        int32_t rel = x - x_start;
        int32_t cur_amp = rel < 16 ? (amp * rel) / 16 : amp;
        int32_t wy = y0 + (osc_sine(ph) * cur_amp >> 15);
        if (x > x_start) vg_line((float)prev_wx, (float)prev_wy, (float)x, (float)wy, 3.0f, col);
        prev_wx = x; prev_wy = wy;
    }
    char vb[16]; vb[0] = (char)('0' + voices);
    lv_str_cpy(vb + 1, 14, voices == 1 ? " VOICE" : " VOICES");
    vg_round(VX0 + 10, VY0 + 10, 74, 20, 4, col);
    vg_text(vb, VX0 + 47, VY0 + 12, VG_MED, 0x05050A, VG_CENTER);
}

/* DELAY: bouncing trampoline line and dots */
static void lv_draw_fx_delay(void)
{
    int32_t time_val = lv_clamp(song.g[G_DTIME], 0, 102);
    int32_t fdbk = lv_clamp(song.g[G_DFDBK], 0, 120);
    int32_t tape = lv_clamp(song.g[G_DCOLOR], 0, 127);
    int32_t cross = lv_clamp(song.g[G_DMIX], 0, 127);
    uint32_t col_tramp = 0xFFB300, col_dot = 0x39FF88, col_core = 0xFFFFFF;
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    const int32_t xc = VCX, yc = VY0 + VH0 / 2;
    int32_t half_len = 80 - (cross * 22) / 127;
    int32_t thickness = 1 + (tape * 3) / 127;
    int32_t wobble_amp = (tape * 6) / 127;
    int32_t n_dots = 1 + (fdbk * 15) / 120;
    if (n_dots > 16) n_dots = 16;
    int32_t sin_t = (cross * 23170) / 127;
    int32_t cos_t = 32768 - (cross * 9598) / 127;
    int32_t n_lines = (cross > 4) ? 2 : 1;
    uint32_t frame = (uint32_t)fm1_ms / 16u;
    for (int32_t l = 0; l < n_lines; l++) {
        int32_t s_ang = (l == 0) ? sin_t : -sin_t;
        int32_t prev_x = xc, prev_y = yc;
        int32_t first = 1;
        for (int32_t u = -half_len; u <= half_len; u += 2) {
            int32_t wob = 0;
            if (wobble_amp > 0)
                wob = (osc_sine((uint32_t)((int32_t)u * 0x01800000) + frame * 0x04000000u) * wobble_amp) >> 15;
            int32_t ox = (u * cos_t - wob * s_ang) >> 15;
            int32_t oy = (u * s_ang + wob * cos_t) >> 15;
            int32_t x = xc + (int32_t)(ox * 1.75f);
            int32_t y = yc + (int32_t)(oy * 1.05f);
            if (!first) vg_line((float)prev_x, (float)prev_y, (float)x, (float)y, (float)thickness + 1.6f, col_tramp);
            if (first) { vg_rect(x - 3, y - 3, 6, 6, UCELL2); first = 0; }
            prev_x = x; prev_y = y;
        }
        vg_rect(prev_x - 3, prev_y - 3, 6, 6, UCELL2);
        uint32_t bounce_inc = ((uint32_t)(105 - time_val) * 0x00800000u) + 0x01000000u;
        int32_t bounce_h = 22;
        for (int32_t d = 0; d < n_dots; d++) {
            int32_t u_dot = (n_dots == 1) ? 0 : (-half_len * 7 / 10 + (d * (half_len * 14 / 10)) / (n_dots - 1));
            uint32_t phase = frame * bounce_inc + (uint32_t)((0x100000000ULL * (uint64_t)d) / (uint64_t)n_dots);
            int32_t h = (osc_sine(phase) * bounce_h) >> 15;
            if (h < 0) h = -h;
            int32_t dx = (u_dot * cos_t - h * s_ang) >> 15;
            int32_t dy = (u_dot * s_ang - h * cos_t) >> 15;
            int32_t dot_x = xc + (int32_t)(dx * 1.75f);
            int32_t dot_y = yc + (int32_t)(dy * 1.05f);
            if (dot_x < VX0 + 10) dot_x = VX0 + 10; if (dot_x > VX0 + VW0 - 10) dot_x = VX0 + VW0 - 10;
            if (dot_y < VY0 + 10) dot_y = VY0 + 10; if (dot_y > VY1 - 10) dot_y = VY1 - 10;
            int32_t bx = xc + (int32_t)(((u_dot * cos_t) >> 15) * 1.75f);
            int32_t by = yc + (int32_t)(((u_dot * s_ang) >> 15) * 1.05f);
            vg_rect(bx - 1, by - 1, 2, 2, UCELL2);
            vg_rect(dot_x - 2, dot_y - 3, 4, 6, col_dot);
            vg_rect(dot_x - 3, dot_y - 2, 6, 4, col_dot);
            vg_rect(dot_x - 1, dot_y - 1, 2, 2, col_core);
        }
    }
    vg_round(VX0 + 10, VY0 + 10, 56, 20, 4, col_tramp);
    vg_text("ECHO", VX0 + 38, VY0 + 12, VG_MED, 0x05050A, VG_CENTER);
}

static void lv_draw_fx_sidechain(void)
{
    uint32_t col = lv_page_col();
    int32_t rel = lv_clamp(song.sc[0], 10, 100);
    int32_t atk = lv_clamp(song.sc[1], 0, 50);
    uint32_t src = (uint32_t)song.sc[3] & 3u;
    int32_t live_env = fx_sidechain_env();
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    char sb[24]; sb[0] = 0;
    lv_str_cat(sb, sizeof sb, "SRC  ");
    lv_str_cat(sb, sizeof sb, N_SCSRC[src]);
    int bw = vg_text_width(sb, VG_MED) + 26;
    vg_round(VX0 + 10, VY0 + 10, bw, 20, 4, UACC);
    vg_text(sb, VX0 + 10 + bw / 2, VY0 + 12, VG_MED, 0x05050A, VG_CENTER);
    vg_text("DUCKING ENVELOPE", VX0 + 12, VY0 + 34, VG_SMALL, UDIM, VG_LEFT);
    int x0 = VX0 + 16, w = VW0 - 86, y_top = VY0 + 52, h_area = VH0 - 72;
    vg_line((float)x0, (float)y_top, (float)(x0 + w), (float)y_top, 1.4f, USEP);
    vg_text("0dB", x0 + w - 4, y_top - 16, VG_SMALL, UDIM, VG_RIGHT);
    int duck_dip = (h_area * 115) / 128;
    vg_line((float)x0, (float)(y_top + duck_dip), (float)(x0 + w), (float)(y_top + duck_dip), 1.4f, USEP);
    int atk_w = 4 + (atk * 52) / 50;
    int rel_w = 40 + (rel * (w - atk_w - 60)) / 100;
    if (rel_w > w - atk_w - 12) rel_w = w - atk_w - 12;
    int px = x0, py = y_top;
    for (int x = 0; x < w; x += 2) {
        int y;
        if (x <= 4) y = y_top;
        else if (x <= 4 + atk_w) {
            int prog = ((x - 4) << 8) / (atk_w > 0 ? atk_w : 1);
            y = y_top + ((duck_dip * prog) >> 8);
        } else if (x <= 4 + atk_w + rel_w) {
            int dx = x - (4 + atk_w), rem = rel_w - dx;
            int curve = (rem * rem) / (rel_w > 0 ? rel_w : 1);
            y = y_top + (duck_dip * curve) / (rel_w > 0 ? rel_w : 1);
        } else y = y_top;
        if (x > 0) vg_line((float)px, (float)py, (float)(x0 + x), (float)y, 3.0f, col);
        px = x0 + x; py = y;
    }
    int mx = VX0 + VW0 - 44, mw = 22;
    vg_round(mx, y_top, mw, h_area, 5, UTROUGH);
    int gr = (live_env * h_area) >> 15;
    if (gr > h_area) gr = h_area;
    if (gr > 1) vg_round(mx, y_top, mw, gr, 5, UGREEN);
    vg_text("GR", mx + mw / 2, y_top - 18, VG_SMALL, UDIM, VG_CENTER);
}

/* ---- ARP multi-lane 7 x 16 sequencer geometry ---- */
static const uint32_t LV_ARP_LANE_RGB[7] = {0x7C4DFF, 0xD500F9, 0x00E676, 0x00B0FF,
                                            0xFFB300, 0xFF6D00, 0xFF1744};
static const char *const LV_ARP_LANE_NAME[7] = {"+3", "+2", "+1", "Rt", "-1", "-2", "-3"};
static void lv_arp_cell_rect(int lane, int step, int *x, int *y, int *w, int *h)
{
    *x = VX0 + 42 + step * 22 + 1;
    *y = VY0 + 56 + lane * 22 + 1;
    *w = 20; *h = 20;
}
static int lv_arp_cell_hit(int x, int y, int *lane, int *step)
{
    if (x < VX0 + 42 || y < VY0 + 56) return 0;
    int c = (x - (VX0 + 42)) / 22, r = (y - (VY0 + 56)) / 22;
    if (c < 0 || c >= 16 || r < 0 || r >= 7) return 0;
    *lane = r; *step = c;
    return 1;
}
static void lv_arp_toggle(int lane, int step)
{
    if (lane < 0 || lane >= 7 || step < 0 || step >= 16) return;
    TSEL->arp_pat[step] ^= (uint8_t)(1u << lane);
    if (!TSEL->p[P_AMODE]) TSEL->p[P_AMODE] = 1;   /* first lane tap enables UP arp */
}
static void lv_draw_arp_lanes(void)
{
    uint32_t col = lv_page_col();
    int mode = lv_clamp(TSEL->p[P_AMODE], 0, (int)(sizeof N_AMODE / sizeof N_AMODE[0]) - 1);
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    vg_text("ARP LANES", VX0 + 10, VY0 + 6, VG_MED, col, VG_LEFT);
    {
        char mb[32]; mb[0] = 0; lv_str_cat(mb, sizeof mb, "MODE ");
        lv_str_cat(mb, sizeof mb, N_AMODE[mode]);
        vg_text(mb, VX0 + VW0 - 10, VY0 + 8, VG_SMALL, mode ? UFG : UDIM, VG_RIGHT);
    }
    {
        char ab[40], t[8]; ab[0] = 0;
        lv_str_cat(ab, sizeof ab, "A STRUM "); vg_itoa(lv_clamp((int)TSEL->arp_strum, 0, 100), t); lv_str_cat(ab, sizeof ab, t); lv_str_cat(ab, sizeof ab, "%");
        lv_str_cat(ab, sizeof ab, "  B PROB "); vg_itoa(lv_clamp((int)TSEL->p[P_APROB] * 100 / 127, 0, 100), t); lv_str_cat(ab, sizeof ab, t); lv_str_cat(ab, sizeof ab, "%");
        vg_text(ab, VX0 + 10, VY0 + 26, VG_SMALL, UDIM, VG_LEFT);
        if (mode == 0) vg_text("TAP CELL = ENABLE UP", VX0 + VW0 - 10, VY0 + 26, VG_SMALL, UYELLOW, VG_RIGHT);
    }
    for (int c = 0; c < 16; c += 4) {
        char t[4]; vg_itoa(c + 1, t);
        int x = VX0 + 42 + c * 22 + 10;
        vg_text(t, x, VY0 + 42, VG_SMALL, (c == 0) ? UFG : UMUTED, VG_CENTER);
    }
    int cur = song.playing ? (int)(TSEL->arp_pstep & 15) : -1;
    for (int lane = 0; lane < 7; lane++) {
        uint32_t lc = LV_ARP_LANE_RGB[lane];
        vg_text(LV_ARP_LANE_NAME[lane], VX0 + 22, VY0 + 56 + lane * 22 + 3, VG_BOLD, lc, VG_CENTER);
        for (int c = 0; c < 16; c++) {
            int x, y, w, h; lv_arp_cell_rect(lane, c, &x, &y, &w, &h);
            int on = (TSEL->arp_pat[c] & (1u << lane)) != 0;
            uint32_t bg = on ? lc : ((c & 3) == 0 ? USEP : UCELL2);
            vg_round(x, y, w, h, 3, bg);
            if (c == cur) vg_frame(x, y, w, h, 2, 0xFFFFFF);
        }
    }
}

static const char *const LV_PERF_FX_NAME[PF_M1] = {
    "RPT 1/8", "RPT 1/16", "RPT 1/32", "REVERSE", "LPF", "HPF", "TAPE",
    "FREEZE", "OCT +", "OCT -", "FLANGE", "PHASER", "REV THR", "ECHO THR", "GRAIN"
};

static void lv_draw_macro_dest_row(int m, int slot, int rx, int ry, int rw, int rh, int active)
{
    macro_t *mc = lv_patch_macro(m);
    macro_dest_t *dst = &mc->dest[slot & 1];
    uint32_t col = LV_PATCH_RGB;
    vg_round(rx, ry, rw, rh, 4, active ? UCELL2 : USEP);
    if (active) vg_frame(rx, ry, rw, rh, 1, col);
    char pb[3] = {'P', (char)('1' + (slot & 1)), 0};
    vg_text(pb, rx + 4, ry + 5, VG_SMALL, active ? UFG : UDIM, VG_LEFT);
    if (!dst->dest) {
        vg_text("OFF", rx + 28, ry + 4, VG_SMALL, UMUTED, VG_LEFT);
        vg_text("0%", rx + rw - 5, ry + 5, VG_SMALL, UMUTED, VG_RIGHT);
        return;
    }
    uint32_t ecol; char tb[4]; const char *dn;
    if (dst->dest == MACRO_DEST_MFILTER) {
        ecol = UACC; tb[0] = 'M'; tb[1] = 'S'; tb[2] = 'T'; tb[3] = 0;
        dn = macro_dest_name(0, MACRO_DEST_MFILTER);
    } else {
        int trk = (int)(dst->trk % NTRK);
        ecol = lv_eng_col(lv_eng_of(trk));
        tb[0] = 'T'; tb[1] = (char)('1' + trk); tb[2] = 0;
        dn = macro_dest_name((uint8_t)trk, dst->dest);
    }
    vg_round(rx + 26, ry + 3, 24, 15, 3, ecol);
    vg_text(tb, rx + 38, ry + 4, VG_SMALL, 0x05050A, VG_CENTER);
    vg_text(dn, rx + 56, ry + 3, VG_MED, ecol, VG_LEFT);
    int pct = (int)dst->amt * 100 / 63;
    char ab[16];
    if (pct > 0) { ab[0] = '+'; vg_itoa(pct, ab + 1); }
    else vg_itoa(pct, ab);
    lv_str_cat(ab, sizeof ab, "%");
    vg_text(ab, rx + rw - 5, ry + 4, VG_SMALL, dst->amt > 0 ? ecol : (dst->amt < 0 ? URED : UMUTED), VG_RIGHT);
}

static void lv_draw_patch(void)
{
    uint32_t col = LV_PATCH_RGB;
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    if (!lv_patch_edit) {
        vg_text("PATCH", VX0 + 10, VY0 + 6, VG_MED, col, VG_LEFT);
        vg_text("K1-K4 = MACRO 1-4 VALUES", VX0 + VW0 - 10, VY0 + 7, VG_SMALL, UMUTED, VG_RIGHT);
        for (int m = 0; m < LV_PATCH_MACROS; m++) {
            macro_t *mc = lv_patch_macro(m);
            int cx, cy, cw, ch;
            lv_macro_card_rect(m, &cx, &cy, &cw, &ch);
            vg_round(cx, cy, cw, ch, 7, UCELL2);
            vg_frame(cx, cy, cw, ch, 1, vg_mix(UCELL, col, 0.35f));
            char b[24]; b[0] = 0;
            lv_str_cat(b, sizeof b, "MACRO ");
            char mb[4]; vg_itoa(m + 1, mb); lv_str_cat(b, sizeof b, mb);
            vg_text(b, cx + 8, cy + 4, VG_MED, col, VG_LEFT);
            char vb[8]; vg_itoa(lv_clamp(mc->val, 0, 127), vb);
            vg_text(vb, cx + cw - 8, cy + 4, VG_MED, UFG, VG_RIGHT);
            vg_round(cx + 8, cy + 19, cw - 16, 3, 2, UTROUGH);
            int vw = lv_clamp((int)mc->val, 0, 127) * (cw - 16) / 127;
            if (vw > 0) vg_round(cx + 8, cy + 19, vw, 3, 2, col);
            for (int slot = 0; slot < LV_PATCH_DESTS; slot++) {
                int rx, ry, rw, rh;
                lv_macro_row_rect(m, slot, &rx, &ry, &rw, &rh);
                lv_draw_macro_dest_row(m, slot, rx, ry, rw, rh, 0);
            }
        }
        vg_text("TAP A DESTINATION TO EDIT · 2 DESTS PER MACRO", VCX, VY0 + 195, VG_SMALL, UMUTED, VG_CENTER);
        return;
    }
    macro_t *mc = lv_patch_macro(lv_macro_edit);
    char hb[48]; hb[0] = 0;
    lv_str_cat(hb, sizeof hb, "EDIT MACRO ");
    char nb[8]; vg_itoa(lv_macro_edit + 1, nb); lv_str_cat(hb, sizeof hb, nb);
    lv_str_cat(hb, sizeof hb, " · VAL "); vg_itoa(lv_clamp(mc->val, 0, 127), nb); lv_str_cat(hb, sizeof hb, nb);
    vg_text(hb, VX0 + 10, VY0 + 7, VG_MED, col, VG_LEFT);
    int bx, by, bw, bh;
    lv_macro_back_rect(&bx, &by, &bw, &bh);
    vg_round(bx, by, bw, bh, 4, UCELL2);
    vg_frame(bx, by, bw, bh, 1, col);
    vg_text("BACK", bx + bw / 2, by + 3, VG_SMALL, UFG, VG_CENTER);
    for (int slot = 0; slot < LV_PATCH_DESTS; slot++) {
        int sx, sy, sw, sh;
        lv_macro_slot_rect(slot, &sx, &sy, &sw, &sh);
        lv_draw_macro_dest_row((int)lv_macro_edit, slot, sx, sy, sw, sh, slot == (lv_macro_line & 1));
    }
    int slot = lv_macro_line & 1;
    macro_dest_t *adst = &mc->dest[slot];
    uint32_t sel = lv_macro_dest_sel(adst);
    char lb[48]; lb[0] = 0;
    lv_str_cat(lb, sizeof lb, "DEST LIST · P"); char pn[2] = {(char)('1' + slot), 0}; lv_str_cat(lb, sizeof lb, pn);
    vg_text(lb, VX0 + 10, VY0 + 73, VG_SMALL, col, VG_LEFT);
    {
        char cb[24]; cb[0] = 0;
        vg_itoa((int)sel + 1, cb); lv_str_cat(cb, sizeof cb, "/");
        char tt[8]; vg_itoa((int)LV_MACRO_CAT_N, tt); lv_str_cat(cb, sizeof cb, tt);
        vg_text(cb, VX0 + VW0 - 10, VY0 + 73, VG_SMALL, UMUTED, VG_RIGHT);
    }
    int lx, ly, lw, lh;
    lv_macro_list_rect(&lx, &ly, &lw, &lh);
    vg_round(lx, ly, lw, lh, 5, UTROUGH);
    uint32_t first = lv_macro_list_first(sel);
    for (int vis = 0; vis < 8; vis++) {
        uint32_t idx = first + (uint32_t)vis;
        if (idx >= LV_MACRO_CAT_N) break;
        int rx, ry, rw, rh;
        lv_macro_list_row_rect(vis, &rx, &ry, &rw, &rh);
        int isSel = (int)idx == (int)sel;
        if (isSel) {
            vg_round(rx + 1, ry + 1, rw - 2, rh - 1, 3, UCELL2);
            vg_frame(rx + 1, ry + 1, rw - 2, rh - 1, 1, col);
        }
        uint8_t trk = 0, dest = 0;
        lv_macro_cat_unpack(idx, &trk, &dest);
        if (!dest) {
            vg_text("OFF", rx + 8, ry + 1, VG_SMALL, isSel ? UFG : UDIM, VG_LEFT);
        } else if (dest == MACRO_DEST_MFILTER) {
            vg_round(rx + 5, ry + 1, 24, 11, 2, UACC);
            vg_text("MST", rx + 17, ry + 1, VG_SMALL, 0x05050A, VG_CENTER);
            vg_text("ALL", rx + 33, ry + 1, VG_SMALL, isSel ? UDIM : UMUTED, VG_LEFT);
            vg_text("MASTER FILTER", rx + 64, ry + 1, VG_SMALL, UACC, VG_LEFT);
        } else {
            uint32_t ecol = lv_eng_col(lv_eng_of(trk));
            vg_round(rx + 5, ry + 1, 24, 11, 2, ecol);
            char tkb[3] = {'T', (char)('1' + trk), 0};
            vg_text(tkb, rx + 17, ry + 1, VG_SMALL, 0x05050A, VG_CENTER);
            vg_text(lv_eng_short(lv_eng_of(trk)), rx + 33, ry + 1, VG_SMALL, isSel ? UDIM : UMUTED, VG_LEFT);
            const char *dn = macro_dest_name(trk, dest);
            vg_text(dn, rx + 64, ry + 1, VG_SMALL, ecol, VG_LEFT);
        }
    }
    vg_text("K1/K3 DEST · K2/K4 -/+ AMT · SHIFT: TRACK · TAP P1/P2", VCX, VY0 + 195, VG_SMALL, UMUTED, VG_CENTER);
}

static void lv_draw_perf(void)
{
    uint32_t col = LV_PERF_RGB;
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    vg_text("LIVE FX", VX0 + 12, VY0 + 8, VG_MED, col, VG_LEFT);
    vg_text("PAD MIRROR MODAL — use physical pads 1-16 or the LIV button / hold FX", VX0 + 12, VY0 + 32, VG_SMALL, UDIM, VG_LEFT);
    vg_text("K1-4: FILTER / CRUSH / THROW / DEPTH-GRAIN (live values, not saved)", VX0 + 12, VY0 + 54, VG_SMALL, UMUTED, VG_LEFT);
    vg_text("MOD: motion LFO + pad velocity / MIDI aftertouch -> filter, grain cloud, flanger/phaser", VX0 + 12, VY0 + 76, VG_SMALL, UMUTED, VG_LEFT);
    (void)col;
}

static void lv_draw_track_modal(void)
{
    int t = (int)song.sel;
    int byp = trk[t].bypass != 0;
    uint32_t ecol = byp ? UMUTED : lv_eng_col(lv_eng_of(t));
    uint32_t tcol = byp ? UMUTED : LV_TRK_RGB[t];
    uint32_t pc = lv_page_col();
    vg_rect_a(0, 0, 480, 288, 0x000000, 0.45f);
    vg_round(TM_X, TM_Y, TM_W, TM_H, 10, 0x0A0812);
    vg_frame(TM_X, TM_Y, TM_W, TM_H, 2, ecol);
    char b[40];
    b[0] = 0;
    lv_str_cat(b, sizeof b, t == NPART ? "DRUM TRACK" : "TRACK ");
    if (t != NPART) { char nb[4]; vg_itoa(t + 1, nb); lv_str_cat(b, sizeof b, nb); }
    vg_text(b, TM_X + 14, TM_Y + 9, VG_MED, ecol, VG_LEFT);
    const engine_t *e = ENGINES[lv_eng_of(t)];
    vg_text(e->name, TM_X + TM_W - 14, TM_Y + 8, VG_BIG, ecol, VG_RIGHT);
    vg_text("VOL", TM_X + 14, TM_Y + 35, VG_SMALL, UDIM, VG_LEFT);
    int vx, vy, vw, vh; lv_tm_vol_rect(&vx, &vy, &vw, &vh);
    vg_round(vx, vy, vw, vh, 4, UTROUGH);
    int lvl = lv_clamp(TSEL->p[P_LEVEL], 0, 127);
    vg_round(vx, vy, vw * lvl / 127, vh, 4, tcol);
    { char vb[8]; vg_itoa(lvl, vb); vg_text(vb, TM_X + TM_W - 14, TM_Y + 35, VG_MED, UFG, VG_RIGHT); }
    vg_text("PAN", TM_X + 14, TM_Y + 63, VG_SMALL, UDIM, VG_LEFT);
    int px, py, pw, ph; lv_tm_pan_rect(&px, &py, &pw, &ph);
    vg_round(px, py, pw, ph, 4, UTROUGH);
    vg_rect(px + pw / 2, py, 1, ph, UDIM);
    {
        int pan = lv_clamp(TSEL->p[P_PAN], -64, 63);
        int half = pw / 2;
        if (pan >= 0) vg_round(px + half, py, pan * half / 63, ph, 4, LV_KEY_RGB[2]);
        else vg_round(px + half - (-pan) * half / 64, py, (-pan) * half / 64, ph, 4, LV_KEY_RGB[2]);
        char pb[8]; if (pan > 0) { pb[0] = '+'; vg_itoa(pan, pb + 1); } else vg_itoa(pan, pb);
        vg_text(pb, TM_X + TM_W - 14, TM_Y + 63, VG_MED, UFG, VG_RIGHT);
    }
    int bx, by, bw, bh;
    lv_tm_prev_rect(&bx, &by, &bw, &bh);
    vg_round(bx, by, bw, bh, 5, UCELL2);
    vg_text("<", bx + bw / 2, by + 4, VG_MED, UFG, VG_CENTER);
    lv_tm_next_rect(&bx, &by, &bw, &bh);
    vg_round(bx, by, bw, bh, 5, UCELL2);
    vg_text(">", bx + bw / 2, by + 4, VG_MED, UFG, VG_CENTER);
    {
        int ex = TM_X + 54, ew = TM_W - 108, ey = TM_Y + 92, eh = 28;
        vg_round(ex, ey, ew, eh, 5, UCELL);
        vg_text(e->name, ex + ew / 2, ey + 5, VG_MED, ecol, VG_CENTER);
    }
    int mx, my, mw, mh;
    lv_tm_bypass_rect(&mx, &my, &mw, &mh);
    vg_round(mx, my, mw, mh, 5, byp ? UMUTED : UCELL2);
    if (byp) vg_frame(mx, my, mw, mh, 1, UFG);
    vg_text("BYPASS", mx + mw / 2, my + 5, VG_MED, byp ? 0x05050A : UFG, VG_CENTER);
    lv_tm_mute_rect(&mx, &my, &mw, &mh);
    int mu = TSEL->p[P_MUTE] != 0;
    vg_round(mx, my, mw, mh, 5, mu ? URED : UCELL2);
    vg_text("MUTE", mx + mw / 2, my + 5, VG_MED, mu ? 0x05050A : UFG, VG_CENTER);
    lv_tm_solo_rect(&mx, &my, &mw, &mh);
    int so = (lv_solo_mask >> t) & 1u;
    vg_round(mx, my, mw, mh, 5, so ? UYELLOW : UCELL2);
    vg_text("SOLO", mx + mw / 2, my + 5, VG_MED, so ? 0x05050A : UFG, VG_CENTER);
    lv_tm_close_rect(&mx, &my, &mw, &mh);
    vg_round(mx, my, mw, mh, 5, pc);
    vg_text("CLOSE", mx + mw / 2, my + 5, VG_MED, 0x05050A, VG_CENTER);
    {
        int presets = e->npresets;
        b[0] = 0; lv_str_cat(b, sizeof b, "PRESET ");
        if (presets) {
            const char *pn = (TSEL->preset < presets) ? e->presets[TSEL->preset].name : "-";
            lv_str_cat(b, sizeof b, pn);
        } else lv_str_cat(b, sizeof b, "-");
        vg_text(b, TM_X + 14, TM_Y + 170, VG_SMALL, UDIM, VG_LEFT);
        vg_text("DRAG BARS · < > ENGINE · RETURN CLOSE", TM_X + 14, TM_Y + 188, VG_SMALL, UMUTED, VG_LEFT);
    }
}

static void lv_draw_perf_modal(void)
{
    uint32_t col = LV_PERF_RGB;
    vg_rect_a(0, 0, 480, 288, 0x000000, 0.45f);
    vg_round(PM_X, PM_Y, PM_W, PM_H, 10, 0x0A0812);
    vg_frame(PM_X, PM_Y, PM_W, PM_H, 2, col);
    vg_text(lv_perf_bank ? "LIVE FX · TRACK MUTES" : "LIVE FX · PAD FX", PM_X + 10, PM_Y + 8, VG_MED, col, VG_LEFT);
    int cx, cy, cw, ch; lv_perf_close_rect(&cx, &cy, &cw, &ch);
    vg_round(cx, cy, cw, ch, 4, UCELL2);
    vg_text("X", cx + cw / 2, cy + 1, VG_MED, UFG, VG_CENTER);
    lv_perf_off_rect(&cx, &cy, &cw, &ch);
    vg_round(cx, cy, cw, ch, 4, URED);
    vg_text("OFF", cx + cw / 2, cy + 2, VG_BOLD, 0x05050A, VG_CENTER);
    uint32_t avail = perf_avail();
    for (int p = 0; p < 16; p++) {
        int x, y, w, h; lv_perf_pad_rect(p, &x, &y, &w, &h);
        uint32_t bg = UCELL2, fg = UFG;
        char l[12];
        l[0] = 0;
        int lit = 0;
        if (!lv_perf_bank) {
            if (p < (int)PF_M1) {
                int on = (int)((perf_latched >> p) & 1u), act = (int)((perf_act >> p) & 1u), ok = (int)((avail >> p) & 1u);
                lv_str_cpy(l, sizeof l, LV_PERF_FX_NAME[p]);
                bg = on ? col : (ok ? UCELL2 : USEP);
                fg = on ? 0x05050A : (ok ? UFG : UMUTED);
                lit = on;
                if (act && !on) { vg_frame(x, y, w, h, 1, col); }
            } else {
                lv_str_cpy(l, sizeof l, "MUTE >"); bg = UCELL2; fg = UYELLOW;
            }
        } else {
            if (p < NTRK) {
                l[0] = (char)('1' + p); l[1] = 0;
                int on = (int)((perf_latched >> (PF_M1 + p)) & 1u);
                bg = on ? URED : UCELL2; fg = on ? 0x05050A : LV_TRK_RGB[p]; lit = on;
            } else if (p == 15) {
                lv_str_cpy(l, sizeof l, "< FX"); bg = UCELL2; fg = UYELLOW;
            } else {
                lv_str_cpy(l, sizeof l, "--"); bg = USEP; fg = UMUTED;
            }
        }
        vg_round(x, y, w, h, 5, bg);
        char num[4]; vg_itoa(p + 1, num);
        vg_text(num, x + 4, y + 2, VG_SMALL, lit ? 0x05050A : UMUTED, VG_LEFT);
        vg_text(l, x + w / 2, y + 11, VG_BOLD, fg, VG_CENTER);
    }
    vg_text(lv_perf_bank ? "P1-8 MUTE · P16 FX · OFF · MOD V/AT"
                          : "P1-15 FX · P16 MUTE · OFF · MOD V/AT",
            VCX, PM_Y + PM_H - 18, VG_SMALL, UDIM, VG_CENTER);
}

static void lv_draw_mix_levels(void)
{
    uint32_t col = lv_page_col();
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    vg_text("MIXER · LEVELS", VX0 + 8, VY0 + 6, VG_SMALL, col, VG_LEFT);
    vg_text("TAP ROW: SELECT · M/S: MUTE/SOLO · A: TRACK", VX0 + VW0 - 8, VY0 + 7, VG_SMALL, UMUTED, VG_RIGHT);
    for (int t = 0; t < NTRK; t++) {
        int y = MIX_Y0 + t * MIX_STEP;
        int on = t == (int)song.sel, mu = trk[t].p[P_MUTE] != 0, byp = trk[t].bypass != 0;
        int so = (lv_solo_mask >> t) & 1u;
        uint32_t tc = byp ? UMUTED : LV_TRK_RGB[t], ec = byp ? UMUTED : lv_eng_col(lv_eng_of(t));
        vg_round(VX0 + 4, y, VW0 - 8, MIX_H - 2, 4, on ? UCELL2 : UCELL);
        if (on) vg_frame(VX0 + 4, y, VW0 - 8, MIX_H - 2, 1, tc);
        char l[2]; if (t == NPART) { l[0] = 'D'; l[1] = 0; } else { l[0] = (char)('1' + t); l[1] = 0; }
        vg_text(l, VX0 + 16, y + 2, VG_MED, byp ? UMUTED : (mu ? URED : ec), VG_CENTER);
        const engine_t *e = ENGINES[lv_eng_of(t)];
        vg_text(e->name, VX0 + 30, y + 4, VG_SMALL, (mu || byp) ? UMUTED : UFG, VG_LEFT);
        int lvl = trk[t].p[P_LEVEL];
        vg_round(VX0 + 116, y + 4, 150, 5, 2, UTROUGH);
        if (lvl > 0) vg_round(VX0 + 116, y + 4, lvl * 150 / 127, 5, 2, (mu || byp) ? UMUTED : tc);
        int pk = trk[t].peak, ph = 0;
        if (pk > 0) { int a = pk; while (ph < 10 && a > 64) { a >>= 1; ph++; } }
        vg_round(VX0 + 116, y + 11, 150, 5, 2, UTROUGH);
        if (ph > 0 && !byp) vg_round(VX0 + 116, y + 11, ph * 150 / 10, 5, 2, ph > 8 ? URED : UGREEN);
        vg_round(MIX_MUTE_X, y + 1, MIX_BTN_W, 16, 3, mu ? URED : UCELL2);
        vg_text("M", MIX_MUTE_X + MIX_BTN_W / 2, y + 3, VG_MED, mu ? 0x05050A : UDIM, VG_CENTER);
        vg_round(MIX_SOLO_X, y + 1, MIX_BTN_W, 16, 3, so ? UYELLOW : UCELL2);
        vg_text("S", MIX_SOLO_X + MIX_BTN_W / 2, y + 3, VG_MED, so ? 0x05050A : UDIM, VG_CENTER);
    }
}

static void lv_draw_mix_fx(void)
{
    uint32_t col = lv_page_col();
    static const char *const FXH[4] = {"DUCK", "CHO", "DLY", "REV"};
    static const uint32_t FXC[4] = {0xFFE600, 0x39FF14, 0x00E5FF, 0xD946FF};
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    vg_text("MIXER · FX LEVELS", VX0 + 8, VY0 + 6, VG_SMALL, col, VG_LEFT);
    vg_text("K1-4: DUCK CHO DLY REV OF SELECTED TRACK", VX0 + VW0 - 8, VY0 + 7, VG_SMALL, UMUTED, VG_RIGHT);
    for (int f = 0; f < 4; f++) {
        int cx = VX0 + 116 + f * 76 + 30;
        vg_text(FXH[f], cx, VY0 + 22, VG_SMALL, FXC[f], VG_CENTER);
    }
    for (int t = 0; t < NTRK; t++) {
        int y = MIX_Y0 + t * MIX_STEP;
        int on = t == (int)song.sel, mu = trk[t].p[P_MUTE] != 0, byp = trk[t].bypass != 0;
        uint32_t tc = byp ? UMUTED : LV_TRK_RGB[t], ec = byp ? UMUTED : lv_eng_col(lv_eng_of(t));
        vg_round(VX0 + 4, y, VW0 - 8, MIX_H - 2, 4, on ? UCELL2 : UCELL);
        if (on) vg_frame(VX0 + 4, y, VW0 - 8, MIX_H - 2, 1, tc);
        char l[2]; if (t == NPART) { l[0] = 'D'; l[1] = 0; } else { l[0] = (char)('1' + t); l[1] = 0; }
        vg_text(l, VX0 + 14, y + 1, VG_MED, byp ? UMUTED : (mu ? URED : ec), VG_CENTER);
        vg_text(lv_eng_short(lv_eng_of(t)), VX0 + 34, y + 4, VG_SMALL, (mu || byp) ? UMUTED : UDIM, VG_LEFT);
        static const uint16_t FXP[4] = {P_DUCK, P_CHOR, P_DLY, P_REV};
        for (int f = 0; f < 4; f++) {
            int v = lv_clamp(trk[t].p[FXP[f]], 0, 127);
            int bx = VX0 + 116 + f * 76;
            vg_round(bx, y + 6, 50, 7, 2, UTROUGH);
            if (v > 0) vg_round(bx, y + 6, v * 50 / 127, 7, 2, (mu || byp) ? UMUTED : FXC[f]);
            char vb[8]; vg_itoa(v, vb);
            vg_text(vb, bx + 53, y + 2, VG_SMALL, (mu || byp) ? UMUTED : UFG, VG_LEFT);
        }
    }
}

static void lv_draw_chord_page(void)
{
    uint32_t col = lv_page_col();
    const int16_t *p = TSEL->p;
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    vg_text("ARP · CHORD PROGRESSION", VX0 + 12, VY0 + 8, VG_MED, col, VG_LEFT);
    int ch = lv_clamp(p[P_CHRD], 0, (int)(sizeof N_CHRD / sizeof N_CHRD[0]) - 1);
    int vo = lv_clamp(p[P_VOIC], 0, (int)(sizeof N_VOIC / sizeof N_VOIC[0]) - 1);
    int mo = lv_clamp(p[P_CMOOD], 0, (int)(sizeof N_CMOOD / sizeof N_CMOOD[0]) - 1);
    int cx = lv_clamp(p[P_CCMPX], 0, (int)(sizeof N_CCMPX / sizeof N_CCMPX[0]) - 1);
    char b[48];
    b[0] = 0; lv_str_cat(b, sizeof b, "CHORD KEYS  "); lv_str_cat(b, sizeof b, N_CHRD[ch]);
    vg_text(b, VX0 + 14, VY0 + 36, VG_BIG, col, VG_LEFT);
    b[0] = 0; lv_str_cat(b, sizeof b, "VOICING  "); lv_str_cat(b, sizeof b, N_VOIC[vo]);
    vg_text(b, VX0 + 14, VY0 + 68, VG_MED, UFG, VG_LEFT);
    b[0] = 0; lv_str_cat(b, sizeof b, "PROGRESSION  "); lv_str_cat(b, sizeof b, N_CMOOD[mo]);
    lv_str_cat(b, sizeof b, " · "); lv_str_cat(b, sizeof b, N_CCMPX[cx]);
    vg_text(b, VX0 + 14, VY0 + 96, VG_MED, UDIM, VG_LEFT);
    if (ch == 1) {
        ensure_track_prog(TSEL);
        int ti = (int)(TSEL - trk);
        const loom_chord_t *pc = &trk_prog[ti].chords[0];
        (void)pc;
        vg_text("GENERATED PROGRESSION (8 CHORDS)", VX0 + 14, VY0 + 128, VG_SMALL, UDIM, VG_LEFT);
        for (int i = 0; i < 8; i++) {
            const loom_chord_t *c = &trk_prog[ti].chords[i % LOOM_CHORD_STEPS];
            char nb[12]; nb[0] = 0;
            static const char *const NN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
            lv_str_cat(nb, sizeof nb, NN[(c->root_note % 12 + 12) % 12]);
            char deg[4]; vg_itoa(i + 1, deg);
            int x = VX0 + 14 + i * 48;
            vg_round(x, VY0 + 148, 42, 34, 5, (i == (int)trk_prog[ti].active_step) ? col : UCELL2);
            vg_text(deg, x + 21, VY0 + 151, VG_SMALL, (i == (int)trk_prog[ti].active_step) ? 0x05050A : UDIM, VG_CENTER);
            vg_text(nb, x + 21, VY0 + 163, VG_MED, (i == (int)trk_prog[ti].active_step) ? 0x05050A : UFG, VG_CENTER);
        }
    } else {
        vg_text("SET CHRD = PROG TO GENERATE THE CHORD PROGRESSION", VX0 + 14, VY0 + 132, VG_MED, UMUTED, VG_LEFT);
    }
    vg_text("PADS: 1-8 CHORDS · 9-16 STRUM", VX0 + 14, VY1 - 36, VG_SMALL, UDIM, VG_LEFT);
    vg_text("K1 CHRD · K2 VOIC · K3 MOOD · K4 CMPX", VX0 + 14, VY1 - 18, VG_SMALL, UMUTED, VG_LEFT);
}

/* live master oscilloscope: past frames recede/fade at the current BPM (one 1/16-note tick per
 * history trace), with LV_SCOPE_TICK's fractional phase gliding the traces between ticks */
static void lv_draw_scope(int x, int y, int w, int h, uint32_t ecol)
{
    vg_round(x, y, w, h, 7, UTROUGH);
    vg_frame(x, y, w, h, 1, vg_mix(UCELL, ecol, 0.28f));
    int32_t peak = 0;
    for (uint32_t f = 0; f < LV_SCOPE_FRAMES; f++)
        for (uint32_t p = 0; p < LV_SCOPE_PTS; p++) {
            int32_t v = lv_scope_hist[f][p];
            if (v < 0) v = -v;
            if (v > peak) peak = v;
        }
    float scale = peak > 24 ? ((float)(h * 14 / 100)) / (float)peak : 0.0f;
    int n = (int)LV_SCOPE_FRAMES;
    float dy = (float)(h - 58) / (float)(n - 1);
    if (dy < 4.0f) dy = 4.0f;
    float frac = (float)lv_scope_phase / (float)LV_SCOPE_TICK;
    if (frac < 0.0f) frac = 0.0f; else if (frac >= 1.0f) frac = 0.9999f;
    for (int age = n - 1; age >= 0; age--) {
        float af = (float)age + frac;
        if (af >= (float)n) continue;
        float exit = af > (float)(n - 1) ? ((float)n - af) : 1.0f;
        float fp = ((float)n - af) / (float)n;
        float alpha = (0.045f + 0.955f * fp * fp) * exit;
        uint32_t col = vg_mix(UTROUGH, ecol, alpha);
        float wf = 100.0f - af * 4.0f;
        if (wf < 55.0f) wf = 55.0f;
        float wwf = (float)w * wf / 100.0f;
        if (wwf < 20.0f) wwf = 20.0f;
        int ww = (int)(wwf + 0.5f);
        int xx = x + (w - ww) / 2;
        int base_y = y + h - 36 - (int)(af * dy + 0.5f);
        float shrink = 0.55f + 0.45f * fp;
        float lw = 1.0f + 0.8f * (1.0f - af);
        if (lw < 1.0f) lw = 1.0f;
        int px = 0, py = 0;
        for (int p = 0; p < (int)LV_SCOPE_PTS; p++) {
            int qx = xx + (int)(((uint64_t)p * (uint32_t)(ww - 1)) / (uint32_t)(LV_SCOPE_PTS - 1u));
            int qy = base_y - (int)((float)lv_scope_hist[age][p] * scale * shrink);
            if (p) vg_line((float)px, (float)py, (float)qx, (float)qy, lw, col);
            px = qx; py = qy;
        }
    }
    uint32_t lc = vg_mix(UTROUGH, ecol, 0.5f);
    vg_text("SCOPE", x + 7, y + 6, VG_SMALL, lc, VG_LEFT);
    {
        char sb[24]; sb[0] = 0;
        lv_str_cat(sb, sizeof sb, "1/16 · ");
        char tb[8]; vg_itoa(lv_clamp((int)song.g[G_BPM], 12, 240), tb);
        lv_str_cat(sb, sizeof sb, tb);
        lv_str_cat(sb, sizeof sb, " BPM");
        vg_text(sb, x + w - 7, y + 6, VG_SMALL, lc, VG_RIGHT);
    }
}

/* ARP > PATTERN: mode-linked piano-roll preview — 16 steps across, 25 semitones up, root/scale/transpose visible.
 * Scrolling the Mode knob (or lane masks) reshapes the notes shown here, matching arp_pick()/arp_fire(). */
static uint32_t lv_arp_prev_hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7FEB352Du;
    x ^= x >> 15; x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}
static int lv_arp_prev_pick(int mode, int ti, uint32_t i, uint32_t len)
{
    if (!len) return 0;
    uint32_t cyc = len > 1u ? 2u * len - 2u : 1u, k = i % cyc;
    switch (mode) {
    case 2: return (int)(len - 1u - i % len);                         /* DOWN */
    case 3: return (int)(k < len ? k : cyc - k);                      /* UP / DOWN */
    case 4: {                                                         /* STAGGER UP */
        uint32_t step = i % (len > 1u ? 2u * len - 2u : 1u), base = step / 2u;
        if (step & 1u) return (int)((base + 2u < len) ? base + 2u : base);
        return (int)(base < len ? base : 0u);
    }
    case 5: {                                                         /* STAGGER DOWN */
        uint32_t step = i % (len > 1u ? 2u * len - 2u : 1u), base = step / 2u;
        uint32_t rev = len > 0u ? len - 1u - base : 0u;
        if (step & 1u) return (int)(rev >= 2u ? rev - 2u : rev);
        return (int)(rev < len ? rev : 0u);
    }
    case 6:                                                           /* RANDOM (stable preview) */
        return (int)(lv_arp_prev_hash(0x9E37u + (uint32_t)ti * 733u + i * 37u) % len);
    case 7: {                                                         /* RANDOM PATTERN */
        int rp = (ti >= 0 && ti < NTRK) ? (int)arp_rnd_pat[ti][i % 16u] : 0;
        if (!rp && TSEL->arp_mode_seen != 7u)
            rp = (int)(lv_arp_prev_hash(0x51u + (uint32_t)ti * 97u + (i & 15u)) & 0xFFu);
        return (int)((uint32_t)rp % len);
    }
    case 8: return (int)(((i / 3u) + (i % 3u)) % len);                /* BACH */
    case 10:                                                          /* CONVERGE */
    case 11: {                                                        /* DIVERGE */
        uint32_t kk = i % len;
        if (mode == 11) kk = len - 1u - kk;
        return (int)((kk & 1u) ? len - 1u - kk / 2u : kk / 2u);
    }
    default: return (int)(i % len);                                   /* UP / PATTERN */
    }
}
static void lv_draw_arp_pattern_page(void)
{
    static const int8_t lane_off[7] = {3, 2, 1, 0, -1, -2, -3};       /* +3 +2 +1 Rt -1 -2 -3 */
    const int16_t *p = TSEL->p;
    uint32_t col = lv_page_col();
    int root = lv_clamp(p[P_ROOT], 0, 11);
    int sc = lv_clamp(p[P_SCALE], 0, (int)(sizeof N_SCALE / sizeof N_SCALE[0]) - 1);
    int qn = lv_clamp(p[P_QUANT], 0, (int)(sizeof N_QUANT / sizeof N_QUANT[0]) - 1);
    int tr = lv_clamp(p[P_TRANS], -24, 24);
    int mode = lv_clamp(p[P_AMODE], 0, (int)(sizeof N_AMODE / sizeof N_AMODE[0]) - 1);
    int eff_root = ((root + tr) % 12 + 12) % 12;
    int ti = (int)(TSEL - trk);
    uint16_t mask = SCALE_MASK[sc];
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    vg_text("ARP PATTERN", VX0 + 10, VY0 + 6, VG_SMALL, UDIM, VG_LEFT);
    char b[48]; b[0] = 0;
    lv_str_cat(b, sizeof b, "QNT "); lv_str_cat(b, sizeof b, N_QUANT[qn]);
    lv_str_cat(b, sizeof b, " · TR ");
    if (tr > 0) lv_str_cat(b, sizeof b, "+");
    { char t[8]; vg_itoa(tr, t); lv_str_cat(b, sizeof b, t); }
    vg_text(b, VX0 + VW0 - 10, VY0 + 7, VG_SMALL, UDIM, VG_RIGHT);
    vg_text(N_AMODE_FULL[mode], VX0 + 10, VY0 + 20, VG_BIG, mode ? col : UMUTED, VG_LEFT);
    b[0] = 0; lv_str_cat(b, sizeof b, N_NOTE[eff_root]); lv_str_cat(b, sizeof b, " ");
    lv_str_cat(b, sizeof b, N_SCALE[sc]);
    vg_text(b, VX0 + VW0 - 10, VY0 + 25, VG_MED, UFG, VG_RIGHT);
    int px = VX0 + 10, py = VY0 + 46, pw = VW0 - 20, ph = 132;
    vg_round(px, py, pw, ph, 6, UTROUGH);
    int kbw = 24;
    int colw = (pw - kbw - 4) / 16;
    if (colw < 8) colw = 8;
    int gx = px + kbw + 3, gw = colw * 16;
    int rows = 25;
    for (int r = 0; r < rows; r++) {
        int y1 = py + ph - ((r + 1) * ph) / rows;
        int y2 = py + ph - (r * ph) / rows;
        int rh = y2 - y1; if (rh < 1) rh = 1;
        int sem = (48 + eff_root + r) % 12;
        int black = (sem == 1 || sem == 3 || sem == 6 || sem == 8 || sem == 10);
        int in_scale = (mask >> (r % 12)) & 1;
        int is_root = (r % 12) == 0;
        uint32_t kc = black ? 0x08070F : 0x2A2838;
        if (in_scale) kc = black ? 0x241D38 : 0x35304F;
        if (is_root) kc = col;
        vg_rect(px + 2, y1, kbw, rh, kc);
        uint32_t bg = UCELL;
        if (in_scale) bg = is_root ? vg_mix(UCELL, UYELLOW, 0.24f) : vg_mix(UCELL, col, 0.10f);
        vg_rect(gx, y1, gw, rh, bg);
    }
    for (int c = 0; c <= 16; c++) {
        int x = gx + c * colw;
        vg_rect(x, py + 1, 1, ph - 2, (c % 4 == 0) ? vg_mix(UTROUGH, col, 0.34f) : USEP);
    }
    for (int r = 0; r <= rows; r += 12) {
        int y = py + ph - (r * ph) / rows;
        if (y >= py && y <= py + ph) vg_rect(px + 1, y, pw - 2, 1, vg_mix(UTROUGH, UYELLOW, 0.35f));
    }
    int notes[64], nn = 0;
    for (int r = 0; r < rows && nn < 64; r++)
        if ((mask >> (r % 12)) & 1) notes[nn++] = r;
    if (!nn) notes[nn++] = 0;
    int cur = (song.playing && mode) ? (int)(TSEL->arp_pstep & 15) : -1;
    if (cur >= 0) {
        int yc1 = py + 1, yc2 = py + ph - 1;
        vg_rect(gx + cur * colw + 1, yc1, colw - 1, yc2 - yc1, vg_mix(UTROUGH, UYELLOW, 0.18f));
    }
    if (mode) {
        int active = 0, brown = 0;
        for (int c = 0; c < 16; c++) {
            uint8_t lm = (uint8_t)(TSEL->arp_pat[c] & 0x7Fu);
            if (!lm) continue;
            uint32_t i = (uint32_t)active++;
            int j;
            if (mode == 9) {                                          /* BROWNIAN */
                if (!i) brown = 0;
                else if (brown >= nn) brown = nn - 1;
                else if (nn > 1) {
                    int mv = (int)(lv_arp_prev_hash(0xB0B0u + (uint32_t)ti * 131u + i * 53u) % 3u) - 1;
                    int nw = brown + mv;
                    if (nw < 0) nw = 0;
                    if (nw >= nn) nw = nn - 1;
                    brown = nw;
                }
                j = brown;
            } else j = lv_arp_prev_pick(mode, ti, i, (uint32_t)nn);
            uint32_t seen = 0;
            for (int lane = 0; lane < 7; lane++) {
                if (!(lm & (1u << lane))) continue;
                int idx = (j + lane_off[lane]) % nn;
                if (idx < 0) idx += nn;
                int row = notes[idx];
                if (seen & (1u << row)) continue;
                seen |= (1u << row);
                int y1 = py + ph - ((row + 1) * ph) / rows;
                int y2 = py + ph - (row * ph) / rows;
                int bh = y2 - y1 - 1; if (bh < 2) bh = 2;
                int x = gx + c * colw + 2;
                int bw = colw - 3; if (bw < 4) bw = 4;
                if (c == cur) vg_round(x - 1, y1 - 1, bw + 2, bh + 2, 2, 0xFFFFFF);
                vg_round(x, y1, bw, bh, 1, LV_ARP_LANE_RGB[lane]);
            }
        }
    } else {
        vg_text("ARP OFF", gx + gw / 2, py + ph / 2 - 10, VG_MED, UMUTED, VG_CENTER);
    }
    vg_frame(px, py, pw, ph, 1, USEP);
    if (cur >= 0) {
        int x = gx + cur * colw + colw / 2;
        vg_rect(x, py + 2, 1, ph - 4, 0xFFFFFF);
    }
    b[0] = 0;
    lv_str_cat(b, sizeof b, "ROOT "); lv_str_cat(b, sizeof b, N_NOTE[eff_root]);
    lv_str_cat(b, sizeof b, " "); lv_str_cat(b, sizeof b, N_SCALE[sc]);
    lv_str_cat(b, sizeof b, " · 2 OCT · 16 STEPS");
    vg_text(b, VX0 + 10, VY0 + 184, VG_SMALL, UDIM, VG_LEFT);
    vg_text("MODE-LINKED", VX0 + VW0 - 10, VY0 + 184, VG_SMALL, mode ? col : UMUTED, VG_RIGHT);
    vg_text("K1 MODE · K2 ROOT · K3 SCALE · K4 TRANSPOSE", VX0 + 10, VY0 + 198, VG_SMALL, UMUTED, VG_LEFT);
}

static void lv_draw_master_filter(void)
{
    uint32_t col = UACC;
    int v = lv_clamp((int)lv_mfilter, -100, 100);
    int ev = (int)lv_mfilter_effective();
    int res = lv_clamp((int)lv_mres, 0, 127);
    vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
    vg_text("MASTER FILTER", VX0 + 14, VY0 + 10, VG_SMALL, UDIM, VG_LEFT);
    vg_text("FINAL OUTPUT", VX0 + VW0 - 14, VY0 + 11, VG_SMALL, UMUTED, VG_RIGHT);
    const char *mode = ev < 0 ? "LOWPASS" : (ev > 0 ? "HIGHPASS" : "BYPASS");
    uint32_t mcol = ev < 0 ? UACC : (ev > 0 ? UYELLOW : UMUTED);
    vg_text(mode, VX0 + 14, VY0 + 30, VG_BIG, mcol, VG_LEFT);
    char b[32]; b[0] = 0;
    if (ev == 0) lv_str_cat(b, sizeof b, "0% · THRU");
    else {
        if (ev > 0) b[0] = '+'; else b[0] = '-';
        vg_itoa(ev < 0 ? -ev : ev, b + 1);
        lv_str_cat(b, sizeof b, "%");
    }
    vg_text(b, VX0 + 14, VY0 + 58, VG_MED, UFG, VG_LEFT);
    {
        char rb[24]; rb[0] = 0;
        lv_str_cat(rb, sizeof rb, "RESONANCE "); char rt[4]; vg_itoa(res, rt); lv_str_cat(rb, sizeof rb, rt);
        vg_text(rb, VX0 + 14, VY0 + 80, VG_MED, res ? UACC : UDIM, VG_LEFT);
    }
    if (ev != v) vg_text("MACRO / X-Y OFFSET ACTIVE", VX0 + 14, VY0 + 100, VG_SMALL, UYELLOW, VG_LEFT);
    vg_text("K1 LEFT: LOWPASS", VX0 + 14, VY0 + 122, VG_SMALL, UMUTED, VG_LEFT);
    vg_text("K1 RIGHT: HIGHPASS", VX0 + 14, VY0 + 138, VG_SMALL, UMUTED, VG_LEFT);
    vg_text("K2: RESONANCE · 0 CLEAN", VX0 + 14, VY0 + 154, VG_SMALL, UMUTED, VG_LEFT);
    int gx = VX0 + 196, gy = VY0 + 30, gw = VW0 - 206, gh = 112;
    vg_round(gx, gy, gw, gh, 6, UTROUGH);
    int x0 = gx + 10, x1 = gx + gw - 10, ytop = gy + 16, ybot = gy + gh - 28;
    uint32_t grid = vg_mix(UCELL, col, 0.28f);
    vg_line((float)x0, (float)ytop, (float)x1, (float)ytop, 1.0f, grid);
    vg_line((float)x0, (float)ybot, (float)x1, (float)ybot, 1.0f, grid);
    int ypass = ytop + (int)(((ybot - ytop) * 22 / 100) * (int64_t)res / 127);
    int ypeak = res ? ytop : ypass;
    if (ev == 0 && res == 0) {
        vg_line((float)x0, (float)ytop, (float)x1, (float)ytop, 2.5f, UMUTED);
        vg_text("FLAT", gx + gw / 2, (ytop + ybot) / 2 - 6, VG_SMALL, UMUTED, VG_CENTER);
    } else if (ev == 0) {
        /* filter bypassed, but the resonance control is still set: show the filter slope greyed at open cutoff */
        vg_line((float)x0, (float)ypass, (float)x1, (float)ypass, 2.0f, UMUTED);
        int cx = x1 - 8, pk = 10 + res * 6 / 127;
        vg_line((float)(cx - pk), (float)ypass, (float)cx, (float)ypeak, 2.0f, vg_mix(UTROUGH, UACC, 0.55f));
        vg_line((float)cx, (float)ypeak, (float)(cx + pk), (float)ypass, 2.0f, vg_mix(UTROUGH, UACC, 0.55f));
    } else {
        int cf = ev < 0 ? 15 + ((ev + 100) * 70) / 100 : 15 + (ev * 70) / 100;
        int cx = x0 + ((x1 - x0) * cf) / 100;
        int slope = (x1 - x0) * 22 / 100;
        if (slope < 8) slope = 8;
        int peak = res * 16 / 127;
        vg_line((float)cx, (float)(gy + 6), (float)cx, (float)(gy + gh - 8), 1.0f, vg_mix(UTROUGH, mcol, 0.55f));
        if (ev < 0) {
            int xe = cx + slope; if (xe > x1) xe = x1;
            vg_line((float)x0, (float)ypass, (float)cx, (float)ypass, 2.5f, mcol);
            if (peak) vg_line((float)(cx - peak), (float)ypass, (float)cx, (float)ypeak, 2.0f, mcol);
            int xp = cx + peak; if (xp > x1) xp = x1;
            vg_line((float)cx, (float)ypeak, (float)xp, (float)ypass, 2.5f, mcol);
            vg_line((float)cx, (float)ypass, (float)xe, (float)ybot, 2.5f, mcol);
            if (xe < x1) vg_line((float)xe, (float)ybot, (float)x1, (float)ybot, 2.5f, mcol);
            vg_text("LPF", gx + 8, gy + 4, VG_SMALL, mcol, VG_LEFT);
        } else {
            int xs = cx - slope; if (xs < x0) xs = x0;
            if (xs > x0) vg_line((float)x0, (float)ybot, (float)xs, (float)ybot, 2.5f, mcol);
            vg_line((float)xs, (float)ybot, (float)cx, (float)ypass, 2.5f, mcol);
            if (peak) vg_line((float)(cx - peak), (float)ypass, (float)cx, (float)ypeak, 2.0f, mcol);
            int xp = cx + peak; if (xp > x1) xp = x1;
            vg_line((float)cx, (float)ypeak, (float)xp, (float)ypass, 2.5f, mcol);
            vg_line((float)cx, (float)ypass, (float)x1, (float)ypass, 2.5f, mcol);
            vg_text("HPF", gx + 8, gy + 4, VG_SMALL, mcol, VG_LEFT);
        }
    }
    vg_text("30Hz", gx + 8, gy + gh - 14, VG_SMALL, UMUTED, VG_LEFT);
    vg_text("15k", gx + gw - 8, gy + gh - 14, VG_SMALL, UMUTED, VG_RIGHT);
    vg_text("X/Y DEFAULT: X FILTER · Y RESO · PATCH DEST M.FILTER", VCX, VY0 + 196, VG_SMALL, UMUTED, VG_CENTER);
}

static void lv_draw_visual(void)
{
    const int16_t *p = TSEL->p;
    uint32_t col = lv_page_col();
    if (lv_page == PG_PAT) { lv_draw_pat_list(); return; }
    lv_knob_t k[4];
    lv_get_knobs(k);
    switch (lv_page) {
    case PG_PATCH:
        lv_draw_patch();
        break;
    case PG_PERF:
        lv_draw_perf();
        break;
    case PG_START: {
        const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
        const char *pn = (e->npresets && TSEL->preset < e->npresets) ? e->presets[TSEL->preset].name : "";
        int byp = TSEL->bypass != 0;
        uint32_t ecol = byp ? UMUTED : lv_eng_col(lv_eng_of((int)song.sel));
        uint32_t tc = byp ? UMUTED : LV_TRK_RGB[song.sel % NTRK];
        char b[40]; b[0] = 0;
        vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
        vg_text("TRACK", VX0 + 14, VY0 + 10, VG_SMALL, UDIM, VG_LEFT);
        lv_str_cat(b, sizeof b, "TRACK ");
        { char t[4]; vg_itoa((int)song.sel + 1, t); lv_str_cat(b, sizeof b, t); }
        vg_text(b, VX0 + 14, VY0 + 26, VG_MED, ecol, VG_LEFT);
        vg_text(e->name, VX0 + 14, VY0 + 46, VG_BIG, ecol, VG_LEFT);
        vg_text(pn, VX0 + 14, VY0 + 76, VG_BIG, UFG, VG_LEFT);
        vg_text(byp ? "BYPASSED — TRACK OFF" : (song.rec & (1u << song.sel)) ? "REC ARMED" : "KEYS / PADS PLAY THIS TRACK", VX0 + 14, VY0 + 112, VG_MED,
                byp ? UMUTED : (song.rec & (1u << song.sel)) ? URED : UDIM, VG_LEFT);
        {
            char kb[24], nb[8]; kb[0] = 0;
            int lo = 36 + 12 * vibe_keys_octave_get();
            lv_knob_note_name(lo, nb); lv_str_cat(kb, sizeof kb, "KEYS "); lv_str_cat(kb, sizeof kb, nb);
            lv_knob_note_name(lo + 24, nb); lv_str_cat(kb, sizeof kb, "-"); lv_str_cat(kb, sizeof kb, nb);
            vg_text(kb, VX0 + 14, VY0 + 136, VG_MED, UDIM, VG_LEFT);
        }
        if (drum_track(TSEL)) {
            step_t *s = &TSEL->step[lv_cursor % NSTEP];
            vg_text(lv_step_active(s) ? "DRUM STEP ON" : "DRUM GRID: K6 · SEQ", VX0 + 14, VY0 + 160, VG_MED,
                    lv_step_active(s) ? UGREEN : UMUTED, VG_LEFT);
        } else {
            vg_text("PADS CHORDS · SHIFT NOTES", VX0 + 14, VY0 + 160, VG_MED, UMUTED, VG_LEFT);
        }
        /* 64-step overview on the right */
        int mx = VX0 + VW0 - 166, my = VY0 + 38, mw = 9, mh = 10, stepy = 15;
        vg_text("STEPS 1-64", mx, VY0 + 14, VG_SMALL, UDIM, VG_LEFT);
        for (int i = 0; i < 64; i++) {
            int r = i / 16, c = i % 16;
            int on = lv_step_active(&TSEL->step[i]);
            int pl = song.playing && ((int)(TSEL->seq_idx % NSTEP) == i);
            uint32_t cc = on ? tc : UTROUGH;
            if (pl) cc = 0xFFFFFF;
            vg_round(mx + c * mw, my + r * stepy, mw - 2, mh, 2, cc);
        }
        {
            char pb[24]; pb[0] = 'P';
            vg_itoa((int)(lv_pat_sel % NPATTERNS) + 1, pb + 1);
            lv_str_cat(pb, sizeof pb, " ");
            lv_str_cat(pb, sizeof pb, PATTERNS[lv_pat_sel % NPATTERNS].name);
            vg_text(pb, mx, VY0 + 110, VG_MED, UDIM, VG_LEFT);
        }
        vg_text("TAP TITLE: PAGES", mx, VY0 + 136, VG_SMALL, UMUTED, VG_LEFT);
        vg_text("PATCH ON RAIL: PCH", mx, VY0 + 154, VG_SMALL, UMUTED, VG_LEFT);
        break; }
    case PG_SOUND: {
        if (lv_sub >= 2 && lv_sub <= 3) { lv_draw_meters(k, col); break; }
        if (lv_sub == 4) { lv_draw_sampler_ui(); break; }
        const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
        const char *pn = (e->npresets && TSEL->preset < e->npresets) ? e->presets[TSEL->preset].name : "-";
        uint32_t ecol = lv_eng_col(lv_eng_of((int)song.sel));
        vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
        vg_text("ENGINE", VX0 + 14, VY0 + 10, VG_SMALL, UDIM, VG_LEFT);
        vg_text(e->name, VX0 + 14, VY0 + 28, VG_BIG, ecol, VG_LEFT);
        vg_text(pn, VX0 + 14, VY0 + 58, VG_BIG, UFG, VG_LEFT);
        {
            char b[40]; b[0] = 0;
            lv_str_cat(b, sizeof b, "PRESET "); vg_itoa((int)TSEL->preset + 1, b + lv_str_len(b));
            vg_text(b, VX0 + 14, VY0 + 96, VG_MED, UDIM, VG_LEFT);
            vg_text("SHIFT+F3/F4: ENGINE", VX0 + 14, VY0 + 120, VG_SMALL, UMUTED, VG_LEFT);
        }
        lv_draw_scope(VX0 + 220, VY0 + 14, VW0 - 230, VH0 - 28, ecol);
        break; }
    case PG_ENV:
        if (lv_sub < 2) lv_draw_env_graph();
        else if (lv_sub == 2) lv_draw_meters(k, col);
        else {
            vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
            vg_text("ENV SYNC", VX0 + 16, VY0 + 10, VG_SMALL, UDIM, VG_LEFT);
            vg_text(p[P_ESYNC] ? "ON" : "OFF", VX0 + 16, VY0 + 32, VG_BIG, p[P_ESYNC] ? col : UDIM, VG_LEFT);
            vg_text("ATK / DEC / REL FOLLOW THE TEMPO", VX0 + 16, VY0 + 84, VG_MED, UDIM, VG_LEFT);
            vg_text("AS NOTE VALUES (AMP + FILTER ENVELOPES)", VX0 + 16, VY0 + 110, VG_SMALL, UMUTED, VG_LEFT);
        }
        break;
    case PG_LFO:
        if (lv_sub == 0) lv_draw_lfo_graph();
        else lv_draw_meters(k, col);
        break;
    case PG_ARP:
        if (lv_sub == 0) lv_draw_arp_pattern_page();
        else if (lv_sub == 1) lv_draw_meters(k, col);
        else if (lv_sub == 2) lv_draw_arp_lanes();
        else {
            lv_draw_chord_page();
        }
        break;
    case PG_FX:
        if (lv_sub == 2) {
            vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
            int it = lv_clamp(p[P_ITYPE], 0, (int)(sizeof N_ITYPE / sizeof N_ITYPE[0]) - 1);
            char b[32]; b[0] = 0;
            lv_str_cat(b, sizeof b, "INSERT  "); lv_str_cat(b, sizeof b, N_ITYPE[it]);
            vg_text("INSERT TYPE", VX0 + 16, VY0 + 10, VG_SMALL, UDIM, VG_LEFT);
            vg_text(b, VX0 + 16, VY0 + 32, VG_BIG, col, VG_LEFT);
            vg_text(it ? "encoders: TYPE · A · B · C" : "TYPE OFF", VX0 + 16, VY0 + 84, VG_MED, UDIM, VG_LEFT);
        } else if (lv_sub == 3) {
            vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
            int it = lv_clamp(p[P_ITYPE], 0, (int)(sizeof N_ITYPE / sizeof N_ITYPE[0]) - 1);
            char b[40]; b[0] = 0;
            lv_str_cat(b, sizeof b, "INSERT  "); lv_str_cat(b, sizeof b, N_ITYPE[it]);
            vg_text("INSERT 2", VX0 + 16, VY0 + 10, VG_SMALL, UDIM, VG_LEFT);
            vg_text(b, VX0 + 16, VY0 + 32, VG_BIG, col, VG_LEFT);
            int bx = VX0 + 24, bw = VW0 - 48, by = VY0 + 104, bh = 22;
            vg_round(bx, by, bw, bh, 6, UTROUGH);
            int fw = (int)(k[0].norm * (float)bw + 0.5f);
            if (fw > 2) vg_round(bx, by, fw, bh, 6, col);
            vg_text("DRY", bx, by - 20, VG_SMALL, UDIM, VG_LEFT);
            vg_text("WET", bx + bw, by - 20, VG_SMALL, UDIM, VG_RIGHT);
            vg_text(k[0].value, bx + bw / 2, by - 22, VG_MED, UFG, VG_CENTER);
        } else if (lv_sub == 4) lv_draw_fx_delay();
        else if (lv_sub == 5) lv_draw_fx_reverb();
        else if (lv_sub == 6) lv_draw_fx_chorus();
        else if (lv_sub == 7) lv_draw_fx_sidechain();
        else lv_draw_meters(k, col);
        break;
    case PG_SEQ:
        lv_draw_seq_grid();
        break;
    case PG_MIX:
        if (lv_sub & 1) lv_draw_mix_fx(); else lv_draw_mix_levels();
        break;
    case PG_GLOBAL:
        if (lv_sub == 0) {
            char b[16];
            vg_round(VX0, VY0, VW0, VH0, 8, UCELL);
            vg_text("TEMPO", VX0 + 16, VY0 + 10, VG_MED, UDIM, VG_LEFT);
            vg_itoa(song.g[G_BPM], b);
            vg_text(b, VCX, VY0 + 38, VG_HUGE, song.playing ? UGREEN : UFG, VG_CENTER);
            vg_text("BPM", VX0 + VW0 - 74, VY0 + 76, VG_MED, UDIM, VG_LEFT);
            vg_text(song.playing ? "PLAYING" : "STOPPED", VX0 + VW0 - 12, VY0 + 12, VG_MED, song.playing ? UGREEN : UMUTED, VG_RIGHT);
            vg_text(song.g[G_CLOCK] ? "CLOCK: EXT" : "CLOCK: INTERNAL", VX0 + VW0 - 12, VY0 + 130, VG_MED, UDIM, VG_RIGHT);
        } else if (lv_sub == 1) lv_draw_meters(k, col);
        else lv_draw_master_filter();
        break;
    default: break;
    }
}

static void lv_draw_cards(void)
{
    lv_knob_t k[4];
    lv_get_knobs(k);
    uint32_t bc = (lv_page == PG_PATCH || lv_page == PG_PERF || lv_page == PG_GLOBAL) ? lv_page_col()
                  : TSEL->bypass ? UMUTED : lv_eng_col(lv_eng_of((int)song.sel));
    for (int i = 0; i < 4; i++) {
        if (!k[i].kind && !(k[i].label && k[i].label[0])) continue;
        int x = CARD_X(i), cx = x + CARD_W / 2;
        vg_round(x, CARD_Y, CARD_W, CARD_H, 6, UCELL);
        vg_rect(x + 6, CARD_Y + 1, 16, 2, bc);
        if (k[i].label && k[i].label[0]) vg_text(k[i].label, cx, CARD_Y + 3, VG_SMALL, UDIM, VG_CENTER);
        if (k[i].value[0]) {
            int vw = vg_text_width(k[i].value, VG_BIG);
            int uw = k[i].unit[0] ? vg_text_width(k[i].unit, VG_SMALL) : 0;
            int total = vw + (uw ? 4 + uw : 0);
            int sx = cx - total / 2;
            if (sx < x + 5) sx = x + 5;
            vg_text(k[i].value, sx, CARD_Y + 14, VG_BIG, UFG, VG_LEFT);
            if (uw) vg_text(k[i].unit, sx + vw + 4, CARD_Y + 21, VG_SMALL, UDIM, VG_LEFT);
        }
        int bx = x + 10, bw = CARD_W - 20, by = CARD_Y + CARD_H - 8;
        vg_round(bx, by, bw, 4, 2, UTROUGH);
        int fw = (int)(k[i].norm * (float)bw + 0.5f);
        if (fw < 0) fw = 0; if (fw > bw) fw = bw;
        if (k[i].bipolar) {
            int mid = bw / 2;
            if (fw >= mid) vg_round(bx + mid, by, fw - mid, 4, 2, bc);
            else { int w2 = mid - fw; vg_round(bx + fw, by, w2, 4, 2, bc); }
        } else if (fw > 0) {
            vg_round(bx, by, fw, 4, 2, bc);
        }
        vibe_led_ring(VE_1 + i, k[i].norm, k[i].bipolar);
        vibe_link_encoder(VE_1 + i, k[i].label ? k[i].label : "", k[i].value);
    }
    vibe_link_page(lv_page_title());
    if (lv_page == PG_ARP) {
        char tv[16];
        vg_itoa(lv_clamp((int)TSEL->arp_strum, 0, 100), tv); lv_str_cat(tv, sizeof tv, "%");
        vibe_link_encoder(VE_A, "STRUM", tv);
        tv[0] = 0; vg_itoa(lv_clamp((int)TSEL->p[P_APROB] * 100 / 127, 0, 100), tv); lv_str_cat(tv, sizeof tv, "%");
        vibe_link_encoder(VE_B, "PROB", tv);
    } else {
        vibe_link_encoder(VE_A, lv_page == PG_SEQ ? "STEP" : "TRACK", "");
        vibe_link_encoder(VE_B, lv_page == PG_SEQ ? "NOTE" : "SOUND", "");
    }
    vibe_link_encoder(VE_DATA, "FOCUS", "");
}

static void lv_draw_softkeys(void)
{
    char lbl[6][8];
    for (int i = 0; i < 6; i++) lv_str_cpy(lbl[i], sizeof lbl[i], lv_shift ? LV_SOFT_SH[i] : LV_SOFT[i]);
    if (lv_page == PG_MIX) lv_str_cpy(lbl[0], sizeof lbl[0], (lv_sub & 1) ? "M-FX" : "MIX");
    uint32_t mask = (lv_page == PG_MIX ? 1u : 0u) | (lv_page == PG_PAT ? 2u : 0u) | (lv_page == PG_GLOBAL ? 32u : 0u);
    vg_rect(0, 288, VIBE_SCREEN_W, 32, 0x05050A);
    for (int i = 0; i < 6; i++) {
        int x = 40 + i * 80, on = (int)((mask >> i) & 1u);
        vg_round(x - 37, 291, 74, 26, 5, on ? UACC : UCELL2);
        vg_text(lbl[i], x, 296, VG_MED, on ? 0x05050A : UFG, VG_CENTER);
        vibe_label(VB_F1 + i, lbl[i]);
    }
    for (int i = 0; i < 6; i++) vibe_label(VB_K1 + i, LV_KEY_NAME[i]);
}

static void lv_draw_toast(void)
{
    if (!lv_toast_buf[0]) return;
    if (fm1_ms - lv_toast_ms > 1600u) { lv_toast_buf[0] = 0; return; }
    int w = vg_text_width(lv_toast_buf, VG_MED) + 28;
    if (w > 440) w = 440;
    vg_round(240 - w / 2, VY1 - 44, w, 26, 6, UACC);
    vg_text(lv_toast_buf, 240, VY1 - 39, VG_MED, 0x05050A, VG_CENTER);
}

static void lv_draw_leds(void)
{
    int npads = lv_dev.pads >= 16 && lv_dev.pads <= VIBE_PADS_MAX ? lv_dev.pads : 16;
    if (lv_perf_modal) {
        for (int p = 0; p < npads; p++) {
            int q = p & 15;
            uint32_t c = LV_PERF_RGB; float v = 0.12f;
            if (!lv_perf_bank) {
                if (q < (int)PF_M1) {
                    int on = (int)((perf_latched >> q) & 1u);
                    int ok = (int)((perf_avail() >> q) & 1u);
                    c = on ? LV_PERF_RGB : (ok ? UCELL2 : UMUTED);
                    v = on ? 1.0f : 0.18f;
                } else { c = UYELLOW; v = 0.5f; }
            } else {
                if (q < NTRK) {
                    int on = (int)((perf_latched >> (PF_M1 + q)) & 1u);
                    c = on ? URED : LV_TRK_RGB[q]; v = on ? 1.0f : 0.22f;
                } else if (q == 15) { c = UYELLOW; v = 0.5f; }
                else { c = 0x000000; v = 0.0f; }
            }
            vibe_led_pad(p, c, v);
        }
    } else if (lv_page == PG_SEQ) {
        int drum = drum_track(TSEL);
        int bank = (lv_cursor / 16) * 16;
        for (int p = 0; p < npads; p++) {
            int idx = p >= 16 ? p % NSTEP : bank + p;
            int on;
            if (drum) on = (TSEL->step[idx].time == ST_NOTE && (TSEL->step[idx].hit & (1u << (p >= 16 ? 0 : lv_drum_lane))));
            else on = lv_step_active(&TSEL->step[idx]);
            int pl = song.playing && ((int)(TSEL->seq_idx % NSTEP) == idx);
            uint32_t c = pl ? 0xFFFFFF : LV_TRK_RGB[song.sel % NTRK];
            vibe_led_pad(p, c, on ? 1.0f : 0.12f);
        }
    } else if (lv_page == PG_MIX) {
        for (int p = 0; p < npads; p++) {
            if (p < NTRK) vibe_led_pad(p, trk[p].bypass ? UMUTED : trk[p].p[P_MUTE] ? URED : lv_eng_col(lv_eng_of(p)),
                                       (!trk[p].bypass && (trk[p].p[P_MUTE] || (song.sel == p))) ? 1.0f : 0.22f);
            else if (p < 2 * NTRK) vibe_led_pad(p, UYELLOW, ((lv_solo_mask >> (p - NTRK)) & 1u) ? 1.0f : 0.10f);
            else vibe_led_pad(p, 0x000000, 0.0f);
        }
    } else {
        for (int p = 0; p < npads; p++) {
            int held = 0;
            for (int i = 0; i < LV_HOLDS; i++)
                if (lv_holds[i].active && lv_holds[i].kind == 1 && lv_holds[i].src == (uint8_t)p) held = 1;
            vibe_led_pad(p, lv_eng_col(lv_eng_of((int)song.sel)), held ? 1.0f : 0.12f);
        }
    }
    for (int i = 0; i < 6; i++) {
        int on = (lv_page == PG_SOUND + i) && !lv_perf_modal;
        vibe_led_button(VB_K1 + i, LV_KEY_RGB[i], on ? 1.0f : 0.15f);
    }
    vibe_led_button(VB_PLAY, UGREEN, song.playing ? 1.0f : 0.0f);
    vibe_led_button(VB_REC, URED, (song.rec & (1u << song.sel)) ? 1.0f : 0.0f);
    vibe_led_button(VB_F1, UACC, lv_page == PG_MIX ? 1.0f : 0.15f);
    vibe_led_button(VB_F2, LV_KEY_RGB[5], lv_page == PG_PAT ? 1.0f : 0.15f);
    vibe_led_button(VB_F6, UACC, lv_page == PG_GLOBAL ? 1.0f : 0.15f);
}

/* ---- shared actions for touch / FOCUS ---- */
static void lv_section_press(int sec)
{
    if (sec >= 0 && sec < 6) lv_tab_press(sec);
    else if (sec == 6) {
        if (lv_page == PG_PATCH) {
            if (lv_patch_edit) lv_patch_back();
            else lv_toast("PATCH: TAP A DESTINATION TO EDIT");
        } else lv_set_page(PG_PATCH, 0);
    } else if (sec == 7) lv_open_perf_modal();
}
static void lv_perf_pad_action_v(int p, float vel)
{
    if (p < 0) return;
    p &= 15;
    if (!lv_perf_bank) {
        if (p < (int)PF_M1) {
            perf_mod_set(lv_clamp(lv_round(vel * 127.0f), 0, 127));
            perf_press((uint32_t)p, 1);
        } else if (p == 15) lv_perf_bank = 1;
    } else {
        if (p < NTRK) perf_press((uint32_t)(PF_M1 + p), 1);
        else if (p == 15) lv_perf_bank = 0;
    }
}
static void lv_perf_pad_action(int p) { lv_perf_pad_action_v(p, 0.8f); }
static void lv_smp_cycle_zoom(void)
{
    smp_ui_t *u = &smp_ui[lv_smp_part()];
    if (u->zoom >= 256u) { u->zoom = 16u; u->view = 0; return; }
    uint32_t oldspan = lv_smp_view_span(), view = lv_smp_view_start();
    uint32_t center = view + oldspan / 2;
    uint16_t nz = u->zoom < 32u ? 32u : u->zoom < 64u ? 64u : u->zoom < 128u ? 128u : 256u;
    u->zoom = nz;
    uint32_t ns = lv_smp_view_span();
    int32_t nv = (int32_t)center - (int32_t)(ns / 2);
    if (nv < 0) nv = 0;
    if (nv > (int32_t)(65535u - ns)) nv = (int32_t)(65535u - ns);
    u->view = (uint16_t)nv;
}
static int lv_sampler_page(void) { return lv_page == PG_SOUND && lv_sub == 4 && lv_is_sampler_track(); }

/* ---- FOCUS registration ---- */
#define FO_PAGE 1
#define FO_TAB 10        /* 10..17: 8 nav sections / rail sections */
#define FO_TRK 20        /* 20..27: track select */
#define FO_ARROW 28      /* 28..35: track dropdown arrows */
#define FO_PAT 40
#define FO_XY_OPEN 41
#define FO_XY_CLOSE 42
#define FO_XY_LEARN_X 43
#define FO_XY_LEARN_Y 44
#define FO_CHIP 50       /* 50..57: nav sub-pages */
#define FO_MIXM 60       /* 60..67 */
#define FO_MIXS 70       /* 70..77 */
#define FO_MIXROW 80     /* 80..87 */
#define FO_STEPTOG 90
#define FO_PATROW 100    /* 100..112: 13 factory patterns */
#define FO_PATCH_ROW 120    /* 120..127: 4 macros x 2 destinations */
#define FO_PATCH_LIST 128   /* 128..135: 8 visible picker rows */
#define FO_PATCH_BACK 136
#define FO_PATCH_SLOT 137   /* 137..138: focused destination slot */
#define FO_TM_BYPASS 139
#define FO_TM_VOL 140
#define FO_TM_PAN 141
#define FO_TM_PREV 142
#define FO_TM_NEXT 143
#define FO_TM_MUTE 144
#define FO_TM_SOLO 145
#define FO_TM_CLOSE 146
#define FO_PERF_CLOSE 150
#define FO_PERF_OFF 149
#define FO_PERF_PAD 151  /* 151..166 */
#define FO_SMP_ZOOM 170
#define FO_SMP_REC 171
#define FO_SMP_SLOT 172
#define FO_SMP_BANK 173
#define FO_SMP_PLAY 174
#define FO_ARP_CELL 200  /* 200..311: 7 x 16 lane cells */

static void lv_focus_register(void)
{
    if (lv_xy_modal) {
        int x, y, w, h;
        lv_xy_close_rect(&x, &y, &w, &h); vf_button(FO_XY_CLOSE, x, y, w, h);
        lv_xy_learn_x_rect(&x, &y, &w, &h); vf_button(FO_XY_LEARN_X, x, y, w, h);
        lv_xy_learn_y_rect(&x, &y, &w, &h); vf_button(FO_XY_LEARN_Y, x, y, w, h);
        return;
    }
    vf_button(FO_PAGE, 66, 1, lv_header_page_w(), 16);
    if (lv_track_modal) {
        int x, y, w, h;
        lv_tm_vol_rect(&x, &y, &w, &h); vf_button(FO_TM_VOL, x, y, w, h);
        lv_tm_pan_rect(&x, &y, &w, &h); vf_button(FO_TM_PAN, x, y, w, h);
        lv_tm_bypass_rect(&x, &y, &w, &h); vf_button(FO_TM_BYPASS, x, y, w, h);
        lv_tm_prev_rect(&x, &y, &w, &h); vf_button(FO_TM_PREV, x, y, w, h);
        lv_tm_next_rect(&x, &y, &w, &h); vf_button(FO_TM_NEXT, x, y, w, h);
        lv_tm_mute_rect(&x, &y, &w, &h); vf_button(FO_TM_MUTE, x, y, w, h);
        lv_tm_solo_rect(&x, &y, &w, &h); vf_button(FO_TM_SOLO, x, y, w, h);
        lv_tm_close_rect(&x, &y, &w, &h); vf_button(FO_TM_CLOSE, x, y, w, h);
        for (int i = 0; i < 6; i++) vf_key(VB_F1 + i, 40 + i * 80 - 37, 291, 74, 26);
        return;
    }
    if (lv_perf_modal) {
        int x, y, w, h;
        lv_perf_close_rect(&x, &y, &w, &h); vf_button(FO_PERF_CLOSE, x, y, w, h);
        lv_perf_off_rect(&x, &y, &w, &h); vf_button(FO_PERF_OFF, x, y, w, h);
        for (int p = 0; p < 16; p++) {
            lv_perf_pad_rect(p, &x, &y, &w, &h);
            vf_button(FO_PERF_PAD + p, x, y, w, h);
        }
        for (int i = 0; i < 6; i++) vf_key(VB_F1 + i, 40 + i * 80 - 37, 291, 74, 26);
        return;
    }
    if (lv_nav_open) {
        for (int i = 0; i < LV_NSEC; i++) {
            int x, y, w, h; lv_nav_sec_rect(i, &x, &y, &w, &h);
            vf_button(FO_TAB + i, x, y, w, h);
        }
        int n = lv_sub_count(); if (n > 8) n = 8;
        for (int i = 0; i < n; i++) {
            int x, y, w, h; lv_nav_sub_rect(i, &x, &y, &w, &h);
            vf_button(FO_CHIP + i, x, y, w, h);
        }
    } else {
        for (int i = 0; i < LV_NSEC; i++) {
            int x, y, w, h; lv_rail_sec_rect(i, &x, &y, &w, &h);
            vf_button(FO_TAB + i, x, y, w, h);
        }
        for (int t = 0; t < NTRK; t++) {
            int x, y, w, h; lv_rail_track_rect(t, &x, &y, &w, &h);
            vf_button(FO_TRK + t, x, y, w - 18, h);
            vf_button(FO_ARROW + t, x + w - 18, y, 18, h);
        }
    }
    vf_button(FO_PAT, 300, 1, 58, 16);
    vf_button(FO_XY_OPEN, XY_BTN_X, XY_BTN_Y, XY_BTN_W, XY_BTN_H);
    if (lv_nav_open) {
        /* modal is open: leave the rest for after the choice */
    } else if (lv_page != PG_PAT) {
        lv_knob_t fk[4];
        lv_get_knobs(fk);
        for (int i = 0; i < 4; i++)
            if (fk[i].kind || (fk[i].label && fk[i].label[0]))
                vf_encoder(VE_1 + i, CARD_X(i) + 2, CARD_Y, CARD_W - 4, CARD_H);
        if (lv_page == PG_MIX) {
            for (int t = 0; t < NTRK; t++) {
                int y = MIX_Y0 + t * MIX_STEP;
                vf_button(FO_MIXROW + t, VX0 + 4, y, VW0 - 8, MIX_H - 2);
                if (!(lv_sub & 1)) {
                    vf_button(FO_MIXM + t, MIX_MUTE_X, y + 1, MIX_BTN_W, 16);
                    vf_button(FO_MIXS + t, MIX_SOLO_X, y + 1, MIX_BTN_W, 16);
                }
            }
        }
        if (lv_page == PG_SEQ && lv_sub == 0 && vf_active()) vf_button(FO_STEPTOG, VX0, VY0, VW0, VH0);
        if (lv_page == PG_PATCH) {
            int x, y, w, h;
            if (lv_patch_edit) {
                lv_macro_back_rect(&x, &y, &w, &h);
                vf_button(FO_PATCH_BACK, x, y, w, h);
                for (int slot = 0; slot < LV_PATCH_DESTS; slot++) {
                    lv_macro_slot_rect(slot, &x, &y, &w, &h);
                    vf_button(FO_PATCH_SLOT + slot, x, y, w, h);
                }
                for (int vis = 0; vis < 8; vis++) {
                    lv_macro_list_row_rect(vis, &x, &y, &w, &h);
                    vf_button(FO_PATCH_LIST + vis, x, y, w, h);
                }
            } else {
                for (int m = 0; m < LV_PATCH_MACROS; m++)
                    for (int slot = 0; slot < LV_PATCH_DESTS; slot++) {
                        lv_macro_row_rect(m, slot, &x, &y, &w, &h);
                        vf_button(FO_PATCH_ROW + m * LV_PATCH_DESTS + slot, x, y, w, h);
                    }
            }
        }
        if (lv_page == PG_ARP && lv_sub == 2) {
            for (int lane = 0; lane < 7; lane++)
                for (int c = 0; c < 16; c++) {
                    int x, y, w, h; lv_arp_cell_rect(lane, c, &x, &y, &w, &h);
                    vf_button(FO_ARP_CELL + lane * 16 + c, x, y, w, h);
                }
        }
        if (lv_sampler_page()) {
            int x, y, w, h;
            lv_smp_zoom_rect(&x, &y, &w, &h);
            vf_button(FO_SMP_ZOOM, x, y, w, h);
            lv_smp_rec_rect(&x, &y, &w, &h);
            vf_button(FO_SMP_REC, x, y, w, h);
            lv_smp_slot_rect(&x, &y, &w, &h);
            vf_button(FO_SMP_SLOT, x, y, w, h);
            lv_smp_bank_rect(&x, &y, &w, &h);
            vf_button(FO_SMP_BANK, x, y, w, h);
            lv_smp_play_rect(&x, &y, &w, &h);
            vf_button(FO_SMP_PLAY, x, y, w, h);
        }
    } else {
        for (int i = 0; i < (int)NPATTERNS && i < 14; i++) {
            int x, y, w, h; lv_pat_row_rect(i, &x, &y, &w, &h);
            vf_button(FO_PATROW + i, x, y, w, h);
        }
    }
    for (int i = 0; i < 6; i++) vf_key(VB_F1 + i, 40 + i * 80 - 37, 291, 74, 26);
}
static void lv_focus_press(int id)
{
    if (id == FO_PAGE) lv_nav_manual(lv_nav_open ? 0 : 1);
    else if (id == FO_XY_OPEN) {
        if (lv_xy_learn) { lv_xy_learn = 0; lv_xy_modal = 1; lv_xy_drag = 0; }
        else lv_xy_open();
    }
    else if (id == FO_XY_CLOSE) { lv_xy_modal = 0; lv_xy_drag = 0; }
    else if (id == FO_XY_LEARN_X) lv_xy_begin_learn(1);
    else if (id == FO_XY_LEARN_Y) lv_xy_begin_learn(2);
    else if (id == FO_SMP_REC) lv_smp_rec_toggle();
    else if (id == FO_SMP_SLOT) lv_smp_slot_cycle();
    else if (id == FO_SMP_BANK) lv_smp_bank_cycle();
    else if (id == FO_SMP_PLAY) lv_smp_audition_toggle();
    else if (id >= FO_TAB && id < FO_TAB + LV_NSEC) {
        if (lv_nav_open) lv_nav_choose_section(id - FO_TAB);
        else lv_section_press(id - FO_TAB);
    }
    else if (id >= FO_TRK && id < FO_TRK + NTRK) lv_select_track(id - FO_TRK);
    else if (id >= FO_ARROW && id < FO_ARROW + NTRK) lv_track_modal_open(id - FO_ARROW);
    else if (id == FO_PAT) lv_open_pat();
    else if (id >= FO_CHIP && id < FO_CHIP + 8) lv_nav_choose_sub(id - FO_CHIP);
    else if (id >= FO_MIXM && id < FO_MIXM + NTRK) {
        trk[id - FO_MIXM].p[P_MUTE] = (int16_t)!trk[id - FO_MIXM].p[P_MUTE];
    } else if (id >= FO_MIXS && id < FO_MIXS + NTRK) {
        lv_solo_mask ^= (uint8_t)(1u << (id - FO_MIXS));
        perf_solo = lv_solo_mask;
    } else if (id >= FO_MIXROW && id < FO_MIXROW + NTRK) {
        lv_select_track(id - FO_MIXROW);
    } else if (id == FO_STEPTOG) {
        lv_step_toggle_cursor(song.sel, lv_drum_lane);
    } else if (id >= FO_PATROW && id < FO_PATROW + (int)NPATTERNS) {
        lv_pat_load_row(id - FO_PATROW, 0);
    } else if (id == FO_PATCH_BACK) {
        lv_patch_back();
    } else if (id >= FO_PATCH_SLOT && id < FO_PATCH_SLOT + LV_PATCH_DESTS) {
        lv_macro_select_row(id - FO_PATCH_SLOT);
    } else if (id >= FO_PATCH_ROW && id < FO_PATCH_ROW + LV_PATCH_MACROS * LV_PATCH_DESTS) {
        int n = id - FO_PATCH_ROW;
        lv_patch_enter_edit(n / LV_PATCH_DESTS, n % LV_PATCH_DESTS);
    } else if (id >= FO_PATCH_LIST && id < FO_PATCH_LIST + 8) {
        int vis = id - FO_PATCH_LIST;
        macro_t *mc = lv_patch_macro(lv_macro_edit);
        uint32_t sel = lv_macro_dest_sel(&mc->dest[lv_macro_line & 1]);
        uint32_t idx = lv_macro_list_first(sel) + (uint32_t)vis;
        if (idx < LV_MACRO_CAT_N) lv_macro_set_catalog(idx);
    } else if (id == FO_TM_BYPASS) {
        lv_track_bypass_toggle(song.sel);
    } else if (id == FO_TM_VOL) {
        int v = (int)TSEL->p[P_LEVEL] + 16; if (v > 127) v = 0;
        TSEL->p[P_LEVEL] = (int16_t)v;
    } else if (id == FO_TM_PAN) {
        int v = (int)TSEL->p[P_PAN] + 16; if (v > 63) v = -64;
        TSEL->p[P_PAN] = (int16_t)v;
    } else if (id == FO_TM_PREV) lv_cycle_track_engine(song.sel, -1);
    else if (id == FO_TM_NEXT) lv_cycle_track_engine(song.sel, 1);
    else if (id == FO_TM_MUTE) TSEL->p[P_MUTE] = (int16_t)!TSEL->p[P_MUTE];
    else if (id == FO_TM_SOLO) { lv_solo_mask ^= (uint8_t)(1u << song.sel); perf_solo = lv_solo_mask; }
    else if (id == FO_TM_CLOSE) lv_track_modal_close();
    else if (id == FO_PERF_CLOSE) lv_close_perf_modal();
    else if (id == FO_PERF_OFF) lv_perf_reset_latched();
    else if (id >= FO_PERF_PAD && id < FO_PERF_PAD + 16) lv_perf_pad_action(id - FO_PERF_PAD);
    else if (id == FO_SMP_ZOOM) lv_smp_cycle_zoom();
    else if (id >= FO_ARP_CELL && id < FO_ARP_CELL + 7 * 16) {
        int n = id - FO_ARP_CELL;
        lv_arp_toggle(n / 16, n % 16);
    }
}

/* ---- v2.0 boot splash: 2 s neon woven patch-cable grid (Loom Android v3.x look, loose organic cables) ---- */
#define LV_SPLASH_MS 2000u
static uint32_t lv_splash_hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7FEB352Du;
    x ^= x >> 15; x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}
static uint32_t lv_splash_grad(int k, int n, const uint32_t *pal)
{
    float fm = (((float)k + 0.5f) / (float)n) * 6.0f;
    int i0 = (int)fm;
    if (i0 > 5) i0 = 5;
    return vg_mix(pal[i0], pal[i0 + 1], fm - (float)i0);
}
static void lv_splash_plug(float x, float y, int dir, uint32_t col)
{
    vg_circle(x, y, 8.0f, vg_mix(0x030306, col, 0.22f));
    if (dir < 2) {
        int sgn = dir == 0 ? -1 : 1;
        int bx = (int)x - 4, by = sgn > 0 ? (int)y + 3 : (int)y - 15;
        vg_round(bx, by, 8, 12, 2, 0x1B1A24);
        vg_rect(bx + 1, by + 1, 6, 2, 0x343242);
        int ty = sgn > 0 ? by + 12 : by - 5;
        vg_rect((int)x - 2, ty, 4, 5, 0xC9C7D8);
        vg_rect((int)x - 1, ty + 1, 1, 3, 0xFFFFFF);
        int cy = sgn > 0 ? (int)y - 2 : (int)y - 4;
        vg_round((int)x - 5, cy, 10, 6, 2, col);
        vg_rect((int)x - 3, cy + 1, 6, 1, vg_mix(col, 0xFFFFFF, 0.5f));
    } else {
        int sgn = dir == 2 ? -1 : 1;
        int bx = sgn > 0 ? (int)x + 3 : (int)x - 15, by = (int)y - 4;
        vg_round(bx, by, 12, 8, 2, 0x1B1A24);
        vg_rect(bx + 1, by + 1, 2, 6, 0x343242);
        int tx = sgn > 0 ? bx + 12 : bx - 5;
        vg_rect(tx, (int)y - 2, 5, 4, 0xC9C7D8);
        vg_rect(tx + 1, (int)y - 1, 3, 1, 0xFFFFFF);
        int cx = sgn > 0 ? (int)x - 2 : (int)x - 4;
        vg_round(cx, (int)y - 5, 6, 10, 2, col);
        vg_rect(cx + 1, (int)y - 3, 1, 6, vg_mix(col, 0xFFFFFF, 0.5f));
    }
}
static float lv_splash_vx(int c, float y, float vx[6][17], float y0, float y1)
{
    float t = (y - y0) / (y1 - y0);
    if (t < 0.0f) t = 0.0f; else if (t > 1.0f) t = 1.0f;
    float f = t * 16.0f; int k = (int)f;
    if (k > 15) k = 15;
    return vx[c][k] + (vx[c][k + 1] - vx[c][k]) * (f - (float)k);
}
static float lv_splash_hy(int j, float x, float hy[4][21], float x0, float x1)
{
    float t = (x - x0) / (x1 - x0);
    if (t < 0.0f) t = 0.0f; else if (t > 1.0f) t = 1.0f;
    float f = t * 20.0f; int k = (int)f;
    if (k > 19) k = 19;
    return hy[j][k] + (hy[j][k + 1] - hy[j][k]) * (f - (float)k);
}
static void lv_draw_splash(void)
{
    static const float CX[6] = {160.0f, 192.0f, 224.0f, 256.0f, 288.0f, 320.0f};
    static const float CY[4] = {86.0f, 113.0f, 140.0f, 167.0f};
    static const uint32_t VPAL[6] = {0x00E5FF, 0x39FF88, 0xFFE600, 0xFF7A00, 0xFF2A55, 0xD946FF};
    static const uint32_t PAL[7] = {0xFF2A55, 0xFF7A00, 0xFFE600, 0x39FF88, 0x00E5FF, 0x4D7CFF, 0xD946FF};
    float vx[6][17], vy[6][17], hx[4][21], hy[4][21];
    const float vy0 = 54.0f, vy1 = 194.0f, hx0 = 124.0f, hx1 = 356.0f;
    vg_clear(0x030306);
    /* dark circular halo with subtle rim, echoes the Loom Android splash */
    vg_circle(240.0f, 124.0f, 148.0f, vg_mix(0x030306, 0x2B2350, 0.30f));
    vg_circle(240.0f, 124.0f, 146.0f, 0x1E1836);
    vg_circle(240.0f, 124.0f, 143.0f, 0x0C0B1A);
    vg_circle(240.0f, 124.0f, 130.0f, 0x0B0A17);
    vg_circle(240.0f, 124.0f, 116.0f, 0x0D0B1D);
    vg_circle(240.0f, 124.0f, 100.0f, 0x0F0C22);
    vg_circle(240.0f, 124.0f, 82.0f, 0x110E27);
    for (int i = 0; i < 52; i++) {
        uint32_t h = lv_splash_hash((uint32_t)i * 2654435761u + 17u);
        int sx = 240 + (int)(h % 277u) - 138;
        int sy = 124 + (int)((h >> 11) % 277u) - 138;
        int dx = sx - 240, dy = sy - 124;
        if (dx * dx + dy * dy > 134 * 134) continue;
        uint32_t sc = (i % 5 == 0) ? 0x8F8AC8 : (i % 3 == 0 ? 0x5B568A : 0x3A365C);
        int sz = (i % 9 == 0) ? 2 : 1;
        vg_rect(sx, sy, sz, sz, sc);
    }
    /* cable paths: gently wobbling, flared ends — loose patch cables laid out in a woven grid */
    for (int c = 0; c < 6; c++) {
        float dir = (c & 1) ? 1.0f : -1.0f;
        for (int k = 0; k < 17; k++) {
            float t = (float)k / 16.0f, u = 2.0f * t - 1.0f;
            float env = 0.55f + 0.45f * vd_sin(t * 0.5f);
            float wob = 4.6f * vd_sin(t * (1.10f + 0.07f * (float)(c % 3)) + 0.19f * (float)c) * env;
            vx[c][k] = CX[c] + wob + dir * (7.0f * u * u + 3.0f * u);
            vy[c][k] = vy0 + (vy1 - vy0) * t;
        }
    }
    for (int j = 0; j < 4; j++) {
        float dir = (j & 1) ? 1.0f : -1.0f;
        for (int k = 0; k < 21; k++) {
            float t = (float)k / 20.0f, u = 2.0f * t - 1.0f;
            float env = 0.55f + 0.45f * vd_sin(t * 0.5f);
            float wob = 4.1f * vd_sin(t * (1.00f + 0.12f * (float)(j & 1)) + 0.27f * (float)j + 0.11f) * env;
            hy[j][k] = CY[j] + wob + dir * (5.0f * u * u + 2.0f * u);
            hx[j][k] = hx0 + (hx1 - hx0) * t;
        }
    }
    /* vertical warp cables (solid neon colours): glow, body, highlight passes keep them smooth */
    for (int c = 0; c < 6; c++) {
        uint32_t glow = vg_mix(0x030306, VPAL[c], 0.19f);
        uint32_t hi = vg_mix(VPAL[c], 0xFFFFFF, 0.58f);
        for (int k = 0; k < 16; k++)
            vg_line(vx[c][k], vy[c][k], vx[c][k + 1], vy[c][k + 1], 12.2f, glow);
        for (int k = 0; k < 16; k++)
            vg_line(vx[c][k], vy[c][k], vx[c][k + 1], vy[c][k + 1], 5.2f, VPAL[c]);
        for (int k = 0; k < 16; k++)
            vg_line(vx[c][k], vy[c][k] - 0.7f, vx[c][k + 1], vy[c][k + 1] - 0.7f, 1.55f, hi);
    }
    /* horizontal weft cables (rainbow gradient) */
    for (int j = 0; j < 4; j++) {
        for (int k = 0; k < 20; k++) {
            uint32_t col = lv_splash_grad(k, 20, PAL);
            vg_line(hx[j][k], hy[j][k], hx[j][k + 1], hy[j][k + 1], 12.2f, vg_mix(0x030306, col, 0.19f));
        }
        for (int k = 0; k < 20; k++) {
            uint32_t col = lv_splash_grad(k, 20, PAL);
            vg_line(hx[j][k], hy[j][k], hx[j][k + 1], hy[j][k + 1], 5.2f, col);
        }
        for (int k = 0; k < 20; k++) {
            uint32_t col = lv_splash_grad(k, 20, PAL);
            vg_line(hx[j][k], hy[j][k] - 0.7f, hx[j][k + 1], hy[j][k + 1] - 0.7f, 1.55f, vg_mix(col, 0xFFFFFF, 0.58f));
        }
    }
    /* woven over/under: vertical passes back over horizontal at alternating crossings */
    for (int c = 0; c < 6; c++) {
        for (int j = 0; j < 4; j++) {
            if (((c + j) & 1) == 0) continue;
            float y = CY[j];
            for (int it = 0; it < 5; it++) {
                float x = lv_splash_vx(c, y, vx, vy0, vy1);
                y = lv_splash_hy(j, x, hy, hx0, hx1);
            }
            float bx[6], by[6];
            for (int s = 0; s < 6; s++) {
                by[s] = y - 13.0f + (26.0f * (float)s) / 5.0f;
                bx[s] = lv_splash_vx(c, by[s], vx, vy0, vy1);
            }
            for (int s = 0; s < 5; s++)
                vg_line(bx[s], by[s], bx[s + 1], by[s + 1], 11.5f, 0x05050A);
            for (int s = 0; s < 5; s++)
                vg_line(bx[s], by[s], bx[s + 1], by[s + 1], 9.2f, vg_mix(0x05050A, VPAL[c], 0.22f));
            for (int s = 0; s < 5; s++)
                vg_line(bx[s], by[s], bx[s + 1], by[s + 1], 5.2f, VPAL[c]);
            for (int s = 0; s < 5; s++)
                vg_line(bx[s], by[s] - 0.7f, bx[s + 1], by[s + 1] - 0.7f, 1.55f, vg_mix(VPAL[c], 0xFFFFFF, 0.58f));
        }
    }
    /* patch plugs on all free cable ends */
    for (int c = 0; c < 6; c++) {
        lv_splash_plug(vx[c][0], vy[c][0], 0, VPAL[c]);
        lv_splash_plug(vx[c][16], vy[c][16], 1, VPAL[c]);
    }
    for (int j = 0; j < 4; j++) {
        lv_splash_plug(hx[j][0], hy[j][0], 2, PAL[0]);
        lv_splash_plug(hx[j][20], hy[j][20], 3, PAL[6]);
    }
    /* branding */
    vg_text("L O O M V I B E", 240, 222, VG_BIG, UFG, VG_CENTER);
    vg_text("G R O O V E B O X", 240, 248, VG_MED, UDIM, VG_CENTER);
    vg_text("v2.0  ·  VIBE FM", 240, 274, VG_SMALL, UDIM, VG_CENTER);
}

void vibe_on_draw(uint16_t *fb)
{
    lv_rec_ui_poll();
    if (lv_usr_bank_poll()) lv_wave_zi = -2;
    lv_smp_audition_poll();
    lv_scope_update();
    lv_daw_sync_all();
    lv_nav_expire();
    lv_lp_poll();
    vg_begin(fb);
    lv_draw_bg();
    if (fm1_ms < LV_SPLASH_MS) {
        lv_draw_splash();
        vf_begin();
        vf_end(UACC);
        return;
    }
    if (lv_help) {
        vg_controls("LOOMVIBE", LV_HELP, (int)(sizeof LV_HELP / sizeof LV_HELP[0] / 2));
        for (int i = 0; i < 6; i++) {
            vibe_label(VB_F1 + i, lv_shift ? LV_SOFT_SH[i] : LV_SOFT[i]);
            vibe_label(VB_K1 + i, LV_KEY_NAME[i]);
        }
        if (lv_xy_learn) lv_draw_xy_learn_overlay();
        vf_begin();
        vf_end(UACC);
        return;
    }
    lv_draw_rail();
    lv_draw_header();
    lv_draw_visual();
    if (lv_page != PG_PAT) lv_draw_cards();
    if (lv_track_modal) lv_draw_track_modal();
    if (lv_perf_modal) lv_draw_perf_modal();
    lv_draw_nav_popup();
    lv_draw_softkeys();
    if (lv_xy_modal) lv_draw_xy_modal();
    lv_draw_toast();
    if (lv_xy_learn) lv_draw_xy_learn_overlay();
    lv_draw_leds();
    vf_begin();
    lv_focus_register();
    vf_end(UACC);
}

/* ---- events ---- */
static uint8_t lv_pad_note(int pad)
{
    if (drum_track(TSEL)) {
        static const uint8_t N[8] = {36, 38, 39, 42, 46, 45, 37, 56};
        return N[pad & 7];
    }
    if (lv_is_sampler_track()) return (uint8_t)(pad & 15);   /* unified SAMPLER: pads always trigger slices */
    return (uint8_t)lv_clamp(48 + pad, 0, 127);
}

static void lv_pad_event(int pad, int down, float vel)
{
    if (pad < 0) return;
    if (lv_perf_modal) {
        if (down) lv_perf_pad_action_v(pad & 15, vel);
        return;
    }
    if (lv_track_modal) return;
    if (lv_page == PG_SEQ) {
        if (!down) return;
        if (pad >= 16) {
            lv_cursor = (uint8_t)(pad % NSTEP);
            lv_step_toggle(song.sel, lv_cursor, lv_drum_lane);
            return;
        }
        int bank = (lv_cursor / 16) * 16;
        lv_cursor = (uint8_t)(bank + (pad % 16));
        lv_step_toggle(song.sel, lv_cursor, lv_drum_lane);
        return;
    }
    if (lv_page == PG_MIX) {
        if (!down) return;
        if (pad < NTRK) {
            trk[pad].p[P_MUTE] = (int16_t)!trk[pad].p[P_MUTE];
        } else if (pad < 2 * NTRK) {
            lv_solo_mask ^= (uint8_t)(1u << (pad - NTRK));
            perf_solo = lv_solo_mask;
        }
        return;
    }
    if (down) {
        int track = song.sel;
        uint8_t note = lv_pad_note(pad);
        uint8_t kind = (uint8_t)((lv_shift && !drum_track(TSEL)) ? 3 : 1);
        if (lv_is_sampler_track() && !drum_track(TSEL)) kind = 3;   /* single slice note, never a chord */
        if (pad < VIBE_PADS_MAX) lv_pad_kind[pad] = kind;
        if ((perf_latched | perf_held) != 0u)
            perf_mod_set(lv_clamp(lv_round((vel > 0.01f ? vel : 0.9f) * 127.0f), 0, 127));
        /* release both possible pad-note kinds for this pad first, so a lost release can never leave it held */
        lv_q_note(1u, (uint8_t)pad, 0, 0, 0, 0);
        lv_q_note(3u, (uint8_t)pad, 0, 0, 0, 0);
        lv_q_note(kind, (uint8_t)pad, (uint8_t)track, note, 1, vel > 0.01f ? vel : 0.9f);
    } else {
        if (pad < VIBE_PADS_MAX) lv_pad_kind[pad] = 0;
        lv_q_note(1u, (uint8_t)pad, 0, 0, 0, 0);
        lv_q_note(3u, (uint8_t)pad, 0, 0, 0, 0);
    }
}

static void lv_note_event(const vibe_event *e)
{
    uint32_t src = e->midi[1];
    if (src == VIBE_NOTE_MIDI) {
        uint8_t ch = (uint8_t)(e->midi[0] & 15u);
        if (e->down) {
            uint8_t vel = (uint8_t)lv_clamp(lv_round(e->value * 127.0f), 1, 127);
            lv_q_midi((uint8_t)(0x90u | ch), (uint8_t)(e->id & 127u), vel);
        } else {
            lv_q_midi((uint8_t)(0x80u | ch), (uint8_t)(e->id & 127u), 0);
        }
        return;
    }
    uint32_t kind = src == VIBE_NOTE_HOST ? 2u : 0u;
    uint8_t note = e->id;
    if (src == VIBE_NOTE_KEYS && drum_track(TSEL)) {
        static const uint8_t LN[8] = {36, 38, 39, 42, 46, 45, 37, 56};
        note = LN[((int)e->id - 48 + 120) % 8];
    }
    if (e->down) {
        float vv = e->value > 0.01f ? e->value : 0.8f;
        if ((perf_latched | perf_held) != 0u) perf_mod_set(lv_clamp(lv_round(vv * 127.0f), 0, 127));
        lv_q_note((uint8_t)kind, (uint8_t)e->id, (uint8_t)song.sel, note, 1, vv);
    } else lv_q_note((uint8_t)kind, (uint8_t)e->id, 0, 0, 0, 0);
}

static void lv_button_event(const vibe_event *e)
{
    int id = e->id;
    if (id == VB_SHIFT) { lv_shift = e->down ? 1 : 0; return; }
    if (!e->down) {
        if ((id >= VB_K1 && id < VB_K1 + 6) || (id >= VB_F1 && id < VB_F1 + 6)) lv_lp_release(id);
        return;
    }
    int lp_ok = (id >= VB_K1 && id < VB_K1 + 6) || (id >= VB_F1 && id < VB_F1 + 6);
    if (lp_ok) lv_lp_track(id);
    if (lv_help) {
        if (id == VB_HOME || id == VB_RETURN || id == VB_MENU) lv_help = 0;
        return;
    }
    if (lv_xy_modal) {
        if (id == VB_RETURN) { lv_xy_restore_defaults(); return; }
        if (id == VB_HOME || id == VB_MENU) { lv_xy_modal = 0; lv_xy_drag = 0; return; }
        if (id >= VB_F1 && id <= VB_F6) return;   /* bottom strip is covered by the modal: ignore hidden soft keys */
        if (id != VB_PLAY && id != VB_STOP && id != VB_REC && id != VB_OCT_DOWN && id != VB_OCT_UP) {
            lv_xy_modal = 0; lv_xy_drag = 0;
        }
    } else if (lv_xy_learn && id == VB_RETURN) {
        lv_xy_restore_defaults();
        return;
    }
    if (lv_track_modal) {
        if (id == VB_RETURN || id == VB_HOME) lv_track_modal_close();
        else if (id == VB_F3) lv_cycle_track_engine(song.sel, -1);
        else if (id == VB_F4) lv_cycle_track_engine(song.sel, 1);
        else if (id == VB_F5 && lv_shift) { if (lv_store_load(0)) lv_toast("STATE LOADED"); else lv_toast("NO SAVED STATE"); }
        return;
    }
    if (lv_perf_modal && id == VB_RETURN) { lv_close_perf_modal(); return; }
    switch (id) {
    case VB_K1: case VB_K2: case VB_K3: case VB_K4: case VB_K5: case VB_K6:
        lv_tab_press(id - VB_K1);
        break;
    case VB_F1:
        if (lv_page == PG_MIX) lv_sub = (uint8_t)((lv_sub + 1u) & 1u);
        else lv_set_page(PG_MIX, 0);
        break;
    case VB_F2:
        if (lv_page == PG_PAT) lv_close_pat();
        else lv_open_pat();
        break;
    case VB_F3:
        if (lv_shift) lv_cycle_engine(TSEL, -1);
        else lv_cycle_preset(TSEL, -1);
        break;
    case VB_F4:
        if (lv_shift) lv_cycle_engine(TSEL, 1);
        else lv_cycle_preset(TSEL, 1);
        break;
    case VB_F5:
        if (lv_shift) { if (lv_store_load(0)) lv_toast("STATE LOADED"); else lv_toast("NO SAVED STATE"); }
        else { lv_store_save(); lv_toast("STATE SAVED"); }
        break;
    case VB_F6:
        if (lv_page == PG_GLOBAL) lv_sub = (uint8_t)((lv_sub + 1u) % (uint32_t)lv_sub_count());
        else lv_set_page(PG_GLOBAL, 0);
        break;
    case VB_LEFT:
        lv_cycle_preset(TSEL, -1);
        break;
    case VB_RIGHT:
        lv_cycle_preset(TSEL, 1);
        break;
    case VB_HOME:
    case VB_MENU:
        lv_help = !lv_help;
        break;
    case VB_RETURN:
        if (lv_help) lv_help = 0;
        else if (lv_nav_open) lv_nav_manual(0);
        else if (lv_perf_modal) lv_close_perf_modal();
        else if (lv_page == PG_PAT) lv_close_pat();
        else lv_set_page(PG_START, 0);
        break;
    case VB_ENTER:
    case VB_DATA_PUSH:
        if (lv_page == PG_PAT) {
            lv_pat_load_row((int)(lv_pat_list_sel % NPATTERNS), 1);
        } else if (lv_page == PG_SEQ) {
            lv_step_toggle_cursor(song.sel, lv_drum_lane);
        }
        break;
    case VB_PLAY:
        if (song.playing) {
            lv_q_transport(2);
            if (vibe_transport()->has) vibe_transport_ask_play(0);
        } else {
            lv_q_transport(1);
            if (vibe_transport()->has) vibe_transport_ask_play(1);
        }
        break;
    case VB_STOP:
        lv_q_transport(2);
        if (vibe_transport()->has) vibe_transport_ask_play(0);
        break;
    case VB_REC:
        if (lv_shift) {
            for (int i = 0; i < NSTEP; i++) lv_step_clear(&TSEL->step[i]);
            lv_q_panic(1u << song.sel);
            lv_toast("TRACK CLEARED");
        } else {
            lv_arm_mask ^= (uint8_t)(1u << song.sel);
            song.rec = lv_arm_mask;
            lv_toast((lv_arm_mask & (1u << song.sel)) ? "REC ARMED" : "REC OFF");
        }
        break;
    case VB_OCT_DOWN:
    case VB_OCT_UP:
        break;
    case VB_X1: case VB_X1 + 1: case VB_X1 + 2: case VB_X1 + 3:
        if (lv_page != PG_PAT && lv_page != PG_SEQ) {
            lv_knob_reset(id - VB_X1);
            lv_toast("RESET");
        }
        break;
    case VB_X1 + 4:
        if (lv_page == PG_MIX) {
            lv_solo_mask ^= (uint8_t)(1u << song.sel);
            perf_solo = lv_solo_mask;
        }
        break;
    case VB_X1 + 5:
        if (lv_page == PG_MIX) {
            TSEL->p[P_MUTE] = (int16_t)!TSEL->p[P_MUTE];
        }
        break;
    default: break;
    }
}

static void lv_encoder_event(int id, float val)
{
    if (id < 0) return;
    if (id >= VE_X1 && id < VE_X1 + 8) id = VE_X1 + (id - VE_X1);   /* extra encoders: kept in lv_enc_acc[16..] */
    else if (id >= VE_COUNT) return;
    int ai = id >= VE_X1 ? 16 + (id - VE_X1) : id;
    lv_enc_acc[ai] += val;
    int s = (int)lv_enc_acc[ai];
    lv_enc_acc[ai] -= (float)s;
    if (s == 0) return;
    if (id >= VE_X1 && id < VE_X1 + 4) id = id - VE_X1;   /* extra encoders 1-4 shortcut the page knobs */
    if (id >= VE_X1) return;
    if (lv_xy_learn) {
        lv_xy_bind_t b;
        int ok = 0;
        b.kind = LVXY_NONE; b.trk = 0; b.id = 0;
        if (lv_track_modal) {
            if (id == VE_1) { b.kind = LVXY_TRACK; b.trk = (int16_t)song.sel; b.id = P_LEVEL; ok = 1; }
            else if (id == VE_2) { b.kind = LVXY_TRACK; b.trk = (int16_t)song.sel; b.id = P_PAN; ok = 1; }
        } else if (id <= VE_4) {
            lv_knob_t k[4];
            lv_get_knobs(k);
            ok = lv_xy_bind_from_knob(&k[id], &b);
        } else if (id == VE_B && lv_page == PG_ARP) {
            b.kind = LVXY_TRACK; b.trk = (int16_t)song.sel; b.id = P_APROB; ok = 1;
        } else if (id == VE_A && lv_page == PG_ARP) {
            b.kind = LVXY_ARP_STRUM; b.trk = (int16_t)song.sel; ok = 1;
        }
        if (ok && lv_xy_valid(&b)) lv_xy_learn_capture(&b);
        else lv_toast("TURN A KNOB THAT HOLDS A PARAMETER");
        return;
    }
    if (lv_track_modal) {
        if (id == VE_1) TSEL->p[P_LEVEL] = (int16_t)lv_clamp((int)TSEL->p[P_LEVEL] + s * (lv_shift ? 1 : 2), 0, 127);
        else if (id == VE_2) TSEL->p[P_PAN] = (int16_t)lv_clamp((int)TSEL->p[P_PAN] + s * (lv_shift ? 1 : 2), -64, 63);
        else if (id == VE_3) lv_cycle_track_engine(song.sel, -1);
        else if (id == VE_4) lv_cycle_track_engine(song.sel, 1);
        else if (id == VE_A) lv_select_track(((int)song.sel + (s > 0 ? 1 : -1) + NTRK) % NTRK);
        else if (id == VE_B) lv_cycle_preset(TSEL, s);
        return;
    }
    if (id <= VE_4) {
        if (lv_page == PG_PAT) {
            lv_pat_list_sel = (uint8_t)(((int)lv_pat_list_sel + (s > 0 ? 1 : -1) + (int)NPATTERNS) % (int)NPATTERNS);
            lv_pat_sel = lv_pat_list_sel;
        } else {
            lv_knob_turn(id, s);
        }
    } else if (id == VE_A) {
        if (lv_page == PG_ARP) {
            int v = lv_clamp((int)TSEL->arp_strum + s * (lv_shift ? 1 : 2), 0, 100);
            TSEL->arp_strum = (uint8_t)v;
        } else if (lv_page == PG_SEQ) {
            int len = lv_clamp(TSEL->p[P_SLEN], 1, NSTEP);
            int c = (int)lv_cursor + (s > 0 ? 1 : -1);
            if (lv_page == PG_SEQ && !drum_track(TSEL)) {
                c = (c % 64 + 64) % 64;
            } else {
                c = (c % len + len) % len;
            }
            lv_cursor = (uint8_t)c;
        } else if (lv_page == PG_PAT) {
            lv_pat_list_sel = (uint8_t)(((int)lv_pat_list_sel + (s > 0 ? 1 : -1) + (int)NPATTERNS) % (int)NPATTERNS);
            lv_pat_sel = lv_pat_list_sel;
        } else {
            int t = (int)song.sel + (s > 0 ? 1 : -1);
            t = (t % NTRK + NTRK) % NTRK;
            lv_select_track(t);
        }
    } else if (id == VE_B) {
        if (lv_page == PG_ARP) {
            TSEL->p[P_APROB] = (int16_t)lv_clamp((int)TSEL->p[P_APROB] + s * (lv_shift ? 2 : 4), 0, 127);
        } else if (lv_page == PG_SEQ) lv_step_note_edit(s);
        else lv_cycle_preset(TSEL, s);
    } else if (id == VE_DATA) {
        /* FOCUS (VF_ALWAYS) handles the DATA encoder before it reaches here; if nothing is registered
           (help/empty page), keep DATA as a harmless no-op rather than cycling patterns. */
    }
}

/* ---- touch: handles, pinch zoom, modals, rail, pages ---- */
static uint8_t lv_tm_drag = 0;
static int16_t lv_touch_btn_id = -1;
static int8_t lv_touch_card = -1;
static int lv_touch_card_y = 0;

/* firmware.json "touch":"drag" gives every drag to the firmware (no host knob columns); the
 * four top value cards keep their up/down drag here, sending the same encoder events. */
static int lv_touch_card_drag(const vibe_event *e)
{
    if (e->type != VIBE_EV_TOUCH) return 0;
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
    if (e->id == VIBE_TOUCH_UP) {
        if (lv_touch_card >= 0) { lv_touch_card = -1; return 1; }
        return 0;
    }
    if (e->id == VIBE_TOUCH_MOVE) {
        if (lv_touch_card < 0) return 0;
        if (lv_help || lv_xy_modal || lv_track_modal || lv_perf_modal || lv_nav_open) { lv_touch_card = -1; return 1; }
        int dy = lv_touch_card_y - y;
        lv_touch_card_y = y;
        if (dy) lv_encoder_event(VE_1 + lv_touch_card, (float)dy / 5.0f);
        return 1;
    }
    if (e->id != VIBE_TOUCH_DOWN) return 0;
    lv_touch_card = -1;
    if (lv_help || lv_xy_modal || lv_track_modal || lv_perf_modal || lv_nav_open) return 0;
    if (lv_page == PG_PAT || vf_active()) return 0;
    if (y < CARD_Y || y >= CARD_Y + CARD_H) return 0;
    for (int i = 0; i < 4; i++) {
        int cx = CARD_X(i);
        if (x < cx || x >= cx + CARD_W) continue;
        lv_knob_t k[4];
        lv_get_knobs(k);
        if (!k[i].kind && !(k[i].label && k[i].label[0])) return 0;
        lv_touch_card = (int8_t)i;
        lv_touch_card_y = y;
        return 1;
    }
    return 0;
}

static void lv_tm_set_vol(int x)
{
    int rx, ry, rw, rh; lv_tm_vol_rect(&rx, &ry, &rw, &rh);
    int v = lv_clamp((x - rx) * 127 / (rw - 1), 0, 127);
    TSEL->p[P_LEVEL] = (int16_t)v;
}
static void lv_tm_set_pan(int x)
{
    int rx, ry, rw, rh; lv_tm_pan_rect(&rx, &ry, &rw, &rh);
    int v = lv_clamp(-64 + (x - rx) * 127 / (rw - 1), -64, 63);
    TSEL->p[P_PAN] = (int16_t)v;
}
static void lv_smp_drag_move_x(int x)
{
    int wx, wy, ww, wh; lv_smp_wave_rect(&wx, &wy, &ww, &wh);
    if (x < wx) x = wx;
    if (x > wx + ww - 1) x = wx + ww - 1;
    uint32_t norm = lv_smp_x_norm(x);
    smp_ui_t *u = &smp_ui[lv_smp_part()];
    if (lv_smp_drag == SMP_DRAG_TRIM0) {
        int pct = (int)(((uint64_t)norm * 100u) / 65535u);
        int mx = lv_clamp((int)TSEL->p[P_E6] - 1, 0, 99);
        TSEL->p[P_E5] = (int16_t)lv_clamp(pct, 0, mx);
    } else if (lv_smp_drag == SMP_DRAG_TRIM1) {
        int pct = (int)(((uint64_t)norm * 100u) / 65535u);
        int mn = lv_clamp((int)TSEL->p[P_E5] + 1, 1, 100);
        TSEL->p[P_E6] = (int16_t)lv_clamp(pct, mn, 100);
    } else if (lv_smp_drag == SMP_DRAG_SLICE) {
        int i = lv_smp_drag_idx;
        if (i < 1) i = 1;
        if (i >= (int)u->nsl) i = (int)u->nsl - 1;
        if (i >= 1 && i < (int)u->nsl) {
            uint32_t lo = (uint32_t)u->cut[i - 1] + 64u, hi = (uint32_t)u->cut[i + 1] - 64u;
            if (lo > hi) { lo = hi = u->cut[i]; }
            u->cut[i] = (uint16_t)lv_clamp((int)norm, (int)lo, (int)hi);
        }
    } else if (lv_smp_drag == SMP_DRAG_SCRUB) {
        uint32_t t0 = (uint32_t)lv_clamp((int)TSEL->p[P_E5], 0, 100) * 65535u / 100u;
        uint32_t t1 = (uint32_t)lv_clamp((int)TSEL->p[P_E6], 0, 100) * 65535u / 100u;
        if (t1 <= t0) t1 = t0 + 1u;
        int pct = 0;
        if (norm <= t0) pct = 0;
        else if (norm >= t1) pct = 100;
        else pct = (int)(((uint64_t)(norm - t0) * 100u) / (t1 - t0));
        u->scrub = (uint8_t)lv_clamp(pct, 0, 100);
        u->scrub_hold = 70;
    } else if (lv_smp_drag == SMP_DRAG_PAN) {
        uint32_t span = (uint32_t)lv_smp_span0;
        int span2 = (int)span;
        int dx = lv_smp_drag_x - x;
        int32_t nv = (int32_t)lv_smp_view0 + dx * span2 / (ww > 1 ? ww - 1 : 1);
        if (nv < 0) nv = 0;
        if (nv > (int32_t)(65535u - span)) nv = (int32_t)(65535u - span);
        u->view = (uint16_t)nv;
    }
}
static void lv_smp_drag_start(int x)
{
    lv_smp_drag = SMP_DRAG_NONE;
    smp_ui_t *u = &smp_ui[lv_smp_part()];
    uint32_t view = lv_smp_view_start(), span = lv_smp_view_span();
    uint32_t t0 = (uint32_t)lv_clamp((int)TSEL->p[P_E5], 0, 100) * 65535u / 100u;
    uint32_t t1 = (uint32_t)lv_clamp((int)TSEL->p[P_E6], 0, 100) * 65535u / 100u;
    if (t1 <= t0) t1 = 65535u;
    int ns = lv_clamp((int)u->nsl, 1, (int)SMP_UI_SLICES);
    int mode = lv_clamp((int)TSEL->p[P_E1], 0, SMP_NMODE - 1);
    int best = 99;
    int wx, wy, ww, wh; lv_smp_wave_rect(&wx, &wy, &ww, &wh);
    if (mode == SMP_SCRUB) {
        uint32_t sp = (uint32_t)lv_clamp((int)u->scrub, 0, 100);
        uint32_t sn = t0 + (uint32_t)(((uint64_t)(t1 - t0) * sp) / 100u);
        int px = lv_smp_norm_x(sn, view, span), d = x > px ? x - px : px - x;
        if (px < wx + 8) px = wx + 8;
        if (px > wx + ww - 9) px = wx + ww - 9;
        d = x > px ? x - px : px - x;
        if (d <= 14) { lv_smp_drag = SMP_DRAG_SCRUB; best = d; }
    }
    if (lv_smp_drag == SMP_DRAG_NONE && t0 >= view && t0 <= view + span) {
        int px = lv_smp_norm_x(t0, view, span), d = x > px ? x - px : px - x;
        if (d <= 10) { lv_smp_drag = SMP_DRAG_TRIM0; best = d; }
    }
    if (lv_smp_drag == SMP_DRAG_NONE && t1 >= view && t1 <= view + span) {
        int px = lv_smp_norm_x(t1, view, span), d = x > px ? x - px : px - x;
        if (d <= 10 && d < best) { lv_smp_drag = SMP_DRAG_TRIM1; best = d; }
    }
    if (lv_smp_drag == SMP_DRAG_NONE) {
        int bi = -1, bd = 9;
        for (int i = 1; i < ns; i++) {
            uint32_t cut = u->cut[i];
            if (cut < view || cut > view + span) continue;
            int px = lv_smp_norm_x(cut, view, span), d = x > px ? x - px : px - x;
            if (d < bd) { bd = d; bi = i; }
        }
        if (bi >= 0) { lv_smp_drag = SMP_DRAG_SLICE; lv_smp_drag_idx = (uint8_t)bi; }
    }
    if (lv_smp_drag == SMP_DRAG_NONE) {
        if (mode == SMP_SCRUB) lv_smp_drag = SMP_DRAG_SCRUB;
        else {
            lv_smp_drag = SMP_DRAG_PAN;
            lv_smp_drag_x = x;
            lv_smp_view0 = (int)view;
            lv_smp_span0 = (int)span;
        }
    }
    if (lv_smp_drag == SMP_DRAG_SCRUB) lv_smp_drag_move_x(x);
}

static void lv_touch_down(int x, int y)
{
    lv_nav_expire();
    if (lv_help) return;
    if (lv_xy_modal) {
        int rx, ry, rw, rh;
        lv_xy_close_rect(&rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { lv_xy_modal = 0; lv_xy_drag = 0; return; }
        lv_xy_learn_x_rect(&rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { lv_xy_begin_learn(1); return; }
        lv_xy_learn_y_rect(&rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { lv_xy_begin_learn(2); return; }
        int px, py, pw, ph; lv_xy_pad_rect(&px, &py, &pw, &ph);
        if (x >= px && x < px + pw && y >= py && y < py + ph) {
            lv_xy_drag = 1;
            lv_xy_touch_set(x, y);
            return;
        }
        return;
    }
    if (lv_xy_btn_hit(x, y)) {
        if (lv_xy_learn) { lv_xy_learn = 0; lv_xy_modal = 1; lv_xy_drag = 0; }
        else lv_xy_open();
        return;
    }
    if (lv_track_modal) {
        int rx, ry, rw, rh;
        lv_tm_close_rect(&rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { lv_track_modal_close(); return; }
        lv_tm_vol_rect(&rx, &ry, &rw, &rh);
        if (x >= rx - 8 && x < rx + rw + 8 && y >= ry - 4 && y < ry + rh + 4) {
            lv_tm_drag = 1; lv_tm_set_vol(x); return;
        }
        lv_tm_pan_rect(&rx, &ry, &rw, &rh);
        if (x >= rx - 8 && x < rx + rw + 8 && y >= ry - 4 && y < ry + rh + 4) {
            lv_tm_drag = 2; lv_tm_set_pan(x); return;
        }
        lv_tm_prev_rect(&rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { lv_cycle_track_engine(song.sel, -1); return; }
        lv_tm_next_rect(&rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { lv_cycle_track_engine(song.sel, 1); return; }
        lv_tm_bypass_rect(&rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { lv_track_bypass_toggle(song.sel); return; }
        lv_tm_mute_rect(&rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { TSEL->p[P_MUTE] = (int16_t)!TSEL->p[P_MUTE]; return; }
        lv_tm_solo_rect(&rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { lv_solo_mask ^= (uint8_t)(1u << song.sel); perf_solo = lv_solo_mask; return; }
        if (x < TM_X || x >= TM_X + TM_W || y < TM_Y || y >= TM_Y + TM_H) lv_track_modal_close();
        return;
    }
    if (lv_perf_modal) {
        int rx, ry, rw, rh;
        lv_perf_close_rect(&rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { lv_close_perf_modal(); return; }
        lv_perf_off_rect(&rx, &ry, &rw, &rh);
        if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { lv_perf_reset_latched(); return; }
        if (x >= PM_X && x < PM_X + PM_W && y >= PM_Y && y < PM_Y + PM_H) {
            int p = lv_perf_pad_hit(x, y);
            if (p >= 0) lv_perf_pad_action(p);
            return;
        }
        lv_close_perf_modal();
        return;
    }
    if (lv_header_page_hit(x, y)) {
        lv_nav_manual(lv_nav_open ? 0 : 1);
        return;
    }
    if (lv_nav_open) {
        int row = 0, idx = 0;
        if (lv_nav_hit(x, y, &row, &idx)) {
            if (row == 1) lv_nav_choose_section(idx);
            else lv_nav_choose_sub(idx);
            return;
        }
        lv_nav_manual(0);
        return;
    }
    int sec = lv_rail_sec_at(x, y);
    if (sec >= 0) {
        lv_section_press(sec);
        lv_lp_track(100 + sec);
        lv_touch_btn_id = (int16_t)(100 + sec);
        return;
    }
    int arrow = 0;
    int tr = lv_rail_track_at(x, y, &arrow);
    if (tr >= 0) {
        if (arrow) lv_track_modal_open(tr);
        else lv_select_track(tr);
        return;
    }
    if (lv_pat_open_at(x, y)) {
        if (lv_page == PG_PAT) lv_close_pat(); else lv_open_pat();
        return;
    }
    if (lv_page == PG_PAT) {
        for (int i = 0; i < (int)NPATTERNS && i < 14; i++) {
            int rx, ry, rw, rh; lv_pat_row_rect(i, &rx, &ry, &rw, &rh);
            if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) {
                lv_pat_load_row(i, 0);              /* single tap loads immediately, list stays open to audition */
                return;
            }
        }
        return;
    }
    if (lv_page == PG_SEQ) {
        int idx, lane;
        if (lv_grid_hit(x, y, &idx, &lane)) {
            lv_cursor = (uint8_t)idx;
            if (drum_track(TSEL)) lv_drum_lane = (uint8_t)lane;
            lv_step_toggle(song.sel, idx, lane);
        }
        return;
    }
    if (lv_page == PG_MIX) {
        if (y >= MIX_Y0 && y < MIX_Y0 + NTRK * MIX_STEP) {
            int t = (y - MIX_Y0) / MIX_STEP;
            int ry = MIX_Y0 + t * MIX_STEP;
            if (y < ry + MIX_H - 2) {
                if (!(lv_sub & 1)) {
                    if (x >= MIX_MUTE_X && x < MIX_MUTE_X + MIX_BTN_W && y >= ry + 1 && y < ry + 17)
                        trk[t].p[P_MUTE] = (int16_t)!trk[t].p[P_MUTE];
                    else if (x >= MIX_SOLO_X && x < MIX_SOLO_X + MIX_BTN_W && y >= ry + 1 && y < ry + 17) {
                        lv_solo_mask ^= (uint8_t)(1u << t);
                        perf_solo = lv_solo_mask;
                    } else lv_select_track(t);
                } else {
                    lv_select_track(t);
                    static const uint16_t FXP[4] = {P_DUCK, P_CHOR, P_DLY, P_REV};
                    int f = (x - (VX0 + 116)) / 76;
                    int bx = VX0 + 116 + f * 76;
                    if (f >= 0 && f < 4 && x >= bx && x < bx + 50) {
                        int v = lv_clamp((x - bx) * 127 / 50, 0, 127);
                        trk[t].p[FXP[f]] = (int16_t)v;
                    }
                }
            }
        }
        return;
    }
    if (lv_page == PG_ARP && lv_sub == 2) {
        int lane, step;
        if (lv_arp_cell_hit(x, y, &lane, &step)) { lv_arp_toggle(lane, step); return; }
    }
    if (lv_sampler_page()) {
        int sx, sy, sw, sh; lv_smp_bank_rect(&sx, &sy, &sw, &sh);
        if (x >= sx && x < sx + sw && y >= sy && y < sy + sh) { lv_smp_bank_cycle(); return; }
        lv_smp_slot_rect(&sx, &sy, &sw, &sh);
        if (x >= sx && x < sx + sw && y >= sy && y < sy + sh) { lv_smp_slot_cycle(); return; }
        lv_smp_rec_rect(&sx, &sy, &sw, &sh);
        if (x >= sx && x < sx + sw && y >= sy && y < sy + sh) { lv_smp_rec_toggle(); return; }
        lv_smp_play_rect(&sx, &sy, &sw, &sh);
        if (x >= sx && x < sx + sw && y >= sy && y < sy + sh) { lv_smp_audition_toggle(); return; }
        int zx, zy, zw, zh; lv_smp_zoom_rect(&zx, &zy, &zw, &zh);
        if (x >= zx && x < zx + zw && y >= zy && y < zy + zh) { lv_smp_cycle_zoom(); return; }
        int wx, wy, ww, wh; lv_smp_wave_rect(&wx, &wy, &ww, &wh);
        if (x >= wx && x < wx + ww && y >= wy && y < wy + wh) {
            if (lv_touch_contacts == 1u && fm1_ms - lv_pinch_t < 800u) {
                lv_tp_x[1] = x; lv_tp_y[1] = y;
                lv_touch_contacts = 2u;
                lv_pinch_last = (lv_tp_x[0] > lv_tp_x[1] ? lv_tp_x[0] - lv_tp_x[1] : lv_tp_x[1] - lv_tp_x[0]) +
                                (lv_tp_y[0] > lv_tp_y[1] ? lv_tp_y[0] - lv_tp_y[1] : lv_tp_y[1] - lv_tp_y[0]);
                if (lv_pinch_last < 24) lv_pinch_last = 24;
                lv_smp_drag = SMP_DRAG_NONE;
                return;
            }
            lv_touch_contacts = 1u;
            lv_tp_x[0] = x; lv_tp_y[0] = y;
            lv_pinch_t = fm1_ms;
            lv_smp_drag_start(x);
            return;
        }
        return;
    }
    if (lv_page == PG_PATCH) {
        if (!lv_patch_edit) {
            for (int m = 0; m < LV_PATCH_MACROS; m++) {
                int cx, cy, cw, ch;
                lv_macro_card_rect(m, &cx, &cy, &cw, &ch);
                if (x < cx || x >= cx + cw || y < cy || y >= cy + ch) continue;
                for (int slot = 0; slot < LV_PATCH_DESTS; slot++) {
                    int rx, ry, rw, rh;
                    lv_macro_row_rect(m, slot, &rx, &ry, &rw, &rh);
                    if (x >= rx && x < rx + rw && y >= ry && y < ry + rh) { lv_patch_enter_edit(m, slot); return; }
                }
                lv_patch_enter_edit(m, 0);
                return;
            }
            return;
        }
        int bx, by, bw, bh;
        lv_macro_back_rect(&bx, &by, &bw, &bh);
        if (x >= bx && x < bx + bw && y >= by && y < by + bh) { lv_patch_back(); return; }
        for (int slot = 0; slot < LV_PATCH_DESTS; slot++) {
            int sx, sy, sw, sh;
            lv_macro_slot_rect(slot, &sx, &sy, &sw, &sh);
            if (x >= sx && x < sx + sw && y >= sy && y < sy + sh) { lv_macro_line = (uint8_t)slot; return; }
        }
        int lx, ly, lw, lh;
        lv_macro_list_rect(&lx, &ly, &lw, &lh);
        if (x >= lx && x < lx + lw && y >= ly && y < ly + lh) {
            int vis = (y - ly) / 13;
            if (vis >= 0 && vis < 8) {
                macro_t *mc = lv_patch_macro(lv_macro_edit);
                uint32_t sel = lv_macro_dest_sel(&mc->dest[lv_macro_line & 1]);
                uint32_t idx = lv_macro_list_first(sel) + (uint32_t)vis;
                if (idx < LV_MACRO_CAT_N) lv_macro_set_catalog(idx);
            }
            return;
        }
        return;
    }
    if (lv_page == PG_PERF) lv_open_perf_modal();
}

static void lv_touch_move(int x, int y)
{
    if (lv_xy_modal) {
        if (lv_xy_drag) lv_xy_touch_set(x, y);
        return;
    }
    if (lv_track_modal) {
        if (lv_tm_drag == 1) lv_tm_set_vol(x);
        else if (lv_tm_drag == 2) lv_tm_set_pan(x);
        return;
    }
    if (lv_perf_modal) return;
    if (lv_sampler_page() && lv_touch_contacts >= 2u) {
        int d0 = (x > lv_tp_x[0] ? x - lv_tp_x[0] : lv_tp_x[0] - x) + (y > lv_tp_y[0] ? y - lv_tp_y[0] : lv_tp_y[0] - y);
        int d1 = (x > lv_tp_x[1] ? x - lv_tp_x[1] : lv_tp_x[1] - x) + (y > lv_tp_y[1] ? y - lv_tp_y[1] : lv_tp_y[1] - y);
        if (d0 <= d1) { lv_tp_x[0] = x; lv_tp_y[0] = y; }
        else { lv_tp_x[1] = x; lv_tp_y[1] = y; }
        int dx = lv_tp_x[0] > lv_tp_x[1] ? lv_tp_x[0] - lv_tp_x[1] : lv_tp_x[1] - lv_tp_x[0];
        int dy = lv_tp_y[0] > lv_tp_y[1] ? lv_tp_y[0] - lv_tp_y[1] : lv_tp_y[1] - lv_tp_y[0];
        int dist = dx + dy;
        if (dist < 24) dist = 24;
        int wx, wy, ww, wh; lv_smp_wave_rect(&wx, &wy, &ww, &wh);
        smp_ui_t *u = &smp_ui[lv_smp_part()];
        uint32_t oldspan = lv_smp_view_span();
        uint32_t view = lv_smp_view_start();
        int cx = (lv_tp_x[0] + lv_tp_x[1]) / 2;
        if (cx < wx) cx = wx;
        if (cx > wx + ww - 1) cx = wx + ww - 1;
        uint32_t center_norm = view + (uint32_t)(((uint64_t)(cx - wx) * oldspan) / (uint32_t)(ww - 1));
        uint32_t nz = (uint32_t)u->zoom * (uint32_t)dist / (uint32_t)(lv_pinch_last > 0 ? lv_pinch_last : 24);
        if (nz < 16u) nz = 16u;
        if (nz > 256u) nz = 256u;
        if (nz != u->zoom) {
            u->zoom = (uint16_t)nz;
            uint32_t ns = lv_smp_view_span();
            int32_t nv = (int32_t)center_norm - (int32_t)(((uint64_t)(cx - wx) * ns) / (uint32_t)(ww - 1));
            if (nv < 0) nv = 0;
            if (nv > (int32_t)(65535u - ns)) nv = (int32_t)(65535u - ns);
            u->view = (uint16_t)nv;
        }
        lv_pinch_last = dist;
        return;
    }
    if (lv_sampler_page() && lv_smp_drag != SMP_DRAG_NONE) lv_smp_drag_move_x(x);
}

static void lv_touch_up(int x, int y)
{
    (void)x; (void)y;
    if (lv_xy_modal) { lv_xy_drag = 0; return; }
    if (lv_touch_btn_id >= 0) { lv_lp_release(lv_touch_btn_id); lv_touch_btn_id = -1; }
    if (lv_track_modal) { lv_tm_drag = 0; return; }
    if (lv_perf_modal) return;
    if (lv_touch_contacts) { lv_touch_contacts = 0; lv_smp_drag = SMP_DRAG_NONE; }
    lv_smp_drag = SMP_DRAG_NONE;
    lv_tm_drag = 0;
}

void vibe_on_event(const vibe_event *e)
{
    lv_lp_poll();
    if (lv_touch_card_drag(e)) { lv_daw_sync_all(); return; }
    int fid = -1;
    int r = vf_event(e, &fid);
    if (r == VF_PRESS) {
        lv_focus_press(fid);
        lv_daw_sync_all();
        return;
    }
    if (r != VF_NO) return;
    switch (e->type) {
    case VIBE_EV_NOTE:
        lv_note_event(e);
        break;
    case VIBE_EV_PAD:
        lv_pad_event(e->id, e->down, e->value);
        break;
    case VIBE_EV_BUTTON:
        lv_button_event(e);
        break;
    case VIBE_EV_ENCODER:
        lv_encoder_event(e->id, e->value);
        break;
    case VIBE_EV_MIDI: {
        uint8_t st = e->midi[0], hi = (uint8_t)(st & 0xF0u);
        if (hi == 0xD0u) perf_mod_set(e->midi[1] & 127);            /* channel aftertouch -> perf FX modulation */
        else if (hi == 0xA0u) perf_mod_set(e->midi[2] & 127);       /* poly aftertouch */
        if (st >= 0x80u) lv_q_midi(st, e->midi[1] & 127u, e->midi[2] & 127u);
        break; }
    case VIBE_EV_TOUCH:
        if (e->id == VIBE_TOUCH_DOWN) lv_touch_down(VIBE_TOUCH_X(e), VIBE_TOUCH_Y(e));
        else if (e->id == VIBE_TOUCH_MOVE) lv_touch_move(VIBE_TOUCH_X(e), VIBE_TOUCH_Y(e));
        else if (e->id == VIBE_TOUCH_UP) lv_touch_up(VIBE_TOUCH_X(e), VIBE_TOUCH_Y(e));
        break;
    case VIBE_EV_PARAM:
        lv_daw_from_host(e->id, e->value);
        break;
    case VIBE_EV_SAVE:
        lv_store_save();
        break;
    case VIBE_EV_TRANSPORT:
        if (e->id == VIBE_TRANSPORT_TEMPO) {
            if (e->value >= 12.0f && e->value <= 400.0f)
                song.g[G_BPM] = (int16_t)lv_clamp(lv_round(e->value), 12, 240);
        } else if (e->id == VIBE_TRANSPORT_PLAY) {
            lv_q_transport(e->down ? 1 : 2);
        }
        break;
    case VIBE_EV_FADER:
        if (e->id < NTRK && e->value >= 0.0f && e->value <= 1.0f) {
            trk[e->id].p[P_LEVEL] = (int16_t)lv_clamp(lv_round(e->value * 127.0f), 0, 127);
        }
        break;
    case VIBE_EV_PEDAL:
        if (e->id == VIBE_PEDAL_SWITCH) {
            uint8_t ch = (uint8_t)(trk_midi_ch((uint32_t)song.sel) & 15u);
            lv_q_midi((uint8_t)(0xB0u | ch), 64, e->down ? 127 : 0);
        }
        break;
    default: break;
    }
    lv_daw_sync_all();
}

#endif /* LV_UI_H */

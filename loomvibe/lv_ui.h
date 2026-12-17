/* SPDX-License-Identifier: GPL-3.0-only
 * LoomVibe display, controls, touch and FOCUS (480 x 320, house layout).
 */
#ifndef LV_UI_H
#define LV_UI_H

#define UBG    0x0B0D12
#define UFG    0xE6EAF2
#define UDIM   0x8A93A6
#define UMUTED 0x5B6577
#define UCELL  0x141A26
#define UCELL2 0x24314A
#define USEP   0x1C2333
#define URED   0xFF5A4D
#define UGREEN 0x6EE7A8
#define UACC   0xFF6A1A
#define UYELLOW 0xF5C93F

enum {
    PG_START = 0, PG_SOUND, PG_ENV, PG_LFO, PG_ARP, PG_FX, PG_SEQ,
    PG_MIX, PG_GLOBAL, PG_PAT
};
static uint8_t lv_page = PG_START, lv_sub, lv_prev_page = PG_START, lv_prev_sub;
static uint8_t lv_help, lv_shift;
static uint8_t lv_cursor, lv_drum_lane = 0;
static uint8_t lv_pat_sel, lv_pat_list_sel;
static char lv_toast_buf[48];
static uint32_t lv_toast_ms;
static float lv_enc_acc[24];
static vibe_device_info lv_dev;
static uint8_t lv_pad_kind[VIBE_PADS_MAX];

static const char *const LV_KEY_NAME[6] = {"SOUND", "ENV", "LFO", "ARP", "FX", "SEQ"};
static const uint32_t LV_KEY_RGB[6] = {0xB38CFF, 0xF5C93F, 0x6EE7A8, 0xFF6A1A, 0x3FA9F5, 0xFF5A8A};
static const uint32_t LV_TRK_RGB[5] = {0x60B0FF, 0xFF9628, 0x6EDC96, 0xFF6096, 0xF5C93F};
static const char *const LV_SOFT[6] = {"MIX", "PAT", "PREV", "NEXT", "SAVE", "GLOBAL"};
static const char *const LV_SOFT_SH[6] = {"MIX", "PAT", "ENG -", "ENG +", "LOAD", "GLOBAL"};
static const char *const LV_HELP[] = {
    "K1-K6", "pages: SOUND ENV LFO ARP FX SEQ (again: sub-page)",
    "F1-F6", "MIX PAT PREV NEXT SAVE GLOBAL",
    "1-4", "the four values above the soft keys",
    "A / B", "track / sound (SEQ: step / note)",
    "DATA", "pattern; push: load (SEQ: toggle step)",
    "SHIFT", "fine; +F3/F4 engine; F5 loads state; +REC clears",
    "KEYS", "play the selected track (OCT -/+ moves them)",
    "PADS", "chords 1-8, 9-16 strummed (SHIFT: single note); SEQ: steps; MIX: mute / solo",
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
static int lv_colx(int i) { return 10 + i * 115 + 57; }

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
    case PG_MIX: return "MIXER";
    case PG_GLOBAL: return "GLOBAL";
    case PG_PAT: return "PATTERNS";
    default: return "PERFORM";
    }
}
static uint32_t lv_page_col(void)
{
    if (lv_page >= PG_SOUND && lv_page <= PG_SEQ) return LV_KEY_RGB[lv_page - 1];
    if (lv_page == PG_MIX || lv_page == PG_GLOBAL) return UACC;
    if (lv_page == PG_PAT) return LV_KEY_RGB[5];
    return LV_TRK_RGB[song.sel % NTRK];
}
static int lv_sub_count(void)
{
    switch (lv_page) {
    case PG_SOUND: return 2;
    case PG_ENV: return 3;
    case PG_LFO: return 3;
    case PG_ARP: return 4;
    case PG_FX: return 8;
    case PG_SEQ: return 2;
    case PG_GLOBAL: return 2;
    default: return 1;
    }
}
static const char *lv_sub_title(int i)
{
    static const char *const ENV_T[3] = {"AMP ENV", "FLT ENV", "ENV MOD"};
    static const char *const LFO_T[3] = {"LFO", "DEST", "LFO 2"};
    static const char *const ARP_T[4] = {"ARP", "ARP 2", "SCALE", "CHORD"};
    static const char *const FX_T[8] = {"FX", "SLICER", "INSERT", "INS 2", "TAPE", "REVERB", "CHORUS", "SIDE"};
    static const char *const SEQ_T[2] = {"GRID", "TRACK"};
    static const char *const GLO_T[2] = {"TEMPO", "SYS"};
    if (lv_page == PG_SOUND) {
        const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
        if (e->page_title[i] && e->page_title[i][0]) return e->page_title[i];
        return i ? "EDIT 2" : "EDIT 1";
    }
    switch (lv_page) {
    case PG_ENV: return ENV_T[i % 3];
    case PG_LFO: return LFO_T[i % 3];
    case PG_ARP: return ARP_T[i % 4];
    case PG_FX: return FX_T[i % 8];
    case PG_SEQ: return SEQ_T[i % 2];
    case PG_GLOBAL: return GLO_T[i % 2];
    default: return "";
    }
}

/* ---- shared geometry ---- */
static int lv_tab_x(int i) { return 10 + i * (460 / 6); }
static int lv_tab_w(void) { return 460 / 6 - 6; }
static int lv_tab_at(int x, int y)
{
    if (y < 40 || y >= 68 || x < 10 || x >= 470) return -1;
    int i = (x - 10) / (460 / 6);
    return i >= 0 && i < 6 ? i : -1;
}
static int lv_track_x(int t) { return 176 + t * 20; }
static int lv_track_at(int x, int y)
{
    if (y < 0 || y >= 35) return -1;
    for (int t = 0; t < 5; t++) {
        int cx = lv_track_x(t);
        if (x >= cx - 9 && x < cx + 10) return t;
    }
    return -1;
}
static int lv_chip_x(int i) { int n = lv_sub_count(); return 10 + i * (460 / n); }
static int lv_chip_w(void) { int n = lv_sub_count(); return 460 / n - 4; }
static int lv_chip_hit(int x, int y)
{
    if (y < 70 || y >= 97 || x < 10 || x >= 470) return -1;
    int n = lv_sub_count();
    if (n <= 1) return -1;
    int i = (x - 10) / (460 / n);
    return i >= 0 && i < n ? i : -1;
}
static int lv_pat_open_at(int x, int y) { return y >= 0 && y < 35 && x >= 272 && x < 318; }

/* ---- page actions ---- */
static void lv_set_page(uint8_t p, uint8_t sub)
{
    lv_page = p; lv_sub = sub;
    if (p == PG_PAT) lv_pat_list_sel = lv_pat_sel;
}
static void lv_tab_press(int tab)
{
    if (tab < 0 || tab >= 6) return;
    uint8_t target = (uint8_t)(PG_SOUND + tab);
    if (lv_page == target) lv_sub = (uint8_t)((lv_sub + 1u) % (uint32_t)lv_sub_count());
    else lv_set_page(target, 0);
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
static void lv_select_track(int t)
{
    if (t < 0) t = 0;
    if (t >= NTRK) t = NTRK - 1;
    song.sel = (uint8_t)t;
}

/* ---- knob descriptors ---- */
enum {
    KK_TRACK = 1, KK_GLOBAL, KK_SC, KK_MASTER, KK_CLICK, KK_COUNTIN,
    KK_STEP_NOTE, KK_STEP_VEL, KK_STEP_CHANCE, KK_STEP_RATCH, KK_STEP_NUDGE
};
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
static void lv_knob_custom(lv_knob_t *k, int kind)
{
    memset(k, 0, sizeof *k);
    k->kind = (uint8_t)kind;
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
    } else {
        static const char *const NM[3] = {"OFF", "1 BAR", "2 BAR"};
        k->label = "COUNT-IN";
        int v = lv_clamp(cin_bars, 0, 2);
        lv_str_cpy(k->value, sizeof k->value, NM[v]);
        k->min = 0; k->max = 2; k->val = v; k->norm = v / 2.0f;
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
        for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, (uint16_t)(P_E0 + (lv_sub ? 4 : 0) + i));
        break;
    case PG_ENV:
        if (lv_sub == 0) {
            static const uint16_t IDs[4] = {P_ATK, P_DEC, P_SUS, P_REL};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 1) {
            static const uint16_t IDs[4] = {P_FATK, P_FDEC, P_FSUS, P_FREL};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else {
            static const uint16_t IDs[4] = {P_FAMT, P_ED_FLT, P_ED_PIT, P_ED_SHP};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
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
            static const uint16_t IDs[4] = {P_LSYNC, P_LTRIG, P_LPOL, P_LPHASE};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        }
        break;
    case PG_ARP:
        if (lv_sub == 0) {
            static const uint16_t IDs[4] = {P_AMODE, P_ARATE, P_AOCT, P_AGATE};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 1) {
            static const uint16_t IDs[4] = {P_ASWING, P_APROB, P_AHOLD, P_AWEIRD};
            for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        } else if (lv_sub == 2) {
            static const uint16_t IDs[4] = {P_ROOT, P_SCALE, P_QUANT, P_TRANS};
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
    case PG_MIX: {
        static const uint16_t IDs[4] = {P_LEVEL, P_PAN, P_REV, P_DLY};
        for (int i = 0; i < 4; i++) lv_knob_param(&k[i], KK_TRACK, IDs[i]);
        break; }
    case PG_GLOBAL:
        if (lv_sub == 0) {
            lv_knob_param(&k[0], KK_GLOBAL, G_BPM);
            lv_knob_param(&k[1], KK_GLOBAL, G_SWING);
            lv_knob_custom(&k[2], KK_MASTER);
            lv_knob_param(&k[3], KK_GLOBAL, G_TUNE);
        } else {
            lv_knob_custom(&k[0], KK_CLICK);
            lv_knob_custom(&k[1], KK_COUNTIN);
            lv_knob_param(&k[2], KK_GLOBAL, G_ROUTE);
            lv_knob_param(&k[3], KK_GLOBAL, G_CLOCK);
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
    case KK_CLICK: nv = (q->val + (steps > 0 ? 1 : -1) + 3) % 3; break;
    case KK_COUNTIN: nv = (q->val + (steps > 0 ? 1 : -1) + 3) % 3; break;
    case KK_STEP_NOTE: nv = q->val + steps; break;
    case KK_STEP_VEL: nv = q->val + steps * (lv_shift ? 1 : 2); break;
    case KK_STEP_CHANCE: nv = q->val + steps * (lv_shift ? 1 : 2); break;
    case KK_STEP_RATCH: nv = q->val + (steps > 0 ? 1 : -1); break;
    case KK_STEP_NUDGE: nv = q->val + steps; break;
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
    else if (q->kind == KK_CLICK || q->kind == KK_COUNTIN) lv_knob_set_value(i, 0);
    else if (q->kind == KK_STEP_NOTE) lv_knob_set_value(i, 60);
    else if (q->kind == KK_STEP_VEL) lv_knob_set_value(i, 96);
    else if (q->kind == KK_STEP_CHANCE) lv_knob_set_value(i, 100);
    else if (q->kind == KK_STEP_RATCH) lv_knob_set_value(i, 1);
    else if (q->kind == KK_STEP_NUDGE) lv_knob_set_value(i, 0);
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
    vg_text("LOOM", 12, 8, VG_MED, UACC, VG_LEFT);
    vg_text(lv_page_title(), 62, 8, VG_MED, pc, VG_LEFT);
    for (int t = 0; t < NTRK; t++) {
        char l[2];
        if (t == NPART) { l[0] = 'D'; l[1] = 0; } else { l[0] = (char)('1' + t); l[1] = 0; }
        int on = t == song.sel;
        int mu = trk[t].p[P_MUTE] != 0;
        uint32_t c = mu ? URED : LV_TRK_RGB[t];
        if (!on && !mu) c = vg_mix(UBG, c, 0.5f);
        int x = lv_track_x(t);
        vg_text(l, x, 7, VG_MED, c, VG_CENTER);
        if (on) vg_rect(x - 5, 27, 10, 2, LV_TRK_RGB[t]);
        if (mu) vg_rect(x - 5, 17, 10, 2, URED);
    }
    b[0] = 'P'; vg_itoa((int)(lv_pat_sel % NPATTERNS) + 1, b + 1);
    vg_text(b, 278, 8, VG_MED, (lv_page == PG_PAT) ? pc : UDIM, VG_LEFT);
    vg_itoa(song.g[G_BPM], b);
    vg_text(b, 428, 8, VG_MED, UDIM, VG_RIGHT);
    if (song.playing) vg_tri(436, 9, 448, 16, 436, 23, UGREEN);
    else vg_rect(436, 10, 11, 11, UMUTED);
    vg_rect(10, 34, 460, 1, USEP);
}

static void lv_draw_tabs(void)
{
    for (int i = 0; i < 6; i++) {
        int x = lv_tab_x(i), w = lv_tab_w(), on = lv_page == PG_SOUND + i;
        vg_round(x, 41, w, 26, 5, on ? LV_KEY_RGB[i] : UCELL);
        vg_text(LV_KEY_NAME[i], x + w / 2, 46, VG_BOLD, on ? 0x111214 : UDIM, VG_CENTER);
    }
}

static void lv_draw_chips(void)
{
    int n = lv_sub_count();
    if (n <= 1) return;
    uint32_t col = lv_page_col();
    for (int i = 0; i < n; i++) {
        int x = lv_chip_x(i), w = lv_chip_w(), on = i == (int)lv_sub;
        vg_round(x, 71, w, 24, 4, on ? col : UCELL);
        vg_text(lv_sub_title(i), x + w / 2, 75, w > 100 ? VG_MED : VG_BOLD, on ? 0x111214 : UDIM, VG_CENTER);
    }
}

static void lv_draw_meters(const lv_knob_t k[4], uint32_t col)
{
    for (int i = 0; i < 4; i++) {
        int x = 10 + i * 115 + 16, w = 82, y = 126, h = 52;
        int fh = (int)(k[i].norm * (float)h + 0.5f);
        if (fh < 0) fh = 0; if (fh > h) fh = h;
        vg_round(x, y, w, h, 4, UCELL);
        if (k[i].bipolar) {
            int mid = h / 2;
            if (fh >= mid) vg_round(x, y + h - fh, w, fh - mid, 3, col);
            else { int bot = mid - fh; vg_round(x, y + mid, w, bot, 3, col); }
        } else {
            vg_round(x, y + h - fh, w, fh, 3, col);
        }
        vg_text(k[i].label ? k[i].label : "", 10 + i * 115 + 57, 106, VG_BOLD, UDIM, VG_CENTER);
    }
}

static void lv_draw_env_graph(void)
{
    const int16_t *p = TSEL->p;
    int a = lv_sub == 0 ? P_ATK : P_FATK;
    int d = lv_sub == 0 ? P_DEC : P_FDEC;
    int s = lv_sub == 0 ? P_SUS : P_FSUS;
    int r = lv_sub == 0 ? P_REL : P_FREL;
    float x0 = 22, y0 = 178, h = 58, w = 436;
    float ta = (float)lv_clamp(p[a], 0, 127) / 127.0f;
    float td = (float)lv_clamp(p[d], 0, 127) / 127.0f;
    float sv = (float)lv_clamp(p[s], 0, 127) / 127.0f;
    float tr = (float)lv_clamp(p[r], 0, 127) / 127.0f;
    float tot = ta + td + 0.35f + tr + 0.01f, k = w / tot;
    float xa = x0 + ta * k, xd = xa + td * k, xs = xd + 0.35f * k, xr = xs + tr * k;
    uint32_t col = LV_KEY_RGB[1];
    vg_round(10, 102, 460, 84, 6, UCELL);
    vg_line(x0, y0, xa, y0 - h, 2.5f, col);
    vg_line(xa, y0 - h, xd, y0 - h * sv, 2.5f, col);
    vg_line(xd, y0 - h * sv, xs, y0 - h * sv, 2.5f, col);
    vg_line(xs, y0 - h * sv, xr, y0, 2.5f, col);
}
static void lv_draw_lfo_graph(void)
{
    uint32_t col = LV_KEY_RGB[2];
    vg_round(10, 102, 460, 84, 6, UCELL);
    int wave = TSEL->p[P_LWAVE];
    float ph = (float)(TSEL->p[P_LPHASE] & 127) / 127.0f;
    float px = 14, py = 144;
    for (int x = 14; x <= 466; x += 2) {
        float t = (float)(x - 14) / 452.0f;
        float a = t * 2.0f + ph; a -= (int)a;
        float y;
        if (wave == 1) { float s = a < 0.5f ? a * 4.0f - 1.0f : 3.0f - a * 4.0f; y = s; }
        else if (wave == 2) { y = a * 2.0f - 1.0f; }
        else if (wave == 3) { y = a < 0.5f ? 1.0f : -1.0f; }
        else if (wave == 4) { y = ((x / 18) & 1) ? 0.5f : -0.5f; }
        else y = vd_sin(a);
        float yy = 144.0f - y * 30.0f;
        vg_line(px, py, (float)x, yy, 2.2f, col);
        px = (float)x; py = yy;
    }
}

static void lv_grid_geom(int *x0, int *y0, int *cw, int *ch, int *rows)
{
    if (drum_track(TSEL)) { *x0 = 30; *y0 = 104; *cw = 27; *ch = 10; *rows = 8; }
    else { *x0 = 14; *y0 = 104; *cw = 28; *ch = 20; *rows = 4; }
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
    uint32_t tcol = LV_TRK_RGB[song.sel % NTRK];
    int drum = drum_track(t);
    int bank = drum ? (lv_cursor / 16) * 16 : 0;
    int play_idx = (int)(t->seq_idx % NSTEP);
    vg_round(8, 100, 464, 88, 5, UCELL);
    for (int r = 0; r < rows; r++) {
        if (drum) {
            static const char *const AB[8] = {"BD", "SD", "CP", "CH", "OH", "TM", "RS", "CB"};
            vg_text(AB[r], 12, y0 + r * ch - 1, VG_SMALL, lv_drum_lane == r ? tcol : UDIM, VG_LEFT);
        }
        for (int c = 0; c < 16; c++) {
            int idx = drum ? bank + c : r * 16 + c;
            step_t *s = &t->step[idx];
            int on, cur = idx == (int)lv_cursor, pl = song.playing && idx == play_idx;
            uint32_t col = UCELL2;
            if (drum) {
                on = (s->time == ST_NOTE && (s->hit & (1u << r))) || (s->hit & (1u << r));
                if (on) col = tcol;
                if (pl && on) col = 0xFFFFFF;
                if (cur) vg_frame(x0 + c * cw, y0 + r * ch, cw - 1, ch - 1, 1, 0xFFFFFF);
            } else {
                on = lv_step_active(s);
                if (s->time == ST_NOTE && s->n) col = (s->flags & SF_ACCENT) ? vg_mix(tcol, 0xFFFFFF, 0.35f) : tcol;
                else if (s->time == ST_TIE) col = vg_mix(UBG, tcol, 0.45f);
                else col = UCELL2;
                if (pl && on) col = 0xFFFFFF;
                if (cur) vg_frame(x0 + c * cw, y0 + r * ch, cw - 2, ch - 2, 2, 0xFFFFFF);
                if (on && s->flags & SF_SLIDE) vg_rect(x0 + c * cw + 3, y0 + r * ch + ch - 5, cw - 8, 2, UYELLOW);
            }
            vg_round(x0 + c * cw + 2, y0 + r * ch + 2, cw - 4, ch - 4, 2, col);
        }
    }
    if (drum) {
        /* lane cursor + step cursor info */
        char b[24]; b[0] = 0;
        static const char *const LN[8] = {"KICK", "SNARE", "CLAP", "HATCL", "HATOP", "TOM", "RIM", "BELL"};
        lv_str_cat(b, sizeof b, LN[lv_drum_lane & 7]);
        vg_text(b, 462, 103, VG_SMALL, tcol, VG_RIGHT);
    }
}

static void lv_draw_pat_list(void)
{
    vg_text("FACTORY PATTERNS", 16, 75, VG_MED, LV_KEY_RGB[5], VG_LEFT);
    vg_text("A/DATA: select · ENTER: load", 464, 78, VG_SMALL, UDIM, VG_RIGHT);
    for (int i = 0; i < (int)NPATTERNS && i < 14; i++) {
        int col = i < 7 ? 0 : 1, row = i < 7 ? i : i - 7;
        int x = 10 + col * 232, y = 104 + row * 23, w = 224, h = 20;
        int on = i == (int)lv_pat_list_sel;
        vg_round(x, y, w, h, 4, on ? LV_KEY_RGB[5] : UCELL);
        char b[24]; b[0] = 0;
        b[0] = (char)('0' + (i + 1) / 10);
        b[1] = (char)('0' + (i + 1) % 10);
        b[2] = ' '; b[3] = 0;
        lv_str_cat(b, sizeof b, PATTERNS[i].name);
        vg_text(b, x + 10, y + 3, VG_BOLD, on ? 0x111214 : UFG, VG_LEFT);
    }
    vg_text("tap again to load · F2 / RETURN: back", 240, 268, VG_SMALL, UDIM, VG_CENTER);
}

/* ---- FM-1 FX visualisations, adapted to the 460 x 84 VIBE graph strip ---- */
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
    static const uint32_t BASE[4] = { 0xE1A04B, 0x37D7BE, 0xF0373C, 0xBE55FF };
    uint32_t col = lv_tone_rgb(BASE[rtype], tone);
    uint32_t dim_col = lv_tone_rgb(BASE[rtype], -50);
    uint32_t dark_fill = lv_tone_rgb(BASE[rtype], -60);
    const int32_t xc = 240, y_floor = 180;
    const int32_t r_cave = 62 + (size * 126) / 127;      /* 62 .. 188 */
    const int32_t h_cave = 26 + (size * 46) / 127;       /* 26 .. 72 */
    vg_round(10, 102, 460, 84, 6, UCELL);
    int32_t prev_x = xc - r_cave, prev_y = y_floor;
    for (int32_t x = xc - r_cave; x <= xc + r_cave; x += 2) {
        int32_t dx = x - xc, num = r_cave * r_cave - dx * dx;
        if (num < 0) num = 0;
        int32_t arch_h = (int32_t)lv_isqrt_u32((uint32_t)num) * h_cave / r_cave;
        int32_t rough = ((((x * 37) ^ 0x55) & 7) - 3) * 3 / 4;
        int32_t y_roof = y_floor - arch_h + rough;
        if (y_roof < 106) y_roof = 106;
        if (y_roof > y_floor) y_roof = y_floor;
        if (y_floor > y_roof) vg_rect(x, y_roof, 2, y_floor - y_roof, dark_fill);
        if (x > xc - r_cave) vg_line((float)prev_x, (float)prev_y, (float)x, (float)y_roof, 2.2f, col);
        prev_x = x; prev_y = y_roof;
    }
    vg_line((float)(xc - r_cave - 6), (float)y_floor, (float)(xc + r_cave + 6), (float)y_floor, 1.8f, dim_col);
    for (int32_t rx = xc - r_cave + 12; rx <= xc + r_cave - 12; rx += 22) {
        vg_line((float)(rx - 3), (float)y_floor, (float)rx, (float)(y_floor - 3), 1.4f, dim_col);
        vg_line((float)rx, (float)(y_floor - 3), (float)(rx + 3), (float)y_floor, 1.4f, dim_col);
    }
    int32_t nstals = 2 + (damp * 12) / 127;
    int32_t span = (r_cave * 15) / 10;
    int32_t step = span / (nstals + 1);
    for (int32_t s = 0; s < nstals; s++) {
        int32_t sx = xc - span / 2 + (s + 1) * step;
        int32_t dx = sx - xc, num = r_cave * r_cave - dx * dx;
        if (num < 0) num = 0;
        int32_t arch_h = (int32_t)lv_isqrt_u32((uint32_t)num) * h_cave / r_cave;
        int32_t sy = y_floor - arch_h;
        if (sy < 108) sy = 108;
        int32_t slen = 5 + ((s * 5 + 9) % 12);
        if (sy + slen > y_floor - 2) slen = y_floor - 2 - sy;
        if (slen < 2) slen = 2;
        vg_line((float)(sx - 2), (float)sy, (float)sx, (float)(sy + slen), 1.6f, col);
        vg_line((float)(sx + 2), (float)sy, (float)sx, (float)(sy + slen), 1.6f, col);
        vg_line((float)(sx - 1), (float)sy, (float)(sx + 1), (float)sy, 1.4f, col);
    }
    if (rtype == 3) {
        static const int8_t CX_OFF[10] = {-38, -25, -15, -6, 4, 12, 22, 32, -45, 42};
        static const int8_t CY_OFF[10] = {18, 12, 22, 14, 20, 15, 24, 18, 30, 28};
        uint32_t frame = fm1_ms / 50u;
        uint32_t c_cyan = lv_rgb(0, 240, 255), c_white = 0xFFFFFF;
        for (int32_t k = 0; k < 10; k++) {
            int32_t kx = xc + (CX_OFF[k] * r_cave) / 60;
            int32_t ky = y_floor - h_cave + CY_OFF[k];
            if (ky >= y_floor - 2) ky = y_floor - 4;
            if (ky < 108) ky = 108;
            uint32_t tw = (frame / 4u + (uint32_t)k * 3u) & 7u;
            uint32_t cc = (tw == 0 || tw == 1) ? c_white : (tw == 2 || tw == 3) ? c_cyan : dim_col;
            vg_rect(kx - 1, ky, 3, 1, cc);
            vg_rect(kx, ky - 1, 1, 3, cc);
        }
    }
    const char *tname = N_RTYPE[rtype];
    vg_round(18, 107, 50, 16, 3, col);
    vg_text(tname, 43, 108, VG_BOLD, 0x111214, VG_CENTER);
}

/* CHORUS: FM-1 singing face(s) – one outline per voice, arched eyes, open mouth, animated sine wave
   on the right whose density follows RATE and height follows DEPTH; tone red→blue. */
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
    vg_round(10, 102, 460, 84, 6, UCELL);
    const int32_t x0 = 126, y0 = 147, R = 25;
    for (int32_t v = voices - 1; v >= 1; v--) {
        int32_t vx = x0 - v * 11, vy = y0 - v * 5;
        uint32_t vcol = lv_tone_rgb(col, -25 - v * 14);
        int32_t prev_vx = 0, prev_vy = 0;
        for (int32_t a = 0; a <= 360; a += 10) {
            uint32_t ph = (uint32_t)a * 0x01249249u;
            int32_t px = vx + (osc_sine(ph) * R >> 15);
            int32_t py = vy + (osc_sine(ph + 0x40000000u) * R >> 15);
            if (a > 0) vg_line((float)prev_vx, (float)prev_vy, (float)px, (float)py, 1.8f, vcol);
            prev_vx = px; prev_vy = py;
        }
    }
    vg_circle((float)x0, (float)y0, (float)R, UCELL);
    int32_t prev_fx = 0, prev_fy = 0;
    for (int32_t a = 0; a <= 360; a += 10) {
        uint32_t ph = (uint32_t)a * 0x01249249u;
        int32_t px = x0 + (osc_sine(ph) * R >> 15);
        int32_t py = y0 + (osc_sine(ph + 0x40000000u) * R >> 15);
        if (a > 0) vg_line((float)prev_fx, (float)prev_fy, (float)px, (float)py, 2.2f, col);
        prev_fx = px; prev_fy = py;
    }
    int32_t ex1 = x0 - 9, ex2 = x0 + 9, ey = y0 - 7;
    vg_line((float)(ex1 - 4), (float)(ey + 2), (float)ex1, (float)(ey - 2), 2.2f, col);
    vg_line((float)ex1, (float)(ey - 2), (float)(ex1 + 4), (float)(ey + 2), 2.2f, col);
    vg_line((float)(ex2 - 4), (float)(ey + 2), (float)ex2, (float)(ey - 2), 2.2f, col);
    vg_line((float)ex2, (float)(ey - 2), (float)(ex2 + 4), (float)(ey + 2), 2.2f, col);
    int32_t mx0 = x0, my0 = y0 + 7, mrx = 6, mry = 9;
    for (int32_t my = -mry; my <= mry; my++) {
        int32_t num = mry * mry - my * my;
        if (num < 0) continue;
        int32_t mw = (int32_t)lv_isqrt_u32((uint32_t)num) * mrx / mry;
        vg_line((float)(mx0 - mw), (float)(my0 + my), (float)(mx0 + mw), (float)(my0 + my), 1.0f, UCELL);
    }
    int32_t prev_mx = 0, prev_my = 0;
    for (int32_t a = 0; a <= 360; a += 15) {
        uint32_t ph = (uint32_t)a * 0x01249249u;
        int32_t px = mx0 + (osc_sine(ph) * mrx >> 15);
        int32_t py = my0 + (osc_sine(ph + 0x40000000u) * mry >> 15);
        if (a > 0) vg_line((float)prev_mx, (float)prev_my, (float)px, (float)py, 2.2f, col);
        prev_mx = px; prev_my = py;
    }
    vg_line((float)(mx0 - 3), (float)(my0 + 5), (float)(mx0 + 3), (float)(my0 + 5), 1.8f, dim_col);
    int32_t x_start = 172, x_end = 448;
    int32_t amp = 3 + (depth * 30) / 127;
    uint32_t lfo_inc = 0x000F0000u + ((uint32_t)rate * 0x00880000u) / 127u;
    uint32_t ph_anim = (uint32_t)fm1_ms * 0x00800000u;
    int32_t prev_wx = x_start, prev_wy = y0;
    for (int32_t x = x_start; x <= x_end; x++) {
        uint32_t ph = ph_anim + (uint32_t)(x - x_start) * lfo_inc;
        int32_t rel = x - x_start;
        int32_t cur_amp = rel < 12 ? (amp * rel) / 12 : amp;
        int32_t wy = y0 + (osc_sine(ph) * cur_amp >> 15);
        if (x > x_start) vg_line((float)prev_wx, (float)prev_wy, (float)x, (float)wy, 2.2f, col);
        prev_wx = x; prev_wy = wy;
    }
    char vb[16]; vb[0] = (char)('0' + voices);
    lv_str_cpy(vb + 1, 14, voices == 1 ? " VOICE" : " VOICES");
    vg_round(18, 107, 60, 16, 3, col);
    vg_text(vb, 48, 108, VG_BOLD, 0x111214, VG_CENTER);
}

/* DELAY: FM-1 bouncing trampoline line and dots – tape amount sets thickness/wobble, time sets bounce
   tempo, feedback the number of dots, cross the stereo split into two angled lines. */
static void lv_draw_fx_delay(void)
{
    int32_t time_val = lv_clamp(song.g[G_DTIME], 0, 102);
    int32_t fdbk = lv_clamp(song.g[G_DFDBK], 0, 120);
    int32_t tape = lv_clamp(song.g[G_DCOLOR], 0, 127);
    int32_t cross = lv_clamp(song.g[G_DMIX], 0, 127);
    uint32_t col_tramp = 0xFFAF32, col_dot = 0x50F078, col_core = 0xFFFFFF;
    vg_round(10, 102, 460, 84, 6, UCELL);
    const int32_t xc = 240, yc = 146;
    int32_t half_len = 92 - (cross * 26) / 127;
    int32_t thickness = 1 + (tape * 3) / 127;
    int32_t wobble_amp = (tape * 7) / 127;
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
            int32_t x = xc + (int32_t)(ox * 1.85f);
            int32_t y = yc + (int32_t)(oy * 0.52f);
            if (!first) vg_line((float)prev_x, (float)prev_y, (float)x, (float)y, (float)thickness + 1.0f, col_tramp);
            if (first) { vg_rect(x - 2, y - 2, 4, 4, UCELL2); first = 0; }
            prev_x = x; prev_y = y;
        }
        vg_rect(prev_x - 2, prev_y - 2, 4, 4, UCELL2);
        uint32_t bounce_inc = ((uint32_t)(105 - time_val) * 0x00800000u) + 0x01000000u;
        int32_t bounce_h = 24;
        for (int32_t d = 0; d < n_dots; d++) {
            int32_t u_dot = (n_dots == 1) ? 0 : (-half_len * 7 / 10 + (d * (half_len * 14 / 10)) / (n_dots - 1));
            uint32_t phase = frame * bounce_inc + (uint32_t)((0x100000000ULL * (uint64_t)d) / (uint64_t)n_dots);
            int32_t h = (osc_sine(phase) * bounce_h) >> 15;
            if (h < 0) h = -h;
            int32_t dx = (u_dot * cos_t - h * s_ang) >> 15;
            int32_t dy = (u_dot * s_ang - h * cos_t) >> 15;
            int32_t dot_x = xc + (int32_t)(dx * 1.85f);
            int32_t dot_y = yc + (int32_t)(dy * 0.52f);
            if (dot_x < 14) dot_x = 14; if (dot_x > 466) dot_x = 466;
            if (dot_y < 108) dot_y = 108; if (dot_y > 181) dot_y = 181;
            int32_t bx = xc + (int32_t)(((u_dot * cos_t) >> 15) * 1.85f);
            int32_t by = yc + (int32_t)(((u_dot * s_ang) >> 15) * 0.52f);
            vg_rect(bx - 1, by - 1, 2, 2, UCELL2);
            vg_rect(dot_x - 2, dot_y - 2, 4, 4, col_dot);
            vg_rect(dot_x - 1, dot_y - 1, 2, 2, col_core);
        }
    }
    vg_round(18, 107, 50, 16, 3, col_tramp);
    vg_text("ECHO", 43, 108, VG_BOLD, 0x111214, VG_CENTER);
}

static void lv_draw_visual(void)
{
    const int16_t *p = TSEL->p;
    uint32_t col = lv_page_col();
    if (lv_page == PG_PAT) { lv_draw_pat_list(); return; }
    lv_knob_t k[4];
    lv_get_knobs(k);
    switch (lv_page) {
    case PG_START: {
        const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
        const char *pn = (e->npresets && TSEL->preset < e->npresets) ? e->presets[TSEL->preset].name : "";
        char b[40]; b[0] = 0;
        b[0] = 'T'; b[1] = (char)('1' + (int)song.sel); b[2] = 0;
        if (song.sel == 4) { b[0] = 'D'; b[1] = 'R'; b[2] = 'M'; b[3] = 0; }
        vg_text(b, 16, 103, VG_MED, LV_TRK_RGB[song.sel % NTRK], VG_LEFT);
        vg_text(e->name, 16, 120, VG_BIG, UFG, VG_LEFT);
        vg_text(pn, 16, 146, VG_BIG, LV_TRK_RGB[song.sel % NTRK], VG_LEFT);
        vg_text(song.rec & (1u << song.sel) ? "REC ARMED" : "KEYS / PADS PLAY THIS TRACK", 16, 173, VG_SMALL,
                song.rec & (1u << song.sel) ? URED : UDIM, VG_LEFT);
        /* mini 32-step sequence strip */
        int mx = 300, my = 112, mw = 10, mh = 9;
        vg_text("STEPS 1-32", mx, 98, VG_SMALL, UDIM, VG_LEFT);
        for (int i = 0; i < 32; i++) {
            int r = i / 16, c = i % 16;
            int on = lv_step_active(&TSEL->step[i]);
            int pl = song.playing && ((int)(TSEL->seq_idx % NSTEP) == i);
            uint32_t cc = on ? LV_TRK_RGB[song.sel % NTRK] : UCELL2;
            if (pl) cc = 0xFFFFFF;
            vg_round(mx + c * mw, my + r * mh + r * 3, mw - 2, mh - 2, 2, cc);
        }
        {
            char kb[24], nb[8]; kb[0] = 0;
            int lo = 36 + 12 * vibe_keys_octave_get();
            lv_knob_note_name(lo, nb); lv_str_cat(kb, sizeof kb, "KEYS "); lv_str_cat(kb, sizeof kb, nb);
            lv_knob_note_name(lo + 24, nb); lv_str_cat(kb, sizeof kb, "-"); lv_str_cat(kb, sizeof kb, nb);
            vg_text(kb, mx, 146, VG_SMALL, UDIM, VG_LEFT);
            if (drum_track(TSEL)) {
                step_t *s = &TSEL->step[lv_cursor % NSTEP];
                vg_text(lv_step_active(s) ? "DRUM STEP ON" : "DRUM GRID: K6", mx, 164, VG_SMALL,
                        lv_step_active(s) ? UGREEN : UMUTED, VG_LEFT);
            } else {
                vg_text("PADS CHORDS · SHIFT NOTES", mx, 164, VG_SMALL, UMUTED, VG_LEFT);
            }
        }
        break; }
    case PG_SOUND: {
        const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
        const char *pn = (e->npresets && TSEL->preset < e->npresets) ? e->presets[TSEL->preset].name : "-";
        vg_text(e->name, 16, 104, VG_BIG, UFG, VG_LEFT);
        vg_text(pn, 16, 132, VG_BIG, LV_TRK_RGB[song.sel % NTRK], VG_LEFT);
        {
            char b[32];
            b[0] = 0;
            lv_str_cat(b, sizeof b, "PRESET ");
            vg_itoa((int)TSEL->preset + 1, b + lv_str_len(b));
            lv_str_cat(b, sizeof b, " · SHIFT+F3/F4 ENGINE");
            vg_text(b, 16, 162, VG_SMALL, UDIM, VG_LEFT);
        }
        /* 8 engine parameter bars */
        for (int i = 0; i < 8; i++) {
            const param_desc_t *d = track_desc(TSEL, (uint32_t)(P_E0 + i));
            int v = TSEL->p[P_E0 + i];
            int mn = d ? d->min : 0, mx = d ? d->max : 127;
            float norm = mx > mn ? (float)(v - mn) / (float)(mx - mn) : 0.0f;
            if (norm < 0) norm = 0; if (norm > 1) norm = 1;
            int x = 306 + i * 20, y = 128, w = 13, h = 46;
            vg_round(x, y, w, h, 3, UCELL);
            int fh = (int)(norm * h + 0.5f);
            if (fh > 0) vg_round(x, y + h - fh, w, fh, 2, LV_KEY_RGB[0]);
            if (i == (lv_sub ? 4 : 0)) { /* small marker under first param of page */ }
        }
        break; }
    case PG_ENV:
        if (lv_sub < 2) lv_draw_env_graph();
        else lv_draw_meters(k, col);
        break;
    case PG_LFO:
        if (lv_sub == 0) lv_draw_lfo_graph();
        else lv_draw_meters(k, col);
        break;
    case PG_ARP:
        if (lv_sub == 1) { lv_draw_meters(k, col); break; }
        vg_round(10, 102, 460, 84, 6, UCELL);
        if (lv_sub == 0) {
            const char *mn = N_AMODE[lv_clamp(p[P_AMODE], 0, (int)(sizeof N_AMODE / sizeof N_AMODE[0]) - 1)];
            vg_text("ARP MODE", 24, 108, VG_SMALL, UDIM, VG_LEFT);
            vg_text(mn, 24, 126, VG_BIG, col, VG_LEFT);
            char b[40]; b[0] = 0;
            lv_str_cat(b, sizeof b, "RATE ");
            lv_str_cat(b, sizeof b, N_DIV[lv_clamp(p[P_ARATE], 0, (int)(sizeof N_DIV / sizeof N_DIV[0]) - 1)]);
            lv_str_cat(b, sizeof b, " · OCT ");
            char t[8]; vg_itoa(p[P_AOCT], t); lv_str_cat(b, sizeof b, t);
            vg_text(b, 24, 160, VG_MED, UDIM, VG_LEFT);
        } else if (lv_sub == 2) {
            int root = lv_clamp(p[P_ROOT], 0, 11);
            int sc = lv_clamp(p[P_SCALE], 0, (int)(sizeof N_SCALE / sizeof N_SCALE[0]) - 1);
            int qn = lv_clamp(p[P_QUANT], 0, (int)(sizeof N_QUANT / sizeof N_QUANT[0]) - 1);
            vg_text("KEY / SCALE", 24, 108, VG_SMALL, UDIM, VG_LEFT);
            char b[32]; b[0] = 0;
            lv_str_cat(b, sizeof b, N_NOTE[root % 12]);
            lv_str_cat(b, sizeof b, " ");
            lv_str_cat(b, sizeof b, N_SCALE[sc]);
            vg_text(b, 24, 126, VG_BIG, col, VG_LEFT);
            b[0] = 0; lv_str_cat(b, sizeof b, "QUANTIZE "); lv_str_cat(b, sizeof b, N_QUANT[qn]);
            vg_text(b, 24, 160, VG_MED, UDIM, VG_LEFT);
        } else {
            int ch = lv_clamp(p[P_CHRD], 0, (int)(sizeof N_CHRD / sizeof N_CHRD[0]) - 1);
            int vo = lv_clamp(p[P_VOIC], 0, (int)(sizeof N_VOIC / sizeof N_VOIC[0]) - 1);
            int mo = lv_clamp(p[P_CMOOD], 0, (int)(sizeof N_CMOOD / sizeof N_CMOOD[0]) - 1);
            int cx = lv_clamp(p[P_CCMPX], 0, (int)(sizeof N_CCMPX / sizeof N_CCMPX[0]) - 1);
            char b[40]; b[0] = 0;
            lv_str_cat(b, sizeof b, "CHORD KEYS  ");
            lv_str_cat(b, sizeof b, N_CHRD[ch]);
            vg_text(b, 24, 108, VG_MED, col, VG_LEFT);
            b[0] = 0; lv_str_cat(b, sizeof b, "VOICING  "); lv_str_cat(b, sizeof b, N_VOIC[vo]);
            vg_text(b, 24, 132, VG_MED, UFG, VG_LEFT);
            b[0] = 0; lv_str_cat(b, sizeof b, "PROG  "); lv_str_cat(b, sizeof b, N_CMOOD[mo]);
            lv_str_cat(b, sizeof b, " · "); lv_str_cat(b, sizeof b, N_CCMPX[cx]);
            vg_text(b, 24, 158, VG_MED, UDIM, VG_LEFT);
        }
        break;
    case PG_FX:
        if (lv_sub == 2) {
            vg_round(10, 102, 460, 84, 6, UCELL);
            int it = lv_clamp(p[P_ITYPE], 0, (int)(sizeof N_ITYPE / sizeof N_ITYPE[0]) - 1);
            char b[32]; b[0] = 0;
            lv_str_cat(b, sizeof b, "INSERT  ");
            lv_str_cat(b, sizeof b, N_ITYPE[it]);
            vg_text(b, 24, 110, VG_BIG, col, VG_LEFT);
            vg_text(it ? "encoders: TYPE · A · B · C" : "TYPE OFF", 24, 150, VG_MED, UDIM, VG_LEFT);
        } else if (lv_sub == 3) {
            vg_round(10, 102, 460, 84, 6, UCELL);
            int it = lv_clamp(p[P_ITYPE], 0, (int)(sizeof N_ITYPE / sizeof N_ITYPE[0]) - 1);
            char b[40]; b[0] = 0;
            lv_str_cat(b, sizeof b, "INSERT  ");
            lv_str_cat(b, sizeof b, N_ITYPE[it]);
            lv_str_cat(b, sizeof b, " · MIX ");
            lv_str_cat(b, sizeof b, k[0].value);
            vg_text(b, 24, 110, VG_BIG, col, VG_LEFT);
            vg_text("DRY / WET BALANCE", 24, 150, VG_MED, UDIM, VG_LEFT);
        } else if (lv_sub == 4) {
            lv_draw_fx_delay();
        } else if (lv_sub == 5) {
            lv_draw_fx_reverb();
        } else if (lv_sub == 6) {
            lv_draw_fx_chorus();
        } else if (lv_sub == 7) {
            vg_round(10, 102, 460, 84, 6, UCELL);
            vg_text("SIDECHAIN", 24, 108, VG_MED, UDIM, VG_LEFT);
            vg_text("DUCKING ENVELOPE · FX BUS · TRIGGER", 24, 128, VG_MED, col, VG_LEFT);
            char b[40]; b[0] = 0; lv_str_cat(b, sizeof b, "SRC "); lv_str_cat(b, sizeof b, k[3].value);
            lv_str_cat(b, sizeof b, " · FX "); lv_str_cat(b, sizeof b, k[2].value); lv_str_cat(b, sizeof b, k[2].unit);
            vg_text(b, 24, 158, VG_MED, UDIM, VG_LEFT);
        } else {
            lv_draw_meters(k, col);
        }
        break;
    case PG_SEQ:
        lv_draw_seq_grid();
        break;
    case PG_MIX: {
        for (int t = 0; t < NTRK; t++) {
            int y = 104 + t * 17;
            int on = t == song.sel, mu = trk[t].p[P_MUTE] != 0;
            int so = (lv_solo_mask >> t) & 1u;
            uint32_t tc = LV_TRK_RGB[t];
            vg_round(10, y, 460, 16, 3, on ? UCELL2 : UCELL);
            if (on) vg_frame(10, y, 460, 16, 1, tc);
            char l[2]; if (t == NPART) { l[0] = 'D'; l[1] = 0; } else { l[0] = (char)('1' + t); l[1] = 0; }
            vg_text(l, 18, y + 1, VG_BOLD, mu ? URED : tc, VG_LEFT);
            const engine_t *e = ENGINES[trk[t].eng_req % NENGINES];
            vg_text(e->name, 36, y + 1, VG_SMALL, mu ? UMUTED : UFG, VG_LEFT);
            int lvl = trk[t].p[P_LEVEL];
            vg_rect(146, y + 5, 104, 5, UCELL2);
            vg_rect(146, y + 5, lvl * 104 / 127, 5, mu ? UMUTED : tc);
            int pk = trk[t].peak;
            int ph = 0;
            if (pk > 0) { int a = pk; while (ph < 9 && a > 128) { a >>= 1; ph++; } }
            if (ph > 10) ph = 10;
            if (ph > 0) vg_rect(256, y + 12 - ph, 40, ph, ph > 8 ? URED : UGREEN);
            vg_round(396, y + 1, 26, 14, 3, mu ? URED : UCELL2);
            vg_text("M", 409, y + 1, VG_BOLD, mu ? 0x111214 : UDIM, VG_CENTER);
            vg_round(430, y + 1, 26, 14, 3, so ? UYELLOW : UCELL2);
            vg_text("S", 443, y + 1, VG_BOLD, so ? 0x111214 : UDIM, VG_CENTER);
        }
        break; }
    case PG_GLOBAL:
        if (lv_sub == 0) {
            char b[16];
            vg_text("TEMPO", 24, 106, VG_SMALL, UDIM, VG_LEFT);
            vg_itoa(song.g[G_BPM], b);
            vg_text(b, 240, 112, VG_HUGE, song.playing ? UGREEN : UFG, VG_CENTER);
            vg_text("BPM", 340, 144, VG_MED, UDIM, VG_LEFT);
            vg_text(song.playing ? "PLAYING" : "STOPPED", 464, 108, VG_SMALL, song.playing ? UGREEN : UMUTED, VG_RIGHT);
            vg_text(song.g[G_CLOCK] ? "CLOCK: EXT" : "CLOCK: INTERNAL", 464, 160, VG_SMALL, UDIM, VG_RIGHT);
        } else {
            lv_draw_meters(k, col);
        }
        break;
    default: break;
    }
}

static void lv_draw_cards(void)
{
    lv_knob_t k[4];
    lv_get_knobs(k);
    for (int i = 0; i < 4; i++) {
        if (!k[i].kind && !(k[i].label && k[i].label[0])) continue;
        int x = 10 + i * 115, cx = x + 57;
        vg_round(x + 2, 198, 111, 82, 6, UCELL);
        if (k[i].label && k[i].label[0]) vg_text(k[i].label, cx, 203, VG_MED, UDIM, VG_CENTER);
        if (k[i].value[0]) vg_text(k[i].value, cx, 224, VG_BIG, UFG, VG_CENTER);
        if (k[i].unit[0]) vg_text(k[i].unit, cx, 247, VG_SMALL, UDIM, VG_CENTER);
        int bx = x + 13, bw = 89;
        vg_round(bx, 263, bw, 7, 3, UCELL2);
        int fw = (int)(k[i].norm * (float)bw + 0.5f);
        if (fw < 0) fw = 0; if (fw > bw) fw = bw;
        if (k[i].bipolar) {
            int mid = bw / 2;
            if (fw >= mid) vg_round(bx + mid, 263, fw - mid, 7, 3, LV_TRK_RGB[song.sel % NTRK]);
            else { int w2 = mid - fw; vg_round(bx + fw, 263, w2, 7, 3, LV_TRK_RGB[song.sel % NTRK]); }
        } else if (fw > 0) {
            vg_round(bx, 263, fw, 7, 3, LV_TRK_RGB[song.sel % NTRK]);
        }
        vibe_led_ring(VE_1 + i, k[i].norm, k[i].bipolar);
        vibe_link_encoder(VE_1 + i, k[i].label ? k[i].label : "", k[i].value);
    }
    vibe_link_page(lv_page_title());
    vibe_link_encoder(VE_A, lv_page == PG_SEQ ? "STEP" : "TRACK", "");
    vibe_link_encoder(VE_B, lv_page == PG_SEQ ? "NOTE" : "SOUND", "");
    vibe_link_encoder(VE_DATA, "PAT", "");
}

static void lv_draw_softkeys(void)
{
    const char *const *lbl = lv_shift ? LV_SOFT_SH : LV_SOFT;
    uint32_t mask = (lv_page == PG_MIX ? 1u : 0u) | (lv_page == PG_PAT ? 2u : 0u) | (lv_page == PG_GLOBAL ? 32u : 0u);
    vg_rect(0, 282, VIBE_SCREEN_W, 38, 0x0E1220);
    for (int i = 0; i < 6; i++) {
        int x = 40 + i * 80, on = (int)((mask >> i) & 1u);
        vg_round(x - 37, 286, 74, 30, 5, on ? UACC : UCELL2);
        vg_text(lbl[i], x, 293, VG_MED, on ? 0x111214 : UFG, VG_CENTER);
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
    vg_round(240 - w / 2, 232, w, 28, 6, UACC);
    vg_text(lv_toast_buf, 240, 238, VG_MED, 0x111214, VG_CENTER);
}

static void lv_draw_leds(void)
{
    int npads = lv_dev.pads >= 16 && lv_dev.pads <= VIBE_PADS_MAX ? lv_dev.pads : 16;
    if (lv_page == PG_SEQ) {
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
            if (p < 5) vibe_led_pad(p, trk[p].p[P_MUTE] ? URED : LV_TRK_RGB[p],
                                    (trk[p].p[P_MUTE] || (song.sel == p)) ? 1.0f : 0.22f);
            else if (p < 10) vibe_led_pad(p, UYELLOW, ((lv_solo_mask >> (p - 5)) & 1u) ? 1.0f : 0.10f);
            else vibe_led_pad(p, 0x000000, 0.0f);
        }
    } else {
        for (int p = 0; p < npads; p++) {
            int held = 0;
            for (int i = 0; i < LV_HOLDS; i++)
                if (lv_holds[i].active && lv_holds[i].kind == 1 && lv_holds[i].src == (uint8_t)p) held = 1;
            vibe_led_pad(p, LV_TRK_RGB[song.sel % NTRK], held ? 1.0f : 0.12f);
        }
    }
    for (int i = 0; i < 6; i++) {
        int on = (lv_page == PG_SOUND + i);
        vibe_led_button(VB_K1 + i, LV_KEY_RGB[i], on ? 1.0f : 0.15f);
    }
    vibe_led_button(VB_PLAY, UGREEN, song.playing ? 1.0f : 0.0f);
    vibe_led_button(VB_REC, URED, (song.rec & (1u << song.sel)) ? 1.0f : 0.0f);
    vibe_led_button(VB_F1, UACC, lv_page == PG_MIX ? 1.0f : 0.15f);
    vibe_led_button(VB_F2, LV_KEY_RGB[5], lv_page == PG_PAT ? 1.0f : 0.15f);
    vibe_led_button(VB_F6, UACC, lv_page == PG_GLOBAL ? 1.0f : 0.15f);
}

/* ---- FOCUS registration ---- */
#define FO_TAB 1
#define FO_TRK 10
#define FO_CHIP 20
#define FO_PAT 30
#define FO_MIXM 40
#define FO_MIXS 50
#define FO_MIXROW 60
#define FO_STEPTOG 70
#define FO_PATROW 80
static void lv_focus_register(void)
{
    for (int i = 0; i < 6; i++) vf_button(FO_TAB + i, lv_tab_x(i), 41, lv_tab_w(), 26);
    for (int t = 0; t < NTRK; t++) vf_button(FO_TRK + t, lv_track_x(t) - 9, 2, 19, 30);
    vf_button(FO_PAT, 274, 2, 44, 30);
    if (lv_page != PG_PAT) {
        int n = lv_sub_count();
        if (n > 1)
            for (int i = 0; i < n && i < 8; i++) vf_button(FO_CHIP + i, lv_chip_x(i), 71, lv_chip_w(), 24);
        {
            lv_knob_t fk[4];
            lv_get_knobs(fk);
            for (int i = 0; i < 4; i++)
                if (fk[i].kind || (fk[i].label && fk[i].label[0]))
                    vf_encoder(VE_1 + i, 10 + i * 115 + 4, 198, 107, 82);
        }
        if (lv_page == PG_MIX) {
            for (int t = 0; t < NTRK; t++) {
                int y = 104 + t * 17;
                vf_button(FO_MIXROW + t, 12, y, 378, 16);
                vf_button(FO_MIXM + t, 396, y + 1, 26, 14);
                vf_button(FO_MIXS + t, 430, y + 1, 26, 14);
            }
        }
        if (lv_page == PG_SEQ && lv_sub == 0 && vf_active()) vf_button(FO_STEPTOG, 10, 100, 460, 88);
    } else {
        for (int i = 0; i < (int)NPATTERNS && i < 14; i++) {
            int col = i < 7 ? 0 : 1, row = i < 7 ? i : i - 7;
            vf_button(FO_PATROW + i, 10 + col * 232, 104 + row * 23, 224, 20);
        }
    }
    for (int i = 0; i < 6; i++) vf_key(VB_F1 + i, 40 + i * 80 - 37, 286, 74, 30);
}
static void lv_focus_press(int id)
{
    if (id >= FO_TAB && id < FO_TAB + 6) lv_tab_press(id - FO_TAB);
    else if (id >= FO_TRK && id < FO_TRK + NTRK) lv_select_track(id - FO_TRK);
    else if (id == FO_PAT) lv_open_pat();
    else if (id >= FO_CHIP && id < FO_CHIP + 8) {
        int n = lv_sub_count();
        int i = id - FO_CHIP;
        if (i < n) lv_sub = (uint8_t)i;
    } else if (id >= FO_MIXM && id < FO_MIXM + NTRK) {
        trk[id - FO_MIXM].p[P_MUTE] = (int16_t)!trk[id - FO_MIXM].p[P_MUTE];
    } else if (id >= FO_MIXS && id < FO_MIXS + NTRK) {
        lv_solo_mask ^= (uint8_t)(1u << (id - FO_MIXS));
        perf_solo = lv_solo_mask;
    } else if (id >= FO_MIXROW && id < FO_MIXROW + NTRK) {
        lv_select_track(id - FO_MIXROW);
    } else if (id == FO_STEPTOG) {
        lv_step_toggle_cursor(song.sel, lv_drum_lane);
    } else if (id >= FO_PATROW && id < FO_PATROW + (int)NPATTERNS) {
        int i = id - FO_PATROW;
        lv_pat_list_sel = (uint8_t)i;
        lv_pat_sel = (uint8_t)i;
        if (lv_pattern_load(TSEL, (uint32_t)i)) {
            lv_toast2("LOADED ", PATTERNS[i].name);
            lv_close_pat();
        }
    }
}

void vibe_on_draw(uint16_t *fb)
{
    lv_daw_sync_all();
    vg_begin(fb);
    lv_draw_bg();
    if (lv_help) {
        vg_controls("LOOMVIBE", LV_HELP, (int)(sizeof LV_HELP / sizeof LV_HELP[0] / 2));
        for (int i = 0; i < 6; i++) {
            vibe_label(VB_F1 + i, lv_shift ? LV_SOFT_SH[i] : LV_SOFT[i]);
            vibe_label(VB_K1 + i, LV_KEY_NAME[i]);
        }
        vf_begin();
        vf_end(UACC);
        return;
    }
    lv_draw_header();
    lv_draw_tabs();
    lv_draw_chips();
    lv_draw_visual();
    if (lv_page != PG_PAT) lv_draw_cards();
    lv_draw_softkeys();
    lv_draw_toast();
    lv_draw_leds();
    vf_begin();
    lv_focus_register();
    vf_end(UACC);
}

/* ---- events ---- */
static void lv_select_pat_candidate(int steps)
{
    int n = (int)NPATTERNS;
    int v = (int)lv_pat_sel + (steps > 0 ? 1 : -1);
    v = (v % n + n) % n;
    lv_pat_sel = (uint8_t)v;
    if (lv_page == PG_PAT) lv_pat_list_sel = (uint8_t)v;
    char b[32]; b[0] = 0;
    lv_str_cat(b, sizeof b, "PATTERN ");
    vg_itoa(v + 1, b + lv_str_len(b));
    lv_str_cat(b, sizeof b, " ");
    lv_str_cat(b, sizeof b, PATTERNS[v].name);
    lv_toast(b);
}

static uint8_t lv_pad_note(int pad)
{
    if (drum_track(TSEL)) {
        static const uint8_t N[8] = {36, 38, 39, 42, 46, 45, 37, 56};
        return N[pad & 7];
    }
    return (uint8_t)lv_clamp(48 + pad, 0, 127);
}

static void lv_pad_event(int pad, int down, float vel)
{
    if (pad < 0) return;
    if (lv_page == PG_SEQ) {
        if (!down) return;
        if (pad >= 16) {
            /* bigger grids: pads 16.. map to steps directly */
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
        if (pad < 5) {
            trk[pad].p[P_MUTE] = (int16_t)!trk[pad].p[P_MUTE];
        } else if (pad < 10) {
            lv_solo_mask ^= (uint8_t)(1u << (pad - 5));
            perf_solo = lv_solo_mask;
        }
        return;
    }
    if (down) {
        int track = song.sel;
        uint8_t note = lv_pad_note(pad);
        uint8_t kind = (uint8_t)((lv_shift && !drum_track(TSEL)) ? 3 : 1);
        if (pad < VIBE_PADS_MAX) lv_pad_kind[pad] = kind;
        lv_q_note(kind, (uint8_t)pad, (uint8_t)track, note, 1, vel > 0.01f ? vel : 0.9f);
    } else {
        uint8_t kind = 1;
        if (pad < VIBE_PADS_MAX) { kind = lv_pad_kind[pad] ? lv_pad_kind[pad] : 1; lv_pad_kind[pad] = 0; }
        lv_q_note(kind, (uint8_t)pad, 0, 0, 0, 0);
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
    if (e->down) lv_q_note((uint8_t)kind, (uint8_t)e->id, (uint8_t)song.sel, note, 1,
                           e->value > 0.01f ? e->value : 0.8f);
    else lv_q_note((uint8_t)kind, (uint8_t)e->id, 0, 0, 0, 0);
}

static void lv_button_event(const vibe_event *e)
{
    int id = e->id;
    if (id == VB_SHIFT) { lv_shift = e->down ? 1 : 0; return; }
    if (!e->down) return;
    if (lv_help) {
        if (id == VB_HOME || id == VB_RETURN || id == VB_MENU) lv_help = 0;
        return;
    }
    switch (id) {
    case VB_K1: case VB_K2: case VB_K3: case VB_K4: case VB_K5: case VB_K6:
        lv_tab_press(id - VB_K1);
        break;
    case VB_F1:
        if (lv_page == PG_MIX) lv_set_page(PG_START, 0);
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
        if (lv_page == PG_PAT) lv_close_pat();
        else lv_set_page(PG_START, 0);
        break;
    case VB_ENTER:
    case VB_DATA_PUSH:
        if (lv_page == PG_PAT) {
            int i = lv_pat_list_sel % NPATTERNS;
            lv_pat_sel = (uint8_t)i;
            if (lv_pattern_load(TSEL, (uint32_t)i)) lv_toast2("LOADED ", PATTERNS[i].name);
            lv_close_pat();
        } else if (lv_page == PG_SEQ) {
            lv_step_toggle_cursor(song.sel, lv_drum_lane);
        } else {
            int i = lv_pat_sel % NPATTERNS;
            if (lv_pattern_load(TSEL, (uint32_t)i)) lv_toast2("LOADED ", PATTERNS[i].name);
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
    case VB_OCT_UP: {
        int o = lv_shift ? 1 : 1;
        (void)o;
        /* the SDK moves the keys' octave; the button still arrives for display / shift use */
        break; }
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
    if (id <= VE_4) {
        if (lv_page == PG_PAT) {
            lv_pat_list_sel = (uint8_t)(((int)lv_pat_list_sel + (s > 0 ? 1 : -1) + (int)NPATTERNS) % (int)NPATTERNS);
            lv_pat_sel = lv_pat_list_sel;
        } else {
            lv_knob_turn(id, s);
        }
    } else if (id == VE_A) {
        if (lv_page == PG_SEQ) {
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
        if (lv_page == PG_SEQ) lv_step_note_edit(s);
        else lv_cycle_preset(TSEL, s);
    } else if (id == VE_DATA) {
        if (lv_page == PG_PAT) {
            lv_pat_list_sel = (uint8_t)(((int)lv_pat_list_sel + (s > 0 ? 1 : -1) + (int)NPATTERNS) % (int)NPATTERNS);
            lv_pat_sel = lv_pat_list_sel;
        } else {
            lv_select_pat_candidate(s > 0 ? 1 : -1);
        }
    }
}

static void lv_touch_down(int x, int y)
{
    if (lv_help) return;
    int tab = lv_tab_at(x, y);
    if (tab >= 0) { lv_tab_press(tab); return; }
    int tr = lv_track_at(x, y);
    if (tr >= 0) { lv_select_track(tr); return; }
    if (lv_pat_open_at(x, y)) { lv_open_pat(); return; }
    if (lv_page == PG_PAT) {
        for (int i = 0; i < (int)NPATTERNS && i < 14; i++) {
            int col = i < 7 ? 0 : 1, row = i < 7 ? i : i - 7;
            int rx = 10 + col * 232, ry = 104 + row * 23;
            if (x >= rx && x < rx + 224 && y >= ry && y < ry + 20) {
                if (lv_pat_list_sel == i) {
                    lv_pat_sel = (uint8_t)i;
                    if (lv_pattern_load(TSEL, (uint32_t)i)) lv_toast2("LOADED ", PATTERNS[i].name);
                    lv_close_pat();
                } else {
                    lv_pat_list_sel = (uint8_t)i;
                    lv_pat_sel = (uint8_t)i;
                }
                return;
            }
        }
        return;
    }
    int ch = lv_chip_hit(x, y);
    if (ch >= 0) { lv_sub = (uint8_t)ch; return; }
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
        if (y >= 104 && y < 104 + 5 * 17) {
            int t = (y - 104) / 17;
            if (x >= 396 && x < 422) trk[t].p[P_MUTE] = (int16_t)!trk[t].p[P_MUTE];
            else if (x >= 430 && x < 456) { lv_solo_mask ^= (uint8_t)(1u << t); perf_solo = lv_solo_mask; }
            else lv_select_track(t);
        }
        return;
    }
}

void vibe_on_event(const vibe_event *e)
{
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
        uint8_t st = e->midi[0];
        if (st >= 0x80u) lv_q_midi(st, e->midi[1] & 127u, e->midi[2] & 127u);
        break; }
    case VIBE_EV_TOUCH:
        if (e->id == VIBE_TOUCH_DOWN) lv_touch_down(VIBE_TOUCH_X(e), VIBE_TOUCH_Y(e));
        break;
    case VIBE_EV_PARAM:
        lv_daw_from_host(e->id, e->value);
        break;
    case VIBE_EV_SAVE:
        lv_store_save();
        break;
    case VIBE_EV_TRANSPORT:
        if (e->id == VIBE_TRANSPORT_TEMPO) {
            if (e->value >= 20.0f && e->value <= 400.0f)
                song.g[G_BPM] = (int16_t)lv_clamp(lv_round(e->value), 40, 240);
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
            uint8_t ch = (uint8_t)lv_clamp(song.sel, 0, 3);
            lv_q_midi((uint8_t)(0xB0u | ch), 64, e->down ? 127 : 0);
        }
        break;
    default: break;
    }
    lv_daw_sync_all();
}

#endif /* LV_UI_H */

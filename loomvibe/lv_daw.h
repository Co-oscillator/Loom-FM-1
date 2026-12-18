/* SPDX-License-Identifier: GPL-3.0-only
 * LoomVibe DAW parameters: a curated, permanent set of Loom's mix, sound, sequencer,
 * global FX and mixer-convention (SDK 11) parameters.
 */
#ifndef LV_DAW_H
#define LV_DAW_H

#define LV_MAXP 256
enum {
    PM_TRACK = 1, PM_GLOBAL, PM_SC, PM_MASTER, PM_CLICK, PM_COUNTIN,
    PM_MIXLVL, PM_MIXPAN, PM_MIXMUTE, PM_MIXSOLO, PM_MIXARM, PM_MIXSEL,
    PM_MACRO, PM_PFK, PM_MFILTER, PM_MRESO
};
typedef struct { uint8_t kind, trk, id; } lv_pmap_t;

static vibe_param lv_param_list[LV_MAXP];
static const char *lv_pgroup_ptrs[LV_MAXP];
static lv_pmap_t lv_pmap[LV_MAXP];
static char lv_pid_pool[LV_MAXP][20];
static char lv_pname_pool[LV_MAXP][24];
static char lv_pgroup_pool[LV_MAXP][24];
static int lv_nparam;

static const vibe_card lv_editor_cards[] = {
    { "SOUND", 12, "Loom engine, envelope, LFO, sends and mixer (T1-T8 freely assignable)" },
    { "TEMPO", 6, "Tempo, swing, master and tune" },
    { "MASTER", 6, "Master output filter (LP/HP sweep + resonance)" },
    { "SYS", 6, "Click, count-in, routing, clock" },
    { "TAPE DELAY", 6, "Global tape echo (FX tab)" },
    { "REVERB", 6, "Global hall / room / spring / space reverb (FX tab)" },
    { "CHORUS", 6, "Global chorus (FX tab)" },
    { "SIDECHAIN", 6, "Global ducking envelope and trigger (FX tab)" },
    { "MACROS", 6, "Patch performance macros 1-8 (1-4 active; 5-8 legacy)" },
    { "LIVE FX", 6, "Live performance FX macros: filter, crush, throw, depth" },
};

static void lv_mk_id(char *out, const char *a, int num, const char *b)
{
    char t[8];
    out[0] = 0;
    lv_str_cat(out, 20, a);
    if (num >= 0) { vg_itoa(num, t); lv_str_cat(out, 20, t); }
    if (b) lv_str_cat(out, 20, b);
}
static void lv_mk_name(char *out, const char *prefix, int num, const char *name)
{
    char t[8];
    out[0] = 0;
    if (prefix) lv_str_cat(out, 24, prefix);
    if (num >= 0) { vg_itoa(num, t); lv_str_cat(out, 24, t); }
    if (prefix && name) lv_str_cat(out, 24, " ");
    if (name) lv_str_cat(out, 24, name);
}
static void lv_mk_group(char *out, const char *tab, const char *card)
{
    out[0] = 0;
    lv_str_cat(out, 24, tab);
    lv_str_cat(out, 24, " \xC2\xB7 ");   /* UTF-8 middle dot, as the SDK expects ("A · FILTER") */
    lv_str_cat(out, 24, card);
}

static void lv_add_param(uint8_t kind, uint8_t trk, uint8_t id, const char *pid, const char *name,
                         float mn, float mx, float def, const char *unit, int steps, const char *const *choices,
                         const char *group)
{
    if (lv_nparam >= LV_MAXP) return;
    int i = lv_nparam++;
    lv_pmap[i].kind = kind; lv_pmap[i].trk = trk; lv_pmap[i].id = id;
    lv_str_cpy(lv_pid_pool[i], 20, pid);
    lv_str_cpy(lv_pname_pool[i], 24, name);
    lv_str_cpy(lv_pgroup_pool[i], 24, group);
    lv_param_list[i].id = lv_pid_pool[i];
    lv_param_list[i].name = lv_pname_pool[i];
    lv_param_list[i].min = mn; lv_param_list[i].max = mx; lv_param_list[i].def = def;
    lv_param_list[i].unit = unit ? unit : "";
    lv_param_list[i].steps = steps;
    lv_param_list[i].choices = steps ? choices : 0;
    lv_pgroup_ptrs[i] = lv_pgroup_pool[i];
}
static void lv_add_track_param(uint32_t t, uint32_t id, const char *suffix)
{
    const param_desc_t *d = track_desc(&trk[t], id);
    if (!d) return;
    char pid[20], name[24], group[24], tab[8];
    tab[0] = 'T'; tab[1] = (char)('1' + (int)t); tab[2] = 0;
    if (t == NTRK - 1u) { tab[0] = 'D'; tab[1] = 'R'; tab[2] = 'M'; tab[3] = 0; }
    char pfx[8]; pfx[0] = tab[0]; pfx[1] = tab[1]; pfx[2] = 0;
    if (t == NTRK - 1u) { pfx[0] = 'D'; pfx[1] = 'R'; pfx[2] = 'M'; pfx[3] = 0; }
    char us[16]; us[0] = '_'; lv_str_cpy(us + 1, 14, suffix);
    lv_mk_id(pid, tab[0] == 'D' ? "drm_" : "t", (int)t + 1, us);
    lv_mk_name(name, pfx, -1, d->label ? d->label : suffix);
    lv_mk_group(group, tab, "SOUND");
    int steps = (d->fmt == F_ENUM && d->names && d->max >= d->min) ? (d->max - d->min + 1) : 0;
    lv_add_param(PM_TRACK, (uint8_t)t, (uint8_t)id, pid, name, (float)d->min, (float)d->max, (float)d->def,
                 d->unit ? d->unit : "", steps, d->names, group);
}
static void lv_add_track_param_e(uint32_t t, uint32_t e)
{
    /* engine parameters E0..E7: use the default engine's labels/ranges; all fit -64..127 */
    const engine_t *en = ENGINES[trk[t].eng_req % NENGINES];
    const param_desc_t *d = &en->edit[e];
    char pid[20], name[24], group[24], tab[8];
    tab[0] = 'T'; tab[1] = (char)('1' + (int)t); tab[2] = 0;
    if (t == NTRK - 1u) { tab[0] = 'D'; tab[1] = 'R'; tab[2] = 'M'; tab[3] = 0; }
    char suf[8]; suf[0] = 'e'; suf[1] = (char)('0' + (int)e); suf[2] = 0;
    char pfx[8];
    if (tab[0] == 'D') { pfx[0] = 'D'; pfx[1] = 'R'; pfx[2] = 'M'; pfx[3] = 0; }
    else { pfx[0] = 'T'; pfx[1] = (char)('1' + (int)t); pfx[2] = 0; }
    char us[8]; us[0] = '_'; lv_str_cpy(us + 1, 6, suf);
    lv_mk_id(pid, tab[0] == 'D' ? "drm_" : "t", (int)t + 1, us);
    lv_mk_name(name, pfx, -1, d->label ? d->label : suf);
    lv_mk_group(group, tab, "SOUND");
    int steps = (d->fmt == F_ENUM && d->names) ? (d->max - d->min + 1) : 0;
    lv_add_param(PM_TRACK, (uint8_t)t, (uint8_t)(P_E0 + e), pid, name, (float)d->min, (float)d->max, (float)d->def,
                 d->unit ? d->unit : "", steps, d->names, group);
}
static void lv_add_global_param(uint8_t g, const char *suffix, const char *tab, const char *card)
{
    const param_desc_t *d = &GP[g];
    char pid[20], name[24], group[24];
    lv_mk_id(pid, "g_", -1, suffix);
    lv_mk_name(name, 0, -1, d->label ? d->label : suffix);
    lv_mk_group(group, tab, card);
    int steps = (d->fmt == F_ENUM && d->names) ? (d->max - d->min + 1) : 0;
    lv_add_param(PM_GLOBAL, 0, g, pid, name, (float)d->min, (float)d->max, (float)d->def,
                 d->unit ? d->unit : "", steps, d->names, group);
}

/* the per-track list (suffix ids are stable: never rename an existing id).
 * 14 core track parameters per track; the full sound edit stays on the device UI and its eight E0..E7
 * engine params here cover the engine's own controls. 8 tracks x (5 mix + 14 core + 8 engine) + 25 global
 * + 8 patch macro values + 4 live FX macros + master filter + master resonance = 255 parameters (the SDK's limit is 256). */
typedef struct { uint16_t id; const char *suffix; } lv_tparam_def;
static const lv_tparam_def LV_TPARAMS[] = {
    { P_DIST, "duck" }, { P_CHOR, "chor" }, { P_DLY, "dly" }, { P_REV, "rev" },
    { P_ATK, "atk" }, { P_DEC, "dec" }, { P_SUS, "sus" }, { P_REL, "rel" },
    { P_FAMT, "famt" }, { P_ED_FLT, "ed_flt" },
    { P_LRATE, "lrate" }, { P_LWAVE, "lwave" }, { P_LD_PIT, "ld_pit" }, { P_LD_FLT, "ld_flt" },
};
static const char *const LV_MUTE_CHOICES[2] = { "OFF", "ON" };
static const char *const LV_CLICK_CHOICES[3] = { "OFF", "REC", "ON" };
static const char *const LV_CIN_CHOICES[3] = { "OFF", "1 BAR", "2 BAR" };
static const char *const LV_MIX_CHOICES[8] = { "T1", "T2", "T3", "T4", "T5", "T6", "T7", "DRM" };

static void lv_daw_init(void)
{
    lv_nparam = 0;
    for (uint32_t t = 0; t < NTRK; t++) {
        char tab[8], group[24], pid[20], name[24];
        tab[0] = 'T'; tab[1] = (char)('1' + (int)t); tab[2] = 0;
        if (t == NTRK - 1u) { tab[0] = 'D'; tab[1] = 'R'; tab[2] = 'M'; tab[3] = 0; }
        lv_mk_group(group, tab, "SOUND");
        char pfx[8];
        if (t == NTRK - 1u) { pfx[0] = 'D'; pfx[1] = 'R'; pfx[2] = 'M'; pfx[3] = 0; }
        else { pfx[0] = 'T'; pfx[1] = (char)('1' + (int)t); pfx[2] = 0; }
        /* mixer convention (SDK 11): mix_<n>_level / pan / mute / solo / arm */
        lv_mk_id(pid, "mix_", (int)t + 1, "_level"); lv_mk_name(name, pfx, -1, "LEVEL");
        lv_add_param(PM_MIXLVL, (uint8_t)t, 0, pid, name, 0.0f, 1.0f, TP[P_LEVEL].def / 127.0f, "", 0, 0, group);
        lv_mk_id(pid, "mix_", (int)t + 1, "_pan"); lv_mk_name(name, pfx, -1, "PAN");
        lv_add_param(PM_MIXPAN, (uint8_t)t, 0, pid, name, -1.0f, 1.0f, 0.0f, "", 0, 0, group);
        lv_mk_id(pid, "mix_", (int)t + 1, "_mute"); lv_mk_name(name, pfx, -1, "MUTE");
        lv_add_param(PM_MIXMUTE, (uint8_t)t, 0, pid, name, 0.0f, 1.0f, 0.0f, "", 2, LV_MUTE_CHOICES, group);
        lv_mk_id(pid, "mix_", (int)t + 1, "_solo"); lv_mk_name(name, pfx, -1, "SOLO");
        lv_add_param(PM_MIXSOLO, (uint8_t)t, 0, pid, name, 0.0f, 1.0f, 0.0f, "", 2, LV_MUTE_CHOICES, group);
        lv_mk_id(pid, "mix_", (int)t + 1, "_arm"); lv_mk_name(name, pfx, -1, "ARM");
        lv_add_param(PM_MIXARM, (uint8_t)t, 0, pid, name, 0.0f, 1.0f, 0.0f, "", 2, LV_MUTE_CHOICES, group);
        for (uint32_t i = 0; i < sizeof LV_TPARAMS / sizeof LV_TPARAMS[0]; i++)
            lv_add_track_param(t, LV_TPARAMS[i].id, LV_TPARAMS[i].suffix);
        for (uint32_t e = 0; e < 8u; e++) lv_add_track_param_e(t, e);
    }
    {
        char group[24], pid[20], name[24];
        lv_mk_group(group, "GLOBAL", "TEMPO");
        lv_add_global_param(G_BPM, "tempo", "GLOBAL", "TEMPO");
        lv_add_global_param(G_SWING, "swing", "GLOBAL", "TEMPO");
        lv_mk_id(pid, "g_", -1, "master");
        lv_add_param(PM_MASTER, 0, 0, pid, "MASTER", 0.0f, 100.0f, 100.0f, "%", 0, 0, group);
        lv_add_global_param(G_TUNE, "tune", "GLOBAL", "TEMPO");
        lv_mk_group(group, "GLOBAL", "MASTER");
        lv_mk_id(pid, "g_", -1, "master_filter");
        lv_add_param(PM_MFILTER, 0, 0, pid, "MASTER FILTER", -100.0f, 100.0f, 0.0f, "", 0, 0, group);
        lv_mk_id(pid, "g_", -1, "master_reso");
        lv_add_param(PM_MRESO, 0, 0, pid, "MASTER RESO", 0.0f, 127.0f, 0.0f, "", 0, 0, group);
        /* Loom FM-1's FX family: the global send effects live on the FX key, not GLOBAL */
        lv_add_global_param(G_DTIME, "delay_time", "FX", "TAPE DELAY");
        lv_add_global_param(G_DFDBK, "delay_feedback", "FX", "TAPE DELAY");
        lv_add_global_param(G_DCOLOR, "delay_color", "FX", "TAPE DELAY");
        lv_add_global_param(G_DMIX, "delay_cross", "FX", "TAPE DELAY");
        lv_add_global_param(G_RTYPE, "reverb_type", "FX", "REVERB");
        lv_add_global_param(G_RSIZE, "reverb_size", "FX", "REVERB");
        lv_add_global_param(G_RDAMP, "reverb_damp", "FX", "REVERB");
        lv_add_global_param(G_RTONE, "reverb_tone", "FX", "REVERB");
        lv_add_global_param(G_CRATE, "chorus_rate", "FX", "CHORUS");
        lv_add_global_param(G_CDEPTH, "chorus_depth", "FX", "CHORUS");
        lv_add_global_param(G_CTONE, "chorus_tone", "FX", "CHORUS");
        lv_add_global_param(G_CVOICE, "chorus_voices", "FX", "CHORUS");
        lv_mk_group(group, "GLOBAL", "SYS");
        lv_mk_id(pid, "g_", -1, "click");
        lv_add_param(PM_CLICK, 0, 0, pid, "CLICK", 0.0f, 2.0f, 0.0f, "", 3, LV_CLICK_CHOICES, group);
        lv_mk_id(pid, "g_", -1, "countin");
        lv_add_param(PM_COUNTIN, 0, 0, pid, "COUNT-IN", 0.0f, 2.0f, 0.0f, "", 3, LV_CIN_CHOICES, group);
        lv_add_global_param(G_ROUTE, "midi_route", "GLOBAL", "SYS");
        lv_add_global_param(G_CLOCK, "clock", "GLOBAL", "SYS");
        lv_mk_id(pid, "mix_", -1, "select"); lv_mk_name(name, 0, -1, "SELECT");
        lv_add_param(PM_MIXSEL, 0, 0, pid, name, 1.0f, (float)NTRK, 1.0f, "", NTRK, LV_MIX_CHOICES, group);
        /* FX > SIDECHAIN (song.sc[0..3]) */
        lv_mk_group(group, "FX", "SIDECHAIN");
        {
            static const char *const sc_suf[4] = {"sc_rel", "sc_atk", "sc_fx", "sc_src"};
            for (uint32_t sc = 0; sc < 4u; sc++) {
                const param_desc_t *d = &SC_DESC[sc];
                lv_mk_id(pid, "g_", -1, sc_suf[sc]);
                lv_mk_name(name, 0, -1, d->label ? d->label : sc_suf[sc]);
                int steps = (d->fmt == F_ENUM && d->names) ? (d->max - d->min + 1) : 0;
                lv_add_param(PM_SC, 0, (uint8_t)sc, pid, name, (float)d->min, (float)d->max, (float)d->def,
                             d->unit ? d->unit : "", steps, d->names, group);
            }
        }
        /* Patch macros 1..8 (1-4 active on the PATCH page, 5-8 kept for legacy projects) and live FX macros */
        lv_mk_group(group, "GLOBAL", "MACROS");
        for (uint32_t m = 0; m < NMACROS; m++) {
            lv_mk_id(pid, "macro_", (int)m + 1, "");
            lv_mk_name(name, "MACRO ", (int)m + 1, 0);
            lv_add_param(PM_MACRO, 0, (uint8_t)m, pid, name, 0.0f, 127.0f, 64.0f, "", 0, 0, group);
        }
        lv_mk_group(group, "FX", "LIVE FX");
        {
            static const struct { const char *id, *nm; float mn, mx, df; } PF[4] = {
                { "perf_filter", "FILTER", -100.0f, 100.0f, 0.0f },
                { "perf_crush",  "CRUSH",     0.0f, 100.0f, 0.0f },
                { "perf_throw",  "THROW",     0.0f, 100.0f, 0.0f },
                { "perf_depth",  "DEPTH",     0.0f, 100.0f, 100.0f },
            };
            for (uint32_t i = 0; i < 4u; i++) {
                lv_mk_id(pid, "g_", -1, PF[i].id);
                lv_mk_name(name, 0, -1, PF[i].nm);
                lv_add_param(PM_PFK, 0, (uint8_t)i, pid, name, PF[i].mn, PF[i].mx, PF[i].df,
                             i ? "%" : "", 0, 0, group);
            }
        }
    }
    vibe_params(lv_param_list, lv_nparam);
    vibe_param_groups(lv_pgroup_ptrs);
    vibe_editor_cards(lv_editor_cards, (int)(sizeof lv_editor_cards / sizeof lv_editor_cards[0]));
    vibe_editor_accent(0xFF6A1A);
    /* SDK Editor allows at most 8 tab colours: the eight track tabs (FX and GLOBAL keep the default) */
    vibe_editor_tab_color("T1", 0x60B0FF);
    vibe_editor_tab_color("T2", 0xFF9628);
    vibe_editor_tab_color("T3", 0x6EDC96);
    vibe_editor_tab_color("T4", 0xFF6096);
    vibe_editor_tab_color("T5", 0xB38CFF);
    vibe_editor_tab_color("T6", 0x52D6E8);
    vibe_editor_tab_color("T7", 0xA8E05F);
    vibe_editor_tab_color("DRM", 0xF5C93F);
}

static float lv_param_local(int i)
{
    const lv_pmap_t *m = &lv_pmap[i];
    switch (m->kind) {
    case PM_TRACK: return (float)trk[m->trk].p[m->id];
    case PM_GLOBAL: return (float)song.g[m->id];
    case PM_SC: return (float)song.sc[m->id & 3u];
    case PM_MASTER: return (float)((song.master_q12 * 100 + 2048) / 4096);
    case PM_CLICK: return (float)click_mode;
    case PM_COUNTIN: return (float)cin_bars;
    case PM_MIXLVL: return trk[m->trk].p[P_LEVEL] / 127.0f;
    case PM_MIXPAN: {
        int p = trk[m->trk].p[P_PAN];
        return p < 0 ? p / 64.0f : p / 63.0f;
    }
    case PM_MIXMUTE: return trk[m->trk].p[P_MUTE] ? 1.0f : 0.0f;
    case PM_MIXSOLO: return (lv_solo_mask >> m->trk) & 1u ? 1.0f : 0.0f;
    case PM_MIXARM: return (lv_arm_mask >> m->trk) & 1u ? 1.0f : 0.0f;
    case PM_MIXSEL: return (float)(song.sel + 1u);
    case PM_MACRO: return (float)loom_macros[m->id % NMACROS].val;
    case PM_PFK: return (float)lv_perf_k_get((int)(m->id & 3u));
    case PM_MFILTER: return (float)lv_mfilter;
    case PM_MRESO: return (float)lv_mres;
    default: return 0.0f;
    }
}
static void lv_param_set_local(int i, float v)
{
    const lv_pmap_t *m = &lv_pmap[i];
    int nv = lv_round(v);
    switch (m->kind) {
    case PM_TRACK: {
        const param_desc_t *d = track_desc(&trk[m->trk], m->id);
        if (!d) return;
        if (nv < d->min) nv = d->min;
        if (nv > d->max) nv = d->max;
        trk[m->trk].p[m->id] = (int16_t)nv;
        if (m->id == P_E7 && trk[m->trk].eng_req == ENGI_FM6) fm6_poll();
        break; }
    case PM_GLOBAL: {
        const param_desc_t *d = &GP[m->id];
        if (nv < d->min) nv = d->min;
        if (nv > d->max) nv = d->max;
        song.g[m->id] = (int16_t)nv;
        if (m->id == G_BPM) vibe_tempo_set((float)nv);
        break; }
    case PM_SC: {
        uint32_t sc = m->id & 3u;
        const param_desc_t *d = &SC_DESC[sc];
        if (nv < d->min) nv = d->min;
        if (nv > d->max) nv = d->max;
        song.sc[sc] = (int16_t)nv;
        break; }
    case PM_MASTER:
        nv = lv_clamp(nv, 0, 100);
        song.master_q12 = (uint32_t)((nv * 4096 + 50) / 100);
        break;
    case PM_CLICK: click_mode = (uint8_t)lv_clamp(nv, 0, 2); break;
    case PM_COUNTIN: cin_bars = (uint8_t)lv_clamp(nv, 0, 2); break;
    case PM_MIXLVL:
        trk[m->trk].p[P_LEVEL] = (int16_t)lv_clamp(lv_round(v * 127.0f), 0, 127); break;
    case PM_MIXPAN: {
        int p = v < 0.0f ? lv_round(v * 64.0f) : lv_round(v * 63.0f);
        trk[m->trk].p[P_PAN] = (int16_t)lv_clamp(p, -64, 63); break; }
    case PM_MIXMUTE:
        trk[m->trk].p[P_MUTE] = (int16_t)(v >= 0.5f ? 1 : 0); break;
    case PM_MIXSOLO:
        if (v >= 0.5f) lv_solo_mask |= (uint8_t)(1u << m->trk);
        else lv_solo_mask &= (uint8_t)~(1u << m->trk);
        perf_solo = lv_solo_mask;
        break;
    case PM_MIXARM:
        if (v >= 0.5f) lv_arm_mask |= (uint8_t)(1u << m->trk);
        else lv_arm_mask &= (uint8_t)~(1u << m->trk);
        song.rec = lv_arm_mask;
        break;
    case PM_MIXSEL:
        song.sel = (uint8_t)lv_clamp(lv_round(v) - 1, 0, NTRK - 1);
        break;
    case PM_MACRO: {
        int mi = (int)(m->id % NMACROS);
        loom_macros[mi].val = (uint8_t)lv_clamp(lv_round(v), 0, 127);
        break; }
    case PM_PFK:
        lv_perf_k_set((int)(m->id & 3u), lv_round(v));
        break;
    case PM_MFILTER:
        lv_mfilter = (int16_t)lv_clamp(lv_round(v), -100, 100);
        break;
    case PM_MRESO:
        lv_mres = (int16_t)lv_clamp(lv_round(v), 0, 127);
        break;
    default: break;
    }
}
static void lv_daw_from_host(int i, float v)
{
    if (i < 0 || i >= lv_nparam) return;
    lv_param_set_local(i, v);
}
static void lv_daw_sync_all(void)
{
    for (int i = 0; i < lv_nparam; i++) {
        float a = lv_param_local(i), b = vibe_param_get(i);
        float d = a - b;
        if (d < 0) d = -d;
        float tol = 1.0e-4f + (b < 0 ? -b : b) * 1.0e-4f;
        if (d > tol) vibe_param_set(i, a);
    }
}
static void lv_daw_boot_sync(void)
{
    for (int i = 0; i < lv_nparam; i++) vibe_param_set(i, lv_param_local(i));
}

#endif /* LV_DAW_H */

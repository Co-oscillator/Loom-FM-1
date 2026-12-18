// SPDX-License-Identifier: GPL-3.0-only
/* LoomVibe – Loom's 5-track groovebox on the VIBE FM SDK.
 * One translation unit: Loom's sound engine (firmware/src, GPL-3.0) followed by the VIBE host layer.
 */
#include "vibe.h"
#include "vibe_gfx.h"
#include "vibe_dsp.h"
#include <stdint.h>
#include <stddef.h>

/* Loom's sources are written for a freestanding target: drop the FM-1 section attributes. */
#define __attribute__(x)
#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#include "engine/felucca_tables.h"
#include "engine/libc.c"
#undef memset
#undef memcpy
#undef memcmp
void *memset(void *d, int c, unsigned n);
void *memcpy(void *d, const void *s, unsigned n);
int memcmp(const void *a, const void *b, unsigned n);
size_t strlen(const char *s);
int strcmp(const char *a, const char *b);
char *strcpy(char *d, const char *s);
char *strncpy(char *d, const char *s, size_t n);

/* FM-1 input snapshot (Loom's key scanner is replaced by VIBE events; kept quiet here). */
static struct { volatile uint32_t notes, buttons; } fm1_in;
#include "engine/core.h"
#define PANEL_NO_DEFINE 1
panel_t panel;
#include "engine/engines.c"
#include "engine/params.c"
#include "engine/loom_macro.h"
#include "engine/loom_macro.c"
#include "engine/mod.c"
#include "engine/voice.c"
#include "engine/slicer.c"
#include "engine/fx.c"
static void fm1_delay_ms(uint32_t ms) { (void)ms; }

/* MIDI rings seq.c expects from usb.c (kept for Loom's internal queue code; the VIBE bridge uses lv_core's ring). */
#define MQ 64u
static uint32_t midi_in_q[MQ], midi_in_ms[MQ];
static uint8_t midi_in_source[MQ];
static volatile uint32_t mi_w, mi_r;
static volatile uint8_t midi_in_overflow;
static int midi_enqueue(uint32_t pkt, uint32_t source)
{
    uint32_t at = mi_w % MQ;
    if (midi_in_overflow) return 0;
    if (mi_w - mi_r >= MQ) { midi_in_overflow = 1; return 0; }
    midi_in_q[at] = pkt; midi_in_ms[at] = fm1_ms; midi_in_source[at] = (uint8_t)source;
    mi_w++;
    return 1;
}
static void midi_out_event(uint32_t pkt)
{
    uint8_t st = (uint8_t)((pkt >> 8) & 0xFFu), d1 = (uint8_t)((pkt >> 16) & 0x7Fu), d2 = (uint8_t)((pkt >> 24) & 0x7Fu);
    (void)vibe_midi_send_at(st, d1, d2, 0);
}
#include "engine/song_chain.c"
#include "engine/seq.c"

VIBE_PARALLEL_AUDIO

#include "lv_core.h"
#include "lv_daw.h"
#include "lv_ui.h"

void vibe_on_init(float sample_rate)
{
    lv_sr = sample_rate > 1000.0f ? sample_rate : 48000.0f;
    vibe_device(&lv_dev);
    vibe_notes(VIBE_NOTES);
    vibe_extras_own(1);
    vf_mode(VF_ALWAYS);   /* DATA always walks/edits FOCUS controls; no pattern-picker mode */
    vf_clicks(1);
    lv_engine_boot();
    lv_daw_init();
    lv_store_load(1);
    lv_usr_load_bank_now(lv_smp_bank);
    lv_xy_sanitize();
    lv_daw_boot_sync();
    vibe_tempo_set((float)song.g[G_BPM]);
    vibe_log("LoomVibe 1.10 (VIBE FM)");
    /* ask the host for IN 1/IN 2 up front so the Chrome Playground offers its Audio input button
     * before the first recording; REC asks again in case the user switches the input off */
    vibe_input_mode(0, VIBE_IN_MIC);
    vibe_request(VIBE_REQ_AUDIO_INPUT);
}

void vibe_on_audio(const float *in, float *out_l, float *out_r, int frames)
{
    lv_rec_audio_block(in, vibe_input(1), frames);
    if (!lv_rs_init) {
        lv_internal_frame(&lv_prev_l, &lv_prev_r);
        lv_internal_frame(&lv_next_l, &lv_next_r);
        lv_phase = 0.0;
        lv_rs_init = 1;
    }
    double step = 44100.0 / (double)lv_sr;
    for (int i = 0; i < frames; i++) {
        while (lv_phase >= 1.0) {
            lv_prev_l = lv_next_l; lv_prev_r = lv_next_r;
            lv_internal_frame(&lv_next_l, &lv_next_r);
            lv_phase -= 1.0;
        }
        float t = (float)lv_phase;
        float a = lv_prev_l + (lv_next_l - lv_prev_l) * t;
        float b = lv_prev_r + (lv_next_r - lv_prev_r) * t;
        if (!(a == a)) a = 0.0f;
        if (!(b == b)) b = 0.0f;
        if (a > 1.0f) a = 1.0f; else if (a < -1.0f) a = -1.0f;
        if (b > 1.0f) b = 1.0f; else if (b < -1.0f) b = -1.0f;
        out_l[i] = a; out_r[i] = b;
        lv_phase += step;
    }
}

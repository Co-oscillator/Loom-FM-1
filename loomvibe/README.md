# LoomVibe – Loom on the VIBE FM SDK

**LoomVibe** (this repository, a fork of Co-oscillator/Loom FM-1) adapts the Loom groovebox to the [VIBE FM SDK](https://github.com/Vibe-FM-SDK/vibe-fm-sdk) (SDK 31, protocol 7). One `.wasm` runs in the VIBE emulator / Playground, in VIBE FM VST, and natively on the VIBE hardware family. **Version 1.4** expands it to **8 tracks** (7 melodic tracks sharing 16 voices + the dedicated 8-lane DRM track), an **8-macro PATCH bay** (3 destinations per macro, knob/LFO/ENV/VEL/KEY/RAND/MIDI sources) and the full **LIVE FX** performance layer (repeat, reverse, LPF/HPF, tape stop, freeze, octave up/down, flanger, phaser, reverb/echo throws, live track mutes and four live macro knobs), on top of Loom's 14 engines, FX/insert chain, arpeggiator, chord progression, 64-step sequencer, scale keyboard and sidechain ducking — in a 480 × 320 touch-friendly VIBE instrument face.

> Future hardware target: the VIBE hardware is a Raspberry Pi-class device (quad-core Cortex-A53, 1 GB RAM, 480 × 320 touch screen, 25 keys, 16 pads, encoders 1–4 / A / B / DATA, F1–F6, K1–K6, transport); LoomVibe is fully playable on the **VIBE FM base** and supports extra encoders, faders, pads and encoder pushes as shortcuts (SDK 19/20).

---

## What is in the box

| Area | What works |
|---|---|
| Sound | Loom's own `engines.c` / `voice.c` / `fx.c`: SUBTRACT (ANALOG), FM6, PHASE, LOFI, WAVETABLE, SAMPLE, SLICE, SCRUB, GRAIN, VOICE, WHEEL, PHYS, NOISE, DRUM. **7 melodic tracks** (16-voice shared budget) + dedicated **DRM** track (8 lanes) |
| Patch / Live FX | **PATCH**: 8 assignable macros, 3 destinations each (track + target + bipolar amount), sources OFF/KNOB/LFO/ENV/VEL/KEY/RAND/MODW/AT/EXPR/S&H/SLEW, value 0–127. **LIVE FX** (latched): RPT 1/8·1/16·1/32, REVERSE, LPF, HPF, TAPE STOP, FREEZE, OCT+/OCT−, FLANGER, PHASER, REV THROW, ECHO THROW, live track mutes, plus live macros FILTER/CRUSH/THROW/DEPTH |
| Mix / FX | Per-track SEND (DUCK/CHO/DLY/REV), INSERT (12 types incl. drives, CRUSH, PHASR, FLANG, CHOR, WOBBLE, OCTAVER, OVERDRIVE, PANNER) with A/B/C/MIX, SLICER, global tape echo, reverb (ROOM/SPRING/HALL/SPACE), chorus, sidechain ducker |
| Sound shaping | Amp envelope, FILTER envelope + depth, ENV SYNC (tempo-synced envelope times), LFO / LFO destinations / LFO 2 (sync, trigger, polarity), VOICE (mode/glide/glide mode/priority) and OUTPUT (allocation/detune/spread, ANALOG filter LP/BP/HP), ARP (mode/rate/oct/gate/swing/probability/hold/weirdness), scale keyboard, chord keys and chord-progression controls |
| Sequencer | 64-step patterns per track, 4×16 melodic grid, 8-lane drum grid, step NOTE/VEL/CHANCE/RATCH/NUDGE, LEN/DIV/SWING/GATE, factory pattern list (13), live REC arming, transport |
| Mixer | **8-track** mixer view (T1–T7 + DRM) with level bars, meters, mute, solo; mixer parameters exposed in the SDK 11 convention (`mix_1_level` … `mix_8_arm`, `mix_select`) |
| Play surface | 25 keys (sdk note events), 16 pads (notes on play pages, step grid on SEQ, mute/solo on MIX), transport, OCT −/+ via the SDK |
| Touch | Header title opens the 8-section nav modal (SOUND ENV LFO ARP FX SEQ PATCH PERF + sub-pages), track letters, PATCH rows/source/track/destination chips, LIVE FX/mute/reset buttons, step cells, drum lanes, pattern list rows, mixer rows/mute/solo; house-layout cards are draggable through the host's knob columns; soft keys use the host strip |
| Remote / FOCUS | `vf_mode(VF_ON_HOLD)`, `vf_clicks(1)`, FOCUS frame over tabs/tracks/chips/cards/soft keys; `vibe_led_ring` for encoders 1–4 every frame; Link page/encoder text |
| DAW | **253 parameters**: 8 tracks × 27 (5 mixer + 14 core sound/FX + 8 engine `e0`–`e7`), 25 global/FX/sidechain, 8 PATCH macro values, 4 LIVE FX macros; 9 Editor cards, 8 track tab colours; `VIBE_EV_PARAM` and `vibe_param_set` stay in sync |
| Storage | `loomvibe.sav` via `vibe_store_*`: F5 SAVE, SHIFT+F5 LOAD, `VIBE_EV_SAVE`, auto-loaded on boot |
| MIDI | `vibe_notes(VIBE_NOTES)` for keys/MIDI/DAW notes; MIDI channel routing (G_ROUTE), chords, arp, pedal, CC map, bend, aftertouch, MIDI out through Loom's note paths |

A fresh boot loads Loom's starting sounds with matching factory patterns (ACID, PAD, MELODY, KEYS, BELL, PAD, KEYS, BEAT across T1–T7 + DRM; defaults include ANALOG, FM6, PHASE, LOFI, WAVETABLE, SAMPLE and WHEEL) so pressing **PLAY** makes a groove immediately; keys and pads play at once too.

---

## Play in Chrome

- **Launcher page (GitHub Pages):** <https://co-oscillator.github.io/LoomVibe/> — download `loomvibe.wasm` there, then use the link to the official **VIBE FM Playground**.
- **Official Playground:** <https://play.thefirmwarehub.com/> — open it, drop `loomvibe.wasm` (or `loomvibe.zip`) onto the device, click/tap once so Chrome enables sound.
- The VIBE FM emulator/Playground itself is the official host and its licence does not allow redistribution or hosting, so the GitHub Page hosts only the LoomVibe launcher and firmware download; the firmware runs in the official Playground (or locally).

### Local SDK emulator (why refresh can look stale)

`python3 tools/emulator.py` copies `build/*.wasm` into `emulator/firmware/` and writes `emulator/firmware/index.json` **when it starts**. After rebuilding, stop the emulator (`Ctrl+C`) and start it again, then refresh Chrome; refreshing the browser alone keeps the old firmware list. If the browser still shows an old copy, hard-reload (`Ctrl+Shift+R`) or drop the new `build/loomvibe.wasm` directly onto the device ("Load your own .wasm …" also works).

## Build, test, emulator

The folder is self-contained: `engine/` is a copy of the GPL-3.0 Loom engine sources plus Loom's generated tables/samples (so no generated build directory is needed).

```sh
# in a clone of https://github.com/Vibe-FM-SDK/vibe-fm-sdk (needs Zig 0.13.0 on PATH or ZIG=...)
sh tools/build.sh "/absolute/path/to/Loom FM-1/loomvibe"
node tools/vibe-check.mjs build/loomvibe.wasm --manifest "/absolute/path/to/Loom FM-1/loomvibe/firmware.json"
python3 tools/emulator.py            # http://127.0.0.1:8766 → choose LOOMVIBE in the top bar
```

`tools/build.sh` compiles the folder into `build/loomvibe.wasm` and `build/loomvibe.zip`. Drop the `.zip` onto VIBE FM VST or pick the `.wasm` in the emulator. Headless test example:

```sh
node tools/wasmtest.mjs build/loomvibe.wasm script.json out/
```

Verified during the port:

- `vibe-check`: **PASSED** (format, imports, shared memory, two flows, HOME, touch tabs, knob rings, button events, 60 s fuzz with no crash/NaN, real-time rules, storage restart, MIDI out, 9 Editor cards / 8 tab colours, icon).
- Audio tested at 44.1 kHz, 48 kHz and 96 kHz (resampler around the native 44.1 kHz engine), variable host block sizes supported by design.
- All 13 melodic engines play after live engine switching; DRUM track plays its kit through the drum grid/pads/MIDI; 8 tracks play together with low CPU (Node/V8 mean ~0.5 % of a 128-frame block; hardware runs WAMR AOT at ~1.1–1.2× native).
- PATCH macros verified to change the rendered audio (T1 CUT macro test); LIVE FX toggles and track mutes verified to change the rendered audio; state save/load persists the 8 tracks and macros across restarts; v2/v3 5-track saves migrate automatically (old DRM moves to D, T5–T7 get defaults).
- MIDI notes (all channels/routing), CC cutoff map, keys and pads checked.

---

## Controls

### Header and navigation modal
- **Header title chip** (top left, e.g. `SOUND ▾`): tap it to open the navigation popup. The popup has two rows — **SOUND · ENV · LFO · ARP · FX · SEQ · PATCH · PERF** and the current section's sub-pages. Tap a section, then a sub-page; tap outside to dismiss. PATCH and PERF have no dedicated K key; open the title menu (touch or FOCUS).
- **K1–K6** still change section directly: **K1 SOUND · K2 ENV · K3 LFO · K4 ARP · K5 FX · K6 SEQ**. Pressing the open section's key again cycles its sub-pages. Each press flashes the same two-row popup for **500 ms**, then it vanishes — no permanent strips, so the creative/visual cell gets the space.
- **Header track letters `1 2 3 4 5 6 7 D`** select the track; tap them or use **A** (SEQ: A chooses the step).
- **`Pxx`** is the selected factory pattern candidate; tap it to open the pattern list.
- The creative/visual cell is **460 × 182 px** (y 36–218); the four value cards are compact (**56 px** high, y 224–280) with the label, value + unit and bar on one card.

### Soft keys (F1–F6 / bottom strip)
| Soft key | Action |
|---|---|
| **F1 MIX** | Open/close the 8-track mixer view |
| **F2 PAT** | Open/close the factory pattern list (A/DATA scroll, ENTER/tap-again loads) |
| **F3 PREV / F4 NEXT** | Previous/next sound preset of the selected track; **SHIFT** = previous/next engine |
| **F5 SAVE / SHIFT+F5 LOAD** | Save/load full state (`loomvibe.sav`) |
| **F6 GLOBAL** | Open GLOBAL; press again to cycle TEMPO · ECHO · REVERB · CHORUS · SYS |

### Encoders and DATA
- **Encoders 1–4** turn the four values shown in the cards above F1–F6. On the house layout you can also drag the four columns in the display.
- **Encoder pushes (VIBE Box / extras)** = reset the matching card to default (`VB_X1`…`X4`); `X5` solo, `X6` mute on MIX.
- **A** = track (SEQ: step cursor; PAT: list cursor).
- **B** = sound preset (SEQ: transpose the cursor note; on DRUM: move the lane cursor).
- **DATA** = pattern candidate; **ENTER / DATA push** = confirm/load pattern on sound pages, toggle the cursor step on SEQ, load row in PAT.
- **SHIFT** = fine values; SHIFT+F3/F4 engine; SHIFT+F5 load; SHIFT+REC clear the selected track's steps.
- **REC** arms the selected track for live recording (SHIFT+REC clears the pattern); **STOP / PLAY** transport.
- **HOME** toggles the controls overview (`vg_controls`), RETURN closes it or returns to the PERFORM start page.
- **FOCUS**: hold ENTER or DATA pushed for 0.6 s; DATA walks tabs, tracks, chips, cards and soft keys; ENTER presses/edits; RETURN or holding again leaves FOCUS.

### Pages
- **PERFORM (start)**: track/engine/preset, 64-step overview, keys range, engine HOME knobs (CUT/RES/ATK/REL on SUBTRACT etc.). RETURN always comes here.
- **SOUND**: **EDIT 1 / EDIT 2** (engine E0–E3, E4–E7 with bars), **VOICE** (mode/glide/glide mode/priority), **OUTPUT** (allocation/detune/spread, TYPE = ANALOG filter LP/BP/HP); F3/F4 presets, SHIFT+F3/F4 engines.
- **ENV**: AMP ENV, FLT ENV, ENV MOD (filter env depth and env→filter/pitch/shape), **SYNC** (ENV SYNC on/off: ATK/DEC/REL follow tempo as note values).
- **PATCH** (title menu): 8 macro pages **MACRO 1–8**; each has 3 destination rows (`P1–P3`, each track `T1–T7`/`DRM` → destination + amount) and a source. Encoders: **K1 VAL** (0–127), **K2 TRACK**, **K3 DEST** (OFF/PITCH/CUT/AMP/PAN/DLY/REV/E1–E8 or DRM lanes), **K4 AMT** (−100…+100 %). Tap a row to select, tap **SRC** to cycle OFF/KNOB/LFO/ENV/VEL/KEY/RAND/MODW/AT/EXPR/S&H/SLEW, or tap the row's TRACK/DEST field to cycle it; FOCUS exposes the same. Macros are saved in `loomvibe.sav`; macro values are DAW parameters (`macro_1`…`macro_8`).
- **LIVE FX** (title menu, PERF): the FM-1 performance FX layer, latched. Tap **RPT 1/8 · 1/16 · 1/32 · REVERSE · LPF · HPF · TAPE · FREEZE · OCT + · OCT − · FLANGE · PHASER · REV THR · ECHO THR** to toggle; tap track blocks **1–7/D** to mute live; **FX OFF** clears all latched effects/mutes. Encoders/cards are live FX macros **FILTER** (−100…+100), **CRUSH**, **THROW**, **DEPTH**. FX/mute state and macros are performance-only (not saved); buffered effects (repeat/reverse/tape/freeze/octave) are available at the current tempo where they fit (dim when not).
- **LFO**: LFO (rate/wave/phase/fade with waveform), DEST (pitch/filter/shape/amp), LFO 2 (sync/trigger/polarity/phase).
- **ARP**: ARP (mode/rate/oct/gate), ARP 2 (swing/prob/hold/weirdness), SCALE (root/scale/quantize/transpose), CHORD (chord keys/voicing/progression mood/complexity).
- **FX** (FM-1 FX family order): **FX** (per-track DUCK/CHO/DLY/REV sends), **SLICER** (type/pattern/rate/depth), **INSERT** (type/A/B/C), **INS 2** (dry/wet mix), **TAPE** (global tape delay TIME/FDBK/TAPE/CROSS with FM-1 bouncing dots/trampoline lines), **REVERB** (global TYPE/SIZE/DAMP/TONE with FM-1 cave, cave roof size, stalactite damping, SPACE crystals and type badge), **CHORUS** (global CRT/CDP/TONE/VOIC with FM-1 singing face(s), stacked voices and animated sine wave), **SIDE** (global sidechain REL/ATK/FX/SRC). Global no longer holds the send FX parameters.
- **SEQ**: **GRID** shows all 64 steps (4×16) for melodic tracks or an 8-lane × 16-step drum grid for DRUM; encoders edit the cursor step (NOTE/VEL/CHANCE/RATCH; DRUM: VEL/CHANCE/RATCH/NUDGE). Tap cells to toggle, white frame = cursor. **TRACK** edits LEN/DIV/SWING/GATE. Pads on SEQ toggle steps in the current 16-step bank.
- **MIX** (F1): 8 track rows (T1–T7 + DRM) with level bars, meters, M/S buttons; tap row to select, M mute, S solo; pads 1–8 mute tracks 1–7/D, pads 9–16 solo; encoders = selected track LVL/PAN/REV/DLY.
- **GLOBAL** (F6): TEMPO (BPM/SWING/MASTER/TUNE) and SYS (click/count-in/MIDI route/clock). The send-effect parameters moved to the FX key.
- **PATTERNS** (F2): 13 factory patterns; tap row to select, tap again or ENTER to load.

### Keys, pads, future hardware extras
- **25 keys**: play the selected track (with scale/chord/arp/recording as configured on that track). On DRUM, keys map to the 8 drum lanes. OCT −/+ stay host-managed (`vibe_notes(VIBE_NOTES)`); the key range is shown on PERFORM.
- **Pads**: **chord pads** on PERFORM/sound pages for melodic tracks — pads 1–8 play the selected track's Loom chord-progression chords 1–8 directly; pads 9–16 strum the same 8 chords (~18 ms per note). They follow `ARP > CHORD` (CHRD/VOIC/CMOOD/CCMPX) and `ARP > SCALE` (ROOT/SCALE), and a fresh track defaults to C major triads. `SHIFT + pad` plays a single note (the old note-pad behavior). On DRUM pads play the 8 drum lanes; on SEQ pads toggle steps; on MIX pads mute (1–8) / solo (9–16). On a bigger device grid (SDK 20) pads 16+ toggle steps directly on SEQ and are lit.
- **Faders (VIBE_EV_FADER)** 0–7 set track levels 1–8.
- **Extra encoders** `VE_X1`…`X4` shortcut page encoders 1–4.
- **MIDI**: notes and CCs obey Loom's routing (`GLOBAL → SYS → ROUT`), chord/scale/arp/recording, standard CC map (5/7/10/71/72–75/91/93/94), sustain, bend, aftertouch; generated notes go out over MIDI (`vibe_midi_send_at`). Pedal switch = sustain on selected channel.

---

## Architecture notes

- **Engine transport (`lv_core.h`)**: Loom's engine runs unchanged at its native 44.1 kHz, 32-sample control blocks (`CTL`), with the generated wavetables/sample sets copied into `engine/`. `vibe_on_audio` renders internal blocks and linearly resamples to the host rate (`44100 / sr` phase accumulator), so 44.1/48/96 kHz and arbitrary `frames` (1…256) work without changing the sound engine.
- **Two flows**: `VIBE_PARALLEL_AUDIO` is set. The control flow (events/draw) pushes notes, MIDI messages, transport commands and panics through a single-writer/single-reader ring (`lv_q`, release/acquire around the counter). Direct notes are owned in a small table in the audio flow; MIDI channel input goes through Loom's own `midi_event`/`midi_channel` path. Parameter edits are scalar writes to Loom's `p[]`/`song.g[]`; structural changes (preset/engine/pattern) queue a track panic so `engine_block` fades old voices before switching. UI reads `song.playing`, peaks and step indices as single-writer values from the audio flow.
- **Audio output**: Loom's `mix_block` (Q15) + Loom's metronome click (`click_render`) → float clamped to ±1. Master level maps `GLOBAL → TEMPO → MASTER` 0–100 % onto `song.master_q12`.
- **DAW parameters (`lv_daw.h`)**: table built at init from Loom's own descriptors (`TP`/`GP`/engine `edit[]`) with stable ids like `mix_1_level`…`mix_8_arm`, `mix_select`, `t1_duck`…`t7_ld_flt`, `drm_8_e0`…, `macro_1`…`macro_8`, `g_perf_filter`/`crush`/`throw`/`depth`, global FX/SC. It is **253 parameters** (8 tracks × 27 + 25 global + 8 macro values + 4 live FX macros); 1.4 re-curated the per-track map to fit the SDK's 256-parameter ceiling, keeping 5 mixer + 14 core sound/FX + 8 engine controls per track (the full parameter set remains on the device pages). `lv_daw_sync_all()` reconciles local Loom state with the host's `vibe_param_*` values after events and in draw; `VIBE_EV_PARAM` writes back through the same clamp/descriptor logic.
- **State file (`loomvibe.sav`)**: versioned fixed struct (v4, ~7.8 KB) with globals, solo/arm masks, click settings, 8 tracks' params, engine/preset selection, arp pattern and 64 steps, plus the 8 PATCH macros. No pointers/floats in the file. v2/v3 (5-track) files load and migrate: old T1–T4 stay, old DRM moves to D, T5–T7 start with their defaults and macros reset.
- **Tracks/voices**: `NPART=7`, `NDRUM_TRK=1`, `NTRK=8`, `NVOICE=16` in `engine/core.h`; the melodic parts share the 16-voice budget while the dedicated DRM track keeps its 8 lanes. All per-track engine state arrays are sized from `NPART`/`NTRK`; sidechain trigger, macro lanes and MIDI routing were updated for the dedicated drum index `NPART` and 8 tracks (`G_ROUTE` CH1-7 maps channels 1–7 to T1–T7, SEL as before; CH5-8/9-12/13-16 map four channels to parts 1–4). Automation/locks remain engine-only and limited to T1–T4 (2-bit track field in the saved motion format).
- **Display (`lv_ui.h`)**: 480 × 320 RGB565: header y 0–30 (title chip opens manual navigation), creative/visual cell y 36–218 (460 × 182), compact value cards y 224–280 (56 px), host soft-key strip y 282–320. Section/sub-page navigation is a two-row modal overlay shown for 500 ms after K-key presses (or until a choice / outside tap when opened from the header title). All touch hit tests share geometry functions with the drawing code. Every frame calls `vibe_led_ring` for the four encoders and `vibe_link_page/encoder` for the Link remote.

---

## Known limitations / next steps

This is a working port, not a byte-for-byte clone of every Loom FM-1 screen/menu. Deliberate scope choices:

- Loom's 240 × 240 UI, menus, quick layers (GLO/EDIT/SCL/SEQ hold layers, etc.), automation recording/parameter-lock UI, SONG chain, user preset bank, FM6 6-operator patch editor and MIDI-learn screen are replaced by the VIBE pages above. The PATCH macros and LIVE FX layer are exposed on the face; automation is not exposed and is restricted to T1–T4 by its 2-bit track field (the extra tracks still play and record notes normally).
- External user sample slots (Loom flash `USR1–USR3`) are not loaded from VIBE media yet; built-in sample sets (PIANO/FLUTE/SAX) and SLICE's built-in loops work. `engine/hal/fm1_xip.h` returns a safe empty page for the old FM-1 XIP window.
- DAW transport sync covers tempo + start/stop (with `vibe_transport_ask_*` for Link leaders) but does not chase bar/beat position or loop ranges; MIDI clock input is supported when `GLOBAL → SYS → CLK` is set to USB and clock bytes arrive.
- No custom Editor HTML page is bundled; the standard Editor is built from the declared cards/groups.
- Engine parameter ranges in the DAW parameter table use the boot engine's descriptors; the firmware clamps to the current engine's ranges on each change. The 1.4 DAW map is re-curated for 8 tracks under the 256-parameter SDK limit (per-track macro/arp/scale/insert fields are on the device pages rather than separate DAW parameters).
- The `engine/` copy is pinned to this Loom revision; regenerate `felucca_tables.h`, `felucca_samples.h`, `felucca_fm6.h` with Loom's `tools/` if you update the engine, then re-run `vibe-check`.

---

## Bundled sounds and attribution

**No soundfont (`.sf2` / `.sf3` / `.sfz`) files are included in LoomVibe.** The sound data compiled into `loomvibe.wasm` consists of:

| Sound material | Source | Licence | Use in the firmware |
|---|---|---|---|
| Instrument samples: **PIANO** (5 zones), **FLUTE** (3 zones), **SAX** (3 zones) | Versilian Studios / Sam Gossner: VCSL (Kawai grand piano sustains, tenor saxophone non-vibrato) and VSCO-2-CE (flute susvib); exact files in `assets/samples-cc0/ATTRIBUTION.txt` | **CC0 1.0 Universal** (public-domain dedication; redistribution and modification allowed, attribution not legally required) | Original WAVs in `assets/samples-cc0/`; trimmed, resampled to 22.05 kHz and IMA-ADPCM encoded by `tools/gen_samples.py` into `engine/felucca_samples.h` (`SMP_DATA`). Used by SAMPLE (sets PIANO/FLUTE/SAX), SLICE (PIANO), WAVETABLE and GRAIN |
| SLICE **BREAK** one-bar loop (120 BPM, 16 steps) | Felucca's own synthesized drums, generated by `tools/gen_waves.py` ("Hügelton Sample Pack"); no third-party loop recording | **GPL-3.0-only**, © 2026 Leo Kuroshita / Hügelton Instruments | Rendered by `tools/gen_samples.py` into `engine/felucca_samples.h` (`SLC_BREAK_INIT`) |
| FM6 factory patches, factory patterns, all other engine sounds/presets | Original Felucca/Loom code and data (`tools/gen_fm6_patches.py`, `engine/engines.c`); FM6 patches are Felucca's own, not a DX7 ROM or soundfont | **GPL-3.0-only** | Synthesized at runtime by the engines; parameter/note data only |

Attribution carried over from Loom FM-1 / Felucca: the repository root keeps `LICENSING.md`, `LICENSES/`, `assets/samples-cc0/ATTRIBUTION.txt` and `assets/samples-cc0/CREDITS.txt` (Versilian Studios thanks: Sam Gossner; VCSL and VSCO-2-CE are both CC0-1.0). User sample slots `USR1`–`USR3` are empty in LoomVibe, so no user or external samples are distributed. The `.sf2` files used by the separate Android "Loom Groovebox" project (GeneralUser GS, Chorium, etc.) are **not** part of this firmware or repository.

## Files

| Path | Role |
|---|---|
| `main.c` | SDK entry points (`vibe_on_init`, `vibe_on_event`, `vibe_on_audio`, `vibe_on_draw`), unity build of the engine, audio/resampler loop |
| `lv_core.h` | engine boot, sound/preset/pattern loading, control→audio ring, direct note ownership, state save/load, internal render |
| `lv_daw.h` | 253 DAW parameters + SDK 11 mixer convention + Editor cards/groups |
| `lv_ui.h` | pages, renderers, touch, encoders, buttons, FOCUS, LED/link rings |
| `engine/` | GPL-3.0 Loom sound engine sources + generated tables/samples |
| `hal/fm1_xip.h` | safe empty XIP page for the VIBE build |
| `firmware.json`, `icon.png` | VIBE FM firmware card and 960 × 540 face |

Licence: **GPL-3.0-only** (inherited from Loom/Felucca; see the repository `LICENSE` and `LICENSING.md`; the VIBE FM SDK itself is Apache-2.0). "VIBE FM" is a trademark of its owner; this firmware is *built with the VIBE FM SDK* and is not affiliated with or endorsed by it.

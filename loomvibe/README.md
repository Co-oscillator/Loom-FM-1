# LoomVibe – Loom on the VIBE FM SDK

**LoomVibe** (this repository, a fork of Co-oscillator/Loom FM-1) adapts the Loom groovebox to the [VIBE FM SDK](https://github.com/Vibe-FM-SDK/vibe-fm-sdk) (SDK 31, protocol 7). One `.wasm` runs in the VIBE emulator / Playground, in VIBE FM VST, and natively on the VIBE hardware family.

**Version 1.5** is a major workflow and sampler/arp release while keeping the v1.4 8-track engine:

- **LoomPi-style shell** — a **left border rail** holds the eight section buttons and all eight track buttons; the **four encoder value cards moved to the top** next to the hardware knobs; the top status strip is one compact line; the bottom soft-key strip has short labels. The creative/visual cell is enlarged to **410 × 218** (`x64..474`, `y66..284`).
- **Track dropdown modal** — every rail track has a drop-down arrow (`▾`). Tap the track number to select it; tap the arrow (or hold K1 / the track on the rail where supported) to open **TRACK** settings with **VOL**, **PAN**, **ENGINE** (`< >`), **MUTE**, **SOLO** and CLOSE. Track numbers are coloured by the **loaded engine**, not by a fixed track colour.
- **LONG-PRESS on the menu keys** (`K1–K6`, rail sections, F keys): hold ~0.6 s for a secondary action — K1 TRACK settings, K2 ENV SYNC, K3 LFO 1/4 sync, K4 ARP CHORD page, K5 LIVE FX pad modal, K6 PATTERNS, F1 MIX FX levels, F3/F4 engine, F5 load state, F6 GLOBAL > SYS.
- **MIX has two pages** — F1 opens LEVELS; press F1 again for **FX LEVELS** (eight tracks × DUCK/CHO/DLY/REV bars, editable with K1–K4 or by tapping a bar; selected track row).
- **PATCH is directly discoverable** — a magenta `PCH` button on the left rail (and FOCUS) opens the 8-macro PATCH bay; the start page also points to it.
- **LIVE FX is a pad modal** — `LIV` on the rail, the PERF section in the title menu, or holding K5 / F1 opens a **4 × 4 pad-grid modal mirroring the 16 hardware pads** (FX bank: pads 1–14 latch the 14 live effects, pad 15 switches to the mute bank, pad 16 clears latches; mute bank: pads 1–8 mute tracks T1–T7/DRM, pad 15 back to FX, pad 16 clears). While the modal is open the physical pads act as the FX/mute controls; K1–K4 remain the live FILTER/CRUSH/THROW/DEPTH macros. FX latching itself is still performed by the engine (`perform.c`).
- **Multi-lane ARP** — the ARP key opens a **7-lane × 16-step sequencer** (rows `+3, +2, +1, Rt, -1, -2, -3`), with empty steps, stacked notes from the selected ARP chord/mode, a column playhead when playing, and tap-to-toggle cells (also in FOCUS). **A encoder = STRUM** (0–100 % spread of stacked notes), **B encoder = PROB** (probability). The **chord progression generator** moved to ARP's secondary **CHORD** page (also hold K4): CHRD/PROG, voicing, mood, complexity, and a generated 8-chord preview strip. ARP 2 remains swing/hold/weirdness/hold; SCALE remains root/scale/quantize/transpose.
- **Unified SAMPLER engine (`SAMPLE`)** — the SAMPLE engine now covers LoomPi-style modes **ONE, SUS, LOOP, REV, PING, CHOPS, 1CHOP, LCHOP, SCRUB** in one engine, with a dedicated **SAMPLER waveform editor** page under SOUND:
  - draggable **trim start/end handles** (yellow), **16 slice markers** (cyan), and a **scrub playhead handle** (white/purple, heavy mass-spring-damper physics);
  - **pinch-to-zoom** (up to 16×) plus a tappable **ZOOM** chip and body pan;
  - **pads always play slices** (pads 1–16 map slices 1–16 of the first zone); **keys play keyboard pitch** in tonal modes (and note 60+slice selects slices in chop modes);
  - SCRUB mode has a block-rate physics model (inertia/mass, velocity servo, friction, speed-dependent tape tone, cubic interpolation over a sliding PCM cache), driven by the waveform handle or K3 SCRUB.
- **Long-press, touch-drag, FOCUS, LED/link and state** updated for every new control; **state v5** (`loomvibe.sav`, 8084 bytes) adds per-part sampler slices/zoom/view/scrub and ARP strum/lane masks. **v4, v3 and v2 saves load and migrate**: old v4 single-note arp offset patterns become root-lane masks; v2/v3 5-track saves move old DRM to track D and default T5–T7.

The engine retains v1.4's **8 tracks** (7 melodic parts sharing 16 voices + the dedicated 8-lane DRM track), **14 engines**, **253 DAW parameters**, **8 PATCH macros × 3 destinations**, **LIVE FX**, FX/insert pages + FM-1 visualisations, 64-step sequencer, chord pads, scale keyboard and sidechain ducking — in a 480 × 320 touch-friendly VIBE face.

> Future hardware target: the VIBE hardware is a Raspberry Pi-class device (quad-core Cortex-A53, 1 GB RAM, 480 × 320 touch screen, 25 keys, 16 pads, encoders 1–4 / A / B / DATA, F1–F6, K1–K6, transport); LoomVibe runs on the **VIBE FM base** and supports extra encoders, faders, pads and buttons as shortcuts (SDK 19/20).

---

## What is in the box

| Area | What works |
|---|---|
| Sound | Loom's own `engines.c` / `voice.c` / `fx.c`: ANALOG, FM6, PHASE, LOFI, WAVETABLE, SAMPLE, SLICE, SCRUB, GRAIN, VOICE, WHEEL, PHYS, NOISE, DRUM. **7 melodic tracks** (16-voice shared budget) + dedicated **DRM** track (8 lanes). SAMPLE is the unified multi-mode sampler (trim/slice/scrub/chops); SLICE and SCRUB remain available engines for compatibility. |
| Patch / Live FX | **PATCH**: 8 assignable macros, 3 destinations each (track + target + bipolar amount), sources OFF/KNOB/LFO/ENV/VEL/KEY/RAND/MODW/AT/EXPR/S&H/SLEW, value 0–127. **LIVE FX**: RPT 1/8·1/16·1/32, REVERSE, LPF, HPF, TAPE STOP, FREEZE, OCT+/OCT−, FLANGER, PHASER, REV THROW, ECHO THROW, live track mutes, plus live macros FILTER/CRUSH/THROW/DEPTH — operated through the 4×4 pad-mirror modal. |
| Mix / FX | Per-track SEND (DUCK/CHO/DLY/REV), MIX FX-levels second page, INSERT (12 types incl. drives, CRUSH, PHASR, FLANG, CHOR, WOBBLE, OCTAVER, OVERDRIVE, PANNER) with A/B/C/MIX, SLICER, global tape echo, reverb (ROOM/SPRING/HALL/SPACE), chorus, sidechain ducker |
| Sound shaping | Amp envelope, FILTER envelope + depth, ENV SYNC, LFO / LFO destinations / LFO 2 (sync, trigger, polarity), VOICE (mode/glide/glide mode/priority) and OUTPUT (allocation/detune/spread, ANALOG filter LP/BP/HP), multi-lane ARP, scale keyboard, chord keys and chord progression controls |
| Sequencer | 64-step patterns per track, 4×16 melodic grid, 8-lane drum grid, step NOTE/VEL/CHANCE/RATCH/NUDGE, LEN/DIV/SWING/GATE, factory pattern list (13), live REC arming, transport |
| Mixer | **8-track** mixer LEVELS view (meters, mute, solo) + FX LEVELS view (4 sends per track), mixer DAW parameters `mix_1_level` … `mix_8_arm`, `mix_select` |
| Play surface | 25 keys, 16 pads, transport, OCT −/+ via SDK. Pads: chords/strum on melodic pages, slices on SAMPLER, drum lanes on DRM, steps on SEQ, mute/solo on MIX, 4×4 LIVE FX/mute mirror in the LIVE FX modal. |
| Touch | Left rail sections/tracks/arrows, title menu, top status strip, PATCH rows/source/track/dest chips, MIX rows/mute/solo/FX bars, ARP lane cells, SAMPLER waveform handles/pinch/zoom/pan, track modal bars/buttons, LIVE FX modal pad cells/close, nav popup, pattern rows. All hit tests share geometry with drawing. |
| Remote / FOCUS | `vf_mode(VF_ON_HOLD)`, `vf_clicks(1)`, FOCUS frames over rail sections/tracks/arrows, cards, soft keys, mix/pattern rows, PATCH, ARP cells, sampler zoom, modal controls; `vibe_led_ring` for encoders 1–4 every frame; Link page/encoder text (A/B show STRUM/PROB on ARP). |
| DAW | **253 parameters**: 8 tracks × 27 (5 mixer + 14 core sound/FX + 8 engine `e0`–`e7`), 25 global/FX/sidechain, 8 PATCH macro values, 4 LIVE FX macros; 9 Editor cards, 8 track tab colours; `VIBE_EV_PARAM` and `vibe_param_set` stay in sync. |
| Storage | `loomvibe.sav` v5 via `vibe_store_*`: F5 SAVE, SHIFT+F5 or long-F5 LOAD, `VIBE_EV_SAVE`, auto-loaded on boot; v2/v3/v4 migration |
| MIDI | `vibe_notes(VIBE_NOTES)` for keys/MIDI/DAW notes; MIDI channel routing (`G_ROUTE`), chords, arp, pedal, CC map, bend, aftertouch, MIDI out through Loom's note paths |

A fresh boot loads Loom's starting sounds with matching factory patterns (ACID, PAD, MELODY, KEYS, BELL, PAD, KEYS, BEAT across T1–T7 + DRM; defaults include ANALOG, FM6, PHASE, LOFI, WAVETABLE, SAMPLE and WHEEL) so pressing **PLAY** makes a groove immediately; keys and pads play at once too.

---

## Play in Chrome

- **Launcher page (GitHub Pages):** <https://co-oscillator.github.io/LoomVibe/> — download `loomvibe.wasm` there, then use the link to the official **VIBE FM Playground**.
- **Official Playground:** <https://play.thefirmwarehub.com/> — open it, drop `loomvibe.wasm` (or `loomvibe.zip`) onto the device, click/tap once so Chrome enables sound.
- The VIBE FM emulator/Playground itself is the official host and its licence does not allow redistribution or hosting, so the GitHub Page hosts only the LoomVibe launcher and firmware download; the firmware runs in the official Playground (or locally).

### Local SDK emulator (why refresh can look stale)

`python3 tools/emulator.py` copies `build/*.wasm` into `emulator/firmware/` and writes `emulator/firmware/index.json` **when it starts**. After rebuilding, stop the emulator (`Ctrl+C`) and start it again, then refresh Chrome; refreshing the browser alone keeps the old firmware list. If the browser still shows an old copy, hard-reload (`Ctrl+Shift+R`) or drop the new `build/loomvibe.wasm` directly onto the device ("Load your own .wasm …" also works).

## Build, test, emulator

The folder is self-contained: `engine/` is a copy of the GPL-3.0 Loom engine sources plus Loom's generated tables/samples.

```sh
# in a clone of https://github.com/Vibe-FM-SDK/vibe-fm-sdk (needs Zig 0.13.0 on PATH or ZIG=...)
sh tools/build.sh "/absolute/path/to/Loom FM-1/loomvibe"
node tools/vibe-check.mjs build/loomvibe.wasm --manifest "/absolute/path/to/Loom FM-1/loomvibe/firmware.json"
python3 tools/emulator.py            # http://127.0.0.1:8766 → choose LOOMVIBE in the top bar
```

`tools/build.sh` compiles the folder into `build/loomvibe.wasm` and `build/loomvibe.zip`. Headless test example:

```sh
node tools/wasmtest.mjs build/loomvibe.wasm script.json out/
```

Verified during v1.5:

- `vibe-check`: **PASSED** (format, imports, shared memory, two flows, HOME, touch tabs, knob rings, button events, 60 s fuzz with no crash/NaN, real-time rules, storage restart, MIDI out, 9 Editor cards / 8 tab colours, icon).
- Audio tested at 44.1/48/96 kHz; all 8 boot tracks play together (peak ≈ 0.62, rms ≈ 0.20, ~0.6 % Node CPU).
- All 9 SAMPLE modes render (ONE/SUS/LOOP/REV/PING/CHOPS/1CHOP/LCHOP/SCRUB), pads trigger slices, the waveform trim/slice/scrub drags and pinch zoom work, and SCRUB responds to both the handle and K3 knob.
- Multi-lane arp stacking + A STRUM changes rendered timing/audio; A/B map to strum/probability on ARP pages.
- Track modal volume/pan drag, engine arrows, mute/solo; Live FX modal pad mirror toggles/effects and mutes; Mix LEVELS/FX pages; PATCH direct rail access.
- State v5 save/load persists tracks, macros, sampler slices/zoom/view/scrub and arp lanes/strum; v4 and synthetic v3 states migrate and load.

---

## Controls

### Shell and navigation
- **Left rail** (always visible, x 0–60): 2×4 **section buttons** (`SND ENV LFO ARP FX SEQ PCH LIV`) above **eight track buttons** (`1–7,D`) with engine-coloured numbers, short engine names and a **drop-down arrow**. Tap a section; tap track number to select; tap arrow for the TRACK modal.
- **Title / status strip** (y 0–18): current page chip with `▾` opens the navigation popup (tap a section, then a sub-page; tap outside to close). The `Pxx` pattern chip opens the factory pattern list. BPM and play indicator are at the right.
- **Top cards** (y 20–62): the four current encoder values, close to the hardware knobs. Host knob columns still drag the cards; FOCUS registers them at the same place.
- **K1–K6** still change sections directly: SOUND · ENV · LFO · ARP · FX · SEQ. Pressing the open section's key again cycles its sub-pages. **Hold** for long-press secondary actions (K1 TRACK modal, K2 ENV SYNC toggle, K3 LFO sync toggle, K4 ARP CHORD page, K5 LIVE FX modal, K6 PATTERNS).
- **RAIL long-press** (touch) on sections uses the same long actions as K1–K6; long-press arrow/track? touch arrows open TRACK immediately.
- **Nav popup** (title tap) has `SOUND ENV LFO ARP FX SEQ PATCH PERF` plus the current section's sub-pages. PATCH and PERF are directly reachable from the rail; PERF opens the Live FX modal.

### Soft keys (F1–F6 / bottom strip)
Short labels: **MIX · PAT · PREV · NEXT · SAVE · GLOB** (SHIFT: `MIX PAT ENG- ENG+ LOAD GLOB`).

| Soft key | Action |
|---|---|
| **F1 MIX** | Open MIXER; press again to toggle **LEVELS ↔ FX LEVELS** (label becomes `M-FX` on the FX page). Hold F1 opens MIX FX directly. RETURN leaves MIX. |
| **F2 PAT** | Open/close the factory pattern list (A/DATA scroll, ENTER/tap-again loads; long F2 also opens) |
| **F3 PREV / F4 NEXT** | Previous/next sound preset of the selected track; **SHIFT** = previous/next engine; **HOLD** cycles engine |
| **F5 SAVE / SHIFT+F5 LOAD** | Save/load full state (`loomvibe.sav`); hold F5 loads state |
| **F6 GLOBAL** | Open GLOBAL; press again to cycle TEMPO · SYS; hold F6 opens SYS |

### Encoders, DATA, keys and pads
- **Encoders 1–4** turn the four top cards. Push (VIBE Box/extras) resets the matching card; X5 = solo, X6 = mute on MIX.
- **A** = track (SEQ: step; PAT: list; **ARP: STRUM 0–100 %**).
- **B** = sound preset (SEQ: transpose/note or DRUM lane; **ARP: PROB 0–127**).
- **DATA** = pattern candidate; **ENTER / DATA push** = confirm/load, toggle SEQ cursor step. **SHIFT** fine; SHIFT+F3/F4 engine.
- **Pads**: chord pads 1–8 / strummed 9–16 for melodic tracks; **SAMPLER track pads always trigger slices 1–16**; DRUM lane keys; SEQ step toggles; MIX mute/solo; **LIVE FX modal 4×4 pad mirror** (FX bank / MUTE bank, pads 15/16 switch/reset).
- **25 keys**: play selected track with scale/chord/arp/recording. On SAMPLE tonal modes keys pitch the sample; in chop modes note 60+slice selects slices. On DRM, keys map to drum lanes.
- **REC** arms selected track; **SHIFT+REC** clears its 64 steps; **STOP/PLAY** transport; **OCT −/+** host-managed.
- **HOME** toggles the controls overview (`vg_controls`); **RETURN** closes modal/nav/PAT or returns to PERFORM.
- **FOCUS**: hold ENTER or DATA pushed for 0.6 s; DATA walks registered controls; ENTER presses/edits; RETURN/again leaves.

### Modals
- **TRACK modal** (rail arrow / long K1): header `TRACK n` + engine name in engine colour; **VOL** bar/value (tap or drag; VE_1 also edits), **PAN** bar/value (bipolar; VE_2), **ENGINE `< name >`** arrows (tap; F3/F4 or VE_3/VE_4 cycle), **MUTE**, **SOLO**, **CLOSE**; preset name shown. RETURN/F3/F4/F5/Load work as indicated; tap outside closes.
- **LIVE FX pad modal**: 4×4 cells mirrored by hardware pads 1–16. FX bank: 1–14 toggle latches (same 14 as the engine; dim when unavailable), 15 switches to mute bank, 16 clears all latches. Mute bank: 1–8 mute tracks, 15 returns to FX, 16 clears. Close `X`, RETURN or outside tap. The old full-page list is replaced by this modal.
- **PATCH**: 8 macros pages; each row P1–P3 has track (`T1–T7`/`DRM`), destination + bipolar amount; source chip; K1 VAL/K2 TRACK/K3 DEST/K4 AMT; tap row/source/fields or FOCUS. Saved in state; macro values are DAW parameters `macro_1`…`macro_8`.

### Pages
- **PERFORM (start)**: track number (engine colour), engine, preset, keys range, pads hint, 64-step overview with playhead, current pattern.
- **SOUND**: EDIT1 / EDIT2 engine E0–E7, VOICE, OUTPUT; for SAMPLE an extra **SAMPLER** page (sub 4): waveform, trim/slice/scrub handles, pinch zoom/zoom chip, K1 MODE, K2 SLICES, K3 SCRUB, K4 SPEED. Hold K1 or title nav cycles to it.
- **ENV**: AMP ENV, FLT ENV, ENV MOD, SYNC; hold K2 toggles ENV SYNC.
- **LFO**: LFO waveform, DEST meters, LFO 2; hold K3 toggles LFO 2 sync 1/4.
- **ARP**: **LANES** (7×16 grid, K1 MODE/K2 RATE/K3 OCT/K4 GATE, A STRUM, B PROB, tap cells; first cell enables UP if mode OFF); **ARP 2** (swing/prob/hold/weirdness meters); **SCALE** (root/scale/quantize/transpose); **CHORD** (secondary page: CHRD/voicing/mood/complexity + generated progression preview; hold K4 opens).
- **FX**: FX sends (DUCK/CHO/DLY/REV), SLICER, INSERT, INS 2, TAPE (bouncing delay visual), REVERB (cave visual), CHORUS (singing faces + wave), SIDE (ducking envelope).
- **SEQ**: GRID 4×16 melodic / 8×16 drum lane grid; TRACK LEN/DIV/SWING/GATE; pads toggle steps; FOCUS/step toggle click.
- **MIX**: LEVELS (bars/meters/M/S) and **FX LEVELS** (4 send bars per track; K1–K4 edit selected track; tap bars). RETURN leaves MIX.
- **GLOBAL**: TEMPO (BPM/SWING/MASTER/TUNE) and SYS (click/count-in/route/clock; hold F6 opens SYS).
- **PATTERNS**: 13 factory patterns.

### Keys, pads, extras
- Extra encoders `VE_X1`…`X4` shortcut cards 1–4; faders 0–7 set track levels; X5/X6 solo/mute on MIX.
- MIDI notes/CC follow routing; MIDI out generated through Loom's paths; pedal switch sends CC64 on selected channel.
- **Manual sampler/arp/shell discoverability**: PATCH rail button, hold hints on K/F keys, start/help text.

---

## Architecture notes

- **Engine transport (`lv_core.h`)**: Loom's engine runs at native 44.1 kHz / 32-sample control blocks (`CTL`), resampled to the host rate in `vibe_on_audio`. Two flows (`VIBE_PARALLEL_AUDIO`): control→audio ring (`lv_q`) carries notes/MIDI/transport/panics; direct notes are owned in `lv_holds`; parameters are scalar writes.
- **Multi-lane ARP (`engine/seq.c` + `core.h`)**: `track_t.arp_pat[16]` is a 16-step column of 7 lane bits (`bit0 = +3 … bit3 = Rt … bit6 = -3`). `arp_fire` gets the mode/list from `arp_list`/`arp_pick`, reads each active lane's offset around the sequence position, dedupes up to 7 stacked notes into `arp_note` + `arp_ch[6]`, and schedules them through a strum queue (`arp_strum_q[NTRK]`, gap from `track_t.arp_strum` 0–100 % of the step, capped inside the gate). Empty columns release/hold the walk. Legacy v4/v2 `arp_pat` bytes with bit 7 are migrated to root-lane masks. `P_APROB` still gates each step.
- **Unified sampler (`engine/eng_sample.c`)**: one SAMPLE engine now implements 9 modes. Shared per-part `smp_ui_t` holds 17 Q16 slice boundaries, slice count 1–16, Q4 zoom, view start and scrub percent; persisted in v5 state and read by both audio/control. Trim handles edit P_E5/P_E6; slice handles edit `smp_ui.cut`; scrub handle/K3 updates `smp_ui.scrub` + hold. Tonal modes use key/zone pitch playback; chop modes map note 60+slice to slice bounds. ADPCM state is seeked from the 128-point grid at arbitrary starts; the SCRUB mode adds mass-spring-damper physics, sliding PCM cache, cubic interpolation and speed-dependent low-pass. `sample_block` updates physics and auto-voice; `sample_render` renders all modes.
- **Layout (`lv_ui.h`)**: 480×320 RGB565. Left rail 0–60; status strip 0–18; cards 20–62; visual cell `VX0=64,VY0=66,VW0=410,VH0=218` (ends y284); soft keys 288–320 (keys 291–317). All touch hit tests share geometry helpers with draw code. Modals dim the background and own their touch/FOCUS controls.
- **State (`loomvibe.sav`)**: v5 struct (8084 bytes) = globals, solo/arm, click settings, 8 tracks' params/engine/preset/arp_pat/steps + `rsv[0]=arp_strum`, 8 macros, 7 `smp_ui_t`. v4 (7788 B), v3/v2 (4844 B) accepted; loader validates/repairs sampler UI and migrates legacy arp patterns.
- **DAW parameters (`lv_daw.h`)**: 253 params under the 256 limit (8×27 + 25 global/FX/sidechain + 8 macros + 4 perf macros), stable ids, mixer convention, 9 Editor cards, 8 tab colours. New performance-only data (strum/slices/zoom/scrub) is device/state UI, not extra DAW params.
- **Touch/FOCUS**: custom touch handling covers `VIBE_TOUCH_DOWN/MOVE/UP` with two-contact pinch detection, handle dragging, track bars and modal controls; FOCUS registers all new controls. Host `vf_clicks(1)` still takes clicks on registered cards/buttons/keys first.

---

## Known limitations / next steps

- Loom's original 240×240 UI/menus, automation recording/locks UI, SONG chain, user preset bank and FM6 full patch editor are not replicated; automation remains engine-only and restricted to T1–T4 by the 2-bit track field in the persisted motion format. PATCH live FX macros cover the performance layer.
- External user sample slots (`USR1–USR3` upload via VIBE media) are not loaded yet; built-in SAMPLE sets (PIANO/FLUTE/SAX), slices and SCRUB work. `engine/hal/fm1_xip.h` is the safe empty XIP window. The unified sampler waveform shows the selected built-in set's first zone.
- DAW transport sync covers tempo + start/stop (Link leader asks available) but not bar/beat chasing or loop ranges; MIDI clock input works when `CLOCK` is set to USB/TRS as in Loom.
- No custom Editor HTML; standard Editor is built from cards/groups. Engine params in DAW use boot descriptors; current engine clamps at runtime. `DAW` map remains curated to 253 of 256.
- `engine/` is pinned to this Loom revision; regenerate generated tables with Loom's tools if updating engine, then rerun `vibe-check`.

---

## Bundled sounds and attribution

**No soundfont (`.sf2`/`.sf3`/`.sfz`) files are included in LoomVibe.** The sound data compiled into `loomvibe.wasm` consists of:

| Sound material | Source | Licence | Use in the firmware |
|---|---|---|---|
| Instrument samples: **PIANO** (5 zones), **FLUTE** (3 zones), **SAX** (3 zones) | Versilian Studios / Sam Gossner: VCSL (Kawai grand piano sustains, tenor saxophone non-vibrato) and VSCO-2-CE (flute susvib); exact files in `assets/samples-cc0/ATTRIBUTION.txt` | **CC0 1.0 Universal** (public-domain dedication) | Original WAVs in `assets/samples-cc0/`; trimmed, resampled to 22.05 kHz and IMA-ADPCM encoded by `tools/gen_samples.py` into `engine/felucca_samples.h` (`SMP_DATA`). Used by SAMPLE/SAMPLER, SLICE, WAVETABLE and GRAIN |
| SLICE **BREAK** one-bar loop (120 BPM, 16 steps) | Felucca's own synthesized drums, generated by `tools/gen_waves.py` ("Hügelton Sample Pack"); no third-party loop recording | **GPL-3.0-only**, © 2026 Leo Kuroshita / Hügelton Instruments | Rendered by `tools/gen_samples.py` into `engine/felucca_samples.h` (`SLC_BREAK_INIT`) |
| FM6 factory patches, factory patterns, all other engine sounds/presets | Original Felucca/Loom code and data; FM6 patches are Felucca's own, not a DX7 ROM or soundfont | **GPL-3.0-only** | Synthesized at runtime by the engines; parameter/note data only |

Attribution carried over from Loom FM-1/Felucca: repository root keeps `LICENSING.md`, `LICENSES/`, `assets/samples-cc0/ATTRIBUTION.txt`, `assets/samples-cc0/CREDITS.txt` (Versilian Studios thanks: Sam Gossner; VCSL/VSCO-2-CE both CC0-1.0). User sample slots USR1–USR3 are empty in LoomVibe. The `.sf2` files used by the separate Android "Loom Groovebox" project are not part of this firmware/repository.

## Files

| Path | Role |
|---|---|
| `main.c` | SDK entry points (`vibe_on_init`, `vibe_on_event`, `vibe_on_audio`, `vibe_on_draw`), unity build, audio resampler loop |
| `lv_core.h` | engine boot, sound/preset/pattern loading, control→audio ring, direct note ownership, state v5 save/load/migration, internal render |
| `lv_daw.h` | 253 DAW parameters + SDK 11 mixer convention + Editor cards/groups |
| `lv_ui.h` | shell/rail/top cards, pages, modals, renderers, touch/pinch, encoders/buttons, LONG-PRESS, FOCUS, LED/link |
| `engine/` | GPL-3.0 Loom sound engine sources + generated tables/samples; unified sampler in `eng_sample.c`, multi-lane arp in `seq.c` |
| `hal/fm1_xip.h` | safe empty XIP page for the VIBE build |
| `firmware.json`, `icon.png` | VIBE FM firmware card (v1.5) and 960 × 540 face |

Licence: **GPL-3.0-only** (inherited from Loom/Felucca; see `LICENSE` and `LICENSING.md`; the VIBE FM SDK itself is Apache-2.0). "VIBE FM" is a trademark of its owner; this firmware is *built with the VIBE FM SDK* and is not affiliated with or endorsed by it.

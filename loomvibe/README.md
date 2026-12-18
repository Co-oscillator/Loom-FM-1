# LoomVibe – Loom on the VIBE FM SDK

**LoomVibe** (this repository, a fork of Co-oscillator/Loom FM-1) adapts the Loom groovebox to the [VIBE FM SDK](https://github.com/Vibe-FM-SDK/vibe-fm-sdk) (SDK 31, protocol 7). One `.wasm` runs in the VIBE emulator / Playground, in VIBE FM VST, and natively on the VIBE hardware family.

**Version 1.10** adds a **master output filter** parameter (254th DAW parameter, new **MASTER** Editor card) and makes it available to the PATCH macros and the X/Y pad:

- **Master lowpass/highpass combo filter** — **GLOBAL > MASTER** (press F6 GLOBAL until the third sub-page) has **K1 M.FILTER**: a bipolar sweep from **−100 (lowpass)** through **0 (bypass)** to **+100 (highpass)** on the entire final stereo output (after every track, send FX, master level/limiter/soft clip and click, before the oscilloscope/output clamp). It uses the engine's ZDF state-variable filter table with smoothed cutoff and wet/dry ramps; bypass is bit-identical. K2 MASTER, K3 TUNE and K4 SWING are repeated on the same page, and the display shows the active mode/value plus the LP/HP response curve. The knob is a normal DAW parameter (`g_master_filter`, −100…+100) and can be learned by the **X/Y pad** (`LEARN X/Y` then turn K1 on GLOBAL > MASTER).
- **PATCH macro destination** — the combined destination list now ends with **MASTER FILTER** (`MST` badge; 114 entries: OFF + 8 × 14 track destinations + M.FILTER). Assign it to either destination of macros 1–4: because the macro source is centred at 64, turning the macro **down sweeps lowpass, up sweeps highpass, centre = bypass** (bipolar, amount ±100 %). Base filter value and macro offset sum and clamp to −100…+100; the GLOBAL > MASTER page shows `MACRO / X-Y OFFSET ACTIVE` when modulation is shifting it.
- **State/DAW compatibility** — the base filter is stored in the v7 state's reserved byte (`rsv[3]`, signed −100…+100), so state v7 remains **8136 bytes** and older v7 saves load with filter 0 (bypass); the new `g_master_filter` parameter brings the permanent DAW map to **254 of 256** parameters with **10 Editor cards**. The master filter is also a first-class `LVXY_MFILTER` binding saved in state v7.

**Version 1.9.1** peak-normalizes microphone recordings as soon as the take stops, **before** the slot is written and the waveform preview refreshes. The decoded IMA-ADPCM peak is measured, then the buffer is re-encoded in place to a target peak of 30000 (~−0.8 dBFS), so quiet and loud takes preview at full height and audition at a consistent level; takes peaking below 32 (−60 dBFS) are treated as silence and left untouched. The save toast reports `NORM` when normalization was applied, and state/storage formats are unchanged.

**Version 1.9** redesigns the PATCH menu and improves microphone capture + SAMPLER audition:

- **PATCH menu (4 knob-wired macros × 2 destinations)**: the overview page shows macros **1–4** as the four encoder cards; turning **K1–K4** directly sets each macro's live value (no more confusing selected-macro `VAL` knob or `SRC` chip). Each macro card lists its two destinations (`P1`/`P2`) with track badge, destination name in that track's engine theme colour and bipolar amount. Tap a destination row (or a macro card) to open the edit view: **K1 = DEST 1**, **K2 = AMT 1**, **K3 = DEST 2**, **K4 = AMT 2**. Destinations are chosen from one combined picker list across all 8 tracks (OFF + 8 × 14 destinations, grouped by track and coloured to each track's engine theme; SHIFT on the knob jumps a whole track, or tap a visible row). Tap `P1`/`P2` rows to focus the picker list, **BACK** returns to the overview. The engine and stored macros remain compatible (state size v7 8136 B, DAW parameters `macro_1`…`macro_8` retained; macros 5–8 are legacy/disabled and third destinations are cleared on load).
- **Microphone capture**: the firmware now requests IN 1/IN 2 audio input at startup (so the Chrome Playground highlights its **Audio input** button immediately before the first REC) and again on REC; capture accepts both IN 1 and IN 2 (mono sum when both are present) and shows a live 8-segment input-level meter in the recording overlay with a clearer `WAITING FOR INPUT - TAP AUDIO INPUT TOP BAR` prompt.
- **SAMPLER audition**: a green **PLAY** button sits beside the red **REC** button to audition the current slot immediately (tap again or wait for the sample length/10 s cap to stop).

**Version 1.8** expands sample storage with SD/host-backed banks and adds a live oscilloscope on the SOUND page:

- **8 banks × 8 user slots = 64 samples**: the sample library is stored in host storage — the microSD card on VIBE FM hardware, IndexedDB in the browser, inside the DAW project in VST — as separate files in bank folders (`smp/a/1.fsmp` … `smp/h/8.fsmp`). The active bank (A–H) loads its 8 slots into RAM; the **BANK** chip on the SAMPLER page switches banks, **SLOT** picks slot 1–8. The active bank persists in the state file, and v1.7 `usr1.smp`…`usr3.smp` files migrate into bank A slots 1–3.
- **Higher rate and longer samples**: microphone capture is now **44.1 kHz mono IMA-ADPCM** (up from 22.05 kHz, same 4-bit ADPCM format) with a **45 s** cap (992 KB data per slot, up from 7.2 s / 80 KB). All 8 active slots are available as **USR1–USR8** in SAMPLE, GRAIN, SLICE, SCRUB and WAVETABLE (SLICE keeps PIANO at source 4; USR4–8 append at 5–9). Decoder checkpoints are precomputed in the control flow so long user samples do not decode the whole file in the audio callback.
- **Live SOUND oscilloscope**: the first SOUND page (EDIT1/EDIT2) replaces the 8-bar engine-parameter graph with a live master oscilloscope drawn in the selected engine's theme colour. Past waveform frames stack vertically, shrink and fade into the dark upper space like a mountain range; the newest trace is at the bottom. The sampler helper text “SAMPLER WAVEFORM: K1 next page” is removed (the SAMPLER page is reached by cycling SOUND sub-pages or the title nav).
- **Storage note**: `vibe_store_*` is the firmware's persistent own-file space (microSD on hardware, IndexedDB in browser, DAW project in VST); the SDK's `vibe_media_*` API is the separate host-curated read-only media-source mechanism for arbitrary user files/folders (card `/root/vibe-media`, USB sticks, browser/plugin media folders) and is not yet used for external WAV import. Storage and media calls are never made from the audio flow.

**Version 1.7.1** fixes the X/Y pad controls: the **LEARN X / LEARN Y** buttons now sit above the host soft-key strip (y < 282), so taps on them no longer open the hidden F1–F6 actions underneath (MIX/PAT/PREV/NEXT/SAVE/GLOB); the bottom soft keys are ignored while the pad modal is open. `firmware.json` now uses `"touch": "drag"` so X/Y pad and SAMPLER waveform drags reach the firmware instead of the host knob columns, while the four top value cards keep their own drag handling and FOCUS.

**Version 1.7** adds microphone sampling on the SAMPLER page and a full-screen X/Y performance pad with knob-turn learn:

- **Microphone sampling into the active bank** — on a SAMPLE track's **SOUND > SAMPLER** page, choose **BANK A–H** and **SLOT 1–8**, tap **REC** to request audio input (`VIBE_REQ_AUDIO_INPUT`, IN 1 microphone mode), then tap **STOP** (or let the 45 s cap finish). Input is decimated to 44.1 kHz mono IMA-ADPCM (the built-in zone format), written as a valid FSMP user slot in `smp/<bank>/<slot>.fsmp` via `vibe_store_*` and selected automatically on the recording track. In the Chrome Playground, after REC asks, click the top-bar **Audio input** button and allow the microphone; on VIBE FM hardware plug the mic into **IN 1**; in the VST use the host's audio input/sidechain routing. Headphones are recommended to avoid feedback.
- **X/Y performance pad** — a new **X/Y** button on the top edge opens a full-screen touchpad modal (close `X` top-right). X and Y positions each modulate a learned parameter across its full range; labels show the parameter and live value. **LEARN X / LEARN Y** closes the pad and activates learn mode (animated rainbow border + hint); navigate to any page and turn a knob — the **parameter that knob held** (not the knob slot) binds to that axis, covering track/core/engine parameters, global/FX parameters, sampler slices/scrub, PATCH macro value, LIVE FX macro and ARP strum/prob. RETURN or the X/Y button cancels. Bindings persist in state v7.
- **State v7** (`loomvibe.sav`, 8136 bytes) adds the two X/Y bindings; v6 (8124 B), v5 (8084 B), v4 (7788 B), v3/v2 (4844 B) saves load and migrate automatically.

**Version 1.6.1** clarifies the PATTERNS page (labelled **STEP PATTERNS**, descriptions per row, target track/engine, single-tap immediate load while keeping the list open). **Version 1.6** makes all 8 tracks freely assignable and adds bypass, a Loom Android black/neon palette, and a Grain Cloud performance FX with modulation:

- **Every track is freely assignable** — all 8 tracks can load any of the 14 engines, including DRUM (no fixed drum track). Track numbers stay 1–8, coloured by the loaded engine; track 8 simply boots with DRUM as before. Engine memory (FM6/PHYS/DRUM/SAMPLE/etc.), sidechain triggers, macro/mod destinations and the shared 16-voice budget now cover all 8 tracks.
- **Track BYPASS** — the TRACK modal has a BYPASS button. A bypassed track is greyed out in the rail, mixer and start page; it is completely off: its voices/inserts/sends/FX tails/sequencer/arp are skipped and new notes to it are ignored (frees the shared voices and CPU for the other tracks/FX). Saved with the state.
- **Black & neon theme** — backgrounds moved to near-black (`#030306` / `#0B0A13`) and saturated Loom Android-style neon accents (cyan `#00E5FF`, fuchsia `#FF00FF`/`#FF2BD6`, lime `#39FF14`, gold `#FFD700`, red `#FF3B30`, electric blue `#2979FF`, violet `#B388FF`), engine colours follow the Loom Android engine palette.
- **Pattern list clarity (1.6.1)** — rows now show a short description (BASS ACID LINE, DRUM BEAT, etc.), the selected target track/engine, a clear “SEQUENCE ONLY — SOUND / VOICE UNCHANGED” note, and single-tap immediate loading without leaving the list.
- **GRAIN CLOUD performance FX** — a pool of up to 24 short triangle-windowed grains reads scattered positions of the recent master signal, with random micro-pitch and stereo pan, live recording into a 4096-frame history, and K4 DEPTH as wet share + base density (the K4 card relabels **GRAIN** while active).
- **Performance FX modulation** — a slow free-running motion LFO plus **pad velocity** and **MIDI aftertouch** modulate the performance FX: filter cutoff (LPF/HPF/K1), grain number/scatter in Grain Cloud, and the FLANGER/PHASER sweep rate. (The SDK's VIBE pads deliver velocity on press 0–1; they have no per-pad pressure/aftertouch stream. Channel/poly aftertouch from MIDI is received through `VIBE_EV_MIDI`.)
- **LIVE FX modal pad map** updated for 15 effects: FX bank pads 1–15 = RPT 1/8…ECHO THR, GRAIN; pad 16 = MUTE bank; header **OFF** button clears all latches. Mute bank pads 1–8 = track mutes, pad 16 = back to FX.
- **State v6** (v1.6, 8124 bytes) added 8-track sampler UI (one `smp_ui_t` per track) and per-track bypass (`rsv[1]`); v1.7 supersedes it with state v7 (the 8136-byte layout with X/Y bindings).

The v1.5 shell, unified sampler and multi-lane arp remain:

- **LoomPi-style shell** — left border rail with 8 section buttons and 8 track buttons, top encoder cards, short soft-key strip, 410 × 218 visual cell.

- **LoomPi-style shell** — a **left border rail** holds the eight section buttons and all eight track buttons; the **four encoder value cards moved to the top** next to the hardware knobs; the top status strip is one compact line; the bottom soft-key strip has short labels. The creative/visual cell is enlarged to **410 × 218** (`x64..474`, `y66..284`).
- **Track dropdown modal** — every rail track (`1`–`8`) has a drop-down arrow (`▾`). Tap the track number to select it; tap the arrow (or hold K1) to open **TRACK** settings with **VOL**, **PAN**, **ENGINE** (`< >`, any of the 14 engines on any track), **BYPASS**, **MUTE**, **SOLO** and CLOSE. Track numbers are coloured by the **loaded engine**.
- **X/Y pad modal** — top-edge **X/Y** button opens a full-display touchpad, close `X` top-right. Learn X / Learn Y buttons below the pad; rainbow animated border while learning. Bindings saved in state v7.
- **LONG-PRESS on the menu keys** (`K1–K6`, rail sections, F keys): hold ~0.6 s for a secondary action — K1 TRACK settings, K2 ENV SYNC, K3 LFO 1/4 sync, K4 ARP CHORD page, K5 LIVE FX pad modal, K6 PATTERNS, F1 MIX FX levels, F3/F4 engine, F5 load state, F6 GLOBAL > SYS.
- **MIX has two pages** — F1 opens LEVELS; press F1 again for **FX LEVELS** (eight tracks × DUCK/CHO/DLY/REV bars, editable with K1–K4 or by tapping a bar; selected track row).
- **PATCH is directly discoverable** — a magenta `PCH` button on the left rail (and FOCUS) opens the 4-macro PATCH bay (K1–K4 = macro 1–4 values; 2 destinations each); the start page also points to it.
- **LIVE FX is a pad modal** — `LIV` on the rail, the PERF section in the title menu, or holding K5 opens a **4 × 4 pad-grid modal mirroring the 16 hardware pads** (FX bank: pads 1–15 latch the 15 live effects including **GRAIN**, pad 16 switches to the mute bank; header **OFF** clears latches; mute bank: pads 1–8 mute tracks 1–8, pad 16 returns to FX). While the modal is open the physical pads act as the FX/mute controls (their velocity feeds the FX modulation); K1–K4 remain the live FILTER/CRUSH/THROW/DEPTH-GRAIN macros. FX latching itself is performed by the engine (`perform.c`).
- **Multi-lane ARP** — the ARP key opens a **7-lane × 16-step sequencer** (rows `+3, +2, +1, Rt, -1, -2, -3`), with empty steps, stacked notes from the selected ARP chord/mode, a column playhead when playing, and tap-to-toggle cells (also in FOCUS). **A encoder = STRUM** (0–100 % spread of stacked notes), **B encoder = PROB** (probability). The **chord progression generator** moved to ARP's secondary **CHORD** page (also hold K4): CHRD/PROG, voicing, mood, complexity, and a generated 8-chord preview strip. ARP 2 remains swing/hold/weirdness/hold; SCALE remains root/scale/quantize/transpose.
- **Unified SAMPLER engine (`SAMPLE`)** — the SAMPLE engine now covers LoomPi-style modes **ONE, SUS, LOOP, REV, PING, CHOPS, 1CHOP, LCHOP, SCRUB** in one engine, with a dedicated **SAMPLER waveform editor** page under SOUND:
  - draggable **trim start/end handles** (yellow), **16 slice markers** (cyan), and a **scrub playhead handle** (white/purple, heavy mass-spring-damper physics);
  - **pinch-to-zoom** (up to 16×) plus a tappable **ZOOM** chip and body pan;
  - **pads always play slices** (pads 1–16 map slices 1–16 of the first zone); **keys play keyboard pitch** in tonal modes (and note 60+slice selects slices in chop modes);
  - SCRUB mode has a block-rate physics model (inertia/mass, velocity servo, friction, speed-dependent tape tone, cubic interpolation over a sliding PCM cache), driven by the waveform handle or K3 SCRUB.
- **Long-press, touch-drag, FOCUS, LED/link and state** updated for every new control; **state v5** (`loomvibe.sav`, 8084 bytes) adds per-part sampler slices/zoom/view/scrub and ARP strum/lane masks. **v4, v3 and v2 saves load and migrate**: old v4 single-note arp offset patterns become root-lane masks; v2/v3 5-track saves move old DRM to track D and default T5–T7.

The engine keeps **8 freely assignable tracks** (all sharing the 16-voice budget; DRUM is an engine, not a fixed track), **14 engines**, **254 DAW parameters**, **4 PATCH macros × 2 destinations** (legacy slots 5–8 retained in state/DAW), **15 LIVE FX** (including GRAIN CLOUD), FX/insert pages + FM-1 visualisations, 64-step sequencer, chord pads, scale keyboard and sidechain ducking — in a 480 × 320 touch-friendly VIBE face.

> Future hardware target: the VIBE hardware is a Raspberry Pi-class device (quad-core Cortex-A53, 1 GB RAM, 480 × 320 touch screen, 25 keys, 16 pads, encoders 1–4 / A / B / DATA, F1–F6, K1–K6, transport); LoomVibe runs on the **VIBE FM base** and supports extra encoders, faders, pads and buttons as shortcuts (SDK 19/20).

---

## What is in the box

| Area | What works |
|---|---|
| Sound | Loom's own `engines.c` / `voice.c` / `fx.c`: ANALOG, FM6, PHASE, LOFI, WAVETABLE, SAMPLE, SLICE, SCRUB, GRAIN, VOICE, WHEEL, PHYS, NOISE, DRUM. **8 freely assignable tracks** sharing the 16-voice budget; any track can use any engine including DRUM (8-lane kit). Track BYPASS fully disables a track. SAMPLE is the unified multi-mode sampler (trim/slice/scrub/chops); SLICE and SCRUB remain available engines for compatibility. **8 banks × 8 slots (64 user samples)** are stored in host storage as `smp/<bank>/<slot>.fsmp`, with 8 slots resident per bank; recorded from IN 1 microphone on the SAMPLER page (44.1 kHz mono IMA-ADPCM, up to 45 s) and usable from SAMPLE, GRAIN, SLICE, SCRUB and WAVETABLE. A live master oscilloscope in the active engine colour replaces the old SOUND page bar graph. |
| Patch / Live FX | **PATCH**: 4 knob-driven macros (K1–K4 = macro 1–4 values 0–127), 2 destinations each from one combined track-coloured destination list across all 8 tracks (OFF, PITCH, CUT, AMP, PAN, DLY, REV, E0–E7/LN0–LN7, **MASTER FILTER**) with bipolar amount; tap a destination to edit with K1 DEST 1 / K2 AMT 1 / K3 DEST 2 / K4 AMT 2. **LIVE FX**: RPT 1/8·1/16·1/32, REVERSE, LPF, HPF, TAPE STOP, FREEZE, OCT+/OCT−, FLANGER, PHASER, REV THROW, ECHO THROW, **GRAIN CLOUD**, live track mutes, plus live macros FILTER/CRUSH/THROW/DEPTH-GRAIN and motion LFO + velocity/aftertouch modulation — operated through the 4×4 pad-mirror modal. |
| Mix / FX | Per-track SEND (DUCK/CHO/DLY/REV), MIX FX-levels second page, INSERT (12 types incl. drives, CRUSH, PHASR, FLANG, CHOR, WOBBLE, OCTAVER, OVERDRIVE, PANNER) with A/B/C/MIX, SLICER, global tape echo, reverb (ROOM/SPRING/HALL/SPACE), chorus, sidechain ducker |
| Sound shaping | Amp envelope, FILTER envelope + depth, ENV SYNC, LFO / LFO destinations / LFO 2 (sync, trigger, polarity), VOICE (mode/glide/glide mode/priority) and OUTPUT (allocation/detune/spread, ANALOG filter LP/BP/HP), **master output LP/HP sweep filter** (GLOBAL > MASTER K1 M.FILTER; DAW `g_master_filter`; X/Y learn + PATCH macro destination), multi-lane ARP, scale keyboard, chord keys and chord progression controls |
| Sequencer | 64-step patterns per track, 4×16 melodic grid, 8-lane drum grid, step NOTE/VEL/CHANCE/RATCH/NUDGE, LEN/DIV/SWING/GATE, factory pattern list (13), live REC arming, transport |
| Mixer | **8-track** mixer LEVELS view (meters, mute, solo) + FX LEVELS view (4 sends per track), mixer DAW parameters `mix_1_level` … `mix_8_arm`, `mix_select` |
| Play surface | 25 keys, 16 pads, transport, OCT −/+ via SDK. Pads: chords/strum on melodic pages, slices on SAMPLER, drum lanes on any DRUM-engine track, steps on SEQ, mute/solo on MIX, 4×4 LIVE FX/mute mirror in the LIVE FX modal. **X/Y pad modal** (top-edge button) maps X and Y to any learned knob parameter. |
| Touch | Left rail sections/tracks/arrows, title menu, top status strip incl. **X/Y** button, PATCH macro cards/destination rows/edit back/slot rows/picker list, MIX rows/mute/solo/FX bars, ARP lane cells, SAMPLER waveform handles/pinch/zoom/pan plus BANK/SLOT/REC/PLAY/ZOOM buttons, track modal bars/buttons, LIVE FX modal pad cells/close, X/Y touchpad + LEARN X/Y/close, nav popup, pattern rows. All hit tests share geometry with drawing. |
| Remote / FOCUS | `vf_mode(VF_ON_HOLD)`, `vf_clicks(1)`, FOCUS frames over rail sections/tracks/arrows, cards, soft keys, mix/pattern rows, PATCH cards/destination rows/edit back/slot rows/picker rows, ARP cells, sampler BANK/SLOT/REC/PLAY/ZOOM, modal controls, X/Y header + LEARN/close; `vibe_led_ring` for encoders 1–4 every frame; Link page/encoder text (A/B show STRUM/PROB on ARP). |
| DAW | **254 parameters**: 8 tracks × 27 (5 mixer + 14 core sound/FX + 8 engine `e0`–`e7`), 25 global/FX/sidechain, 8 PATCH macro values (1–4 active on PATCH; 5–8 legacy), 4 LIVE FX macros, **master filter** (`g_master_filter`, −100…+100); 10 Editor cards, 8 track tab colours; `VIBE_EV_PARAM` and `vibe_param_set` stay in sync. |
| Storage | `loomvibe.sav` v7 (8136 B; active bank in reserved byte) + bank folders `smp/a/1.fsmp`…`smp/h/8.fsmp` (64 sample slots, 1 MiB data each) via `vibe_store_*` (microSD on hardware, IndexedDB in browser, DAW project in VST): F5 SAVE, SHIFT+F5 or long-F5 LOAD, `VIBE_EV_SAVE`, auto-loaded on boot; legacy `usr1.smp`…`usr3.smp` load into bank A; v2–v6 state migration |
| MIDI | `vibe_notes(VIBE_NOTES)` for keys/MIDI/DAW notes; MIDI channel routing (`G_ROUTE`), chords, arp, pedal, CC map, bend, aftertouch, MIDI out through Loom's note paths |

A fresh boot loads Loom's starting sounds with matching factory patterns (ACID, PAD, MELODY, KEYS, BELL, PAD, KEYS, BEAT across T1–T7 + DRM; defaults include ANALOG, FM6, PHASE, LOFI, WAVETABLE, SAMPLE and WHEEL) so pressing **PLAY** makes a groove immediately; keys and pads play at once too.

---

## Play in Chrome

- **Launcher page (GitHub Pages):** <https://co-oscillator.github.io/LoomVibe/> — download `loomvibe.wasm` there, then use the link to the official **VIBE FM Playground**.
- **Official Playground:** <https://play.thefirmwarehub.com/> — open it, drop `loomvibe.wasm` (or `loomvibe.zip`) onto the device, click/tap once so Chrome enables sound.
- The VIBE FM emulator/Playground itself is the official host and its licence does not allow redistribution or hosting, so the GitHub Page hosts only the LoomVibe launcher and firmware download; the firmware runs in the official Playground (or locally).

### Recording the microphone into the SAMPLER page

1. Select the track, set its engine to **SAMPLE** (`SHIFT+F4` / `SHIFT+F3` cycles engines; T6 boots with SAMPLE), then open **SOUND > SAMPLER**: press K1 (SOUND) and press K1 again through the five sub-pages `PLAY → TRIM → VOICE → OUTPUT → SAMPLER`, or use the title menu popup.
2. Tap **BANK A** (cycles A–H) and **SLOT 1** (cycles 1–8) to choose the destination bank/slot. Each bank is a folder (`smp/a/` … `smp/h/`) in host storage with 8 sample files (`1.fsmp` … `8.fsmp`); 8 slots of the active bank are resident in RAM at a time.
3. Tap **REC**. The firmware calls `vibe_request(VIBE_REQ_AUDIO_INPUT)` and sets IN 1 to `VIBE_IN_MIC`; it also requests audio input at startup so the Chrome Playground highlights its top-bar **Audio input** button immediately (built-in microphones wait for that click/allow by design). Click the emulator's top-bar **Audio input** button if it is still highlighted; while waiting the SAMPLER shows **WAITING FOR INPUT - TAP AUDIO INPUT TOP BAR**. Capture accepts IN 1 and IN 2 (mono sum when both are available) and shows a live 8-segment input-level meter once input arrives. On hardware, connect the microphone/line source to **IN 1**; in the plugin, route audio/host input as the VST's audio input/sidechain. Use headphones so the microphone does not pick up the speakers.
4. The waveform overlay shows `REC A1 0.0s / 45s` and the level meter. Tap **STOP** (or let it finish automatically at ~45 s). The take is peak-normalized in place to ~−0.8 dBFS (30000 peak; silent/very quiet takes below 32 are left alone; toast adds `· NORM`). The slot is then written to `smp/<bank>/N.fsmp` (v1.7 files `usr1.smp`…`usr3.smp` are read as bank A slots 1–3), selected as the track's SET (**A1–H8**; engine parameter USR1–USR8), trim reset to 0–100 %, slices reset to 8, and the waveform preview refreshes from the normalized sample. Tap the green **PLAY** button (next to **REC**) to audition the current sample at once; tap again to stop early (auto-stops after the sample length, capped at 10 s). It persists across reloads via `vibe_store_*` (IndexedDB in the browser, microSD on hardware, project in the VST).
5. The slot is also selectable as **USR1–USR8** from the SAMPLE **SET** parameter, GRAIN **SRC**, SLICE **SRC**, SCRUB source and WAVETABLE user sources. Recording is mono IN 1 at **44.1 kHz** IMA-ADPCM, max 45 s (~992 KB per slot, 1 MiB slot data area). A recording shorter than 512 samples is discarded; stopping with no input shows `NO INPUT - ALLOW MIC / AUDIO INPUT`. Changing **BANK** reloads those 8 slots from storage (wait ~80 ms for the voice panic; the header shows the new bank).

### X/Y pad and learn

- Tap the top-edge **X/Y** button (or use FOCUS) to open the full-display modal; the small `X` at top-right (or RETURN) closes it.
- Drag the large touchpad: **X** (left→right) maps 0–100 % of the X binding; **Y** (bottom→top) maps 0–100 % of the Y binding. The crosshair tracks the live positions, and the labels above the buttons show `X/Y <parameter> <value>`.
- Tap **LEARN X** or **LEARN Y**: the pad closes and learn mode starts with an animated rainbow border and a banner (`LEARN X - TURN ANY PARAMETER KNOB`). Navigate/tap to any page, then turn any encoder (`K1–K4`, track-modal VOL/PAN, A/B on ARP) while it holds a parameter. The **parameter** the knob edits is bound to that axis (not the knob itself); the pad reopens with the new binding. Turning a knob with no parameter (for example STEP fields or macro routing) shows a hint and stays in learn mode. RETURN or the top-edge X/Y button cancels learn.
- Bindings cover every knob-addressable parameter: per-track core/engine/FX parameters, global/FX/sidechain parameters, MASTER, CLICK, COUNT-IN, PATCH macro 1–4 values, LIVE FX macros (FILTER/CRUSH/THROW/DEPTH), sampler SLICES/SCRUB and ARP STRUM/PROB. They are saved in state v7 and restored on load.
- While the pad modal is open, transport buttons, the 25 keys and pads still play; navigation keys close the modal.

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

Verified during v1.8:

- `vibe-check`: **PASSED** (format, imports, shared memory, two flows, HOME, touch tabs, knob rings, button events, 60 s fuzz with no crash/NaN, real-time rules, storage restart with state v7, MIDI out, 10 Editor cards / 8 tab colours, icon).
- **SD/host sample banks**: recording at 44.1 kHz wrote `smp/a/1.fsmp`, `smp/b/1.fsmp`, `smp/a/8.fsmp` with valid FSMP headers (rate 65536, one looped zone, root16 960 = middle C); bank A/B switching reloads slots after the deferred panic; legacy v1.7 store (`loomvibe.sav` + `usr1.smp`) loads into bank A slot 1 and plays; 8-slot mask/scan/grid works for slot 8.
- **Oscilloscope**: Sound page draws live engine-coloured waveform mountain range while pads/transport play; old 8-bar graph and “SAMPLER WAVEFORM: K1 next page” helper are gone.
- **X/Y bugfix 1.7.1**: Learn buttons moved above soft keys; hidden soft keys ignored while modal open; `"touch":"drag"` plus manual top-card drag verified.
- **X/Y pad verified**: learn X→MASTER and Y→SWING via knob turns; dragging X from ~2 % to ~94 % raised the rendered sustained note RMS ~35×; non-DAW knob parameter T1 VCE (VOICE mode LEG/UNI) also bound and changed; header X/Y button, full-screen modal, close X, animated learn border + banner, cancel via RETURN/X-Y and state v7 binding save/reload all checked.
- Prior v1.6 behavior intact: all 8 tracks play, free engine assignment (T1→DRUM/T8→ANALOG), bypass silence/grey UI, Grain Cloud + velocity/aftertouch modulation, all 9 SAMPLE modes, multi-lane ARP/CHORD page, PATCH/MIX/LIVE FX modal.
- State v7 save/load persists free engines, bypass, macros, sampler UI for all 8 tracks, arp lanes/strum and XY bindings; v6 (8124 B), v5, v4 and v3 saves migrate and load.

---

## Controls

### Shell and navigation
- **Left rail** (always visible, x 0–60): 2×4 **section buttons** (`SND ENV LFO ARP FX SEQ PCH LIV`) above **eight track buttons** (`1–8`) with engine-coloured numbers, short engine names and a **drop-down arrow**. Any track can select any engine; a bypassed track is greyed out with a strike line. Tap a section; tap track number to select; tap arrow for the TRACK modal.
- **Title / status strip** (y 0–18): current page chip with `▾` opens the navigation popup (tap a section, then a sub-page; tap outside to close). The `Pxx` pattern chip opens the factory pattern list. BPM and play indicator are at the right.
- **Top cards** (y 20–62): the four current encoder values, close to the hardware knobs. Host knob columns still drag the cards; FOCUS registers them at the same place.
- **K1–K6** still change sections directly: SOUND · ENV · LFO · ARP · FX · SEQ. Pressing the open section's key again cycles its sub-pages. **Hold** for long-press secondary actions (K1 TRACK modal, K2 ENV SYNC toggle, K3 LFO sync toggle, K4 ARP CHORD page, K5 LIVE FX modal, K6 PATTERNS).
- **RAIL long-press** (touch) on sections uses the same long actions as K1–K6; long-press arrow/track? touch arrows open TRACK immediately.
- **Nav popup** (title tap) has `SOUND ENV LFO ARP FX SEQ PATCH PERF` plus the current section's sub-pages. PATCH and PERF are directly reachable from the rail; PERF opens the Live FX modal.

### Soft keys (F1–F6 / bottom strip)
Short labels: **MIX · PAT · PREV · NEXT · SAVE · GLOB** (SHIFT: `MIX PAT ENG- ENG+ LOAD GLOB`).

| Soft key | Action |
|---|---|
| **F1 MIX** | Open MIXER; press again to toggle **LEVELS ↔ FX LEVELS** (label becomes `M-FX` on the FX page). Hold F1 opens MIX FX directly. RETURN leaves MIX. Bypassed tracks are greyed in both views. |
| **F2 PAT** | Open/close the step-pattern list (single-tap row = load immediately into selected track; A/DATA + ENTER loads & closes; long F2 also opens) |
| **F3 PREV / F4 NEXT** | Previous/next sound preset of the selected track; **SHIFT** = previous/next engine; **HOLD** cycles engine |
| **F5 SAVE / SHIFT+F5 LOAD** | Save/load full state (`loomvibe.sav`); hold F5 loads state |
| **F6 GLOBAL** | Open GLOBAL; press again to cycle TEMPO · SYS; hold F6 opens SYS |

### Encoders, DATA, keys and pads
- **Encoders 1–4** turn the four top cards. Push (VIBE Box/extras) resets the matching card; X5 = solo, X6 = mute on MIX.
- **A** = track (SEQ: step; PAT: list; **ARP: STRUM 0–100 %**).
- **B** = sound preset (SEQ: transpose/note or DRUM lane; **ARP: PROB 0–127**).
- **DATA** = pattern candidate; **ENTER / DATA push** = confirm/load, toggle SEQ cursor step. **SHIFT** fine; SHIFT+F3/F4 engine.
- **Pads**: chord pads 1–8 / strummed 9–16 for melodic tracks; **SAMPLER track pads always trigger slices 1–16**; DRUM lane keys on any DRUM-engine track; SEQ step toggles; MIX mute/solo; **LIVE FX modal 4×4 pad mirror** (pads 1–15 FX incl. GRAIN, pad 16 bank switch, header OFF reset; velocity feeds modulation).
- **SAMPLER page buttons**: tap **BANK A–H** and **SLOT 1–8** to choose the recording destination; tap **REC/STOP** (red/yellow) to capture microphone input into that user slot; tap the green **PLAY** button to audition the current sample (tap again to stop); tap **ZOOM** to cycle waveform zoom. Recorded audio is trimmed/sliced like any sample and persists in host storage.
- **X/Y pad**: top-edge **X/Y** button opens the full-screen touchpad; drag X/Y to modulate learned parameters; **LEARN X / LEARN Y** starts rainbow-border learn mode where the next parameter knob turned becomes the axis binding; `X` or RETURN closes/cancels.
- **25 keys**: play selected track with scale/chord/arp/recording. On SAMPLE tonal modes keys pitch the sample; in chop modes note 60+slice selects slices. On DRM, keys map to drum lanes.
- **REC** arms selected track; **SHIFT+REC** clears its 64 steps; **STOP/PLAY** transport; **OCT −/+** host-managed.
- **HOME** toggles the controls overview (`vg_controls`); **RETURN** closes modal/nav/PAT or returns to PERFORM.
- **FOCUS**: hold ENTER or DATA pushed for 0.6 s; DATA walks registered controls; ENTER presses/edits; RETURN/again leaves.

### Modals
- **TRACK modal** (rail arrow / long K1): header `TRACK n` + engine name in engine colour; **VOL** bar/value (tap or drag; VE_1 also edits), **PAN** bar/value (bipolar; VE_2), **ENGINE `< name >`** arrows (all 14 engines; tap, F3/F4 or VE_3/VE_4 cycle), **BYPASS**, **MUTE**, **SOLO**, **CLOSE**; preset name shown. BYPASS turns the whole track off and greys it out (rail/mixer/start), releasing its voices and skipping its audio/seq/FX. RETURN/F3/F4/F5/Load work as indicated; tap outside closes.
- **LIVE FX pad modal**: 4×4 cells mirrored by hardware pads 1–16. FX bank: pads 1–15 toggle the 15 latches (including GRAIN; dim when unavailable), pad 16 switches to mute bank, header **OFF** clears all latches. Mute bank: pads 1–8 mute tracks 1–8, pad 16 returns to FX. Close `X`, RETURN or outside tap. Pad velocity (and MIDI aftertouch) modulates the FX; a slow motion LFO also moves filter cutoff, grain cloud density/scatter and flanger/phaser sweep rate.
- **PATCH**: overview of 4 macros (M1–M4) in a 2×2 grid; **K1–K4** directly control the four macro values 0–127. Each macro card has two destination rows P1/P2 showing a track badge (`T1`–`T8`, or `MST` for MASTER FILTER), destination name in the track's engine theme colour (cyan for MASTER FILTER) and bipolar amount (+/-%). Tap a card or destination row to edit: **K1 DEST 1**, **K2 AMT 1**, **K3 DEST 2**, **K4 AMT 2**. The edit view shows the two slots (tap P1/P2 to focus the picker) and a combined destination list containing OFF + all 8 tracks × 14 destinations grouped by track, each coloured to that track's engine theme, plus **MASTER FILTER** at the end (114 entries); turn K1/K3 (SHIFT jumps a track) or tap a visible list row to choose. **BACK** (or PCH again) returns to the overview. Saved in state v7 (8136 B); macro values are DAW parameters `macro_1`…`macro_8` (5–8 retained only for legacy projects and ignored by routing). No Knob 1 `VAL` or `SRC` chip is needed: each macro is driven by its own knob and has two destinations with bipolar amount each. With **MASTER FILTER** assigned, the macro is bipolar around value 64: down sweeps lowpass, up sweeps highpass, centre is bypass.

### Pages
- **PERFORM (start)**: track number (engine colour; greyed with BYPASSED when bypassed), engine, preset, keys range, pads hint, 64-step overview with playhead, current pattern.
- **SOUND**: EDIT1 / EDIT2 engine E0–E7 with a live engine-coloured **oscilloscope** on the right (past waveform frames recede/shrink/fade upward like a mountain range), VOICE, OUTPUT; for SAMPLE an extra **SAMPLER** page (sub 4): waveform, trim/slice/scrub handles, pinch zoom/zoom chip, **BANK A–H** + **SLOT 1–8**, **REC/STOP** microphone capture with live progress overlay (`/45s`) and input level meter, peak-normalization after STOP before the waveform preview, green **PLAY** audition, K1 MODE, K2 SLICES, K3 SCRUB, K4 SPEED. Press K1 (SOUND) repeatedly or use title nav to reach it. The old “SAMPLER WAVEFORM: K1 next page” hint was removed; REC captures IN 1 through the SDK audio input request.
- **ENV**: AMP ENV, FLT ENV, ENV MOD, SYNC; hold K2 toggles ENV SYNC.
- **LFO**: LFO waveform, DEST meters, LFO 2; hold K3 toggles LFO 2 sync 1/4.
- **ARP**: **LANES** (7×16 grid, K1 MODE/K2 RATE/K3 OCT/K4 GATE, A STRUM, B PROB, tap cells; first cell enables UP if mode OFF); **ARP 2** (swing/prob/hold/weirdness meters); **SCALE** (root/scale/quantize/transpose); **CHORD** (secondary page: CHRD/voicing/mood/complexity + generated progression preview; hold K4 opens).
- **FX**: FX sends (DUCK/CHO/DLY/REV), SLICER, INSERT, INS 2, TAPE (bouncing delay visual), REVERB (cave visual), CHORUS (singing faces + wave), SIDE (ducking envelope).
- **SEQ**: GRID 4×16 melodic / 8×16 drum lane grid; TRACK LEN/DIV/SWING/GATE; pads toggle steps; FOCUS/step toggle click.
- **MIX**: LEVELS (bars/meters/M/S) and **FX LEVELS** (4 send bars per track; K1–K4 edit selected track; tap bars). RETURN leaves MIX.
- **GLOBAL**: TEMPO (BPM/SWING/MASTER/TUNE), SYS (click/count-in/route/clock; hold F6 opens SYS) and **MASTER** (K1 M.FILTER lowpass/highpass sweep −100…+100 with response graph, K2 MASTER, K3 TUNE, K4 SWING). Press F6 repeatedly or tap the title nav MASTER chip to reach it. The filter applies to the whole final output and is assignable to the X/Y pad and PATCH macros (`M.FILTER`).
- **PATTERNS (F2)**: 13 factory **step patterns** — 16-step note/hit sequences for the selected track (ACID, OFFBEAT, MELODY, LEAD, PAD, KEYS, BELL, SUB, CHOP, STUTTER, SLICES, BEAT, ARP). They change the sequencer steps only, **not** the engine/preset/voice. Single-tap a row to load it immediately into the track shown in the header (`LOAD TO: TRACK n · ENGINE`) and keep the list open to audition; Pxx/F2/RETURN closes; A/DATA scroll + ENTER loads and closes.

### Keys, pads, extras
- Extra encoders `VE_X1`…`X4` shortcut cards 1–4; faders 0–7 set track levels; X5/X6 solo/mute on MIX.
- MIDI notes/CC follow routing; MIDI out generated through Loom's paths; pedal switch sends CC64 on selected channel.
- **Manual sampler/arp/shell discoverability**: PATCH rail button, hold hints on K/F keys, start/help text.

---

## Architecture notes

- **Engine transport (`lv_core.h`)**: Loom's engine runs at native 44.1 kHz / 32-sample control blocks (`CTL`), resampled to the host rate in `vibe_on_audio`. Two flows (`VIBE_PARALLEL_AUDIO`): control→audio ring (`lv_q`) carries notes/MIDI/transport/panics; direct notes are owned in `lv_holds`; parameters are scalar writes.
- **Freely assignable tracks / bypass (`core.h`, `engines.c`, `voice.c`, `fx.c`)**: `NPART=NTRK=8`; engine memory, FM6/PHYS/DRUM/SAMPLE/SLICE/GRAIN/WHEEL state and the 16-voice budget cover all 8 tracks; `eng_ok/eng_step` allow every engine (including DRUM) on every track; sidechain triggers/drum ducking follow DRUM-engine tracks; `track_t.bypass` skips `mix_part`, seq/arp ticks and note input (`seq_note_on/input_on`) and frees the track’s voices via panic when toggled. DAW ids/tab for track 8 retain the historical `drm_`/`DRM` naming for compatibility, while the UI shows track 8 and any loaded engine.
- **Multi-lane ARP (`engine/seq.c` + `core.h`)**: `track_t.arp_pat[16]` is a 16-step column of 7 lane bits (`bit0 = +3 … bit3 = Rt … bit6 = -3`). `arp_fire` gets the mode/list from `arp_list`/`arp_pick`, reads each active lane's offset around the sequence position, dedupes up to 7 stacked notes into `arp_note` + `arp_ch[6]`, and schedules them through a strum queue (`arp_strum_q[NTRK]`, gap from `track_t.arp_strum` 0–100 % of the step, capped inside the gate). Empty columns release/hold the walk. Legacy v4/v2 `arp_pat` bytes with bit 7 are migrated to root-lane masks. `P_APROB` still gates each step.
- **Unified sampler (`engine/eng_sample.c`)**: one SAMPLE engine now implements 9 modes. Shared per-part `smp_ui_t` holds 17 Q16 slice boundaries, slice count 1–16, Q4 zoom, view start and scrub percent; persisted in v5 state and read by both audio/control. Trim handles edit P_E5/P_E6; slice handles edit `smp_ui.cut`; scrub handle/K3 updates `smp_ui.scrub` + hold. Tonal modes use key/zone pitch playback; chop modes map note 60+slice to slice bounds. ADPCM state is seeked from the 128-point grid at arbitrary starts; the SCRUB mode adds mass-spring-damper physics, sliding PCM cache, cubic interpolation and speed-dependent low-pass. `sample_block` updates physics and auto-voice; `sample_render` renders all modes.
- **Layout (`lv_ui.h`)**: 480×320 RGB565. Left rail 0–60; status strip 0–18; cards 20–62; visual cell `VX0=64,VY0=66,VW0=410,VH0=218` (ends y284); soft keys 288–320 (keys 291–317). All touch hit tests share geometry helpers with draw code. Modals dim the background and own their touch/FOCUS controls.
- **State (`loomvibe.sav`)**: v7 struct (8136 bytes) = globals, solo/arm, click settings, 8 tracks' params/engine/preset/arp_pat/steps + `rsv[0]=arp_strum`/`rsv[1]=bypass`/`rsv[2]=active sample bank`/`rsv[3]=master filter (-100…+100)`, 8 macros, 8 `smp_ui_t`, 2 X/Y bindings (`kind, track, id`). v6 (8124 B), v5 (8084 B, first 7 sampler entries copied), v4 (7788 B), v3/v2 (4844 B) accepted; loader validates/repairs sampler UI and migrates legacy arp patterns (older saves have unassigned X/Y axes and bank A).
- **User sample banks & mic capture (`hal/fm1_xip.h`, `lv_core.h`, `lv_ui.h`, `eng_sample.c`)**: eight active-bank slots are RAM-backed 1 MiB FSMP windows (total ~8.4 MiB); each bank A–H has files `smp/<bank>/<slot>.fsmp` in host storage (`vibe_store_*`: microSD / IndexedDB / VST project) and loads on demand after a voice panic (`lv_usr_bank_request`/`lv_usr_bank_poll`, ~80 ms deferred swap). `lv_rec_audio_block` runs in the audio flow, reads IN 1 (`in`/`vibe_input(0)`, VIBE_IN_MIC), decimates host rate to 44.1 kHz, and IMA-encodes 4-bit nibbles into a ~1 MiB temporary buffer with lock-free session flags. Control flow (`lv_rec_poll` in draw) finalizes the FSMP header (one looped zone, root C3/60, rate Q16 65536), panics voices, rescans the slot, selects it and writes `smp/<bank>/<slot>.fsmp`; boot loads bank A (falling back to legacy `usr1.smp`–`usr3.smp` for slots 1–3). `smp_user_scan` precomputes the zone-0 decoder checkpoint grid in control flow and `smp_ensure_grid` copies it for user slots, keeping long samples out of the audio callback's decode path. `SMP_USER_SLOTS=8`, `SMP_NALL=13`; SLICE source map preserves PIANO at 4 and appends USR4–USR8 at 5–9; WAVETABLE maps USR4–8 at 8–12.
- **X/Y pad (`lv_ui.h`, `lv_core.h`)**: `lv_xy_bind_t {kind,trk,id}` covers track params, global params, sidechain params, MASTER/CLICK/COUNT-IN/M.FILTER, macro values, LIVE FX macros, sampler slices/scrub and ARP strum. Drag maps 0–255 to the bound range; learn mode captures the knob descriptor before its normal turn is applied. `lv_save_t.xy[2]` persists bindings in state v7. LEARN X/Y buttons sit above the host soft-key strip (y 258–280); bottom soft keys are ignored while the modal is open; `"touch":"drag"` in firmware.json gives raw display drags to the firmware (with a manual top-card drag handler).
- **Master filter (`lv_core.h`, `lv_ui.h`, `lv_daw.h`)**: `lv_master_filter_block` runs in `lv_render_block` after `mix_block`/`click_render` and before the scope/output conversion. The effective value is `lv_mfilter` plus `lv_mfilter_macro_off()` (macros 1–4 destination `MACRO_DEST_MFILTER`, bipolar around value 64), clamped −100…+100; negative values sweep a 12 dB/oct ZDF lowpass (cutoff PF_TOP→PF_LOW), positive values a highpass (PF_LOW→PF_TOP) with smoothed cutoff and 128-sample wet/dry ramps; 0 bypass leaves the buffer bit-identical. The base value lives in state v7 `rsv[3]` and DAW parameter `g_master_filter`.
- **Oscilloscope (`lv_core.h`, `lv_ui.h`)**: `lv_render_block` writes the clamped master mono mix into a 2048-sample ring published with release/acquire; `lv_scope_update` (draw/control flow) snapshots a 1024-sample window into 64 points and shifts a 9-frame history. `lv_draw_scope` draws the frames newest-at-bottom, each older one narrower/shorter and mixed toward near-black, in the selected engine colour (`lv_eng_col`).
- **DAW parameters (`lv_daw.h`)**: 254 params under the 256 limit (8×27 + 25 global/FX/sidechain + 8 macros + 4 perf macros + master filter), stable ids, mixer convention, 10 Editor cards, 8 tab colours. Track 8 keeps legacy `drm_*` ids and `DRM` tab label so existing projects/automation remain valid; it is freely assignable on the device. New performance-only data (strum/slices/zoom/scrub/bypass/grain cloud modulation) is device/state UI, not extra DAW params.
- **Touch/FOCUS**: custom touch handling covers `VIBE_TOUCH_DOWN/MOVE/UP` with two-contact pinch detection, handle dragging, track bars and modal controls; FOCUS registers all new controls. Host `vf_clicks(1)` still takes clicks on registered cards/buttons/keys first.

---

## Known limitations / next steps

- Loom's original 240×240 UI/menus, automation recording/locks UI, SONG chain, user preset bank and FM6 full patch editor are not replicated; automation remains engine-only and restricted to T1–T4 by the 2-bit track field in the persisted motion format. PATCH macros and LIVE FX cover the performance layer.
- **SD/host storage vs external media**: the 8×8 user sample banks use `vibe_store_*` — on VIBE FM hardware that is the microSD system card's per-firmware space; in the browser it is IndexedDB and in the VST it is stored inside the DAW project (so large banks grow the project). External user sample files/folders on the card (`/root/vibe-media`), USB sticks, browser-picked folders or the plugin media folder are exposed by the separate `vibe_media_*` API (asynchronous read-in-pieces, never in the audio callback); WAV folder browsing/import via `vibe_media_*` is not implemented yet. Built-in SAMPLE sets (PIANO/FLUTE/SAX), slices and SCRUB work alongside the banks. `hal/fm1_xip.h` provides the RAM-backed 8-slot active-bank XIP window (~8.4 MiB).
- DAW transport sync covers tempo + start/stop (Link leader asks available) but not bar/beat chasing or loop ranges; MIDI clock input works when `CLOCK` is set to USB/TRS as in Loom.
- No custom Editor HTML; standard Editor is built from cards/groups. Engine params in DAW use boot descriptors; current engine clamps at runtime. `DAW` map remains curated to 254 of 256.
- `engine/` is pinned to this Loom revision; regenerate generated tables with Loom's tools if updating engine, then rerun `vibe-check`.

---

## Bundled sounds and attribution

**No soundfont (`.sf2`/`.sf3`/`.sfz`) files are included in LoomVibe.** The sound data compiled into `loomvibe.wasm` consists of:

| Sound material | Source | Licence | Use in the firmware |
|---|---|---|---|
| Instrument samples: **PIANO** (5 zones), **FLUTE** (3 zones), **SAX** (3 zones) | Versilian Studios / Sam Gossner: VCSL (Kawai grand piano sustains, tenor saxophone non-vibrato) and VSCO-2-CE (flute susvib); exact files in `assets/samples-cc0/ATTRIBUTION.txt` | **CC0 1.0 Universal** (public-domain dedication) | Original WAVs in `assets/samples-cc0/`; trimmed, resampled to 22.05 kHz and IMA-ADPCM encoded by `tools/gen_samples.py` into `engine/felucca_samples.h` (`SMP_DATA`). Used by SAMPLE/SAMPLER, SLICE, WAVETABLE and GRAIN |
| SLICE **BREAK** one-bar loop (120 BPM, 16 steps) | Felucca's own synthesized drums, generated by `tools/gen_waves.py` ("Hügelton Sample Pack"); no third-party loop recording | **GPL-3.0-only**, © 2026 Leo Kuroshita / Hügelton Instruments | Rendered by `tools/gen_samples.py` into `engine/felucca_samples.h` (`SLC_BREAK_INIT`) |
| FM6 factory patches, factory patterns, all other engine sounds/presets | Original Felucca/Loom code and data; FM6 patches are Felucca's own, not a DX7 ROM or soundfont | **GPL-3.0-only** | Synthesized at runtime by the engines; parameter/note data only |

Attribution carried over from Loom FM-1/Felucca: repository root keeps `LICENSING.md`, `LICENSES/`, `assets/samples-cc0/ATTRIBUTION.txt`, `assets/samples-cc0/CREDITS.txt` (Versilian Studios thanks: Sam Gossner; VCSL/VSCO-2-CE both CC0-1.0). User sample slots A1–H8 contain only material the user records at runtime (the firmware ships with them empty) and are saved in host storage. The `.sf2` files used by the separate Android "Loom Groovebox" project are not part of this firmware/repository.

## Files

| Path | Role |
|---|---|
| `main.c` | SDK entry points (`vibe_on_init`, `vibe_on_event`, `vibe_on_audio`, `vibe_on_draw`), unity build, audio resampler loop |
| `lv_core.h` | engine boot, sound/preset/pattern loading, control→audio ring, direct note ownership, SD/host sample banks + mic IMA capture, live scope ring, X/Y binding state, state v7 save/load/migration, internal render |
| `lv_daw.h` | 254 DAW parameters + SDK 11 mixer convention + Editor cards/groups |
| `lv_ui.h` | black/neon shell, rail/top cards, pages, oscilloscope draw, modals (TRACK with BYPASS, LIVE FX pad modal, X/Y pad + learn), SAMPLER bank/slot/mic UI, renderers, touch/pinch, encoders/buttons, LONG-PRESS, FOCUS, LED/link |
| `engine/` | GPL-3.0 Loom sound engine sources + generated tables/samples; unified sampler and 8 user-slot decoder grid in `eng_sample.c`, SLICE/WAVETABLE USR1–8 mapping, multi-lane arp in `seq.c`, Grain Cloud + modulation in `perform.c` |
| `hal/fm1_xip.h` | RAM-backed 8 × (512 B + 1 MiB) FSMP active-bank user sample window (USR1–USR8, ~8.4 MiB; safe zero page for other flash offsets) |
| `firmware.json`, `icon.png` | VIBE FM firmware card (v1.8, `"touch":"drag"`) and 960 × 540 face |

Licence: **GPL-3.0-only** (inherited from Loom/Felucca; see `LICENSE` and `LICENSING.md`; the VIBE FM SDK itself is Apache-2.0). "VIBE FM" is a trademark of its owner; this firmware is *built with the VIBE FM SDK* and is not affiliated with or endorsed by it.

# Loom Android ↔ FM-1 integration

Two complementary directions over one USB link. Both are control + audio; the FM-1
already has most of the transport.

## What already exists (transport)

- **FM-1 firmware** enumerates as a composite USB device: **USB MIDI in/out**
  (`firmware/src/usb.c`, `midi_out_event`), **USB audio capture** (UAC1 device→host,
  stereo 44.1/48 kHz — `FELUCCA_UAC`), **USB audio playback** (host→device UAC1
  stereo 44.1 kHz PCM16 on EP4 OUT — `FELUCCA_UAC_OUT`), plus TRS MIDI in. It has MIDI note-out (sequencer),
  MIDI CC **in** (`midi_control.c`: a fixed CC map + MIDI-learn to any parameter),
  and a full SysEx editor protocol for every parameter (`web/EDITOR_PROTOCOL.md`,
  `firmware/src/editor.c`).
- **FM-1 does not** currently emit CC on knob/button movement, and Loom/Felucca
  **does not enable the FM-1's Bluetooth radio**. The stock FM-1 firmware has BLE
  MIDI, but it sends notes only (no CC, no clock). USB OTG is therefore the FM-1
  transport; FM-1 BLE would need the JieLi BT stack integrated into Loom firmware.
- **Loom Android** has a full MIDI stack (`com.groovebox.midi`: `MidiManager` with
  input/output devices, `MidiParser` for notes + CC, send/receive channels, MIDI
  clock) and Oboe low-latency audio (output + input streams). It also supports
  **BLE-MIDI controllers** through Android's platform MIDI service
  (`MidiManager.openBluetoothDevice`); see `Loom Groovebox/docs/BLE-MIDI.md`.

So the FM-1 link is: **phone (USB host) ↔ FM-1 (USB device)** carrying MIDI both ways
and digital audio both ways (FM-1 master → phone capture; phone → FM-1 playback for
pass-through or sampling). BLE-MIDI is an optional **control-only** transport for other
controllers (and, with stock firmware, FM-1 notes). It does not carry audio.

### USB audio behavior by mode

- **Control-surface mode (`CTL SURFACE` ON)**: host audio sent to the FM-1's USB output
  is **live pass-through only** to the FM-1 DAC (speaker/headphones), scaled by MASTER.
  It is not recorded to user slots, and no loopback is sent back to the host capture
  stream. The FM-1 stops being a synth in this mode; phone/Loom audio plays through it.
- **Normal mode (`CTL SURFACE` OFF)**: host audio sent to the FM-1's USB output is
  **sampling only — never audible**. Open **MENU → AUDIO → USB SAMPLE** on the FM-1,
  select USR1–USR3, press REC, play audio from the phone/computer, press REC to stop,
  then SAVE (or DISCARD). Incoming stereo 44.1 kHz is mixed to mono, decimated to
  22.05 kHz and stored as IMA ADPCM (≈7.4 s per 80 KiB slot); saved slots are playable
  and choppable with SAMPLE, GRAIN and SLICE. Cancelled/failed takes leave the slot empty.

## Feature 1 — phone XY pad → FM-1 parameters

- The phone shows a 2D pad; touch sends **two MIDI CCs** (X and Y) over USB MIDI.
- The Loom Android pad has **selectable X/Y targets**: the FM-1 fixed map's engine cutoff
  (CC 74) / resonance (CC 71), the **master output filter** (CC 76) / **master resonance**
  (CC 77), and the MIDI-learn contract CC 20 / 21.
- The FM-1's existing **MIDI-learn** maps any CC to any parameter, so X/Y can also be two
  learned CCs → two parameters (e.g. cutoff + resonance, master filter/resonance, or two
  macro targets). CC 76 / 77 work on any track/channel and update the global master.
- Optional polish: the FM-1 echoes parameter values back via the existing SysEx editor
  protocol so the phone can show the current value and detents.

New code: only the phone-side pad + CC send; the FM-1 side is already capable.

## Feature 2 — FM-1 as a control surface for Loom Android

Phone synthesizes (Oboe); FM-1 sends MIDI notes/CC; phone audio plays through the FM-1's
speakers over USB audio. The FM-1 stops being a synth in this mode.

### Mode detection ("not a synthesizer")

- A persistent **MENU setting** toggles control-surface mode, plus a **MIDI handshake**
  (a small SysEx from the phone) to switch automatically and to confirm both sides agree.
- In this mode the FM-1 stops playing notes locally and instead **emits** MIDI notes
  (keys) and CCs (knobs/buttons). Emitting knob CCs is the main new FM-1 code path.

### Button / knob mapping (as specified)

| FM-1 control | Loom Android action |
|---|---|
| ALGORITHM (ALGO) | Previous / next track (CC 30 relative step) |
| SELECT | Previous / next knob bank / LFO on the active screen (CC 31 relative step) |
| PRESETS | Seq screen: previous / next 16-step bank (CC 32 relative step) |
| MASTER (volume) | Phone master volume (scales the passthrough audio) |
| KNOB 1..4 | Assignable parameters, bank 0 (Seq / Patch fixed mappings below) |
| KNOB 1..4 + **SCL** (shift) | Assignable parameters, bank 1 (controls 5–8 of the active box, 8 total) |
| FX | FX screen |
| HOME | Play screen |
| SAVE | Save project dialogue |
| ENV, LFO | Patch screen |
| EDIT | Param screen |
| GLO | Settings screen |
| ARP | Arpeggiator screen + popup; long-press = arp on/off |
| SCL | Scale screen (tap; SCL held is the K1S–K4S knob shift) |
| PLAY/STOP, REC | Loom transport |
| Keys / pads | Chromatic notes → selected track; control-surface raw key edges drive Seq steps / drum voices |

### Screens, knobs and keys

- **Param / FX**: K1–K4 (and K1S–K4S with SCL held) drive the 4 (or 8) controls of
  the highlighted UI box. SELECT (CC 31, 64 = no step) moves to the next / previous
  box on the active screen (wrapping), matching the on-screen FM-1 bank bar (‹ ›).
  On Param screens the default banks are voice-first, and on a drum track the
  highlighted drum-voice bank also follows the selected voice.
- **Seq (Android Seq tab, loads whenever that tab is active)**: K1 = pattern Length
  (4–64 steps), K2 = Transpose in semitones (by note, ±24 semitone range matching the
  engine), K3 = Humanize, K4 = Track Probability. PRESETS (CC 32, 64 = no step)
  selects which of Loom's four 16-step banks the white FM-1 keys control. On the Seq
  tab the 16 white keys always toggle steps of the selected bank (within the pattern
  length), even on a drum track; there they toggle steps of the selected drum
  sub-track, and the first 8 black keys select the drum sub-track / voice bank.
- **Drum engine active (FM Drum / Analog Drum selected track)**: outside the Seq tab,
  white keys play the drum voices 1–8 repeated across the 16 white keys (FM Drum's 8
  voices twice; Analog Drum's 6 exposed voices on the matching keys) and the first 8
  black keys select drum voice banks directly (same function as SELECT on Param / the
  voice selector on Seq), so the knob destination / voice can be changed while finger
  drumming. The FM-1's own mapped notes are suppressed there. On the Seq tab the white
  keys toggle steps instead (the black keys still select sub-tracks) so keys never play
  drum voices while step-sequencing.
- **Other screens**: in control-surface mode the FM-1 keys are a plain chromatic
  keyboard: local QNT/scale, CHRD progressions/chords, transpose and the FM-1's own
  arpeggiator are bypassed, so keys play single chromatic notes on the selected
  Loom track. Scale and arpeggiator settings live in Loom Android (SCALE and ARP
  screens). Raw-key step/drum mapping is inactive outside the Seq tab.
- **ARP (FM-1 ARP button; Android arpeggiator screen/popup)**: K1 cycles through the
  Loom arpeggio types (UP, DOWN, UP/DOWN, STAGGER UP, STAGGER DOWN, RANDOM, BACH,
  BROWNIAN, CONVERGE, DIVERGE, then OFF last); K2 toggles HOLD (right = on, left = off);
  K3 sets RATE (1/32, 1/16, 1/8, 1/4, 1/2); K4 steps OCTAVES up/down (−3..+3).
  Long-pressing ARP still toggles the arpeggiator on/off.
- **SCALE (FM-1 SCL button tap; Android Scale screen)**: K1 cycles the ROOT note
  (C..B in the current octave); K2 cycles the SCALE type. Holding SCL while turning
  K1–K4 remains the shifted knob bank (CC 26–29) and does not switch screens.
- **Patch / LFO (Android Patch tab)**: SELECT steps between LFO 1–6 (the active LFO
  card is highlighted on screen). K1 = RATE, K2 = DPTH, K3 = SHAPE, K4 = SYNC on/off
  for the selected LFO.
- The phone owns the (bank, knob) → (screen section, parameter) mapping because it knows
  its layout; the FM-1 only sends the knob's value.
- The phone draws a **highlight layer** / K1–K4 badges over the on-screen knobs currently
  bound to the FM-1, and re-maps them when the bank changes (Osc 1 → Osc 2 → … on the
  Param screen; compressor → bitcrush → … on the FX screen; LFO 1 → LFO 2 → … on the
  Patch screen).

## What's new vs. what exists

| Side | New work |
|---|---|
| FM-1 | Control-surface mode flag + MENU item; CC-out on knob/button; XY already covered by MIDI-learn; volume passthrough is just the phone scaling its master. BLE needs the JieLi BT stack integrated (separate, larger project). |
| Android | BLE-MIDI pairing is implemented (platform `openBluetoothDevice`). Android now has an **Audio Output** picker in Settings (Oboe `setDeviceId()` from `AudioManager` outputs; System default or any available output, including Felucca USB). Loom macOS still has no audio-output selector (only Loom Pi does); use macOS Sound output → Felucca for testing. Remaining: XY pad + CC send; highlight layer + bank mapping; bind FM-1 CCs/notes to tracks via the existing MIDI stack. |

## Decisions

1. USB OTG is the FM-1 transport (MIDI + audio). Loom Android also supports
   BLE-MIDI controllers as a control-only path; FM-1 BLE is still a separate
   firmware project.
2. Dedicated CC map (below).
3. Mode switch = a persistent MENU setting plus a SysEx handshake.
4. Audio: auto-pick the FM-1 as Loom's output when it is the only USB audio device and
   control-surface mode is active; a Loom settings item overrides the output device.
5. Order: XY pad (feature 1) first, control surface (feature 2) second.

## MIDI link — CC map and protocol

CCs are channel-agnostic (they never route to tracks); notes are keys only. The reserved
CCs avoid the FM-1's own fixed map (`5, 7, 10, 71–75, 91, 93, 94`), the MIDI-learn
"never learned" set (`0, 1, 6, 11, 32, 38, 64, 96–101, 120–127`), and the standard mode
messages.

### Continuous controls — CC 20–32 (standard "undefined" range)

| CC | Direction | Meaning |
|---|---|---|
| 20 | phone → FM-1 | XY pad **X** (0–127, 64 = centre) |
| 21 | phone → FM-1 | XY pad **Y** (0–127, 64 = centre) |
| 22–25 | FM-1 → phone | KNOB 1–4 (bank 0) |
| 26–29 | FM-1 → phone | KNOB 1–4 (bank 1, SCL held) |
| 30 | FM-1 → phone | ALGO track step (relative: 64 = no step, value − 64 = steps, wraps in Loom) |
| 31 | FM-1 → phone | SELECT knob-bank step (relative: 64 = no step, value − 64 = steps, wraps in Loom) |
| 32 | FM-1 → phone | PRESETS Seq step-bank step (relative: 64 = no step, value − 64 = steps, wraps in Loom) |

### Buttons / transport — CC 102–113 (standard "undefined" range)

Momentary: value 127 = press, 0 = release. SCL tap (CC 113) fires after release only
when SCL was not used as the knob-shift while held.

| CC | Button |
|---|---|
| 102 | FX |
| 103 | HOME |
| 104 | SAVE |
| 105 | ENV |
| 106 | LFO |
| 107 | EDIT |
| 108 | GLO |
| 109 | ARP (long-press = arp on/off; short = popup/screen) |
| 110 | PLAY/STOP |
| 111 | REC |
| 112 | SEQ |
| 113 | SCL tap (Scale screen) |

### Keys and raw physical-key edges

Notes on the FM-1's keyboard range go through Loom's existing note-to-track routing
(CH 1–4 → tracks 1–4, etc., per the current MIDI-in channel setting). In control-surface
mode the FM-1 also emits every physical key edge as **poly key pressure on channel 16**
(status `0xAF`, note `96 + keyIndex` for the 27 keys F3..G5 = notes 96–122, value `127`
press / `0` release), before the key's mapped performance notes. Loom's control-surface
implementation consumes this reserved message before MIDI-learn / aftertouch routing, so
it can map the 16 white keys (white place 0–15) and 11 black keys (black place 0–10)
without decoding CHRD/QNT/arp/octave/engine key transformations. While the raw key mapping
is active (Seq tab or a drum-engine track), Loom suppresses the FM-1's own track-mapped
note-ons and note-offs from the same surface source (and releases any surface notes held
across the switch) so the keys act as steps/drum pads rather than double-triggering notes.

### Mode handshake (SysEx)

Phone → FM-1 to enter/exit control-surface mode: the short vendor SysEx
`F0 7D 54 01 <mode> F7` (mode 1 = control surface, 0 = synth). The firmware accepts it
over USB-MIDI and updates the session mode; the persistent **MENU → MIDI → CTL SURFACE**
setting stores the boot state. The current Loom Android build does not send the SysEx yet;
use the MENU setting for hardware testing.

### XY pad behaviour (feature 1)

- Phone sends CC 20 (X) and CC 21 (Y) continuously while a finger is down; release snaps
  back to 64 (centre) for both. The selectable target pickers can instead send CC 74/71
  (engine cutoff/resonance), CC 76/77 (master filter/resonance), or any pair via the two
  axis pickers.
- The FM-1 maps CC 20 / 21 with the existing MIDI-learn (CC 20 → parameter, CC 21 →
  parameter); CC 76 / 77 are in the standard FM-1 CC map and need no mapping.

| Fixed FM-1 CC | Target |
|---|---|
| 74 | current engine cutoff / brightness (per track channel) |
| 71 | current engine resonance (per track channel) |
| 76 | master output filter: 64 = bypass, 0 = low-pass down, 127 = high-pass up (global) |
| 77 | master resonance 0–127 (global) |

## Test rig (browser emulator)

The workbench has a **MIDI LINK** panel under the device:

- **MIDI out** — pick a Web MIDI output. The emulator forwards the firmware's queued MIDI
  (`web_midi_out`: notes/CC/clock) plus the control-surface CCs/notes to it. On the Mac,
  point Loom's desktop build at the same virtual port (IAC). Loom Android cannot see the
  browser emulator directly (the emulator is not a BLE peripheral); use a BLE-MIDI
  controller or the USB-MIDI interface bridge described in `NEXT-SESSION.md`.
- **XY MOD pad** — drag to send CCs to the emulated FM-1 (via `web_midi`) and to the MIDI out.
  Defaults: X = CC 74 (cutoff), Y = CC 71 (resonance); set them to 20/21 for the reserved
  contract.
- **Control surface (FM-1 → app)** — when on, the emulator's buttons emit CC 102–112
  (plus CC 113 for an SCL tap), ALGO emits CC 30 track steps, SELECT emits CC 31 bank
  steps, PRESETS emits CC 32 step-bank steps, K1–K4 emit CC 22–25 (SCL held: 26–29),
  and the keys emit raw physical-key edges (poly pressure ch. 16 notes 96–122) plus
  chromatic notes F3 (53)..G5 (79), all to the MIDI out.

The **firmware side is implemented** behind `FELUCCA_CTL` (`firmware/src/panel.c`,
`ui_input.c`, `seq.c`, `voice.c`): with `ctl_surface` set, buttons emit CCs through `midi_out_event`,
ALGO emits relative track steps on CC 30, SELECT emits relative bank steps on CC 31, PRESETS
emits relative Seq step-bank steps on CC 32 (OCT− / OCT+ stay octave buttons and emit no CC),
an SCL tap emits CC 113 (press and release) while holding SCL with a knob keeps the shift bank,
physical key edges go out as raw poly-pressure channel-16 events (`seq_raw_key`) before their
notes, and the keys themselves are plain chromatic notes (F3 = 53 … G5 = 79 plus the octave
buttons) sent by `seq.c`; local QNT/scale, CHRD, transpose, SCL progressions and the FM-1
arpeggiator are bypassed in control-surface mode, so Loom Android owns the scale/arp behaviour
and its arpeggiator runs on the chromatic notes. The local synth is skipped for those notes.
In **control-surface mode the FM-1's internal sequencer is ignored** (recorded steps send no MIDI
OUT; Loom Android's sequencer is the only sequencer), while in normal mode sequencer steps also go
to MIDI OUT alongside the local synth. In control-surface mode SCL held is the
K1–K4 shift (`CC 26–29`) and does not open the FM-1 SCL layer or change FM-1 scales; a tap emits
CC 113 without changing the local bench state. The FM-1 display switches to a **LOOM CONTROL**
screen: the top cards show
`K1`–`K4` in cyan (matching Loom Android's knob labels) and `K1S`–`K4S` in lavender while SCL is held
(shift), the middle keeps the current FM-1 page's graph/panel (Seq, ARP and SCL/Scale pages show the
oscilloscope instead, since Loom Android owns those views), and the footer keeps the mapping hints
(`K1`–`K4 = LOOM KNOBS` / `K1S`–`K4S = LOOM SHIFT KNOBS`, `ALGO=TRACK SEL=BANK PRE=STEPS`). The FM-1's
physical keys still emit their raw physical-key edges on channel 16 before any chromatic note, so they
keep working as Loom's Seq step toggles / drum-voice selectors while the Seq pages are open. Loom parameter labels are not sent
over SysEx yet. In normal mode
the same generated notes also go to MIDI OUT while the local synth plays. Panic / mode changes
send the matching note-offs. The hardware trigger is the
persistent **MENU → MIDI → CTL SURFACE** row (applied
when the menu closes), plus the SysEx handshake above. The emulator's toggle sends
`{type:"ctl_surface"}` to the worklet, which calls `web_ctl_surface()` — so the emulator
exercises the real firmware path. The CC map above is the contract both sides share.

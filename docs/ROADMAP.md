# Loom FM-1 / Loom integration roadmap

Status: **active** — updated 2026-12-16.

Working test hardware now exists: a newer FM-1 with the UCUN UC25HQ80 flash
(`0xB36014`), `m-bootloader 2.4`, and the M-Flasher recoverable bootloader.
The original FM-1 was lost. The browser emulator plus macOS IAC remains the
primary development rig; the physical unit is used for hardware-only checks.

Related documents:

- [`ANDROID-INTEGRATION.md`](ANDROID-INTEGRATION.md) — architecture, CC map and test rig
- [`SAFETY-CHECKLIST.md`](SAFETY-CHECKLIST.md) — Loom update-loader validation items still open
- [`NEXT-SESSION.md`](NEXT-SESSION.md) — historical 2026-11-01 handoff (superseded by this file)
- [`../ROADMAP.md`](../ROADMAP.md) — archived pre-hardware roadmap and FUN11 notes

## Verified so far

- [x] Newer FM-1 hardware: flash ID `0xB36014` accepted, save/project data survives
      power-off, screen colour/greys acceptable, M-Flasher still detects download mode.
- [x] Browser emulator control-surface mode: K1–K4, SCL shift layer, bank arrows, all
      buttons including SEQ, transport, arp short/long, and Mac Loom highlights.
- [x] Mac desktop Loom CPU regression fixed (current build idles around 2%; old
      `/Applications` build was the culprit).
- [x] Android control-surface UI: Play drawer, K badges, Param/FX bank bar, FM-1 learn,
      Mappings/status, and FM-1 UI visibility setting.
- [x] Android XY pad: drag values and release-to-64; full-screen tap-to-open modal with
      side controls and close icon.
- [x] Android ↔ FM-1 over direct USB-C: Android sees the FM-1 MIDI device; live FM-1
      keys send notes into Android; Android XY pad sends CCs into FM-1.
- [x] Android XY pad → FM-1: fixed CC 74/71 moves cutoff/resonance and release returns
      to 64; contract CC 20/21 MIDI Learn (CC 20) works; unplug/replug reconnects
      automatically with no latency change or Refresh needed.
- [ ] Loom Android/macOS output-device selector: not present in these apps (only Loom Pi has one).
- [ ] USB audio hardware verification (v1.8.4.6): macOS has enumerated Felucca as an audio device;
      verify the playback output stream, control-surface pass-through, and USB sampling.
- [x] Physical FM-1 control surface (USB-C → Android Loom): MENU `CTL SURFACE` enters
      mode; notes and CCs arrive; K1–K4 control the active box; reassignments persist per
      bank; SELECT steps tracks via CC 30; every button/transport shortcut matches; booting in
      control-surface mode and reconnecting work automatically; no loopback/stuck notes.
- [ ] Hardware check: FM-1 ARP/sequencer/SCl chord notes drive Loom with the local synth muted;
      SCL held + K1–K4 shifts Loom knobs without editing FM-1 scales (OCT± stay octaves).
- [x] Param/FX coverage across the pre-assigned engine and pedal banks, except the
      accepted 5-band EQ slider limitation below. Default Param banks are voice-first: each
      oscillator/operator/drum voice is its own bank (Subtractive OSC 1/2/Sub, FM OP 1–6,
      FM Drum and Analog Drum voices), and the bank arrows move to the next voice before
      global boxes.
- [x] Buttons and transport match the emulator/firmware contract on macOS Loom.

## Remaining features

### P0 — Physical FM-1 control surface

- [x] Add a persistent hardware **MENU setting** to enter/leave control-surface mode
      (`MENU → MIDI → CTL SURFACE`; applied when the menu closes and at boot).
- [x] Add the **SysEx mode handshake** handler (`F0 7D 54 01 <mode> F7`) in firmware.
- [x] Emit **track-select CC 30** from the SELECT encoder when control-surface mode is on
      (relative around 64; Loom wraps previous / next track; OCT− / OCT+ stay octave buttons).
- [x] Control-surface **LOOM CONTROL** display: cyan `K1`–`K4` knob labels, switching to lavender
      `K1S`–`K4S` while SCL (shift) is held to match Loom Android; the middle keeps the current
      page's graph/panel and the footer keeps the mapping hints. Android parameter names are not
      sent yet (fallback labels).
- [ ] Send the SysEx handshake from Loom Android/desktop when connecting to an FM-1.
- [x] Verify on hardware: K1–K4 normal mappings, per-bank reassignment persistence,
      button mappings including SEQ, transport, SELECT track steps, boot persistence,
      and automatic reconnect.
- [ ] Verify on hardware: SCL-shifted K1S–K4S mappings, ARP short press vs hold, and
      control-surface notes/CCs over TRS MIDI.
- [ ] Document the hardware workflow, including how to exit control-surface mode.

### P1 — Loom Android integration

- [ ] Persist MIDI-learn overrides per engine/box/slot across app restarts.
- [ ] Decide whether to persist/auto-register the last mapping at startup; today the
      Play drawer shows `NO MAPPING` until PARAM or FX has been opened once.
- [ ] Test Android BLE-MIDI input with a real controller: notes, channel-10 drums,
      CC input into the control surface, and auto-reconnect.
- [x] **USB audio into the FM-1** (host → FM-1, UAC1 playback stream on EP4 OUT, stereo 44.1 kHz PCM16):
      the descriptors expose both the existing 44.1/48 kHz device→host capture stream and the new
      host→device playback stream. Firmware host tests cover the new descriptors (`usb_desc_test`,
      `uac_test`) and the sampling recorder (`usb_sample_test`).
- [x] **Control-surface mode = live pass-through only**: the audio ISR consumes the UAC OUT ring
      through a 16-tap / 256-phase polyphase FIR (44.1 kHz → 44.1176 kHz), scales by MASTER, applies
      the same master chain (DC block, LOWCUT/BASS+, limiter, soft clip) via a separate state, and
      mixes into the DAC path after the USB capture tap (no loopback to the host). The ring consumer
      keeps absolute frame positions (no 16-bit position wrap) and a slow fill controller trims the
      rate against clock drift. Sampling is refused/aborted while CTL SURFACE is ON.
- [x] **Non-control-surface mode = USB sampling only**: `MENU → AUDIO → USB SAMPLE` opens an overlay
      (slot select, overwrite confirm, REC/stop, meter, SAVE/discard). Incoming stereo 44.1 kHz is
      mixed to mono, decimated 2:1 to 22.05 kHz and IMA-ADPCM encoded into USR1–USR3 (one zone,
      C4 root, full keyboard, ~7.4 s per 80 KiB slot). Flash pages stream during capture; the USB
      OUT endpoint is polled during flash page-program waits; the slot header/CRC is written last
      on SAVE. Cancelled/failed takes leave the slot empty. Playback/chopping uses the existing
      SAMPLE / GRAIN / SLICE engines unchanged.
- [ ] **Verify USB audio on hardware**: host (macOS/Android) sees the FM-1 USB output; control-surface
      pass-through audio audible/stable on speaker and headphones; sampling from phone/computer produces
      valid USR slots, survives power cycle, and plays in SAMPLE/GRAIN/SLICE; level/clip meter and flash
      erase/program timing are acceptable. Test 48 kHz host behavior (host should resample to the fixed
      44.1 kHz playback stream).
- [x] **Loom Android output picker**: Settings → Interface → Audio Output lists Android's
      `AudioManager` outputs (System default, speaker, Bluetooth, USB/Felucca, …), persists the
      chosen device by type/product key, and routes Oboe output via `setDeviceId()` (restarting the
      stream on change; falls back to default if the device is unavailable). Users can send Loom
      audio to Felucca for FM-1 control-surface pass-through, or keep Loom audio on another output
      while the FM-1 remains the control surface.
- [ ] **Loom macOS output routing**: the macOS app still has no audio-output selector (only Loom Pi
      has one). Use macOS Sound output → Felucca for testing, or add a CoreAudio output-device
      picker modelled on the Android/Loom Pi work.
- [ ] Android → FM-1 over BLE or network/RTP-MIDI is not yet implemented; direct USB-C
      MIDI is verified above.
- [ ] Optionally expose vertical sliders to the control-surface registry (would let
      the 5-band EQ expose actual bands instead of only MIX).
- [ ] Decide whether the FM-1 UI visibility setting should also hide the Settings
      MIDI XY Pad section.

### P2 — Update loader and release safety

The new unit was flashed through M-Flasher (`M-Flasher 1.3`), which uses its own
loader. These Loom-loader checks remain unexercised:

- [ ] Install/update through Loom's own web installer on hardware and confirm the
      loader's red → green screens.
- [ ] Test an app-only update on the new unit, including slow flash erase/write waits.
- [ ] Interrupt an update mid-write → red `RECONNECT`; resume after replug; verify the
      unit drops to mask-ROM UBOOT after 30 s without a host.
- [ ] Corrupt/foreign package → solid red `FAILED` with nothing erased.
- [ ] Confirm loader size/register-access and ABI requirements remain unchanged.
- [ ] Decide what is published to `gh-pages`/public installers and provide checksums
      and recovery instructions.

### P3 — Longer term / deferred

- [ ] FM-1 BLE-MIDI: integrate the JieLi BT stack and expose a BLE peripheral path.
- [ ] Direct phone transport without a computer: USB-MIDI bridge or network/RTP-MIDI.
- [ ] Emulator test aids: optional latchable SCL for multi-control testing (hardware
      is required for real two-finger combos).
- [ ] Revisit the archived FUN11/SONG work in [`../ROADMAP.md`](../ROADMAP.md) once the
      integration work is complete.

## Visual changes backlog

Most FM-1 screens are inherited from upstream Felucca. Log visual issues and
polish items here as the latest Loom firmware and the Android control-surface
features are tested. Items will be filled in incrementally.

| Area | Screen / element | Issue or desired change | Priority | Status |
|---|---|---|---|---|
| FM-1 firmware | Felucca-inherited screens — general review | Pending testing walkthrough | — | Open |
| FM-1 firmware | New-panel colour/gamma check | Colours and greys verified acceptable; slight washed-out effect too subtle to matter | Low | Verified |
| Android Loom | FM-1 control-surface UI — general review | Pending visual review while testing | — | Open |
| Android Loom | Play drawer, Param/FX bank bar, K-badges, XY modal | Verified layouts; log any remaining polish here | — | Open |

## Test matrix

### Mac desktop + emulator

- [x] `./gradlew :composeApp:testDebugUnitTest :composeApp:compileKotlinDesktop`
- [x] Emulator → IAC → Loom: banks, button matrix, SEQ, ARP short/long, learn.
- [ ] Loom XY pad → emulator with control surface off + emulator In = IAC.
- [ ] Generic MIDI learn with a non-reserved CC; confirm reserved CCs 22–30 / 102–112
      are consumed only while FM-1 UI is visible.
- [ ] Recheck CPU/memory after an extended playback session.

### Android

- [x] Build/install debug APK; drawer, bank bar, K badges, toggle, and XY modal.
- [x] FM-1 UI toggle off → drawer/bars/badges hidden; survives restart; CC range released.
- [x] XY drag values update and release returns to 64.
- [x] Direct USB-C: Android sees FM-1; FM-1 live keys send notes to Android; Android
      XY pad controls FM-1 over fixed CC 74/71 and MIDI-learned CC 20; USB replug
      reconnects automatically.
- [x] FM-1 control surface over USB-C: notes, CCs, banks, buttons, restart/reconnect.
- [x] No loopback/stuck note reproduced with MIDI enabled in both directions.
- [ ] USB audio into FM-1: host sees UAC playback device; control-surface pass-through; non-control-surface sampling into USR slots and playback.
- [ ] FM-1 control surface over BLE-MIDI on a physical controller/device.
- [ ] Note input regression: channel-10 pads, ghost-note filter, BLE reconnect.
- [ ] Audio output routing to FM-1 USB device: OS-level routing works without app changes; in-app
      selection exists only in Loom Pi, not Loom Android/macOS.
- [x] FM-1 arpeggiator, chord progression and strum notes emit USB MIDI note-out in control-surface
      mode (through `seq.c seq_note_on/seq_note_off`; local synth skipped) so Loom plays those
      generated notes. In control-surface mode the FM-1 sequencer's recorded steps are ignored
      (no MIDI OUT; Loom Android owns sequencing). In normal mode sequencer steps also emit MIDI
      out alongside the local synth. Panic / stop / mode changes send matching note-offs.
- [ ] Map the FM-1 sequencer controls to Loom Android's sequencer (or mirror the FM-1 pattern
      over baked into parameters); all FM-1 step/knob/transport controls have Loom counterparts
      but the protocol/UI mapping is a larger feature.

### FM-1 hardware

- [x] New-chip build boots, saves projects across power cycle, screen acceptable.
- [x] M-Flasher recognizes the unit and download mode works.
- [x] Hardware control-surface trigger (MENU), SysEx handler, hardware CC 30; boot mode
      persistence and reconnect verified through Android Loom.
- [ ] Loom loader red/green and interrupt/recovery checks listed under P2.
- [ ] SCL + knob combos, ARP short/long timing, and TRS MIDI on hardware.
- [ ] Hardware USB audio checks listed under P1 (pass-through + sampling).

## Accepted decisions / known limitations

- Two MIDI-learn paths remain: standard Loom MIDI Learn and **FM-1 MIDI LEARN**.
  FM-1 CCs 22–30/102–112 are reserved for the control-surface layer.
- The 5-band EQ exposes only its addressable knob (MIX); its vertical sliders are not
  currently mapped. Accepted as a minor limitation.
- SAVE opens the project save dialog (via Settings); it does not bypass Settings.
- The browser emulator accepts only one pointer at a time, so SCL + knob combos need
  hardware.
- Control-surface tempo sync is not automatic; Loom follows emulator MIDI clock only if
  Clock In is enabled and the emulator sends clock.
- The first Android USB-MIDI connection/reconnect can take a few seconds while Android
  enumerates the device; after that response is immediate.
- FM-1 BLE-MIDI remains a separate, larger firmware project.
- USB audio OUT is fixed at 44.1 kHz stereo PCM16; hosts that prefer 48 kHz must resample.
- USB sampling overwrites the target user slot after explicit confirmation; it has no trim/audition
  step yet, and cancelled/failed takes leave that slot empty.
- USB pass-through takes precedence in control-surface mode; sampling is disabled there.

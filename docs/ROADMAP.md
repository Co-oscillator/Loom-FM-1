# Loom FM-1 / Loom integration roadmap

Status: **active** — updated 2026-12-15.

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
- [x] Param/FX coverage across the pre-assigned engine and pedal banks, except the
      accepted 5-band EQ slider limitation below.
- [x] Buttons and transport match the emulator/firmware contract on macOS Loom.

## Remaining features

### P0 — Physical FM-1 control surface

- [x] Add a persistent hardware **MENU setting** to enter/leave control-surface mode
      (`MENU → MIDI → CTL SURFACE`; applied when the menu closes and at boot).
- [x] Add the **SysEx mode handshake** handler (`F0 7D 54 01 <mode> F7`) in firmware.
- [x] Emit **bank CC 30** from the SELECT encoder when control-surface mode is on.
- [ ] Send the SysEx handshake from Loom Android/desktop when connecting to an FM-1.
- [ ] Verify on hardware: K1–K4 normal and SCL-shifted mappings, the 2×2 knob layout,
      ARP short press vs hold, button mappings including SEQ, transport, and CC 30.
- [ ] Verify control-surface notes and button/knob CCs over USB-MIDI and TRS MIDI.
- [ ] Document the hardware workflow, including how to exit control-surface mode.

### P1 — Loom Android integration

- [ ] Persist MIDI-learn overrides per engine/box/slot across app restarts.
- [ ] Decide whether to persist/auto-register the last mapping at startup; today the
      Play drawer shows `NO MAPPING` until PARAM or FX has been opened once.
- [ ] Test Android BLE-MIDI input with a real controller: notes, channel-10 drums,
      CC input into the control surface, and auto-reconnect.
- [ ] Android FM-1 audio path: `Oboe setDeviceId()` for the FM-1 USB audio device and
      an output override in Settings.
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
- [ ] FM-1 control surface over BLE-MIDI on a physical controller/device.
- [ ] Note input regression: channel-10 pads, ghost-note filter, BLE reconnect.
- [ ] Audio output routing if/when the USB audio path is implemented.
- [ ] Investigate FM-1 stuck note during Android loopback test; retest with a non-MIDI
      Loom track selected and FM-1 Mute Out on (before treating as firmware bug).
- [ ] Decide whether FM-1 sequencer playback should also emit USB MIDI note-out
      (currently only live keys/chord keys do).

### FM-1 hardware

- [x] New-chip build boots, saves projects across power cycle, screen acceptable.
- [x] M-Flasher recognizes the unit and download mode works.
- [ ] Hardware control-surface trigger (MENU + SysEx), hardware CC 30.
- [ ] Loom loader red/green and interrupt/recovery checks listed under P2.
- [ ] SCL + knob combos and timed long-press gestures.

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
- FM-1 BLE-MIDI remains a separate, larger firmware project.

# Switch Blade — SMK-37 virtual testing

Use the existing full-chip emulator rather than the SMKSYNTH application-specific
WebAssembly API. The SMKSYNTH panel/engine uses its own sim_* exports, patch bank,
and UI state; replacing just obervave-voice.wasm cannot run Switch Blade.

- SMKSYNTH reference (GPL-3.0): https://github.com/4t59m4f784-creator/SMKSYNTH/tree/646125d66eb83f9ede89b0a6d2d0cc42137597ee/web/simulator
- Existing full SMK hardware emulator (MIT): https://github.com/joakimeriksson/fm1-emu
- Run locally in browser: https://joakimeriksson.github.io/fm1-emu/smk37/
- Developer documentation: https://joakimeriksson.github.io/fm1-emu/dev/

No fork of the emulator is necessary: its Open .fwsc control loads local binaries
unchanged, with no physical device attached. We are not copying the SMKSYNTH
synthesis engine, preset banks or its app-specific API. Preserve upstream credits.

## Package build (WIP, intentionally blocked)

Board-specific region table, app slot, loader flags and identities were added.
The physical firmware compile-time stop is still present. These commands describe
the intended build after completing and auditing the remaining port work:
```sh
./build.sh --board smk37 --model pro
./build.sh --board smk37 --model elite
```
Expected outputs: build/switchblade-smk37-pro.fwsc and
build/switchblade-smk37-elite.fwsc. Neither file exists as a verified artifact yet.

Once the first candidate exists, open it locally in the browser emulator. For an
HTTPS-hosted candidate with CORS enabled, the upstream emulator also accepts a
package query parameter; see its developer documentation. Do not use an installer
or connect a physical device to test this candidate.

## Acceptance checks
1. Boot and confirm LCD shows Switch Blade rather than SMKSYNTH.
2. Verify all 37 keys, velocity, note-off, all 18 buttons and eight encoders.
3. Move each fader and wheel; check four parts, modulation and note releases.
4. Verify GLOBAL scene pads 1–16, sequencer and BEAT-Z.
5. Save/reboot/reload virtual patches and scenes, verify the original firmware
   behavior and audio. Run the existing FM-1 regression suite as well.
6. Use emulator headless screenshots/audio tests as documented by upstream.
   The emulator does not prove actual board timings or physical USB/TRS output.

Run `python3 tests/smk37_package_test.py` for a synthetic geometry/marker check.
Test added, not yet executed in the current environment. No target build or
emulator run of Switch Blade has been completed.

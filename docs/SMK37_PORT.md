# CFswitchblade — SMK-37 port (WIP, not flashable)

Base: `7d39856de51f8ef91deedc39f97d9408e083c48a` (Switch Blade 2.0).
Target: M-VAVE SMK-37 Pro first; Elite must use a separately identified package. FM-1 remains default.

## Implemented in this commit

- Imported GPL-3.0-only SMK input HAL from [genkigenki/Felucca](https://github.com/genkigenki/Felucca/blob/smk37/firmware/hal/smk_input.h), preserving copyright and author attribution. Not yet wired to the app.
- Added board selector, alternate panel defaults and validation limits with isolated panel magic.
- Allocated all 24 active A/B objects, including 16 scenes, and added an exhaustive host test. The two retired object IDs remain invalid. Storage allocation is selected only under BOARD_SMK37.
- Added an explicit compile-time stop for the incomplete SMK application. No SMK binary should be installed from this revision.

## Controls proposed

Preserve the existing rack UI and DSP engines. K1 master, K2 select, K3 algorithm, K4 presets, K5–K8 existing four performance knobs. Faders 1–4: part volumes, with takeover only on movement. Pads: 16 scenes on GLOBAL, steps on SEQ, BEAT-Z triggers when applicable. Piano keys play all 37 notes with velocity in playing modes, with outer-key events routed through normal chord/latch/note-off handling. On GLOBAL preserve the live FX on white keys and mutes/fills on black keys; decide pad/scene focus interaction explicitly. Pitch/mod wheels: selected-part bend/modulation. Keep the reference physical button map; adapt labels and button loops to 18 physical buttons.

## Flash design (addresses end-exclusive)

| Purpose | Range |
|---|---|
| Settings, 4 projects, 2 user preset banks, autosave (A/B) | 0x9D000–0xAD000 |
| Reserved owner record | 0xAF000–0xB0000 |
| OTA staging and update record | 0xBB000–0xC0000 |
| Bluetooth and factory trim — NEVER WRITE | 0xC0000–0xC2000 |
| 16 scenes (32 sectors) | 0xC2000–0xE2000 |
| Stock USRFLASH marker sector, special erase-only path | 0xEA000–0xEB000 |
| Stock resources — NEVER WRITE | 0xF4000–0xFE000 |
| Device key — NEVER WRITE | 0xFF000–0x100000 |

The scene allocation intentionally reuses stock USRFLASH, including stock controller presets: make a complete per-unit backup and implement the upstream stock-marker invalidation before any scene write. Stock rollback rebuilds mapping, not personal presets. Preserve factory calibration and Bluetooth. Implement an owner tag before first custom store use and verify all erase/reset/backup/restore paths; never bypass the RAM driver guard. Scene/object format and A/B semantics remain unchanged.

## Remaining implementation and release gates

1. Use the GPL reference commits from [Felucca smk37](https://github.com/genkigenki/Felucca/tree/smk37), resolving differences manually against Switch Blade 2.0, not wholesale replacing its files. Reference hardware facts: [FM-1 community wiki](https://github.com/fm1-dev/wiki/blob/master/docs/SMK-37.md).
2. Wire input HAL, audit master ADC, timing, input struct, boot combinations, LED code and LCD/SPI sharing. Integrate 37-key velocity, pads, faders, pitch/mod and MIDI OUT (TRS IN disabled on SMK because PH8 is a matrix row).
3. Integrate flash guards, JEDEC 0xEB6014, plain XIP base 0x9D000, owner record, marker release, app/loader separately audited ranges and every storage call site.
4. Port OTA app and loader, package region table, linker app slot, model-specific identities, Python/web installers including resume model checks and stock rollback. Do not ship factory ROMs or device dumps.
5. Only remove the SMK compile-time stop after all above are implemented. Compare FM-1 app, loader and package hashes against same-day baseline; run host suite and compare pre-existing UI failures. Run dedicated tests:
   `cc -std=c11 -Wall -Wextra -Werror tests/smk37_storage_map_test.c -o /tmp/smkmap && /tmp/smkmap`
6. Build with JieLi toolchain, check RAM/pool and flash budgets, test package parsing and disallowed writes, then test on backed-up real Pro and Elite units before publishing a release. No device flashing without owner approval.

This is a source-only starting point, not a verified firmware or an installer. Existing GPL notices and upstream credits remain applicable.


## Second integration commit

- Retained the original Switch Blade name and attribution; the repository name stays CFswitchblade to avoid breaking links.
- Ported LCD pin multiplexing, SPI1 pad LED transport and LED animation compatibility from Felucca reference commit `b67312cd25bd01b097ed69388b83e86bd8449365`, and selected SMK input in the app with the FM-1 RX driver disabled.
- Added the SMK JEDEC allowlist, model default, RAM-driver application range guards, correct plain XIP start, and verified marker invalidation in the storage write path. The loader remains deliberately unsupported on SMK; current app guard remains in place.
- Expanded the host map test to check all 256 flash sectors against program and erase policies, marker erase-only semantics, and range crossings.
- Remaining: audit owner record and every flash/OTA caller, complete loader and package identity support, input/velocity and UI, MIDI OUT, build and hardware validation. No tested target firmware exists.

## Third integration commit — controls

- Physical-button dispatch and calibration cover all 18 buttons; page release mask is 32-bit on SMK only. Encoder calibration covers all eight but reserves K1 for master. FM-1 retains its original mask size.
- Separate SMK LED rendering reuses existing musical state and sends pad frames between LCD transfers; pads still mirror legacy white keys (including GLOBAL FX, not independent scenes yet).
- Measured strike velocity is used for the middle 27 logical notes, including pads. Factory trim is read only. Faders control four part levels after ADC settling and physical movement.
- Remaining: ten outer keys, independent scene pad events, wheel routing, MIDI OUT, OTA/loader/installer, full host and target regression. Do not remove the target compile guard yet.
- Source review only; no target compiler available.

## Fourth integration commit — outer keys

- Added separate chord ownership for ten outer physical keys, preserving 27 legacy logical slots for the UI. Outer keys use the existing scale, chord, velocity, selected-part, arpeggiator and note-off paths. The SMK arp owner encoding is widened to 6 key bits; FM-1 remains unchanged. Queue reconciliation covers missing releases and track changes. Outer keys are silent in GLOBAL, NAME and other non-playing modes.
- Actual host check: the exact Git blobs for smk37_storage_map.h (cd89fee8c38396ddd34e8eccc6e41c009d3c64cd) and smk37_storage_map_test.c (4cc71db3d746f8531d8461b8e860fae3a31e9f30) were recovered and compiled with cc -std=c11 -Wall -Wextra -Werror -fsanitize=undefined,address; test exited successfully, covering 256 sectors. This is NOT a target firmware build or audio/controls regression.
- Pending real-device validation and full build, including wheel/MIDI OUT, independent scene pads and OTA. Compile guard remains.

## Fifth integration commit — wheels and source-order correction

- Fixed KB_OWNER_COUNT definition before its first use in seq.c. Added local +/-2-semitone pitch bend separate from incoming MIDI, selected-part routing, calibrated wheel ranges and movement-based mod wheel CC1. Mod wheel is queued for USB MIDI OUT through the existing path; pitch bend output and physical TRS TX are still pending. Calibration assumes pitch wheel at rest on boot. No target build or physical validation yet.

## Sixth integration commit — independent GLOBAL scene pads

- Pad hits in GLOBAL are separated from keybed notes and choose scenes 1–16, row-major (top 1–8, bottom 9–16). The original scene highlight, queued recall, empty-slot and GLO-jump rules are used; the keyboard still triggers live FX/mutes. Scene pads display current green, queued amber blink, highlighted blue, filled dim blue, empty dark. Held notes from a previous pad layout release normally; duplicate pad owners release only on the last owner. No target compile/physical validation yet.

## Seventh integration commit — OTA and loader flash isolation

- Staging moved to 0xBB000 and model-specific update record name; SMK uses a separate custom-loader marker. Reject the FM-1/official full-flash loader on SMK. Loader may program only app sectors 0x4000–0x9CFFF, erase verified record sectors only in 0xAD000–0xBFFFF except 0xAF000, and never write calibration, scenes, stock marker or device key. The loader verifies JEDEC ID and decrypted PRCT/BTIF/USRTRIM geometry before writing. Test extended to the separate loader policy.
- The record window intentionally preserves the custom object allocation. Stock first-install recovery must validate actual SPL record placement and may require a safe migration path if stock used one of those sectors. The host still needs exact model validation (including resume), and the build must pass BOARD_SMK37 to loader assembly as well as C. Pro/Elite stock rollback and official-loader replacement are not yet validated. The compile guard stays in place; no SMK package released.

The extended 256-sector app/loader policy test passed under cc -std=c11 -Wall -Wextra -Werror -fsanitize=undefined,address after correcting a GCC parentheses warning. Verified source Git blobs: map cff8d076cc56472bb3c89361595a7f052f84885b, test 6f3842400edc9dd2f39dd999bc46bfc87eba958c. No target build or recovery test was run.

## Virtual test route

Use the existing MIT-licensed fm1-emu full-chip SMK emulator with the eventual Switch Blade .fwsc, instead of duplicating SMKSYNTH's firmware-specific UI. Board-aware package/build configuration and synthetic package test added. See [SMK37_VIRTUAL.md](SMK37_VIRTUAL.md). The physical compile guard is unchanged; no package or virtual run yet.

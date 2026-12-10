# Status

## To do: week of 7 December 2026

1. **Windows builds ([#20](https://github.com/chrissotraidis/annepad/pull/20)).** They wait on PadMint publishing its Windows IDO, binutils, Rabbitizer and asm-processor builds, which is Chris's decision (decision 2 in PadMint's [REMAINING.md](https://github.com/chrissotraidis/padmint/blob/main/docs/REMAINING.md)).
2. **Issue #2 rental detail / Brock gym crash ([#2](https://github.com/chrissotraidis/annepad/issues/2)).** Root-caused in `N64ModernRuntime/librecomp/src/overlays.cpp` (`s_frag_live_range[id]` wiping disjoint live `id=0xEF` double-buffered model slots plus shared-alias / synthetic data-context gaps). Fixed in `patches/n64-modern-runtime/multi-instance-fragment-eviction.patch` and verified by `scripts/test-fragment-eviction.sh` against the real `overlays.cpp` runtime; live ROM / physical iOS Brock rental-detail verification remains required before closing #2.

## Preview 4 diagnostic qualification — 19 September 2026

Build 4 adds a bounded local crash/memory report and **Share Diagnostics** for
[issue #2](https://github.com/chrissotraidis/annepad/issues/2). Device Release
build/app audit and the Simulator fault/relaunch/privacy/export tests pass.
Source verification now rejects extra edits inside patched runtime/renderer
files. No upstream upgrade, save migration or speculative gameplay fix is
included. Physical/reporter battle acceptance and complete source modernization
remain open; see [modernization](MODERNIZATION.md) and [diagnostics](DIAGNOSTICS.md).

The historical acceptance records below apply to their named builds.


Updated: 2026-08-18 CEST

## Preview 3 controller lifecycle result

AnnePad uses SDL2 2.32.10 and owns four `SDL_GameController` handles directly
in the PokémonStadiumRecomp runner. The prior implementation treated a non-null
handle as permanently valid and did not reconcile controller add/remove/remap
events or foreground resume. A removal missed during controller sleep or app
backgrounding could therefore leave stale player-1 ownership, preserve held
input, and assign a returning controller incorrectly.

Preview 3 adds a focused instance-ID slot reconciliation helper. It retains
valid ownership, closes detached or identity-mismatched handles, assigns a sole
returning controller to player 1, places additional controllers in the next
free eligible slot, and ensures gameplay and rumble read only an attached handle.
Reconciliation runs at startup, relevant SDL controller events, foreground
resume, and once per second while active; it does not restart SDL or alter
controller mappings, touch layouts, or preferences.

Deterministic regression coverage passes for a missed removal with held buttons,
sticks, and triggers; neutral input after release; sole return to player 1;
additional assignment to player 2; preservation of the unaffected player when
one of two controllers changes; foreground reconciliation; and launcher slot
eligibility. Repository tests, maintained-patch reconstruction, native macOS,
ROM-free Release Simulator, signed arm64 iPhoneOS, unsigned app/IPA audits, and
two byte-identical package passes all pass.

The signed 0.1.0 build 3 app was installed in place on an attached 12.9-inch
iPad Pro (6th generation) under the existing
`com.chrissotraidis.annepad` identity. The app found the preserved game data,
loaded the Transfer Pak ROM/save, initialized CoreAudio and Metal, initialized
the recomp runtime, and logged startup and foreground controller reconciliation.
Separate pre-install backup and final readback proved the game ROM copies,
Stadium saves/backups, Transfer Pak ROM/save, launcher configuration, and
AnnePad preferences byte-identical. `rom.cfg` changed only its stale data-
container UUID to the current preserved container path required by the runtime.

No physical controller was available during this pass. Bluetooth, wired,
natural-sleep/wake, held-input release on real hardware, full mapping, and
two-controller slot acceptance remain open and are not inferred from build,
install, console, or deterministic test evidence.

## Current state

Research, locked source reconstruction, host-tool compilation, matching ROM
reconstruction, AOT generation, the native macOS runtime gate, and the static
iOS core-separation and iPad Simulator first-frame gates are complete. A
ROM-free unsigned arm64 iPhoneOS app and release-optimized unsigned IPA now
build, pass their static artifact audits, and reproduce from an isolated clean
source snapshot. Native first-run ROM setup, touch-only battle completion, and
atomic save/lifecycle recovery have Simulator evidence. A live rerun on
2026-08-01 found the retained build process stable and frame-advancing across a
short sample and one background/foreground cycle, but also confirmed that its
touch overlay was a bespoke approximation rather than an adaptation of the
preferred HarkinianPad mechanism. The corrected HarkinianPad-derived low-grip
layout now builds, installs, accepts touch navigation, survives a short
background/foreground cycle, and keeps the editor functional on the iPad
Simulator. A fresh visual audit nevertheless found that the shipping overlay
still rendered those mechanisms as generic gray circles, used noisy prefixed
direction labels, and normalized the phone targets below HarkinianPad's accepted
point sizes. The corrected presentation now uses HarkinianPad's accepted phone
target sizes and one right-side Z, N64 color hierarchy, shoulder pills, short
arrow labels, protected analog stick, and 70–150% per-control resizing. Fresh
iPhone and iPad Simulator captures show the complete unclipped overlay, Start
and relocated Z route through the live game, and the editor/reset path remains
functional. A follow-up phone audit moved the stick and right-hand controls
into the black landscape side rails and replaced the wide always-visible
ROM/layout strip with one 44-point utility button. Its native action sheet,
layout editor, and delayed ROM-manager route all passed visibly on iPhone and
iPad Simulators. Physical ergonomic quality is not yet accepted. The retained `-O0` validation build was
confirmed too slow for playability. The separate `-O2` Simulator core and
Release app are now complete,
audited, installed, and smoke-tested. They bring title/menu scenes close to the
game's 30 Hz cadence, but an extended full-resolution attract/battle capture
still averaged 21.83 presents/s across 80 one-second windows where the game
reported a 30 Hz VI rate, including 34 windows below 20 presents/s. A maintained
RT64 descriptor-state cache now skips provably identical Metal argument-buffer
writes. In a follow-up run spanning intro, Game Pak Check, menus, and rental
battle setup, 117 30 Hz VI windows averaged 23.40 presents/s and 20 fell below
20 presents/s. That is a useful reduction in Simulator stalls, but not
performance acceptance. A fresh audit then ruled out internal resolution as the
leading cause: a full-screen 1x RT64 internal-resolution run was visibly more
pixelated and did not improve cadence over the default 3x path. The same audit
found active upstream reverse-engineering probes and a per-clear Metal
depth-state allocation/leak. The clear-state cache now builds and renders.
Ninety-six diagnostic hook sites now compile out of Release while six
correctness hooks remain; targeted runtime lines fell to zero, but a 29-window
title/attract sample still averaged 23.31 presents/s. This confirms that logging
was not the leading FPS cause. The subsequent descriptor-batched source measured
90 post-startup automatic title/attract windows at 29.96 presents/s mean (27.66
minimum, 31.09 maximum), with none below 20 and only one below 28. That accepts
this Simulator path's cadence. A subsequent controlled Battle Now sample began
with the first selected move and spanned two complete animated turns through
the third decision: 154 one-second windows averaged 29.47 presents/s with a
29.96 median, 4.32 minimum, and 31.94 maximum; two were below 20, ten below 28,
and 144 at least 28. This closes the generic sustained Simulator battle-slowdown
claim. A matched entry/steady CPU sample and a 38.625-second, 1,151-frame video
audit then found only three 0.260–0.268-second near-unchanged runs, all at black
scene cuts or the fainted-Pokémon hold rather than a moving-scene freeze.
Physical-iPad performance remains open.
Simulator/device app builds now always invoke the
incremental AOT core build so regenerated source cannot link a stale archive.
Touch quick-tap retention now uses independent atomic lifetimes per button;
deterministic tests cover overlap, expiry, Z clearing, and lifecycle clearing,
and the rebuilt Release app accepted quick Start navigation in Simulator. A
complete corrected-overlay rerun then selected Squirtle/Pikachu/Bulbasaur,
resolved all six rentals through the explicit `LOSE` result, and returned to
the main selection menu using touch only. A subsequent game-specific control
audit removed the inherited persistent Z latch: Stadium's sustained inspection
chords use L/R, while its Z paths are edge-triggered cancel/reset actions. The
source-consistent Release app then built, installed, rendered two advancing
attract scenes, and remained alive through a 12-second live sample. Its
380,988,632-byte executable hashes to
`19bcd1cfef6f0fbaaac31acb046128baa748f87e5e231853de4a4c960b57b540`.
After three earlier Simulator UI-control attachment timeouts, a fresh sanctioned
UI session attached to the dedicated iPhone 16 Pro Simulator. Direct taps on
the current clean build's START, A, and D-left controls advanced title -> Game
Pak Check -> main selection, then moved the selection to Battle Now and entered
its one-player setup. PID 52349 remained alive and no AnnePad crash report was
present. A follow-up Gallery run then gave each disputed control an observable
game action: three separate Z taps cycled the lower display through gold
nameplate, blue nameplate, hidden, and back to gold; L opened the background
selector; and R entered the telephoto close-up. PID 53536 remained alive with
no crash report. This closes current-iPhone quick-Z and independent L/R touch
routing. A touch-only Battle Now run then selected Pikachu/Squirtle/Bulbasaur,
reached Pikachu versus Meowth, opened move selection, and captured held R
revealing Thunderbolt/Quick Attack/Swift/Thunder Wave plus PP/type data. R
release hid the assignments again, and L returned to the strategy screen. The
pre-battle simultaneous R-plus-selection data chord remains open rather than
being inferred from independent or single-held-button actions.
Physical-device runtime acceptance remains externally gated.
One iPhone Simulator launch then aborted on RT64's workload thread when a
transient 11,098-pixel render target exceeded that Metal device's 8,192-pixel
texture limit. The crash is renderer-side, not touch-side. RT64's maintained
iOS sizing clamp now matches the 8,192 limit; the rebuilt Release app completed
a continuous 60-second title/attract/battle run with framebuffer logging and no
new crash report. This closes the reproduced failure mode for the Simulator
candidate. A later 180-second Release soak on both iPhone 16 Pro and iPad Pro
11-inch (M4), iOS 18.5 Simulators kept the same process alive across foreground,
Settings background, and restored foreground intervals, with no new AnnePad
crash report. Physical-device acceptance remains open.
AnnePad now builds as a native arm64 `.app`, renders through Metal, outputs
CoreAudio, accepts keyboard input through the normalized N64 path, persists its
game save, and has completed a full rental battle through an explicit result.

The leading game foundation is `mstan/PokemonStadiumRecomp` at
`de27b7b8481630d41fc7fb913dbd02572d421efd`. The leading Apple architecture
reference is BearBirdPad; HarkinianPad is the preferred touch/Apple interaction
reference while remaining secondary for the static-recomp architecture. The
selected direct-Metal RT64 lineage now has
both macOS runtime proof and a native iOS Simulator frame under maintained
patches.

## Proven

- The user-supplied 32 MiB `.v64` file normalizes to Pokémon Stadium (US) 1.0
  MD5 `ed1378bc12115f71209a77844965ba50`.
- The Mac has Xcode 26.6, CMake 4.4.0, Ninja 1.13.2, Apple Silicon, iOS 18.5 and
  26.5 Simulator runtimes, and available iPhone/iPad simulators.
- The upstream game code, disassembly, runtime, renderer, N64Recomp pin, Apple
  reference ports, release metadata, forks, branches, and issue history were
  inspected at exact commits recorded in `REPOSITORY-INVENTORY.md`.
- BearBirdPad demonstrates the required high-level static-recomp Apple pipeline:
  host code generation, Metal renderer, native iOS shell, user ROM import,
  touch, saves, lifecycle, and deterministic IPA packaging.
- HarkinianPad demonstrates a reusable normalized touch/file/lifecycle design,
  although it is not a static-recomp codebase.
- Exact source revisions are materialized with disabled push URLs and verified
  against `dependencies.lock.json`.
- Native arm64 `N64Recomp` and `RSPRecomp` host tools build and pass architecture
  checks.
- The pinned decomp rebuilds a byte-identical ROM with MD5
  `ed1378bc12115f71209a77844965ba50` on macOS.
- N64Recomp generated 1,006 AOT files. The relative-path manifest SHA-256 is
  `cfb9d1e10d30a43ed2b3f9be439842e2bb7a6ae557ee75f38a9c24fdbfda57d2`.
- `./scripts/build-macos.sh` produces
  `build-macos/AnnePad.app/Contents/MacOS/AnnePad`, a Mach-O arm64 executable
  with SHA-256
  `0eb8b5fbb009b4dc46b13525b0a5d13b8ce9373879ff849d73981d75831941e7`.
- The native bundle uses a real SDL Metal view/CAMetalLayer and keeps macOS
  event/controller polling on the Cocoa main thread.
- A full Battle Now rental match was played from team selection through all six
  knockouts and the explicit `LOSE`/`WIN` result screen. Evidence:
  `evidence/m1-macos-rental-battle-result.png` (SHA-256
  `05f87fae577307221ec12392ddb67ebe1587820fd424c5c82d0ee4c273a07f4d`).
- The run exercised rendered menus and battle animations, CoreAudio at 48 kHz,
  held and short-tap keyboard input, in-battle switching, and result-state
  transitions without a crash.
- `build-macos/saves/pokestadium.us.1.0.bin` and its backup were created, the
  app relaunched to a correct title frame, and App-menu Quit returned exit 0.
- `./scripts/build-ios-core.sh simulator` and `./scripts/build-ios-core.sh
  device` produce arm64 archives for the complete AOT game, `librecomp`,
  `ultramodern`, and the AnnePad core profile under their respective Apple SDKs.
- The strict mobile build graph contains no LiveRecomp or sljit target/artifact
  and its undefined-symbol audit rejects `dlopen`, `dlclose`, `dlsym`, and Apple
  JIT cache-control entry points. The 933 MiB AOT archive SHA-256 is
  `6113f6032877a0e65b7f3ed430de94c9c0322e6ac8c540c260ebbe979cd75305`.
- `./scripts/build-ios-simulator.sh validation` produces a ROM-free native arm64
  iPhoneSimulator app. Its earlier executable SHA-256 is
  `d78061dc29b2e0d91185224e7934d436f7e29c96c6ca53b57d663fc3966c4301`.
- The app was installed on an iPad Pro 11-inch (M4) Simulator running iOS 18.5.
  A private normalized ROM was supplied only through the app data container;
  Metal initialized and rendered the live opening/title sequence. Computer Use
  evidence: `evidence/m3-ios-simulator-first-frame.png` (SHA-256
  `d4cef5ac2512b97e51418db0eb0189387e5d57d854e65c71a7b288dcb672b30a`).
- Home/background followed by tapping AnnePad again returned to an upright live
  frame in the Simulator. This is a smoke check, not the later adverse-lifecycle
  acceptance gate.
- `./scripts/build-ios-device.sh` produces
  `build-ios-app-device/Release/AnnePad.app`, a ROM-free, unsigned, 816 MiB
  native iPhoneOS bundle. Its executable is Mach-O arm64 with `platform IOS`,
  minimum iOS 16.0, SDK 26.5, and SHA-256
  `d97a33ba3159d5caac45c5cb9a5d62fb7b479374d2a060ee45e5589c22be2c29`.
  It links only Apple system frameworks/libraries, including Metal, audio, and
  weak GameController/CoreHaptics; no ROM-format file exists in the bundle.
- The iPhoneOS static core passed the no-dynamic-code archive audit. Its hashes
  are `11e404d5...` (AnnePad core), `16b541c4...` (validation AOT game),
  `e36cdd1b...` (`librecomp`), and `a78f39c6...` (`ultramodern`).
- The retained native UIKit touch layer exposes all N64 controls, handles
  independent simultaneous touches, and supports
  move/resize/opacity/hide/reset with separate phone/tablet persistence. A full
  three-on-three rental battle was
  completed using touch only from team selection through the explicit `LOSE`
  result. Evidence: `evidence/m5-ios-touch-rental-battle-result.png` (SHA-256
  `5054e4799b43b0b825eaa3094b89cae31fc39aa32fc70081df7017522fda3572`).
  That proof does not accept its ergonomics. The corrected candidate replaces
  its generic defaults with HarkinianPad-derived, physically accepted low-grip
  phone/tablet geometry, adds pressed-state feedback and lifecycle-safe input
  clearing, and keeps AnnePad's direct analog N64 input bridge.
  It builds and runs on the iPad Simulator; touch navigation, editor/reset, and
  one background/foreground cycle passed. The overlay is now edge-constrained
  to the live UIKit host rather than relying on an initial frame: three timed
  screenshots across a portrait-origin cold boot retained correct landscape
  geometry where the prior build intermittently clipped controls off both
  edges. The corrected overlay subsequently completed a
  separate full rental battle using Squirtle/Pikachu/Bulbasaur against
  Psyduck/Oddish/Meowth, reached the explicit `LOSE` result, and returned to
  the main selection menu. Evidence:
  `evidence/m5-ios-touch-rental-battle-corrected-result.png` (SHA-256
  `1b931d2d684884fdac983086a4ddb4a439c7d868d1ba1e4a7da9d07bb449b0f3`).
  Game-specific research subsequently removed persistent Z latching while
  retaining normal touch-down hold and short-tap delivery. A fresh exact-source
  Simulator smoke passed; direct revised-control gestures and physical-device
  acceptance remain required.
- A fresh touch presentation audit replaced the generic gray/debug-like layer
  without changing AnnePad's proven direct-analog or independent-touch path.
  iPhone targets now match the accepted 116-point stick, 52-point face,
  44-point D/shoulder, and 40-point C sizes. Both form factors use one right-side
  Z in the A/B/Z cluster, N64 colors, shoulder pills, compact arrows, unified
  native utility and editor surfaces, an unhideable stick, and 70–150% default-
  relative resizing. The iPad and iPhone Release Simulator builds rendered the
  final layouts and accepted visible touch input. Phone defaults now place the
  stick and face clusters primarily in the black landscape side rails; the
  single utility button opens native ROM-management or layout-editing actions
  without leaving a debug-like strip over gameplay.
- A temporary source-local counter at RT64's actual Metal swap-chain present
  call measured the validation candidate on the iPad Pro 11-inch (M4), iOS
  18.5. In the title/attract path it reached the scene's observed 30 Hz ceiling
  briefly but commonly delivered 3-17 presents/s, with other one-second samples
  in the high teens and twenties. The probe was removed after collection and
  the locked source tree again passes verification. This proves that the user's
  visible slowdown was real for this artifact; it does not establish release
  device performance because the measured AOT core was deliberately `-O0`.
- Simulator release builds are now first-class: `build-ios-core.sh simulator
  release` produces a separate `-O2` core, and `build-ios-simulator.sh` defaults
  to that optimized product. The complete arm64 iPhoneSimulator release core
  passed the no-dynamic-code audit. Archive SHA-256 values are
  `739c584e9288ab997b39e235ee138f8ed65f4b1c40a47fdc3321c4b54a0b41ca`
  (AnnePad core),
  `c3e38dfc6e8b454ed4ba9c70d0c4b9797da44cf789a70400e79eace04507c784`
  (AOT game),
  `f3f964d4006be20857d402083b94b54a7ab16dabc0bef7a7be2da5d31d575a76`
  (`librecomp`), and
  `2fe6acd7e4f91add2b19bd467d16138b5fabbc14609cdf9da327b3bb1589f440`
  (`ultramodern`). The clean Release Simulator executable is arm64,
  `platform IOSSIMULATOR`, minimum iOS 16.0, profile-marked `release`, ROM-free,
  and hashes to
  `0e4b09eb2fab410351c8cdee071fceecfa9cad6e0876fe32a6bd6013cc28a50f`.
- The optimized app installed over the existing private ROM/save state and
  visibly rendered full-resolution title, menu, and battle-attract scenes.
  A/Start touch navigation, editor resize/reset/done, and Home/resume passed.
  A temporary present counter was then removed and exact-source verification
  passed. A live five-second process sample identified synchronous
  `MTLSimDriver` descriptor/XPC work as the dominant non-idle sampled path;
  that is Simulator evidence and does not predict physical iPad performance.
- RT64 now caches each descriptor entry's resource, sampler, buffer offset, and
  range type and returns before re-encoding identical state. The optimized
  follow-up recorded 117 one-second 30 Hz VI windows at a 23.40 presents/s mean
  (12.74 minimum, 30.83 maximum), with 20 below 20 and 22 at or above 28. A
  diagnostic-free rebuild then visibly rendered the animated intro at full
  size and accepted Start touch into Game Pak Check. A fresh sample still found
  changing descriptor writes in the dominant Simulator Metal/XPC path, so this
  is retained as a bounded improvement rather than claimed as a complete fix.
- A follow-up batches contiguous dirty descriptor entries immediately before
  draw/dispatch and skips clean descriptor sets. In the exact-source 12-second
  attract sample, the RT64 workload thread spent 3,928 of 6,849 samples waiting
  on its command fence and 265 waiting on its mutex; the prior repeated
  single-entry setter hotspot was replaced by bulk `setBuffers`/`setTextures`
  calls. A temporary present probe then measured 90 post-startup automatic
  title/attract windows at 29.96 presents/s mean (27.66 minimum, 31.09 maximum),
  with zero below 20, one below 28, and 89 at or above 28. The probe was removed,
  maintained-source verification passed, and the official Release Simulator
  build and launch passed. A later controlled two-turn Battle Now sample used
  the same actual present call for 154 windows: 29.47 mean, 29.96 median, 4.32
  minimum, 31.94 maximum, two below 20, ten below 28, and 144 at or above 28.
  This accepts sustained Simulator battle cadence while preserving two real
  transition hitches and the physical-iPad gate.
- On 2026-08-02 the exact 380,988,632-byte Release Simulator executable
  `19bcd1cf...b540` relaunched on the iPad Pro 11-inch (M4), advanced from its
  transient launch card to the animated title path, and remained alive for 45
  seconds. The captures differ, no AnnePad crash report exists in the preceding
  three days, and current logs show active Metal/audio initialization rather
  than termination. This is a crash/freeze smoke, not FPS acceptance.
- The post-probe clean relink is also 380,988,632 bytes, has SHA-256
  `4206a896...3ef2`, contains no probe marker, visibly reaches the animated title,
  and stayed alive for a 20-second smoke. Its byte hash differs from the earlier
  source-verified relink despite identical verified source and size; Simulator
  executable byte reproducibility is therefore not claimed. The UUID-free device
  executable and canonical IPA manifest remain the package reproducibility gate.
- On an iPhone 16 Pro Simulator, a cold launch with no ROM presents an upright
  native setup screen. The document picker imported the user's local `.v64`,
  normalized and validated it to the exact 32 MiB supported image, stored it
  privately with backup exclusion/file protection, and launched the game.
  Remove and replacement flows were also exercised. Evidence:
  `evidence/m6-ios-native-rom-setup.png` (SHA-256
  `7cd68193c5849d0d4f60631f35d0a9554bf51f9682c57a22dc60e930350ac01f`).
- The current clean Release app was then installed over that preserved iPhone
  Simulator state. The install migrated the container UUID while retaining the
  private 32 MiB ROM and matching 131,072-byte primary/backup saves. The app
  visibly advanced from a battle-attract scene to the title screen, remained
  alive for 45 seconds, terminated, relaunched to the title, and stayed alive
  for another 25 seconds. The migrated container remained stable across relaunch,
  both save hashes stayed `b5a41c37...2260`, and no AnnePad crash report appeared.
- Foregrounding the Simulator Settings app then sent AnnePad through recorded
  UIKit deactivation/background events without killing PID 51134. Returning to
  AnnePad reactivated the same PID, restored the live rendered title and phone
  overlay, and preserved the exact save hash. The save modification time advanced
  during the transition, directly confirming the background flush path ran.
- A later current-build lock/unlock smoke sent PID 60409 through recorded UIKit
  deactivation/background and reactivation events. Unlock returned to the same
  process and an upright live title. The matching 131,072-byte primary/backup
  saves retained SHA-256 `85781ca6...c7a`; Start then reached Game Pak Check and
  remained there four seconds later, with no repeated or stuck input.
- Save commits now serialize snapshots, rotate a backup, atomically replace the
  primary, flush on background/termination and before file swaps, validate exact
  sizes, quarantine corrupt primaries, and restore valid backups. Simulator
  background/foreground returned to a live upright frame; deliberate corruption
  of the isolated Simulator primary recovered from backup and preserved the
  3,100-byte corrupt input as `.corrupt`. Evidence:
  `evidence/m7-ios-resume-after-background.png` (SHA-256
  `5d213cbd88c7e8441d5c788ff1ab137b13c4f41a423e1e36681b0671d31ac03f`).
- Recovery primary and backup were each exactly 131,072 bytes with SHA-256
  `b5a41c3758763bbec72769fab4a2533bf2db0b6312d93d25a695f9e4b9e02260`;
  the quarantined injected file hashed to
  `aff563c400119e53f69fd4e91d55c956b60bc9851cd7ac9bbc67efa107fdca4e`.
- The release bundle now includes original AnnePad icons, an Apple privacy
  manifest, and third-party notices, while excluding the unused desktop
  launcher fonts, cartridge art, and box art. The current validation-profile
  executable is arm64 iPhoneOS, unsigned, ROM-free, and hashes to
  `9e89d4bd1a75a2d7b2760616cdee3bd4f10166532fe46e1f8cd6f4989b8d400d`.
- The separate `-O2` release core passed its no-dynamic-code audit. Its four
  archive SHA-256 values are `3c416883...` (AnnePad core), `3794071a...`
  (AOT game), `8535ef7c...` (`librecomp`), and `8325b873...`
  (`ultramodern`).
- `./scripts/package-ios.sh` produced the audited ROM-free unsigned candidate.
  Its current arm64 iPhoneOS executable is 378,197,336 bytes, has no linker UUID,
  and has SHA-256
  `a97b86428340bb5b3350ef60a2ce7e7cdb8ee5e571d2a1fb7fbf312fcbafc6cf`.
  Release pins the shipping audio bridge/smoothing values and makes the
  synthesized-PCM and legacy-queue diagnostic rings validation-only, removing
  819,200 bytes of static ring storage plus per-buffer PCM metric/mutex work.
  The 380,985,336-byte Release Simulator executable hashes to `34d43550...3f67`;
  it installed over the preserved container, rendered the animated intro, and
  accepted Start through the visible overlay.
  Unsigned builds deliberately link with `-reproducible,-no_uuid`; signed
  builds retain the normal UUID for symbolication. Release builds compile out
  validation-only audio capture/synthetic hooks, `aspMain` capture/replay and
  reference-oracle sources, Ares worker, debug server/port, turbo override,
  environment autoboot, and the unavailable-transport log. The app audit
  rejects their markers and avoids `pipefail`/SIGPIPE false negatives.
- Two local package passes produced different raw ZIP hashes, as expected from
  archive timestamps, but the exact same 8-file sorted path/size/content
  manifest. Its SHA-256 is
  `4b7ef2d779aae1146db401c982c724e16e56b3d8786f0e655628af45a0af21fd`.
  Their raw ZIP SHA-256 values are `4591e3f7...826c3` and
  `c88b9428...e68bc`; timestamp variance makes those raw hashes
  non-authoritative. The prior no-hardlink isolated clone of exact published
  source commit `f5b0048b7bd9b38a262f9ef0f516e2a3dae3dfd5` then passed the
  complete fetch, ROM reconstruction, AOT generation, native macOS, Simulator,
  optimized device, app, package, audit, and repository verifier for this
  predecessor. It reproduced the 378,195,736-byte executable SHA-256
  `86be9fe47c51abfa72203b71575638e8cc3c67f37f60cee04357b5476834689d`
  and exact `d5c26978...c8f5` manifest. Its non-authoritative raw ZIP SHA-256
  was `4e6f99e2...46994`; the dependency-lock SHA-256 was
  `aff563c400119e53f69fd4e91d55c956b60bc9851cd7ac9bbc67efa107fdca4e`.
  Sanitized ignored evidence is retained at `logs/clean-checkout-latest/`.
  The bundle contains only the executable, compiled icons/catalog, metadata,
  privacy manifest, and notices; it has no ROM, save, desktop artwork,
  provisioning profile, signature, unexpected dylib, or local developer path.
- The current published candidate at exact commit
  `ceffab4e269e87ba4768cc2a4555eaf73e09f2f4` also passed the complete
  no-hardlink isolated verifier. It reproduced the 378,197,336-byte executable
  SHA-256
  `a97b86428340bb5b3350ef60a2ce7e7cdb8ee5e571d2a1fb7fbf312fcbafc6cf`
  and canonical manifest SHA-256
  `4b7ef2d779aae1146db401c982c724e16e56b3d8786f0e655628af45a0af21fd`.
  Its non-authoritative raw ZIP SHA-256 was
  `f09613ea4e1eb01bb423cb72efa3af6b4ab7b4ec537f05daaec479ccfd86cdf6`.
- The annotated local-acceptance tag points to
  `325fda592129e715a69a4973237ac076b4f0ae6e`. Its delta from the fully
  reproduced candidate above contains only documentation and the Simulator
  soak harness; game, app, patch, dependency-lock, and packaging sources are
  unchanged. A fresh no-hardlink checkout of the exact tag re-fetched and
  verified every pin and patch, reconstructed the ROM, regenerated the 1,006
  AOT files, rebuilt native macOS, and rebuilt/audited the Release Simulator
  core, pinned SDL dependency, and app. The duplicate iPhoneOS AOT pass was
  stopped after those gates because the unchanged device/package source is
  already covered by the complete `ceffab4...f2f4` reproduction above.
- Default `package-ios.sh` now rebuilds the canonical device Release app before
  auditing and archiving. The previous missing-only condition was reproduced
  packaging the stale pre-overlay-fix binary; `--no-build` is now the sole
  explicit reuse path. A rebuilt pass and an independent `--no-build` pass had
  different raw ZIP hashes but the same canonical manifest above.
- The audited 71-file source/document baseline and later release-hardening
  checkpoint (`ee4f1af8...77f2`) are committed on `main` and backed up to the
  private GitHub repository. Local `HEAD` and `origin/main` are compared after
  each push; ignored ROM, generated, build, artifact, log, and signing material
  is not published.

## Not yet proven

- The official Windows v0.4.6 executable has not run on this Mac; no compatible
  Windows runtime is installed.
- The exact dependency graph used to build upstream v0.4.6 is not published.
- Physical controller proof and signed iPhone installation do not exist. Signed
  iPad installation and meaningful boot pass, but do not imply controller,
  touch, audio-route, thermal, or gameplay acceptance.
- Real-speaker audio, lock/unlock, interruptions/routes, thermal performance,
  and a touch-only battle on physical hardware remain open.
- Optimized iOS Simulator frame pacing previously remained below acceptance in
  heavy scenes. The pre-cache run averaged 21.83 presents/s across 80 30 Hz
  VI windows, with 34 below 20. Descriptor-state caching improved a follow-up
  path to 23.40 across 117 windows, with 20 below 20. Descriptor batching removed
  the repeated single-entry setter hotspot and a later 90-window automatic
  title/attract run averaged 29.96 with no window below 20. The later controlled
  two-turn battle averaged 29.47 across 154 windows, with two below 20 and 144
  at or above 28. Sustained Simulator battle cadence is accepted, but rare
  transition hitches and physical-device measurement remain open.
  Physical iPad evidence is still required before treating any remaining
  Simulator Metal/XPC overhead as a device release blocker.
- The 2026-08-02 host snapshot had no attached device or signing assets. The
  2026-08-18 pass rediscovered an attached iPad and valid local development
  signing, then completed a signed in-place install and preservation readback.
- Release now compiles 96 upstream diagnostic hook sites and their argument
  evaluation out while retaining six correctness hooks. Targeted probe output
  is zero. Release also removes the two audio diagnostic rings and pins the
  proven bridge/smoothing values. The retained iOS renderer configuration is
  now classified: the native stub fixes fullscreen, 1x display scaling, and no
  MSAA, while RT64 configuration-file loading is disabled and no renderer menu
  is exposed.
- App Store compatibility and redistribution of unlicensed upstream components
  are not established.
- High-cost replay, capture, oracle, debug-server, turbo, autoboot, and audio-ring
  release surfaces are removed. Release now also compiles out the runtime and
  scheduler trace rings/recorders, removing 7,536,688 bytes of zero-fill static
  storage plus per-event trace work; the app audit rejects their exported
  symbols. The retained renderer defaults are fixed and classified as described
  above.

## Known regressions

An upright cold-launch/setup flow is proven on iPhone Simulator. A 2026-08-02
iPhone 16 Pro Simulator matrix passed from portrait and both supported landscape
origins: the portrait-origin launch selected landscape before the first
inspected frame, both landscape origins remained upright, Start responded after
each relaunch, and a saved Z-size edit survived rotation into the opposite
landscape before the defaults were restored. On iPad, two earlier
portrait-origin cold boots rotated to landscape without manual intervention;
the second exposed transient stale overlay bounds during startup. Constraining
all four overlay edges to the live UIKit host removed that clipping across three
timed startup screenshots. The prior Simulator orientation regressions are not
currently reproducible, but physical-device orientation remains untested. The
desktop window close action returns from gameplay to the launcher by design;
App-menu Quit exits cleanly.

## Current targets

- Host tools: macOS arm64 command-line executables.
- Reference runtime: macOS arm64 native app bundle (passing).
- Passing runtime targets: arm64 iOS Simulator on iPhone 16 Pro and iPad Pro
  11-inch (M4), iOS 18.5.
- Compiling target: arm64 iPhoneOS unsigned app (passing).
- Packaging target: release-optimized arm64 iPhoneOS app and audited unsigned
  IPA (passing and reproduced exactly from the isolated clean snapshot).
- Passing device target: signed arm64 iPhoneOS app installed and meaningfully
  booted on a physical iPad, with protected data preserved.
- External targets: signed physical iPhone runtime and physical-controller
  acceptance on both iPhone and iPad.

## Next concrete task

The locally accepted checkpoint, repeatable Simulator soak harness, and public-
facing project documentation are published. No further speculative renderer
rewrite or unguided Simulator iteration is justified by the current evidence.

Install the reproduced candidate on a physical iPhone when one is available.
Run the controller, real-speaker,
interruption/route, lock/unlock, thermal, sustained-battle, orientation,
ergonomics, and true-multitouch matrix, including R-plus-selection. Keep public
redistribution blocked on license review.

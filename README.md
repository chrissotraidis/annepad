# AnnePad

<p align="center">
  <img src="apple/app/Assets.xcassets/AppIcon.appiconset/AppIcon-1024.png" width="128" height="128" alt="AnnePad app icon">
</p>

<p align="center">
  <img alt="iOS and iPadOS 16+" src="https://img.shields.io/badge/iOS%20%2F%20iPadOS-16%2B-0A84FF?logo=apple">
  <img alt="Apple Silicon Mac app" src="https://img.shields.io/badge/macOS-Apple%20Silicon-0A84FF?logo=apple">
  <img alt="RT64 on Metal" src="https://img.shields.io/badge/renderer-RT64%20on%20Metal-5E5CE6">
  <img alt="Statically recompiled game code" src="https://img.shields.io/badge/game%20code-static%20recompilation-FF9F0A">
  <img alt="Developer preview" src="https://img.shields.io/badge/status-developer%20preview-FFD60A">
  <img alt="Game data not included" src="https://img.shields.io/badge/game%20data-not%20included-FF453A">
  <a href="https://github.com/chrissotraidis/padmint"><img alt="Build AnnePad with PadMint" src="https://img.shields.io/badge/PadMint-build%20your%20own-3EB489"></a>
  <a href="https://discord.gg/xwHfUD2bxW"><img alt="Join the AnnePad Discord" src="https://img.shields.io/badge/Discord-Join%20the%20community-5865F2?logo=discord&amp;logoColor=white"></a>
</p>

**Pokémon Stadium on iPhone, iPad and Apple Silicon Mac, running statically recompiled game code as native arm64 with Metal rendering.**
AnnePad brings touch controls, Files-based setup and persistent saves to
Pokémon Stadium. Supply your own Pokémon Stadium (US) 1.0 ROM.

AnnePad packages the [Pokémon Stadium recompilation project](https://github.com/mstan/PokemonStadiumRecomp)
as a native Apple app. That project uses N64Recomp to turn the game's code into
C, which is compiled ahead of time and runs on N64ModernRuntime with the RT64
renderer on Metal. AnnePad provides the Apple shell, ROM setup, a landscape
touch controller you can customize or hide, lifecycle handling and saves. This
repository holds the Apple integration and build scripts. No ROM, save,
extracted Nintendo asset, signing identity or provisioning profile is included.
The built executable contains translated game logic, while ROM files and
extracted resources stay private. See the
[legal and asset boundaries](docs/LEGAL-AND-ASSET-BOUNDARIES.md).

> [!NOTE]
> **AI disclosure:** AnnePad uses substantial AI assistance for code, tests,
> documentation, debugging and maintenance. Some support replies and maintenance
> tasks are automated. There is no audited percentage of AI-generated code.
> Build, test and device records describe what was checked. This disclosure
> concerns AnnePad's workflow, not the authorship of its upstream projects.

<a id="get-started"></a>
## Get AnnePad

Releases publish no app, because AnnePad contains code translated from the
game. Each release holds only a PadMint recipe and checksums, and
[PadMint](https://github.com/chrissotraidis/padmint) makes your own copy from
your own ROM.

You need an Apple Silicon Mac with Xcode, [Homebrew](https://brew.sh), and your
own Pokémon Stadium (US) 1.0 ROM as `.z64`, `.v64` or `.n64`. For iPhone or
iPad you also need AltStore Classic, SideStore or Sideloadly. Once, in Terminal:

```sh
xcodebuild -downloadComponent MetalToolchain
brew install cmake ninja mips-linux-gnu-binutils jq ripgrep
```

1. Download [PadMint](https://github.com/chrissotraidis/padmint/releases/latest),
   unzip it and double-click `PadMint.command`.
2. Choose AnnePad and pick your Pokémon Stadium (US) ROM. PadMint builds AnnePad
   from this repository's [latest release](https://github.com/chrissotraidis/annepad/releases/latest).
3. For **iPhone or iPad**, PadMint saves an unsigned IPA in your Downloads
   folder. Install it with your sideloading tool, open AnnePad, choose **Choose
   ROM** and select the same ROM in Files.
4. For **This Mac** (PadMint 0.5.5 or newer, plus `brew install sdl2`), PadMint
   saves `AnnePad.app`. Open it and choose your ROM with **Change ROM**.

Either copy contains code translated from your ROM. It is yours alone, so never
share it.

**Updating:** run PadMint again for the newer release and install the new copy
over the old one with the same tool and Apple ID, and your saves stay.
Uninstalling removes the imported ROM and saves.

**No Mac?** Building AnnePad needs an Apple Silicon Mac today. AnnePad reads
your own ROM while it builds, so it can't use GitHub's Mac the way some other
ports do, because that would mean uploading your game file. A Windows build is
in progress, and [PadMint's Windows list](https://github.com/chrissotraidis/padmint/blob/main/docs/WINDOWS.md)
shows where it stands.

### First launch

AnnePad never downloads game data.

1. Launch the app in landscape.
2. Choose **Choose ROM** on the native setup screen.
3. Select your legal Pokémon Stadium (US) 1.0 dump from Files.
4. AnnePad validates its size and hash, normalizes the byte order, and stores a
   private protected copy in the app container.
5. After **Verified. Starting Pokémon Stadium…**, the native game begins.

The in-game utility button keeps **Replace ROM**, **Remove ROM**, and **Edit
Touch Layout** reachable without placing a permanent settings strip over
gameplay.

## Current status

AnnePad 0.2.6 (build 11) is the current release. It adds the multi-instance
fragment eviction fix for rental detail views ([#26](https://github.com/chrissotraidis/annepad/pull/26))
and the single-script Windows ROM-to-module builder ([#20](https://github.com/chrissotraidis/annepad/pull/20)).
In November 2026, 0.2.5 was installed over the previous build on an iPad Pro,
with saves kept, and played on a 1280×720 TV with a controller.

Earlier builds were signed, installed and played on a physical iPad. Files
import, Metal rendering, touch gameplay, the settings and layout editors,
resolution changes, saves, relaunch and in-place updates all passed on that
hardware.

| Area | Current result |
|---|---|
| Native runtime | Static AOT arm64 game code, with no general emulator wrapper, JIT, TCC, LiveRecomp, or runtime plugin loading in iOS builds |
| Rendering | Direct Metal RT64 path on macOS, iPhone/iPad Simulator, and physical iPad |
| Gameplay | Complete rental battles on native macOS and touch-only Simulator. The signed iPad build boots and plays through touch |
| Performance | Automatic title/attract averages 29.96 presents/s. A controlled two-turn battle averages 29.47 presents/s against the game's 30 Hz cadence |
| Touch | Analog stick, D-pad, A/B/Z, C buttons, shoulders, Start, pressed feedback, safe areas, and persistent customization |
| ROM setup | Native Files picker, exact US 1.0 validation, normalization, replacement, and removal |
| Saves | Serialized snapshots, atomic replacement, backup rotation, corrupt-primary quarantine and recovery, background flush, and relaunch persistence |
| Controllers | SDL2 ownership is reconciled across disconnect, reconnect, remap, and foreground resume. Deterministic tests pass, and hands-on hardware acceptance remains open |
| Packaging | ROM-free arm64 iPhoneOS app and unsigned IPA with deterministic content manifest and fail-closed audit |

Still open:

- Physical-controller, headphone and Bluetooth audio, interruption, thermal and
  full iPhone acceptance.
- The Brock-gym battle crash in [issue #2](https://github.com/chrissotraidis/annepad/issues/2).
  The fragment eviction fix landed in [#26](https://github.com/chrissotraidis/annepad/pull/26)
  and passes its runtime regression test; live ROM and physical iOS
  verification remain open before closing the issue.
- The foundational upstream project is archived. AnnePad still prepares its
  pinned source with patches, and a maintained-source conversion and complete
  release-source delivery are pending ([modernization record](docs/MODERNIZATION.md)).

See [status](docs/STATUS.md), [testing](docs/TESTING.md) and the
[release checklist](docs/RELEASE-CHECKLIST.md).

## Frequently asked questions

<details>
<summary><strong>Where is the IPA?</strong></summary>

There is no public IPA. The app contains code translated from the game, so
PadMint builds your own from your ROM on an Apple Silicon Mac. See
[Get AnnePad](#get-started).

</details>

<details>
<summary><strong>Is AnnePad an emulator?</strong></summary>

No. AnnePad uses static recompilation: generated C code is compiled ahead of
time into the native arm64 application. The iOS build audit rejects dynamic
recompilers, JIT-related facilities, and general runtime plugin loading.

</details>

<details>
<summary><strong>Does this repository include Pokémon Stadium?</strong></summary>

No. You must provide your own legally obtained Pokémon Stadium (US) 1.0 ROM.
Do not open issues requesting game data or download links.

</details>

<details>
<summary><strong>Which ROM do I need?</strong></summary>

Pokémon Stadium (US) 1.0 only. The normalized ROM is 32 MiB with MD5
`ed1378bc12115f71209a77844965ba50`. AnnePad accepts `.z64`, `.v64` and `.n64`
byte orders and verifies the exact revision before use. Other revisions and
other games aren't supported.

</details>

<details>
<summary><strong>Is the game playable?</strong></summary>

Yes. Native macOS completed a full rental battle, iPad Simulator completed a
separate full rental battle using touch only, and the signed build has been
installed and played on a physical iPad. The broader controller, audio-route,
iPhone, and device matrix remains incomplete.

</details>

<details>
<summary><strong>How do the touch controls work?</strong></summary>

The left side has a protected analog stick and a compact D-pad. The right side
has A, B, Z, four C buttons, Start, L and R. On a phone the main controls sit in
the landscape side rails to keep the game visible, and on a tablet they use a
wider two-handed layout. **Edit Touch Layout** moves, resizes, hides or resets
each control while the game runs, with global opacity and separate phone and
tablet layouts. Hold R to reveal battle move assignments. See
[controls](docs/CONTROLS.md).

</details>

<details>
<summary><strong>Do physical controllers work?</strong></summary>

The SDL2 controller path feeds the normalized N64 input path, and touch
controls can be hidden while you use a controller. Stale-handle and
player-slot ownership after disconnect, reconnect and foreground resume have
deterministic regression coverage. The real-iPhone and real-iPad controller
matrix hasn't been completed yet, so hardware support isn't claimed as
accepted.

</details>

## Report a problem

If AnnePad crashed, relaunch it, open the in-game utility menu and choose
**Share Diagnostics** (also on the ROM setup screen). Attach
**AnnePad-Diagnostics.txt** to an
[issue](https://github.com/chrissotraidis/annepad/issues) with your device and
OS version, the AnnePad version, what you were doing and which team you
picked. Nothing uploads automatically. See [sharing a crash diagnostic](docs/DIAGNOSTICS.md).

Never send ROMs, saves, Transfer Pak data, certificates or provisioning
profiles.

## Build and contribute

Development uses an Apple Silicon Mac with Xcode, CMake, Ninja, Git, Python
and MIPS GNU binutils, plus room for the generated AOT source. In a clean
checkout:

```sh
./scripts/check-prerequisites.sh
./scripts/fetch-sources.sh
./scripts/prepare-game.sh --rom /absolute/path/to/your-game.v64
./scripts/build-host-tools.sh
./scripts/generate-game.sh --rom /absolute/path/to/your-game.v64
./scripts/build-ios-simulator.sh
```

Generated sources, ROMs, saves and build output stay in ignored folders.

[Build instructions](docs/BUILDING.md) · [Architecture](docs/ARCHITECTURE.md) ·
[Testing](docs/TESTING.md) · [Modernization record](docs/MODERNIZATION.md) ·
[Release checklist](docs/RELEASE-CHECKLIST.md)

## Community and support

[Join the Discord](https://discord.gg/xwHfUD2bxW) for help and news. It is one
community for AnnePad and its sibling projects, such as KartPad, BlueWake and
MeleePad. Ask about setup, building with PadMint and installing, share how it
runs on your device, and hear about new releases first.

Found a bug? [Open an issue](https://github.com/chrissotraidis/annepad/issues)
with your device, its OS version and the steps that led to it.

## License

AnnePad's own code is released under the [GNU GPL v3](LICENSE). Each upstream
component keeps its own copyright and license, and some pinned upstream
components have no repository-level license grant, so the license doesn't
extend to them or to any game content. See the scoped [legal and asset
boundaries](docs/LEGAL-AND-ASSET-BOUNDARIES.md).

AnnePad builds on PokémonStadiumRecomp, the Pokémon Stadium decompilation work,
N64Recomp, N64ModernRuntime, RT64, SDL, and their contributors. Each project
retains its own copyright and license. AnnePad does not relicense upstream or
reverse-engineered material and does not conceal its origin.

## Legal

AnnePad is an unofficial, fan-made project. It is not affiliated with, endorsed
by, or sponsored by Nintendo. Pokémon and related names are trademarks of
Nintendo, Creatures Inc. and GAME FREAK inc. This repository contains no game
data, ROMs, or extracted assets. To use it, you need your own legally obtained
copy of the game, and you build it yourself on your own machine. Please don't
share game files or builds made from them.

Before sharing source, screenshots, or a binary, follow the
[legal and asset boundaries](docs/LEGAL-AND-ASSET-BOUNDARIES.md) and the
[release checklist](docs/RELEASE-CHECKLIST.md).

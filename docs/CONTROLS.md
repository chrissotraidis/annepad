# Pokémon Stadium controls

Updated: 2026-08-02 16:26 CDT

This is the game-specific input contract for AnnePad's touch design. It covers
Pokémon Stadium (US) 1.0, not the superficially similar controls of Zelda or
later Pokémon games.

## Core battle and menu behavior

| Input | Stadium behavior relevant to touch |
| --- | --- |
| D-pad | Primary cursor and list navigation. |
| Control Stick | Used where the game requests analogue input, especially some Kids Club games. |
| A | Confirm; battle; select assigned Pokémon; several minigame actions. |
| B | Cancel; choose/change an assigned Pokémon in battle. |
| C buttons | Choose assigned moves or Pokémon; mode-specific actions. |
| L | Page/list navigation; cancel/back in battle selection; Gallery background selection. |
| R | Page/list navigation; hold to reveal hidden battle assignments; use with an assigned Pokémon button to inspect its data; Gallery telephoto. |
| Z | Not a documented battle combo button. Normal presses reset/cycle a few mode-specific states; holding it accelerates one generic list-scroll helper. |
| Start | Start/pause or battle forfeit where the current mode allows it. |

The original instruction booklet documents the actual battle chord: hold R and
press the assigned button of a Pokémon to inspect its data. The running US 1.0
battle UI labels L as Cancel and R as Check; holding R reveals the hidden move
assignments and releasing it hides them again. The booklet does not assign Z a
battle chord.

An exhaustive audit of controller bit `0x2000` in the pinned decomp found four
direct Z action sites plus one aggregate "any button" mask:

- one `buttonDown` read accelerates a generic list helper;
- one `buttonPressed` read cycles a three-state display;
- one `buttonPressed` read resets mode state;
- one `buttonPressed` read toggles a debug state in `miniUnkControls`; and
- one mask includes Z with every face/shoulder button only to wake an input
  state, not as a chord.

No condition combines Z with another gameplay button. Kids Club's documented
controls use the D-pad/stick, A/B, or alternating L/R depending on the minigame;
persistent Z is not part of its normal controls. This means AnnePad must retain
ordinary finger-down Z holding for the list-speed path, but a Zelda-style
tap-to-toggle latch would add behavior Stadium does not request.

### The reported Z + C-Up + C-Right cheat

One player-written 2000 GameFAQs guide claims that pressing Z, C-Up, and
C-Right together after an attack makes it miss. That claim is not in the
official instruction booklet, is absent from GameFAQs' curated Stadium cheat
list, and is not implemented by the pinned US 1.0 program:

- the exact combination is controller mask `0x2009`, which does not occur in
  the matching decompilation;
- `BTN_Z` is never combined with another named button in a condition;
- every raw controller sample is normalized into `buttonDown` and
  `buttonPressed` in `controller.c`; no alternate raw-button reader bypasses
  the audited sites; and
- each actual Z read has the independent behavior listed above, none of which
  changes attack accuracy or battle RNG.

The old claim is therefore treated as uncorroborated folklore, not a control
requirement. AnnePad nevertheless preserves simultaneous Z + C-Up + C-Right
input through ordinary multitouch, so a future reproducible discovery would
not require a persistent Z toggle.

The real documented holds and chords are different: hold R and press an
assigned Pokémon button to inspect it; hold L and R while pressing Start to
re-center an N64 stick; and some Kids Club games require holding A or
alternating L/R. AnnePad keeps normal hold semantics for every button and adds
only bounded shoulder-tap grace to make the R inspection chord practical on a
touchscreen.

Sources:

- [Pokémon Stadium instruction booklet](https://manualzz.com/doc/24022192/nintendo-64-game-pak-pok%C3%A9mon-stadium-instruction-booklet)
- [GameFAQs player guide containing the uncorroborated Z claim](https://gamefaqs.gamespot.com/n64/198312-pokemon-stadium/faqs/7083)
- [GameFAQs curated Pokémon Stadium cheats](https://gamefaqs.gamespot.com/n64/198312-pokemon-stadium/cheats)
- `ref/harkinianpad/docs/customizable-touch-controls.md`
- `external/sources/PokemonStadiumRecomp/disasm/src/controller.c`
- `external/sources/PokemonStadiumRecomp/disasm/src/controller.h`
- `external/sources/PokemonStadiumRecomp/disasm/src/2E460.c`
- `external/sources/PokemonStadiumRecomp/disasm/src/fragments/15/fragment15_14CA70.c`
- `external/sources/PokemonStadiumRecomp/disasm/src/fragments/19/fragment19.c`
- `external/sources/PokemonStadiumRecomp/disasm/src/fragments/62/fragment62_2F74E0.c`

## HarkinianPad adaptation boundary

AnnePad uses HarkinianPad as the requested starting point for its low-grip
iPhone/iPad geometry, safe-area-normalized layouts, per-control customization,
multitouch ownership, visible pressed state, and cancellation on lifecycle or
management transitions. It keeps AnnePad's direct analogue N64 snapshot bridge
instead of HarkinianPad's synthetic-key path so stick magnitude is preserved.
The presentation also adopts HarkinianPad's accepted phone target sizes, N64
color hierarchy, shoulder pills, protected stick, default-relative editor
scaling, and its single right-side Z placement. The phone defaults keep the
stick and face clusters in the landscape side rails instead of covering the
4:3 game surface, and one 44-point utility button opens native ROM-management
or layout-editing actions. Stadium-specific code and labels remain AnnePad-owned;
no Zelda HUD artwork is copied.

The 0.5-second persistent Z toggle is the one intentionally rejected mechanism.
It solves a Zelda-specific targeting ergonomics problem, while Stadium needs a
normal Z press/hold/release and practical access to Stadium's L cancel and R
inspection actions.

## AnnePad touch consequences

AnnePad feeds touch input into the same normalized N64 input snapshot used by
its other input paths. It does not patch Pokémon Stadium's gameplay logic to
fake touch behavior.

- **Left side:** protected analog stick and compact D-pad.
- **Right side:** A, B, Z, four C buttons, Start, L, and R.
- **Phone layout:** primary controls sit in the landscape side rails to keep
  the game surface visible.
- **Tablet layout:** wider low-grip placement for two-handed play.
- **Customize:** move, resize, hide, show, or reset individual controls while
  the game is running. Global opacity and separate phone/tablet layouts persist
  between launches.
- **Multitouch:** independent button lifetimes preserve quick taps and held
  shoulders without cross-extension or stuck input.
- **Controller coexistence:** touch controls can be hidden while using a
  physical controller. Hardware acceptance still requires a real device.

AnnePad's controller backend is SDL2 2.32.10. Preview 3 reconciles current SDL
controller instance IDs with four stable player slots at startup, controller
add/remove/remap events, foreground resume, and a bounded active check. A stale
or detached handle is closed, its input becomes neutral, a sole returning pad
reclaims player 1, and an additional pad takes the next free slot. This behavior
has deterministic regression coverage. Bluetooth, wired, natural-sleep, full
mapping, and two-controller acceptance still require hands-on hardware tests.

Pokémon Stadium uses held R to reveal battle move assignments, L for cancel in
relevant battle paths, and edge-triggered Z actions. AnnePad therefore keeps Z
as a normal press-and-hold touch.

- Preserve true simultaneous multitouch. R plus a Pokémon button is a real
  chord and must not be reduced to synthetic single-key events.
- Give L and R longer short-tap retention than ordinary face buttons so a
  touchscreen user can enter an inspection chord sequentially without making
  the shoulder remain toggled indefinitely.
- Z follows normal finger-down/finger-up semantics. A very short tap is retained
  for several runtime polls. A finger may keep Z held for the one list-speed
  path, but release clears it instead of toggling a persistent latch.
- Clear every held and retained input when editing controls, opening ROM
  management, cancelling touches, or leaving the foreground.
- Keep the full N64 surface available because menus, battle, Kids Club, GB
  Tower, and utility screens use different subsets.

## Acceptance

Current iPhone Simulator acceptance directly covers quick Z's three-state
Gallery cycle, L background selection, R telephoto, held-R battle move reveal,
R release hiding the assignments again, L battle cancel, final side-rail
placement, utility-menu routing, and layout editing. Deterministic host tests
cover overlapping A+R retention and cancellation, but single-pointer Simulator
automation serializes taps too slowly to accept the real pre-battle
R-plus-selection gesture. Physical iPhone/iPad acceptance must repeat the full
matrix with real multitouch ergonomics before release.

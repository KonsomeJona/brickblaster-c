# Brick Blaster — C/raylib port

<img src="img/BrickBlaster_banner.png" alt="Brick Blaster Banner">

[![Status: preview](https://img.shields.io/badge/status-preview-orange)](#polish-checklist-vs-the-1999-original)
[![Upstream ASM source](https://img.shields.io/badge/upstream-david4599%2FBrickBlaster-blue?logo=github)](https://github.com/david4599/BrickBlaster)
[![EOS Archive](https://img.shields.io/badge/archive-david4599%2FBrickBlaster--EOS--Archive-blue?logo=github)](https://github.com/david4599/BrickBlaster-EOS-Archive)
[![License: GPL v3](https://img.shields.io/badge/license-GPL_v3-blue.svg)](LICENSE)
[![Build](https://github.com/KonsomeJona/brickblaster-c/actions/workflows/build.yml/badge.svg)](https://github.com/KonsomeJona/brickblaster-c/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/KonsomeJona/brickblaster-c)](https://github.com/KonsomeJona/brickblaster-c/releases/latest)

### ▶️ [**Play it on itch.io — Jouer sur itch.io**](https://konsomejona.itch.io/brickblaster) — in your browser, no install

<sub>Mirror without the store page: [konsomejona.github.io/brickblaster-c](https://konsomejona.github.io/brickblaster-c/)</sub>

### ⬇️ [**Download the game here — Téléchargez le jeu ici**](https://github.com/KonsomeJona/brickblaster-c/releases/latest) — Windows / Linux / macOS

> **Status: preview.** Gameplay internals (constants, level format, XOR
> codec, power-up tables, collision LUT, frame pacing) are ported
> byte-for-byte with ASM line citations, and the August 2026 parity pass
> closed the remaining known divergences — see the
> [checklist](#polish-checklist-vs-the-1999-original) and
> [audit-2026-08-13-parity.md](audit-2026-08-13-parity.md).

> **Based on the original x86 assembly sources** of BrickBlaster,
> released for MS-DOS on *Media Pocket 1999* by the **Eclipse** demomaker
> team and open-sourced under GPL v3 in 2024.
> Upstream repo: **[david4599/BrickBlaster](https://github.com/david4599/BrickBlaster)** — contains the original
> `MAIN.ASM`, `HISCORE.ASM`, `FONTE.ASM`, `EDITOR.ASM`, `FILE.ASM`,
> `DRAW.ASM`, `MOUSE.ASM`, `Blaster.inc`, `Blaster.cfg` (FR / EN / ES)
> and the Watcom/DirectX toolchain to rebuild the 1999 binary.
>
> Companion archive: **[david4599/BrickBlaster-EOS-Archive](https://github.com/david4599/BrickBlaster-EOS-Archive)** —
> the unmodified archival snapshot: original sources and 1999 binaries,
> the **WinEOS** 4.00 Alpha runtime, and the standalone **EOS** 3.05 /
> 3.06 DOS extenders (EOS = *Eclipse Operating System*, the custom
> DOS extender the Eclipse demomaker team built for their productions,
> later adapted to Windows/DirectX as WinEOS to host BrickBlaster).
>
> This repo is a **C/raylib translation** of those sources, byte-exact
> for all gameplay constants and file formats. Every non-trivial
> function cites its ASM line in a comment.

This port uses [raylib 5.0](https://www.raylib.com/) for rendering,
audio, and input, and runs on Windows, macOS, Linux, the Web (WebAssembly)
and Android (experimental — see [`android/README.md`](android/README.md)).

## What is BrickBlaster?

A polished Arkanoid-style brick breaker with:
- **88 levels over 3 worlds**: Space and Arcade (40 each, the 1999 data) and
  **Atoll**, 8 new levels designed with Claude Fable 5.1 for this port
- **24 power-ups** (multi-ball, iron ball, laser, magnetic paddle, ghost, teleporters, bonus/malus, …)
- **Monsters** that spawn periodically and must be dodged or destroyed
- **2-player** coop and versus (duel) modes
- **Level editor inside the game**: draw, press Tab to play it, press Tab to
  come back — and the campaign plays what you saved
- **[Standalone level editor](https://github.com/KonsomeJona/brickblaster-editor)**,
  whose world files the game opens directly
- **Demo / attract mode** with AI paddle
- UI localized in English, French, German, Spanish, Italian, Portuguese
  (in-game power-up labels stay in the original game config — FR / EN / ES)

## The Atoll world

Slot *c* of the world menu has been blank since 1999: it was reserved for a
third world whose branch (`@@coin_coin`, `MAIN.ASM:495-501`) is commented out.
The port puts **Atoll** there — a coral island seen from the deep, 8 levels
designed with Claude Fable 5.1, each built around one idea:

| # | Level | Idea |
|---|---|---|
| 1 | the arch | a hollow sea arch the ball clears from the inside |
| 2 | coral comb | transparent lanes the ball drills straight through |
| 3 | tide pools | one-hit shells around four-hit cores |
| 4 | reef roof | get above the concrete roof and it traps the ball up there |
| 5 | whirlpool | nested rings around a teleporting eye |
| 6 | shipwreck | a cargo hold you can only reach through the deck |
| 7 | the trenches | four concrete shafts plugged by four-hit bricks |
| 8 | kraken | the boss: head, eyes, tentacles, and two teleporters |

The levels live in `tools/levels/atoll.txt`, a readable grid that
`tools/txt2lv.py` compiles into `assets/levels/Blaster.lv3` (the same 31,200-byte
format as the 1999 worlds). `bb_tests` checks that every breakable brick of
every level can be reached. The backgrounds are the Space set regraded as deep
water (`tools/make_atoll_backgrounds.py`), and the world plays the credits
module, the one track the 1999 campaign never used.

![Atoll, level 8: the kraken](site/img/atoll-kraken.png)

## Level editor in the game

Press **E** on the main menu (or click **editor**, bottom left), or **E** while
a game is paused to edit the level you were playing.

![The in-game editor on Atoll's kraken](site/img/editeur-jeu.png)

- The screen is the 1999 editor's: the world's own background and bricks, the
  original F1–F12 panel. Left click draws, right click erases; the buttons on
  the left do everything with a mouse or a finger (**eraser** replaces the
  right click on touch screens).
- **Tab** (or **TEST**) plays the level in the real game. Clearing it, losing
  it, **Tab** or **Esc** bring you back to the editor with the grid untouched.
- Every change is saved at once, to `custom.lv0` / `.lv1` / `.lv3` in the save
  folder, next to the high scores (`data/` or the user folder, see the GPL
  notice below; in the browser: IndexedDB). That copy **replaces the shipped
  world in the campaign**: edit level 5 of Space, then play Space, and level 5
  is yours. **RESET** (F11) puts the shipped level back; when a whole world is
  back to its shipped bytes the copy is deleted.
- Drawing on the empty slot after the last level adds a level (up to 80);
  emptying the last level removes it. **Ctrl Z** undoes 32 steps.
- Keys follow `EDITOR.ASM`: F1–F4 normal / multi / indestructible / transparent,
  F9 teleporter, F5–F8 (or 1–4) colours, F10 swap with the clipboard,
  PgUp/PgDn levels, arrows and Space/Delete to draw with the keyboard,
  **W** changes world.

**With the standalone editor.** Drop a world (`.lv0`, `.lv1`, `.lv3` —
31,200 bytes) or a level (`.lvl` — 390 bytes) on the game window, or open it
with the game (`brickblaster my-world.lv0`): it lands in the editor, saved as
the edited copy of that world, ready to play. Going the other way, the edited
copy in the save folder is a normal world file the standalone editor imports.

## Standalone level editor

The [BrickBlaster level editor](https://github.com/KonsomeJona/brickblaster-editor)
is a **separate C/raylib application**, with its own executable and built-in
playtest engine. It includes the [original EDITOR.ASM source](https://github.com/KonsomeJona/brickblaster-editor/blob/main/reference/EDITOR.ASM),
the converted C sources and the original graphics. The game does not need to
be installed to run it.

[Download the editor](https://github.com/KonsomeJona/brickblaster-editor/releases/latest)
· [Full illustrated guide](https://github.com/KonsomeJona/brickblaster-editor#readme).
Version 0.1.0 provides a tested **Linux ARM64** binary; other platforms can
build from source and are not validated by that archive.

![Original-style level editor](site/img/editeur-niveaux.png)
![Playing a level inside the editor](site/img/editeur-test.png)

1. Extract the editor archive and launch `brickblaster-editor`, keeping `assets/`
   next to it. Use **F11** or drag and drop to import an existing world.
2. Select bricks with **F1–F4 / F9** and colours with **F5–F8**. Left click draws,
   right click erases; **Esc** opens the commands menu.
3. Press **Tab**, then **Space**, to test the current level. **P** pauses,
   **R** restarts and **Tab** returns to the unchanged drawing.
4. **F12** saves the whole world (`.lv0/.lv1/.lv2`, 31,200 bytes); **Ctrl E**
   exports one level (`.lvl`, 390 bytes). Enter the destination path and press
   Enter. **PgUp/PgDn** select a level; **Ctrl Insert** appends one.

World files preserve the original binary format. Individual `.lvl` files are
an editor extension. To play a world or level made there in the game, drop the
file on the game window (see [Level editor in the game](#level-editor-in-the-game)).
The original layout, resources and routines have targeted parity checks;
[documented extensions and limitations](https://github.com/KonsomeJona/brickblaster-editor/blob/main/FIDELITY.md)
mean this is not a claim of complete equivalence with the 1999 executable.

## The 1999 retail edition

<p align="center">
  <img src="img/1999_media-pocket_front.webp" alt="Brick Blaster (1999) front cover, Media Pocket" height="300">
</p>

Brick Blaster shipped on **5 October 1999** as a boxed CD-ROM on
**Media Pocket**'s budget line, developed by **Carapace (Softplace)**,
in a complete French edition. The packaging advertises 80 levels and a
two-player mode.

Both claims check out against the data this port ships:
`assets/levels/Blaster.lv0` and `Blaster.lv1` hold **40 playable levels
each** — 80 across the two selectable worlds. A third file,
`blaster.lv2`, holds 40 more that the 1999 build could never reach: its
world-2 branch is commented out in the assembly, so selecting it is a
no-op (see `src/assets.c` `assets_select_world`). The coop and versus
modes survive too: `main.c:139` folds `nbs_player` and `dual_flag` into
the `game_mode` that `game.h:181` still documents as 0 = solo, 1 = coop,
2 = duel.

Twenty-seven years on, the game still surfaces on YouTube: see
[Brick Blaster - Espace 01-08 - Scores](https://www.youtube.com/watch?v=MkLGir4PYfo)
by the channel Nheir, a run through the first eight levels of the Space
world.

> **Licensing note.** The cover image above is reproduced for historical
> documentation of the original release. It is **not** covered by this
> repository's GPL v3: the cover artwork belongs to Media Pocket, and
> the photograph itself comes from a third party. It lives in `img/`,
> outside the `assets/` tree that holds the game's own data. See
> [PROVENANCE.md](PROVENANCE.md) §7 for what is and is not established
> about the rights chain.

## Fidelity goal

The **target** is byte-exact parity with the 1999 x86 binary. The
current state of play:

**Ported byte-for-byte from the ASM** (stable, cross-checked against
`MAIN.ASM` / `HISCORE.ASM` / `FONTE.ASM` / `EDITOR.ASM` / `FILE.ASM` /
`DRAW.ASM` / `MOUSE.ASM` / `Blaster.inc` / `Blaster*.cfg`):
- Physics & collision LUT, ball/angle/speed bookkeeping
- Scoring, per-difficulty spawn frequencies, `Time_Between_Option`
- 24-entry `struc_options` power-up table + per-difficulty frequency triplets
- High-score XOR codec and `blaster.scr` on-disk layout
- Level file format (`.lv0` / `.lv1` / `.lv2`, 390 bytes × 80 slots, of
  which 40 hold a real level — the rest are `0xFF` padding, and
  `search_level_number` stops at the first one)
- Sprite tile offsets and per-world palette selection
- Timing constants (`DELAI_OPTION`, `DELAI_DEMO`, bonus life threshold,
  etc.)

⚠️ These claims describe `v0.2.0` and later. The
August 2026 audit found 8 major divergences in exactly these areas, and a
follow-up pass found two more that changed how the game plays and looks:
ball speed-ups ran 3x too slow (the port compensated a frame rate the
shipped 1999 binary never had), and the world 1 backgrounds were converted
through the wrong palette, so 858 718 pixels per screen were wrong and a
dark veil had been added to hide them. **Releases up to v0.1.5 predate all
of this** and do not have the parity their bundled README claims; `v0.2.0`
is the first release that carries the August parity pass. Its desktop
archives, up to `v0.2.3`, still shipped without `data/`, so the Windows,
Linux and macOS builds played with the compiled defaults instead of
`Blaster.cfg` (options every 60 frames instead of 6/10/12, among others) and
saved nothing; the web build was not affected. A second audit in December
2026 found further gaps (controls, screens, end-of-game flow); they are
fixed on `main` and listed under *Unreleased* in [CHANGELOG.md](CHANGELOG.md).

Where the material comes from, and what the sources actually say about
licensing — including the questions still unanswered upstream:
[PROVENANCE.md](PROVENANCE.md).

Per-iteration audit trail with ASM line citations, newest first:
- [audit-2026-08-13-parity.md](audit-2026-08-13-parity.md) — full ASM ↔ C
  parity audit (August 2026): the 8 P0 divergences, the P1/P2 tail, and
  §6 quater, the pass that closed everything else
- [audit-findings.md](audit-findings.md) — *Audit Findings*, April 2026
- [audit-asm-faithful.md](audit-asm-faithful.md) — *ASM 100% Fidelity Audit
  (Iter 1)*, April 2026

  ⚠️ Both April files are historical. Several of their verdicts were later
  overturned by the August audit — the duel game-over rule, the
  `MONSTER_DELAI` "fabrication" claim, the final-FLC frame count and the
  magnetic-catch semantics. Each is marked inline in the file itself.

## Polish checklist vs the 1999 original

Everything below has shipped; the section is kept as a record of what
diverged from the 1999 binary and when it was closed. Contributions and bug
reports from people who know that binary are genuinely useful — open an
issue or a PR.

**Done (shipped in post-v0.1.4 commits):**
- ✅ **Iron ball**: passes through indestructible bricks and renders
  blue while active — matches `MAIN.ASM:2844-2849` + `3862-3864`
  (`sprite_rebond = Off` disables the bounce, sprite swap is per-frame
  in the ball loop). Dual-mode colour swap mirrored.
- ✅ **Teleport power-up**: teleports each ball to a random free
  position inside the play area (skips incassable tiles), mirroring
  `MAIN.ASM:1526-1563 Teleporte_Ball`. Same routine is now used by
  the `BRICK_TELEPORTER` hit path (was also wrong).
- ✅ **Power-up hitbox**: 26×24 (was inflated to 52×48 — leftover from
  the Wear OS 2x draw path). ASM-exact containment check.
- ✅ **Unbreakable bricks flicker**: removed the ambient frame-toggle
  that pulsed every incassable brick in sync.
- ✅ **ESC binding**: superseded in December 2026. ESC now does what it
  did in 1999 — back to the menu from the game, quit from the menu — and
  `P` pauses; ESC on the pause screen still returns to the menu (see the
  GPL §5 notice).
- ✅ **Startup intro**: plays only `media.png` (Media Pocket splash,
  `MAIN.ASM:54 File_Editor = Media.gif`) + `credit_b.png`. The
  animated `intro.flc` logo and the remaining credit letters are part
  of the **Credits** menu (`MAIN.ASM:146-190 @@credit`), not launch.
- ✅ **Android doc**: `android/README.md` added (honest scaffold
  status).

**Also done (shipped in v0.1.5, this list was stale):** menu logo pinned
with a rounded selection ring and cursor-following label; paddle
explosion, telepod and muzzle-flash animations; hit-triggered reflet
ripple on unbreakable bricks; the 36-frame `intro.flc` sequence in the
Credits menu. The `3 balles` ball-counter glitch was root-caused in the
August 2026 audit — power-ups were collectable during the `ready ?`
screen, so a residual multi-ball fell onto the idle paddle; fixed by
gating collection on `PLAYING` (`MAIN.ASM:5605`).

**Still on the list:** nothing in the audit's P0-P2 lists. The August 2026
parity pass closed the remaining divergences — one carried effect per player,
attract-mode timing, end-of-game flow, `.usr` volumes and the menu VU meter,
sound mapping, wall-bounce positioning, sprite z-order, and the `.cfg`-sourced
end screens. See [audit-2026-08-13-parity.md](audit-2026-08-13-parity.md) §6 quater.

**Two things cannot be made identical, by nature:**
- the audio was converted from `.iff` / `.mod` to WAV, which is not
  bit-reversible;
- the port decodes PNG, not the 1999 GIF/LZW decoder.

## Build

### Prerequisites
- CMake ≥ 3.16. **With CMake ≥ 4 the `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`
  flag in every command below is mandatory**, not optional: raylib is
  pinned to 5.0, whose own `CMakeLists.txt` declares a
  `cmake_minimum_required` below the 3.5 policy floor that CMake 4
  removed. Without the flag, a bare `cmake -B build` fails at
  `FetchContent_MakeAvailable(raylib)`.
- C99 compiler (MSVC / GCC / Clang)
- Internet access on first configure (raylib 5.0 is fetched via `FetchContent`)

### Windows (Visual Studio 2022)
```bash
cmake -G "Visual Studio 17 2022" -A x64 -B build -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Release
build\Release\brickblaster.exe
```

### Linux / macOS
```bash
cmake -B build -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build
./build/brickblaster
```

### Web (Emscripten)
```bash
emcmake cmake -B build-web -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build-web
```
Produces a static bundle; serve `build-web/` over HTTP (opening the
`.html` from `file://` will not work).

### Android
See [`android/README.md`](android/README.md) (Gradle + NDK). The APK is
experimental: not yet soak-tested on a physical phone. Scores and volumes
are written to the app's internal storage (not yet verified on a device).

### Build flags

| Flag | Default | Effect |
|---|---|---|
| `-DTAKOHI_BRANDING=OFF` | `ON` | Strip TakoHi publisher splash at end of intro |
| `-DGIF_RECORDER=ON` | `OFF` | Add F12 GIF capture (for README demo GIFs). While recording, each captured frame is read back from the GPU and encoded on the game thread, so the game slows down until F12 is pressed again. The Android build always has it (`android/app/src/main/cpp/CMakeLists.txt`) |
| `-DDEV_CHEATS=ON` | `OFF` | Add the F9 developer test board (19 balls, an option per brick). Never use it for a release: its scores go into the table like any other |
| `-DBUILD_TESTS=ON` | `OFF` | Build `bb_tests`, the headless parity suite |

With the default flags a desktop build plays like the 1999 game, except for
what the [GPL §5 notice](#modifications-from-the-1999-original-gpl-5-notice)
lists. `-DTAKOHI_BRANDING=OFF` also removes the publisher slide, the one
start-up difference left:
```bash
cmake -B build -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DTAKOHI_BRANDING=OFF
```

## Controls

| Action | Mouse / keyboard | Gamepad | Touch |
|---|---|---|---|
| Move paddle | mouse (relative, as in 1999) / ← → / A D | Left stick / D-pad | Drag |
| Serve | left button / Ctrl / Space | A (Cross) | Tap |
| Fire (gun) | left button / Space | A (Cross) | Tap |
| Pause | P | Start | On-screen pause button |
| Leave the game for the menu | Esc | — | Pause, then EXIT |
| Back in the menus | — (Esc quits, as in 1999) | B (Circle) | On-screen button |
| Quit | Esc in the menus | — | — |
| Music / SFX volume | drag the menu VU meter | — | drag |
| Screenshot GIF | F12 (`-DGIF_RECORDER=ON` builds) | — | — |
| Level editor | E (main menu, or paused) | — | **editor** button |
| Test / back to editor | Tab (Esc also ends a test) | — | **TEST** button / pause → exit |

On desktop the mouse moves the paddle by its motion, scaled by
`Mouse_Speed` in `data/blaster.cfg` (-5..+5), and the cursor is captured
while you play (P or Esc releases it). In the browser the paddle follows the
cursor's position instead.
**2-player keyboard** — P1 on the mouse (or the arrows), P2 Q/A (left)
D (right), fire Ctrl (as in 1999) or F. A/D also move P1 in solo, but not
while P2 is on the keyboard — A is P2's left there.
**2-player gamepad** — P1 on gamepad 0, P2 on gamepad 1.

## Project structure

```
src/              Game source (C99, raylib)
web/              Emscripten shell + web build glue
android/          Gradle project (experimental APK)
img/              README banner and screenshots
assets/
  sprites/        Sprite atlases (PNG — SPRITE.png world 1, SPRITE0.png world 0)
  audio/          Sound effects (WAV, ex-IFF)
  music/          Music tracks (WAV, ex-MOD)
  intro/          Intro animation frames (36 PNG, ex-intro.flc)
  final/          Victory animation frames
  credits/        Credit slides
  menu/ title/    Menu and title screen art
  takohi/         Publisher branding (stripped by -DTAKOHI_BRANDING=OFF)
  levels/         Level files (.lv0 / .lv1 / .lv2 — 80 slots of 390 bytes,
                  40 real levels then 0xFF padding; .lv3 = Atoll, 8 levels)
tools/            Atoll level source + compiler, background regrading script
  backgrounds/    Menu / hiscore backgrounds
data/
  blaster.cfg     Game balance read at start (the 1999 Blaster_en.cfg) —
                  shipped in every release archive, the APK and the web bundle
  blaster.scr     High scores (XOR-encoded) — written to the save folder
  blaster.usr     Volume settings (2 bytes, per FILE.ASM:813) — default
                  shipped here (the 1999 Blaster.usr: music 34, sfx 64),
                  current value written to the save folder
third_party/
  gif.h           Public-domain header-only GIF encoder (for F12 recorder)
audit-2026-08-13-parity.md   Full ASM parity audit, August 2026
audit-findings.md            ASM 100% Fidelity Audit (Iter 1), April 2026
audit-asm-faithful.md        Audit Findings, April 2026
```

## Modifications from the 1999 original (GPL §5 notice)

This work is a modified version of **BrickBlaster** (1999). Per GPL v3
section 5, the following prominent modifications were made in 2026:

- Full C99 rewrite of the x86 assembly source using raylib 5.0 for
  rendering, audio, and input abstraction.
- Target platforms extended from Windows/DOS to Linux, macOS, the Web
  (WebAssembly) and Android.
- A fourth world, Atoll (eight new levels, regraded backgrounds), in the
  world menu's blank slot, and an in-game level editor whose saved worlds
  replace the shipped ones in play (2026-09). Both were designed for this
  port: neither existed in 1999 (see the `Editor_Flag` note below).
- Main loop paced by raylib at 60 Hz with custom
  `SUPPORT_CUSTOM_FRAME_CONTROL`. The 1999 binary is the WinEOS build and
  also ran one frame per 60 Hz vertical blank (`wait_synchro` /
  `Wait_Vbl`, audit-2026-08-13-parity.md §6d), so the mapping is one
  frame for one frame.
- Palette-indexed VGA rendering replaced by RGBA textures. The screen
  fades of `DRAW.ASM` (Shade_Off/Shade_On, 32 steps, the game frozen
  meanwhile) and the night palette (`MAIN.ASM:6650-6658`) are reproduced
  by lowering every channel of the whole picture by 8 per step, which is
  `init_shade`'s 2 per step on the 6-bit palette. Differences: the
  pictures of the intro, the credits and the victory animation fade with
  alpha inside their own screens, and the Shade_Off between the victory
  animation and its text (`HISCORE.ASM:34`) is not played; the two-part
  Shade_On of `display_Intro` (`MAIN.ASM:872-883`) is a single fade;
  `fade_options`, the pulse of a few palette entries on the menu icon
  under the cursor and on the option panel after a pick-up
  (`MAIN.ASM:623-627`, `5703-5706`, `5729-5805`), cannot be reproduced
  without palette indices: the menu draws a pulsing ring instead, and the
  pick-up has no pulse. Wear OS builds play no screen fade at all (a dark
  screen there trips the watch's ambient mode).
- Audio pipeline: IFF samples converted to WAV; MOD tracks converted to
  looped WAV streams played via raylib's `MusicStream`.
- File I/O: level/high-score/config files kept byte-compatible with
  the 1999 format; launcher paths adapted to modern OS conventions.
- Save folder (`src/paths.c`): the 1999 game wrote `Blaster.scr` and
  `Blaster.usr` in its own folder. The port does the same when it runs
  from the game folder (an `assets/` folder is there) and `data/` is
  writable; otherwise it uses
  `%APPDATA%\BrickBlaster` (Windows),
  `~/Library/Application Support/BrickBlaster` (macOS) or
  `$XDG_DATA_HOME/brickblaster` / `~/.local/share/brickblaster` (Linux).
  Android writes to the app's internal storage; the web build keeps them in
  the browser's IndexedDB (an IDBFS mount at `/save`, `web/idbfs-pre.js`).
  On the web and Android, where the game is closed without running its
  exit code, the volumes are saved half a second after they stop changing
  instead of at exit (`MAIN.ASM:1372`).
- `Blaster.cfg`: `Editor_Flag` is not read (the 1999 in-game
  editor and debug keys are not part of this port). The 1999 editor opened
  with `e` during play when `Editor_Flag` was 1 and wrote `Blaster.lv<world>`
  itself (`MAIN.ASM:1108-1111`, `EDITOR.ASM`). The port has its own in-game
  editor instead (`src/screen_editor.c`, an addition designed for the port,
  not the 1999 program): it opens with E from the main menu or the pause,
  for every player, keeps `EDITOR.ASM`'s keys, and saves an edited copy
  (`custom.lv<world>`) that replaces the shipped world in play, never the
  shipped file. The standalone editor is the separate program described
  above. Values outside the ranges written in
  the file (`Time_Between_Option`, `Freq_Change_Speed` or `Extra_Life` at
  0, a difficulty whose 24 `Freq_Option_*` are all 0) fall back to the
  compiled defaults instead of reproducing the 1999 behaviour (an option
  or a bonus life on every frame, or an endless loop in `random_options`).
- Attract demo: losing every ball restarts the board (20 balls again,
  `Init_Demo`) without charging a life, where the 1999 demo really loses
  lives and ends on GAME OVER (`MAIN.ASM:1088`, `4666-4712`); and a ghost
  ball is not counted as in play during the demo, so a ghost stuck in the
  bottom strip cannot freeze it (`count_balls_in_play`, `MAIN.ASM:4601-4622`).
- Game over (solo/coop): the "game over" overlay stays at least 30 frames,
  then any key or click opens the score table, or it opens by itself after
  180 frames; the 1999 game called `display_score` right after it
  (MAIN.ASM:4678-4686). End of a duel: input is ignored for 30 frames so the
  key still held from play does not close the winner panel at once.
- The ship's teleport sequence at the start of a board (`telepod_ship_on`,
  `MAIN.ASM:4716-4748`) is drawn over the paddle without pausing the game,
  and the matching sequence at the end of a level (`telepod_ship_off`,
  `MAIN.ASM:938`) is not shown.
- Web and Android: serving the ball and releasing the magnet happen on a
  fresh press, not while the button is held as in 1999 (`read_click`,
  `MOUSE.ASM:437-465`), because a finger held on the screen to drag the
  paddle would otherwise serve at once. Desktop builds keep the 1999 rule.
- The "new life" text shown when the score earns a bonus life is erased
  after 100 frames, like an option's text. In 1999 it was printed without
  arming the option countdown (`detect_new_life_player_1`,
  `MAIN.ASM:6450-6472`), so it stayed on screen until the next `print`
  or `print_off`: the next option's text, a running option countdown
  reaching `DELAI_INFO` (`MAIN.ASM:6304-6316`), a pause
  (`MAIN.ASM:1274`) or the next serve (`MAIN.ASM:5293`).
- Score table name entry: besides typing the name as in 1999
  (`Get_name`, `HISCORE.ASM:278-344`), the letter under the cursor can be
  changed with the Up/Down arrows, a gamepad, the Watch crown or five
  on-screen buttons, and the cursor moved with Left/Right or a tap on a
  letter, for players without a keyboard (kept on purpose for pen and
  tablet players, commit 3505838). The five buttons sit in the right
  margin, outside the table, and also answer the mouse on a desktop.
  Otherwise the table is the 1999 one: the board's background after a
  game, background 01 to 04 of the world from the menu, and the 15 lines of
  `Print_score` at (120,22), 30 px apart, with the sprite cursor.
- Language: the 1999 game spoke the language of the `Blaster.cfg` that was
  installed (French by default, `Blaster_en.cfg` and `Blaster_es.cfg` on
  the disc). The port adds German, Italian and Portuguese menu texts and
  follows the system language: `LANGUAGE`, `LC_ALL`, `LC_MESSAGES`, `LANG`,
  then the Windows display language, the first macOS preferred language,
  the browser language or the Android locale; English when the system
  language has no texts.
- Mouse: on desktop the paddle follows the mouse's motion as in 1999
  (`MOUSE.ASM:229-288`: half the motion, `Mouse_Speed` applied, a frame
  without motion replaying the last one once, REVERSE inverting the motion).
  One OS pixel of motion is taken as one mickey, which is not measured on
  the 1999 binary. The cursor is captured during play and released on every
  other screen and during the attract demo. The web build, the UWP build and touch screens place the
  paddle under the pointer instead (a browser grants a pointer lock only
  after a click), and REVERSE mirrors that position. In the menus the
  cursor follows the mouse's position everywhere, and the arrow keys,
  Enter and Space can move it and choose, for players without a mouse; in
  1999 the menu cursor moved only by the mouse's motion, any key chose the
  button under the cursor like a click, and Escape quit
  (`MOUSE.ASM:376-379`, `MAIN.ASM:298-335`).
- Keyboard and gamepad: the arrows (and A/D in solo) and the gamepad move
  player 1, by the 1999 keyboard step of player 2 (`speed_counter`, twice
  the ball's launch speed, `MAIN.ASM:5345-5348`); in 1999 player 1 had only
  the mouse. Space serves and fires, kept from earlier releases (audit
  §6e): in 1999 it started a new game at once (`MAIN.ASM:1173-1181`). Ctrl
  serves and fires for player 2 as in 1999 (`MOUSE.ASM:454-455`,
  `475-476`). Player 2's keyboard moves are Q/A and D, plus F to fire: the
  1999 keys are the EOS library's `left`/`right` symbols
  (`MOUSE.ASM:35-46`), whose codes are not in the sources. The gamepad
  (two pads in 2-player games) and the pause key on the gamepad (Start)
  are port additions.
- Esc: as in 1999 it leaves the game for the menu, "ready ?" included
  (`MAIN.ASM:1138-1139`), and quits from any menu page
  (`MAIN.ASM:328-332`, `401-407`). Two differences: Esc on the pause screen
  returns to the menu, where in 1999 every key only resumed
  (`MAIN.ASM:1265-1272`) — kept on purpose (player feedback, April 2026);
  and in the browser and on Android, where the game cannot close itself,
  Esc in the menus goes back one page.
- Window: the 640×480 picture is scaled into a resizable window with black
  bars (nearest-neighbour filtering); it opens at 1280×960, or smaller when
  that does not fit the screen. The 1999 game ran full screen at 640×480.
- Web: on a touch screen, after the first touch, an on-screen pause button
  and "resume" / "exit" zones on the pause screen.
- Android phone and tablet: on-screen left, right and FIRE buttons, finger
  drag, a tilt mode that no screen can switch on today, vibrations on some
  events (life lost, game over, brick hits), a screen asking to unfold a
  folded phone, and a pause when the screen rotates. Their pad buttons step
  1.4 times faster than the desktop keys.
- Wear OS: no start-up intro, the crown moves the paddle and serves, the
  falling options are drawn twice as large, and no screen fade.
- Optional compile-time additions (`CMakeLists.txt`):
  - `TAKOHI_BRANDING`, **ON** by default, a deliberate choice since the
    first release — a publisher slide (logo and `www.takohi.me`) after
    `credit_b` at start-up, which the 1999 game does not have; build with
    `-DTAKOHI_BRANDING=OFF` for the 1999 start-up sequence.
  - `GIF_RECORDER`, **OFF** by default since December 2026 (it was ON
    before) — F12 in-game GIF capture for demo recording. Always compiled
    into the Android build.
  - `DEV_CHEATS`, **OFF** by default — the F9 developer test board. Up to
    `v0.2.3` it was in every release, F9 open to any player, and the
    scores it gave went into the table.

Gameplay constants, scoring rules, the power-up table and the level layouts
are those of 1999 — the 24 power-ups match `struc_options` byte-for-byte and
the levels load unchanged from `.lv0` / `.lv1` / `.lv2`. What differs is
listed above: controls, platform additions, and the texts added for German,
Italian and Portuguese players. Deliberate deviations and their history are
tracked in [CHANGELOG.md](CHANGELOG.md) and the audit files.

## Credits

**Original 1999 game (Eclipse demomaker team):**
- **Marc Radermacher** ("Hacker Croll") — code (BrickBlaster + WinEOS)
- **Christophe Résigné** ("Rez") — music
- **Frédéric Box** ("Profil") — graphics
- **Régis Vidal** ("Light Show") — code (WinEOS)

Developed by [Carapace (Softplace)](https://www.abandonware-france.org/compagnies/carapace-82/),
published by [Media Pocket](https://www.abandonware-france.org/compagnies/media-pocket-1019/).

**Source preservation & upstream archive (2024):**
In early 2024, **Marc Radermacher** provided the original source tree
to [david4599](https://github.com/david4599) — upstream's wording is
"kindly providing the source code of this awesome game and allowing to
preserve it" — who published it on GitHub
as two repositories:
- [BrickBlaster](https://github.com/david4599/BrickBlaster) — the
  working source tree with a ready-to-use `build.bat` (Watcom 11.0B +
  DirectX 6 SDK) and documented patches (`FILE.ASM` env-var limit and
  `MAIN.ASM` privileged-instruction fix) so the 1999 binary rebuilds
  cleanly on Windows 95 through 11.
- [BrickBlaster-EOS-Archive](https://github.com/david4599/BrickBlaster-EOS-Archive)
  — the unmodified archival snapshot: original sources and 1999
  binaries, WinEOS 4.00 Alpha, and the standalone EOS 3.05 / 3.06
  DOS extenders.

**C/raylib port (2026):** [Jonathan Odul (konsomejona)](https://github.com/konsomejona).

**Third-party:**
- [raylib](https://www.raylib.com/) 5.0 (zlib license)
- [gif-h](https://github.com/charlietangora/gif-h) — public domain

A huge thanks to **Marc Radermacher** ([edromel.com](https://www.edromel.com))
for kindly allowing the original sources to be preserved, and for his
written permission (2024-11-21) to remake the game as a modern version
(see [PROVENANCE.md §6b](PROVENANCE.md)), and to
**david4599** for the archive that made this port possible.

## License

**GNU General Public License v3.0** — as published with the upstream
`david4599/BrickBlaster` repositories in 2024. The 1999 sources carry no
license text of their own; what is and is not established about that chain
is written up in [PROVENANCE.md](PROVENANCE.md). See [LICENSE](LICENSE).

This program comes with **ABSOLUTELY NO WARRANTY**. This is free
software, and you are welcome to redistribute it under the conditions
of the GPL v3.

## Release notes

Release history lives in [CHANGELOG.md](CHANGELOG.md). The latest tag is
`v0.2.3` (28 August 2026), which is also the version in `CMakeLists.txt`.
`0.1.6` has a changelog section but was never tagged, and `0.1.7` never
existed.

**Release convention (by hand, not enforced):** a PR that bumps the
version or pushes a `vX.Y.Z` tag should add or update the matching
`CHANGELOG.md` section before the tag is pushed. Nothing checks this
today — no CI job reads the changelog. `.github/workflows/build.yml`
ships it alongside each binary artefact, but the GitHub release notes
themselves are auto-generated from commits
(`generate_release_notes: true`).

## Links

- Play in the browser + downloads: [itch.io page](https://konsomejona.itch.io/brickblaster)
- C/raylib port binaries: [GitHub Releases](https://github.com/KonsomeJona/brickblaster-c/releases)
- Upstream source + toolchain: [david4599/BrickBlaster](https://github.com/david4599/BrickBlaster)
- Unmodified original + EOS archive: [david4599/BrickBlaster-EOS-Archive](https://github.com/david4599/BrickBlaster-EOS-Archive)
- French commercial release (1999): [archive.org](https://archive.org/details/brick-blaster-1999)
- Spanish commercial release: [archive.org](https://archive.org/details/brick-blaster-1999-spanish)
- Eclipse demomaker team: [eclipse-game.com](https://www.eclipse-game.com)

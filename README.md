![Creatures 2 - unofficial PC port](art/readme_banner.png)

# Creatures 2: Torture Trouble — native PC port

An unofficial native Windows/Linux port of **Creatures 2: Torture Trouble** (Thalamus, 1992; by John and Steve
Rowlands — Apex Computer Productions).

> **This repository contains no game data.** You need your own copy of the original cassette.
> The port reads what it needs from your two `.tap` images the first time you run it.

> **Status: early.** The cassette is read exactly, and the title, high scores, credits, the first stage (its torture
> screen and the jungle level) and the game's own pause all run and draw correctly. Playing through every stage to
> the end, and the first release, are next.

- **Exact:** the game runs on a cycle-exact C64 core, so it plays exactly like the 1992 tape. Even the tape's
  Cyberload copy protection runs as it would on a real C64 (encrypted stages, timer-driven decryption). A static
  recompiler can also turn the game's 6502 code into C that makes every bus cycle the original makes (checked byte for
  byte against the emulator). That generated code is made from your own copy and is not published here.
- **No Commodore ROMs:** the few KERNAL routines the tape and the game use are the port's own (see
  [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)).
- **Instant loading:** the game's tape loader is replaced by a native one that writes exactly what the original
  writes, so stages load instantly. There's no rewinding and no side B prompts.
- **Sound:** reSID, the reference SID chip emulation (6581 or 8580).
- **Modern controls:** any controller or keyboard, with jump and fire on buttons, all remappable in
  `creatures2.ini` (see [`docs/CONTROLS.md`](docs/CONTROLS.md)).
- **Extras** (all optional): unlimited lives, Clyde's top helpers kept between sessions, a pause menu, a CRT filter,
  integer scaling, and the cassette's loading screen (see below).

## Playing (Windows)

1. Download `Creatures2-<version>-Windows-x64.zip` from the [Releases](../../releases) page and unzip it.
2. Put **your own images of the original Thalamus cassette** (the two `.tap` files, side A and side B, any names) in
   the same folder as `Creatures2.exe`, and start `Creatures2.exe`. The first time, the port plays the tape
   internally (a progress bar shows; about half a minute) and creates `creatures2_tape.bin` and
   `creatures2_loader.bin`. Dragging the two files onto `Creatures2.exe`, running
   `Creatures2.exe side_a.tap side_b.tap`, or `--game <folder>` pointing at a folder that holds both, also works.
3. After that, just run `Creatures2.exe`. Controls, sound and window options are in `creatures2.ini` (created on
   first start) and in the pause menu (Esc / Start).

You can also extract separately: `creatures2-extract-tape side_a.tap side_b.tap [folder]`.

### The loading screen
Side A's loading picture is PETSCII art drawn with the C64's own character ROM, and this port contains no Commodore
ROM. If you have the C64 character ROM, e.g. from a VICE installation (`C64/chargen`), put it next to the program or
in the data folder as `chargen`. The program then opens on the loading screen until you press a button. Without it
the game starts straight away.

### With RecompLauncher
The release ships a [`recomplauncher.json`](recomplauncher.json), so [RecompLauncher](https://recomplauncher.com) can
install it, ask for the two `.tap` files (with a "verified" badge for the known dumps below), and show every setting
on the game's page. Under the launcher, settings, saves and the prepared game data live in the launcher's
`recompdata` folder (`--data <folder>` or `RECOMPLAUNCHER_DATA`). The launcher reads the cassette once during setup
(`--prepare --data <folder> <side A> <side B>`, no window), so the first start is instant.

### Requirements
- Windows 10 or 11, 64-bit, or a current 64-bit Linux (AppImage; it runs on the Steam Deck too).
- Graphics: any GPU with Direct3D 11 or OpenGL 2.1 (SDL2 picks automatically).
- Any XInput / DirectInput / PlayStation / Switch Pro controller supported by SDL2, or keyboard.
- A sound device is optional (without one the game runs silently at the correct speed).

## Supported game images

The port is built on the **original 1992 Thalamus cassette**. It runs that tape's own boot code, loaders and copy
protection to obtain the game, so no cracked copy is needed. After reading the tapes, the extractor prints a
fingerprint of the game it found (memory and side B files, without the bytes that depend on tape timing).

| Image | Size | SHA-1 | CRC32 | Fingerprint |
|---|---|---|---|---|
| Creatures 2 - Torture Trouble (1992)(Thalamus)(Side A) | 734532 | `0ddaa6836a99336fc3fd1e144c80d500282e133a` | `8111f9e0` | `fb93d37a` (with side B) |
| Creatures 2 - Torture Trouble (1992)(Thalamus)(Side B) | 2175328 | `0b6b31abeac56143140ebb2631f30d673a7e2250` | `60196bbe` | |
| Creatures II (19xx)(Thalamus)(Side A) | 734690 | `0463b8019073bfc2665f6d9dc8c96ad3a5cbae22` | `9624a9ae` | `fb93d37a` (with side B) |
| Creatures II (19xx)(Thalamus)(Side B) | 2175388 | `6a9c4fef2d0e828f193046d38f26758593acc6ea` | `0775332f` | |

The two sets are two recordings of the same cassette: they give the same game, and their side B files are identical
byte for byte. A single `.tap` holding both sides is not read, so split it into its two sides.

## Building

Requirements: CMake 3.16+, a C11/C++11 compiler (Visual Studio 2019+, GCC, Clang), Git.

```sh
git clone <this repo> && cd creatures2-recomp
cmake -S . -B build -DCREATURES_FETCH_SDL=ON     # on Windows SDL2 is fetched automatically
cmake --build build --config Release
```

- **SDL2**: found via `find_package`, or downloaded and built with `-DCREATURES_FETCH_SDL=ON` (default on Windows).
- **reSID** (SID sound emulation, GPL): downloaded from `github.com/daglem/reSID` by default, or point
  `-DCREATURES_RESID_DIR=<dir>` at any reSID source folder containing `sid.cc` (for example VICE's `src/resid`).
- Without SDL2, only `creatures2-extract-tape` and `creatures2-headless` are built (useful for tests and CI).

### Tests
```sh
ctest --test-dir build -C Release
```
`test_input`, `test_settings`, `test_menu`, `test_vsp` and `test_kernal` always run. The lockstep test, which checks
the native tape loader against the original playing the real tape for every file of side B, needs your own
cassette: set `CREATURES2_TEST_SIDE_A` and `CREATURES2_TEST_SIDE_B` to the two `.tap` files before configuring.

### Recompiled code and the identity check
See [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md). In short:

```sh
MODE=cov OUT=cov tools/identity_check.sh build/creatures2-headless creatures2_tape.bin 4   # coverage of many situations
python3 tools/recomp.py src/game/recomp_gen.c cov/title.img cov/title.cov ...            # every .img/.cov pair
cmake --build build && tools/identity_check.sh build/creatures2-headless creatures2_tape.bin 4   # every line: 0 diff
```

### Headless runs
`creatures2-headless creatures2_tape.bin 3000 -i input.txt -shot 1500:frame.ppm -sidlog sid.txt` runs the game
without a window, with scripted input, saving frames and SID register logs. The options are listed at the top of
`src/main_headless.c`.

## Contributing
Never commit game data, memory dumps, the generated `recomp_gen.c` or disassembly listings containing the game's
bytes. `.gitignore` blocks the common file types.

## Licence
GPL-3.0-or-later (see `LICENSE`); reSID is GPL as well. Creatures 2: Torture Trouble itself is © Thalamus / Apex
Computer Productions. This project is not affiliated with or endorsed by any rights holder, and distributes none of
their data.

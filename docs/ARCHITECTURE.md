# How the port works

## Runtime
The game runs on a cycle-exact C64 core (`src/c64/machine.c`, shared with the Flimbo's Quest and Creatures ports).
Every CPU bus access takes one cycle, including the 6510's dummy accesses. Devices are clocked every cycle,
interrupts are sampled as on the real chip, and the CIA timers follow the pipeline measured by Wolfgang Lorenz's test
programs. The VIC-II halts the CPU during badlines and sprite fetches, and raises the raster interrupt in the line's
second cycle (the third on line 0), as measured for Creatures' stable-raster code. The 6510 I/O port and a cassette
deck are modelled too. A line-based renderer draws the screen, with each character cell drawn with the VIC
registers as they were when the VIC fetched it.

Creatures 2 is made of fixed screens (torture screens, jungle levels, title, high scores), so the widescreen mode of
the Creatures port, which drew more of a scrolling level at the sides, has no place here and was taken out.

## No Commodore ROMs
The cassette boot and the game use a few KERNAL routines, so the core has a KERNAL *area* ($E000-$FFFF, visible
while the 6510 port's HIRAM bit is set) that the port fills itself (`src/assets/kernal.c`):

- **As code, run by the interpreter like the real ROM:** the IRQ/BRK entry at `$FF48` (save registers, `JMP ($0314)`
  or `($0316)`), the exit at `$EA7E`/`$EA81` (acknowledge CIA 1, restore registers, `RTI`), the NMI entry `$FE43` and
  exit `$FEBC`/`$FEC1`, the hardware vectors, and the table of default vectors at `$FD30`. These are the documented
  entry points doing the documented thing, written as the plainest 6502 code for it. They make the same bus cycles
  as the C64's own, so raster timing is unchanged.
- **As native routines:** the longer routines used once during the boot: clear screen (`$E544`), `IOINIT` (`$FDA3`),
  `CINT` (`$FF5B`), BASIC's vector and RAM set-up (`$E453`, `$E3BF`), the default IRQ (`$EA31`) and NMI (`$FE47`).
  Each checks that the KERNAL is banked in and otherwise steps aside, because with `$01 = $35` the same addresses
  are the game's own RAM code.
- Executing anything else in the KERNAL area is a trap ("KERNAL routine not provided").

The VIC-II sees the character ROM at `$1000-$1FFF` of banks 0 and 2. The game never shows anything from there, but
side A's loading picture is PETSCII art, so that one screen needs a `chargen` image from the player (optional).

## The cassette
**Side A** begins with a standard KERNAL file, `FURRY BITS`, which loads over the KERNAL's vectors (`$029F-$033B`),
the same Cyberload boot as Creatures' `FLUFFY THANGS`. When the KERNAL's load ends it restores the IRQ vector from
`$029F`, which the load has replaced, so the next timer interrupt enters the boot at `$02A6`. Extraction starts
there with the state the KERNAL leaves. From then on everything is the tape's own code: an encrypted first stage
with its own pulse loader, a zero-page stage that decrypts more code with CIA 2 timer NMIs (it only decrypts on a
cycle-exact machine), and Cyberload's last stage at `$C000`, which puts up the loading picture (its scrolling line
is the bottom row), loads the game under IRQ, resets the machine through the KERNAL (`$01A0`) and starts it.

The game then shows "REWIND SIDE B AND PRESS PLAY" and enters its own loader: **`$4800` with X = file number**
(also in `$133D`, reached through `LDX $133D / JMP $4800` at `$14ED`). The interrupt at `$4000` (CIA 1 FLAG, one
interrupt per pulse; CIA 1 timer A tells short from long) builds bytes, waits for a lead-in of `$0F` bytes, `$B8`
and the file's name byte (`$BB09 + X`), then stores 22528 bytes at `$5800-$AFFF`. Every file has the same size and
place. When the file is in, the game continues at `$48A0`. Side B holds 12 files:

| File number (X) | Name byte | Side B pulses | Seen in testing |
|---|---|---|---|
| 1 | `1` | 7 - 181263 | stage 1: torture screen 1 "Pressed for time", the jungle level; also the title |
| 2 - 11 | `2` - `9`, `A`, `B` | 181 280 pulses each | further torture screens and demon screens (not mapped yet) |
| 12 | `C` | 1994006 - 2175262 | the last file |

File number 0 (name byte `` ` ``) is in the name table but not on the tape.

`$4800` holds the loader only while a load is due: the game copies it there before each load, and the area holds
other code and sprite data the rest of the time.

`tape_extract` (`src/assets/tape.c`) plays side A until the game first reaches `$4800` (asking for file 1), keeps
that machine, then runs the original loader on side B from that state for each file and records every byte it
writes, plus the registers, stack pointer, colour RAM, VIC, SID and CIA set-up at `$48A0`. The result is
`creatures2_tape.bin`.

## Native cassette loader
`$4800` is a native hook (`src/game/boot_tape.c`). When the loader is there (its bytes up to `$48A0` are the ones
the game asked for side B with), it applies exactly what the original loader writes for file X, instantly, and
continues at `$48A0`; anything else at `$4800` runs as it is. The CIA set-up is applied too, but not the
free-running counters and time-of-day clocks: they only measure elapsed time, and a native load takes none.
`tests/lockstep_tape.c` checks this against the original loader playing the real tape, for every file: identical
RAM, colour RAM, VIC, SID, registers and CIA set-up (12 of 12 files identical with both known cassette dumps).
Everything else, including the code that picks the next file and the code that runs after each load, is the
original program.

## Recompiled code (static recompiler)
**Not in the public repository.** `src/game/recomp_gen.c` is the game's own code, translated, so it is generated
locally from your own copy (commands below) and ignored by git. Without it the build uses `recomp_none.c` and the
game runs on the cycle-exact 6502 core with identical results, far faster than real time. Release builds do not
need it.

`tools/recomp.py` translates the game's 6502 code into C: every known instruction becomes a labelled C block that
performs exactly the bus cycles the 6502 performs (fetches, dummy accesses, reads, writes, the double write of
read-modify-write), through the same machine functions the core uses.

Safety rules:
- Each instruction checks its opcode byte (for self-modified code and code loaded at the same address).
- Operands are read from memory when executed.
- Branch, JSR and JMP targets must match. If the game rewrote one, the instruction is executed with the operand
  found in memory.
- JSR keeps the real return address on the C64 stack, and stack tricks hand control back to the emulator.
- Code at `$E000-$FFFF` hands over to the emulator while the KERNAL area is banked in.
- The cassette loader at `$4800` is never translated, so a jump there always reaches the native loader's check.
- Unknown code is emulated.
- `-verify` replays every native chunk on the emulator and compares the whole machine.

Collect coverage and code images of many situations, generate, and check:

    MODE=cov OUT=cov tools/identity_check.sh build/creatures2-headless creatures2_tape.bin 4
    python3 tools/recomp.py src/game/recomp_gen.c cov/title.img cov/title.cov cov/stage1_1.img ...
    cmake --build build
    OUT=check tools/identity_check.sh build/creatures2-headless creatures2_tape.bin 4

The check runs each situation twice, once pure 6502 and once recompiled, and compares the whole 64K RAM afterwards.
The situations are the title with high scores and credits, the first stage with several random players, long games
with unlimited lives, game over, the game's own pause (with resuming and giving up), and two runs that end parts
with `-skip`. Every line must say `0 diff` (13 of 13 on 13 Dec 2026, 98-99.7% of executed instructions native).
`-verify` over a run with `-skip`: 0 mismatches.

### How the game moves through its parts
`$133D` is the side B file the game asks for next, and its progress: 1 on a new game (`$1875`), one more after each
part (`INC $133D` at `$1422`, reached by `JMP $1414` from the part's own code), after which the game clears its
stack and zero page and starts again from `$E121` with the next file.

The first stage is a torture screen followed by a jungle level ("save" and "time" at the bottom):

- Each torture screen's loop ends the same way: `LDA $1321 / BEQ` (a life is lost; `JMP $3B79`), then
  `LDA rescued / BEQ`, a short countdown, and `JSR $126A` on the way to the next phase. The "rescued" flag's address
  differs per screen (`$875C` on the first).
- The jungle level runs on code kept in memory (`$C23C`, one pass per frame). It ends when its clock (`$276C`,
  `$276D`) reaches `00`, then `JSR $126A` and on through the file's own code.

Testing options in `creatures2-headless` (none of them change the game):
- `-skip N`: N frames into each part, end it the way the game does: the screen's "rescued" flag, found from the
  code above. Ending the jungle level and the parts after it is not done yet.
- `-file N`: start from side B file N (files 1 to N-1 are loaded first). Files that expect what the parts before them
  did crash this way (files 2, 5, 9 and 10 at the moment), on both cores.
- `-watch ADDR`: print every write to ADDR with the instruction after it (exact with `-noport`).
- `-press FRAME`: fire for 10 frames from FRAME, over scripted or random play.

## Input
The game reads the joystick in several places. The runtime picks the input context from the address of the reading
instruction (`src/game/hostio.c`): `$123D` is the player's control (read once a frame into `$1314-$1318`) and
`$B44F` the fire button held; everything else is a screen read (fire). See `docs/CONTROLS.md`.

The game's own pause: RUN/STOP with the stick at rest pauses (`$C33A`; `$12D4` = 1), and moving the stick with
RUN/STOP up ends it (`$C319`). While paused, Q gives up the game (lives = `$80`, `$3D1C`) and, on a torture
screen, R gives up the try: the screen starts again for a life, as when time runs out (`$8A3A` on the first; both
keys are read at `$125F`). The port's pause button is a toggle that asks the game to pause or carry on;
after pausing, the stick is ignored until it has been let go once.

## Extras and the game's memory
- Lives: `$B29A` (3 at a new game, `$18C2`; one less per life, `$3D33`; game over below 0). Unlimited lives gives a
  lost life back before the next frame (Q while paused still ends the game).
- Clyde's top helpers: five 5-digit scores at `$3CFE` and their names, 3 characters and `$FF` each, at `$BF52`.
  They're kept in `creatures2_save.txt` when they change, checked on the way back in, and put into memory at start.

## Sound
SID register writes are recorded with their exact CPU cycle and replayed into reSID once per frame.

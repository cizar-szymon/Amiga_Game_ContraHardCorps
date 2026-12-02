# Contra: Hard Corps for the Amiga with a Warp card

**Contra: Hard Corps** (Konami, 1994) from the Mega Drive on the Amiga. This port runs the
**original Mega Drive code natively on the 68060** of a Warp card: the 68000 code of the cartridge
is not emulated, only the Mega Drive hardware (the VDP picture chip, the sound, the pads) is replaced
by Amiga code.

**This is a special port for the Amiga 500 / 1200 / 3000 / 4000 with a Warp accelerator card:
Warp 560, Warp 1240, Warp 1260, Warp 1260 Extreme or Warp 7060.** It was ported and tested on an
A1200 with a Warp 1260 Extreme (68060) and an A4000 with a Warp 7060. The Warp's graphics card makes
full speed possible: the game runs like the US console (NTSC, 60 frames per second) on an RTG screen,
in step with the screen refresh; in the heaviest places the picture skips some frames.

This is a test (beta) version.

- the original game at full speed on an RTG screen, with the per-line video effects (waving and
  stretched planes, backgrounds scrolled line by line) and sprites shown as on the console
- a settings window: Paula or AHI sound; keyboard with changeable keys, 2-button joystick (two
  layouts, the third action on Space), CD32 pad with changeable buttons; each action is shown with
  its name in the game and the key or button that triggers it
- keys: cursor keys, Z fire, X jump, A change weapon, Return Start, P pause; Esc asks before quitting
- **bug reports from the game**: F10 saves a picture and the state of the game and opens the
  WarpReport window (e-mail, description) to send them to the game server

## Play it

The release is in [`releases/amiga`](releases/amiga): `ContraHardCorps-<version>.zip`, also unpacked
next to it. On the Amiga: `UnZip ContraHardCorps-<version>.zip -d Work:Games`, then put your ROM into
`ContraHardCorps/rom` and double-click **Contra**. Read
[`Contra_en.txt`](releases/amiga/ContraHardCorps/doc/Contra_en.txt) (Polish:
[`Contra.txt`](releases/amiga/ContraHardCorps/doc/Contra.txt)),
[`Install.txt`](releases/amiga/ContraHardCorps/doc/Install.txt) and the release history
[`Contra_release_en.txt`](releases/amiga/ContraHardCorps/doc/Contra_release_en.txt).

**Requirements:** an Amiga with a 68060 (Warp card), Fast RAM, AmigaOS 3.2, RTG (Picasso96, best
with a 60 Hz screen), `mmu.library` (MMULib by Thomas Richter). Bug reports need a TCP/IP stack.

**The ROM is not included.** You need your own dump of the cartridge **Contra - Hard Corps (USA)**,
2 097 152 bytes, SHA-1 `68ea84146105bda91f6056932ff4fb42aa3eb4a7`, as `ContraHardCorps/rom/contra.md`.
The program reads it at start; the game code is never stored in this repository or in the release.

**The sound recordings are not included.** The game plays its sounds from recordings in `sounds/`
(`index.txt` and `*.snd`); without them the game is silent.

## How it works

The 68000 code runs on the 68060 under `mmu.library`: the Mega Drive address space (ROM at
`$000000`, RAM at `$FF0000`) is mapped into the game's own MMU context, accesses to the Mega Drive
hardware fault and are handled by a fast bus error handler, and the VBlank interrupt (where this game
does all its work) is delivered as a task exception. The game changes scrolling and colours in the
middle of the frame from its HBlank interrupt; the port runs that handler line by line and records the
VDP state per line. The picture (two planes, the window plane, sprites) is drawn line by line with tile
caches into an 8-bit RTG screen, and only changed lines are copied to the graphics card. Sound: the
game sends commands to the Konami sound driver in the Z80 memory; the port reads them there and plays
recordings through Paula or AHI.

The port is built on the code of the RoboCop versus The Terminator and Urban Strike ports. The full
story, the measurements and the decisions: [`docs/PORTING.md`](docs/PORTING.md).

## Building

- Amiga: bebbo's gcc in Docker (`amigadev/crosstools:m68k-amigaos-gcc10`):
  `port\amiga\native\build.ps1` (game), `port\amiga\launcher\build.ps1` (settings window).
- PC reference version (Musashi + SDL2, MSYS2 UCRT64): `port\pc\build.ps1`.
- Release: `sh tools/make_release.sh`.

## Licence

The port code is under the GNU GPL 2 (`COPYING`). Contra (C) Konami, game (C) 1994 Konami – not
included.

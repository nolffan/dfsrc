# Plan

This file tells what there is to decompile, what we know about it, and
the order of the work.

## The release

*Delta Force: Black Hawk Down* (NovaLogic, 2003), USA, V1.5.0.11
(`VERSION.TXT`), with its expansion *Team Sabre* (2004), USA, V1.2.0.0
(`tsver.dat`: "US GOLD EDITION"). The two discs are the redump dumps named
"(v1.5.0.5)". The build uses the USA release, because these are the
discs that we have. Find out if a later patch or a European (or GOTY)
release exists that we must prefer.

*Team Sabre* adds data only (`EXP1.PFF`, `EXP1.sbf`, a new `menumus.sbf`).
Its game code is in the same `dfbhd.exe`, which loads `exp1.pff` when it
is there. Thus one decompilation gives both games.

## The binaries

`progress/targets.py` gives the scored binaries; `progress/COMPILERS.md`
gives the toolchain of each.

| Binary | Size of its code | What it is |
|---|--:|---|
| `dfbhd.exe` | 1.6 MB, 5,696 functions | the game (VC6 SP5) |
| `dfbhdlc.exe` | 1.6 MB, 5,593 functions | the same source, without the in-game browser |
| `dfbhdmed.exe` | 386 KB, 743 functions | the mission editor (VC6 SP5) |
| `IBrowse.dll` | 157 KB, 666 functions | the in-game web browser (VC .NET 2003) |
| `IBGL.dll` | 66 KB, 256 functions | its network library (VC .NET 2003) |
| `UPDATE.EXE` | 28 KB, 117 functions | the online updater (VC .NET 2002) |
| `pack.exe` | 12 KB, 79 functions | the PFF packer, a mod tool (VC .NET 2002) |
| `APIClient.dll` | 3 KB, 46 functions | NovaLogic's API client (VC6 SP5) |
| `REVUPDAT.EXE` | 1 KB, 6 functions | an update helper (VC6 RTM) |
| `CMPRSSH1.DLL` | 1 KB, 7 functions | a compression library (VC6 RTM) |

`binkw32.dll` (RAD) and `MSVCRT.DLL` (Microsoft) are third-party. The game
imports Direct3D 8, DirectInput 8, DirectSound, DirectPlay and Winsock,
and links D3DX 8.1 statically.

The images have no PDB path, no source-file names and no copy protection
wrapper. The game checks for the disc: it looks for a CDFS volume with a
`DFBHD` folder, and plays the movies from it.

## What helps

* **The mod tools** on the *Team Sabre* disc (`MODTools/`): `pack.exe`,
  `df4oed.exe` (the object editor), `TrnGen.exe`, `TextTool.exe`, the
  definition files `ITEMS.DEF`, `ammo.def`, `weapon.def`, and manuals for
  the file formats. They are not installed by setup; they are on the disc.
* **The mission editor** (`dfbhdmed.exe`) shares code with the game.
* **The Joint Operations demo** on the *Team Sabre* disc
  (`JODemo/JO_DEMO_031804_US.exe`): a later game on the same engine.
  Its binaries can have names or debug data that the retail game does not
  have. This must be examined.
* `dfbhdlc.exe` is a second build of the same source. The functions that
  are different between the two images show where the browser code is.

## Open questions

* The 5 objects without `@comp.id` in the game (not D3DX's). The `_text`
  and `_TEXT` sections show hand-written assembly. Identify the assembler.
* The cl 12.00.8799 objects (C++ ×17, C ×4 in the game; C ×13 in
  `IBGL.dll`). No held toolchain emits build 8799.
* The Visual C++ .NET 2002 toolchain (cl 13.00.9466) for `UPDATE.EXE`
  and `pack.exe`. Add it to `ext/toolchains/`.
* The code of the game after D3DX (0x5a89a0 to 0x5c1c1f in `dfbhd.exe`).
  It is compiled like the game's code before D3DX. Find which library it
  is.

## The order of the work

1. `make retail` and the scoreboard (done).
2. The build system: `msvc-6.00-8966` under Wine, as in our other
   projects. Start with the small binaries (`APIClient.dll`,
   `CMPRSSH1.DLL`, `REVUPDAT.EXE`) to prove the toolchains and the
   flags.
3. `dfbhd.exe`: the entry point and WinMain, then the systems one by one
   (file system and PFF archives, rendering, input, sound, network, game
   logic). Pin each `app` boundary from our `.map` when the link is ours.
4. `dfbhdmed.exe`, then `IBrowse.dll` and `IBGL.dll`.
5. The modern build (the features in the project's requirements:
   widescreen, borderless window, unlocked frame rate, raw mouse input,
   XInput, an open-source Bink player, settings beside the executable,
   ...).

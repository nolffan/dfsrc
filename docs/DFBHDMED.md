# dfbhdmed.exe: the mission editor

This file tells what the mission editor holds and the order of the work.
`docs/PLAN.md` gives the place of the editor in the project.

## The image

`dfbhdmed.exe` (USA, link time 22 December 2003) is a Win32 application
without MFC: dialog boxes (`CreateDialogParamA`, `DialogBoxParamA`), menus,
the common file dialogs, GDI for the 2D map, and Direct3D 8 for the 3D
view. The compiler is VC6 SP5 (`msvc-6.00-8966`), as for the game
(`progress/COMPILERS.md`). The image has no PDB path, but some strings
name source files: `maptile.c`, `MED:prefs.c`, `textbin.c` and
`c:\work\jpg\jpeglib\jpeglib.c`.

`out/progress/functions.csv` gives each function a status. On 10 December
2026: 564 to do, 118 identical, 20 near, 33 too small to score, 529 of
the C library and 856 of the middleware (D3DX).

| Range | Functions | Bytes | What it is (from its strings) |
|---|--:|--:|---|
| 0x401000..0x41fe16 | 127 | 126,486 | the main window and the dialogs: mission information, status, coordinates |
| 0x41fe30..0x421c74 | 22 | 7,748 | the command line (`/mod`, `/SHOWALL`), the LOD, the directory list, the message log |
| 0x421ce0..0x422643 | 8 | 2,387 | not known |
| 0x422660..0x424f74 | 24 | 10,516 | the parsers of the vehicle and character definitions |
| 0x424ff0..0x425788 | 19 | 1,914 | the tile manager (`maptile.c`) |
| 0x4257a0..0x4400c5 | 167 | 108,837 | the 3D view, the map buttons, the layers, the pages |
| 0x440140..0x443996 | 29 | 14,342 | the models (`GPM CModel`), with the guards of their globals |
| 0x4439b0..0x444345 | 9 | 2,453 | the preferences (`prefs.c`), the effect and particle definitions |
| 0x444360..0x444c47 | 37 | 2,279 | a string list (`_STRINGLIST`) |
| 0x444c60..0x4519e6 | 51 | 52,614 | the texts (`textbin.c`), the dialog texts, the error log |
| 0x451a00..0x4523dc | 4 | 2,524 | the wind and the messages |
| 0x4523dc..0x482750 | 856 | | D3DX (middleware) |
| 0x482750..0x48b531 | 140 | | GLib2: 132 identical, 8 to do |
| 0x48b540..0x48f200 | 13 | 15,552 | a JPEG library (`jpeglib.c`) |
| 0x48f220..0x490a30 | 60 | | the C library of the game (memmgr, file, pff): about half identical |
| 0x490a30..0x49fef2 | 529 | | the C runtime |

The editor's own code is 0x401000..0x4523dc: about 500 functions, 340 KB.

## The code that the game also has

A comparison of the instruction shapes (registers and values removed)
with `dfbhd.exe` gives 19 functions with the same shape and 34 similar
ones. The same shape but other bytes shows a second copy of a game file,
compiled from another version or with other options:

* GLib2: `Ghw_Snapshot`, `Ghw_SetFog` (gsnap), `MakeAlphaPermutation`
  (gpermute), `GTexture::Reduce`, `GTexture::InitFromMemory` (gtexture),
  `GHW::SetWorkarounds` (gdevice).
* The models (gpm.cpp): `LoadGpmModel`, `ResetGpmModels`,
  `CModel::ReadMesh`, the destructor, and the guards of the globals.
* The definitions: `FindAmmoDef` (ammodef), `FindLoadout`, `ParseLoadout`
  (loadout), `FindObjDef` (itemdefs), `ParseFile`, `SetExtension`
  (tokfile), `SetImageInfo`, `SetPictureInfo` (dxt), `FindCtrlReg` (lod),
  `FindBlendMode` (grm).
* The C library: `pff_Load`, `text_Find`, `mnu_Bind`, `prim_Find`.

The cause is the source, not the compile options. `fndiff.py` of one
function of each file against the editor shows other statements:
`Ghw_Snapshot` and `pff_Load` of the game test their parameters for NULL,
the editor's do not; `GTexture::Reduce`, `MakeAlphaPermutation`,
`GHW::SetWorkarounds` and `GImage_DestroyAll` have other code. Thus the
editor links an earlier version of GLib2 and of `pff.c`. These files
need copies of their own in `src/dfbhdmed/` (gsnap, gpermute, gtexture,
gdevice, gimage, pff, and the model and definition files of the list
above), made from the game's files and changed to the editor's code. The
files whose functions are all identical stay shared.

## The order of the work

1. **The project** (done, d611aff). Make `src/dfbhdmed/` with a VC6
   project. It compiles the shared files of the game (GLib2, the C
   library, the fixed-point math) and the files of the editor, into a
   static library while the editor is incomplete, as `dfbhd.dsp` did
   (`docs/DFBHD.md`, "The build while the game is incomplete").
   Score the editor from that library in `progress/targets.py` in place
   of the game's objects. Extract the resources (`rsrc2rc.py`, done:
   `src/dfbhdmed/dfbhdmed.rc`, 32 dialogs and 3 menus): the dialogs give
   the names of the controls that the dialog procedures use.
2. **The second copies** (one agent). The comparison is done (above).
   Make the copies and change them to the editor's code.
3. **The file boundaries.** Find the boundaries of the editor's files
   from the strings, the guards (`$E` functions), the `.bss` order and
   the changes of subject, as `docs/DFBHD.md` "The map of the whole
   image" does for the game. Write the map in this file.
4. **The write waves.** Agents on Opus (not Fable), each with a range of
   whole files of about 40 KB, in worktrees, as the near waves of the
   game. Each writes the functions of its files from the retail code,
   with the facts of `docs/DFBHD.md` and the game's source of the same
   subject as a guide. About 8 agents for the 340 KB of the editor's own
   code. The JPEG library is a separate package: it can be a version of
   the Independent JPEG Group library.
5. **The near work.** As for the game, after the write waves.

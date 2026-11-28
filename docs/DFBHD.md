# dfbhd.exe: how the game is reconstructed

This file gives what we know about the retail `dfbhd.exe` that decides how
its source is written and built. Read it before you work on the game. The
method is that of `ext/tools/guides/` (start with `02_the_loop.md` and
`16_tu_mapping.md`); this file gives the facts of this binary.

## The image

* Linked on 14 January 2004 with link 6.00.8447. No base relocations, no
  PDB path, no source-file names. RTTI names are the C++ library's only.
* `.text` 0x401000..0x5e485a. The game's own code is 0x401000..0x5c1c1f
  (`progress/targets.py`): D3DX is inside it at 0x578440..0x5a89a0, and
  the static C runtime and C++ library follow it. `_text`
  (0x5e5000..0x60f1a0) and `_TEXT` are the sections of hand-written
  assembly objects (not scored yet).
* `.data` 0x61f000: initialised to 0x664000, then `.bss` to 0xf67905.
* The entry point is libcmt's `WinMainCRTStartup` (0x5c4f8b). `WinMain` is
  at 0x569e60: it fills a `WNDCLASS` ("NLGAMECLASS"), starts a multimedia
  timer (0x568f60) and runs the game inside `__try`.
* The C++ constructor table (`.CRT$XCU`) is 0x61f000..0x61f338: 205
  entries in about 80 groups. Each group starts the globals of one object.

## The compile flags

`/nologo /MT /W3 /GX /O2 /Oy- /Ob2 /G6`, with Visual C++ 6.0 SP5 (cl
12.00.8966). The evidence:

| Flag | Evidence |
|---|---|
| `/MT` | the image links libcmt.lib (`libscan.py` finds 406 of its functions) and imports `CreateThread` |
| `/GX` | `__CxxFrameHandler` and 315 exception funclets |
| no `/GR` | no type name of the game's own classes |
| `/O2` | 16-byte aligned functions padded with 0x90 |
| `/Oy-` | frame pointers (`push ebp; mov ebp,esp`) in leaf functions with arguments |
| `/Ob2` | `InitAction` (0x4010b0) is inlined into `FindAction` and also called from other objects: it is not an `inline` function of a header, thus the compiler inlined it by itself |
| `/G6` | the instruction order: `action.cpp`'s functions are identical only with `/G6` |

The Rich header also has 21 objects of cl 12.00.8799, which we do not
have, and 13 objects without a `@comp.id` (8 of them are D3DX's
Intel-compiled SSE objects). Find which objects they are before you
compile them.

## The build while the game is incomplete

`src/dfbhd/dfbhd.dsp` builds a static library (`dfbhd.lib`) of the
objects that exist, because an incomplete game does not link.
`progress/targets.py` scores those objects as `partial_objs`: each
function is searched for in the retail image. When all objects exist, the
project becomes the "Win32 Application" that links `dfbhd.exe`.

## Facts of VC6 that decide the layout

These were proven on this project's binaries. Use them when you write a
file.

* Functions that are not `static` are emitted in source order. A `static`
  function is emitted after its first caller.
* The order of a file's `static` variables comes from their names, not
  from their declarations (`src/CMPRSSH1/cmprssh1.c`).
* C: uninitialised globals are communal and go after the runtime's
  `.bss`. C++: they are normal `.bss` definitions of their object.
* A function's string literals are put in `.data` in the reverse order of
  their use. The case bodies of a `switch` are emitted in source order.
* The constructor of a global object is emitted where the object is
  defined.
* Locals: scalars first in declaration order, then aggregates. Locals of
  disjoint blocks share stack slots.
* At `/Ob2` VC6 also inlines a function that is defined later in the
  file (`action.cpp`: `StartFade` 0x401230 and `SoundSetAction` 0x401290
  are inlined into `DefaultAction` 0x401100, which comes before them).

## The translation units

The game has about 230 objects (Rich header: 167 C++ and 40 C objects of
8966, 21 of 8799). The link order is the order of `.text`. To find the
boundaries, use the signals of `ext/tools/guides/16_tu_mapping.md`:

* the groups of the constructor table (above);
* the `.bss` blocks and the string literals that each function references
  (they increase through the link order). The image has no relocations,
  thus take them from the disassembly;
* dead code (with `/O2`'s `/Gy`, a function that nothing references was
  removed; one that stays proves an object without `/Gy`).

The game does not use the STL `<string>`, thus its guard initialisers do
not mark the file ends.

Known so far:

| Range | File | State |
|---|---|---|
| 0x401000..0x401fd0 | `action.cpp`: the action table (particles, sound sets, control-register fades, delays, animations, functions) and its script parser. `.bss` 0x6632a0..0x67ac8c, strings 0x61f380..0x61f4aa | 12 functions: 10 identical, 2 near (`UpdateFades`, `ParseAction`) |
| 0x401fd0..0x406690 | `objtype.cpp`: the table of the 32 object types (by the 4-letter tag of the map, `.data` 0x61f4b0..0x61f7b4) and the update functions of the types that it defines (`bldg`, `ibom`, `flag`, `gnrc`/`gnrl`/`gnl2`, `loco`, `org0`/`org1`, `plyr`, `brrl`, `schg`, `smok`, `envs`, `tree`, `bld2`, `cran`, `towr`, `target`, `door`, `sgul`, `peng`, `slgt`, `prnh`), `SetObjectType`, `SetTeamOrder`. Strings 0x61f7b4..0x61f834; no `.bss` of its own was found. Shared structures: `object.h`, `objtype.h` | 39 functions: 32 identical, 6 near (`PlayerUpdate`, `DoorUpdate`, `FindTarget`, `KeepHeight`, `PrnhAttack`, `GenericInit`), `PengUpdate` near but unplaced (todo) |

## The work

The game is divided into packages of address ranges. A package is one or
more source files in `src/dfbhd/`. Its functions are written in address
order. A package records its state in this file's table above.

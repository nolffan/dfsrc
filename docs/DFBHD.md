# dfbhd.exe: how the game is reconstructed

This file gives what we know about the retail `dfbhd.exe` that decides how
its source is written and built. Read it before you work on the game. The
method is that of `ext/tools/guides/` (start with `02_the_loop.md` and
`16_tu_mapping.md`); this file gives the facts of this binary.

## The image

* Linked on 14 January 2004 with link 6.00.8447. No base relocations, no
  PDB path. Only a few error messages give the name of their source file
  (`ammodef.cpp`, `animmap.c`, `bonefile.cpp`, `bone.cpp`, `powerup.cpp`):
  use these names. RTTI names are the C++ library's only.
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

The Rich header also has 21 objects of cl 12.00.8799 and 13 objects
without a `@comp.id` (8 of them are D3DX's Intel-compiled SSE objects).
Build 8799 is **Visual C++ 6.0 SP4**: `ext/toolchains/msvc-6.00-8799`
(a test object's `@comp.id` is 0x0a225f). To compile an object with it,
name its base name in `SP4_FILES` in `build/build.mk`; for a one-file
test, `CL_REV=8799` with `build/env.sh`'s `run_cl`. Which objects are the
21 is not known yet. `IBGL.dll` also has 13 C objects of 8799: probably
a static library of NovaLogic's that both link. In `dfbhd.exe` the game
code that the link put after `d3dx8.lib` (0x5a89a0..0x5c1c1f) is library
code too, and is the first place to test.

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

Some files include `<string>` (or a header that includes it). Each of
them ends with the 32-byte guarded initialiser of
`std::ctype<unsigned short>::id` (guard bit 0xee0ea4, it registers the
empty destructor 0x55bf30 with `atexit`), and its `.CRT$XCU` entry is the
last of the group of that file. These guards are at 0x408510, 0x409620,
0x409de0, 0x40d720, 0x40f260, 0x416f90, 0x442110, 0x442440, 0x472250,
0x485100, 0x48b330, 0x4bd1e0, 0x4cf120, 0x52ceb0, 0x54b3e0 and 0x559210.
`/O2` implies `/Gf`: a string literal is one COMDAT for all the objects
(`"AI NODE ARRAY"`, 0x61f84c, is used by two files), in the `.data` of
its first user.

The functions of the game have C linkage, also those that the C++ files
define (`ainode.h`, `ai.h`): under `/GX` a call to an `extern "C"`
function cannot throw, thus it needs no unwind state. The constructor
of `_AITaskGuardTeammate` (0x40a070) has no EH frame only when
`FindNearestNode` and `TeamEvent` are `extern "C"`. A function with C
linkage has no unwind state for its own `new` expressions either
(`NewFollowLeader`, 0x40b280, has one, thus it has C++ linkage).
* A 16.16 product `(int)(((__int64)a * b) >> 16)` calls `__allshr` in
  VC6. The game has `imul` then `shrd eax,edx,16` (or 22): these are
  inline functions with `__asm` (`FixedMul`, `FixedMul22` in
  `object.h`). At `/O2` VC6 inlines them, and the operands are in stack
  slots. The optimiser does not remove them when their result is not
  used (0x40ae38).
* A global of a class with an empty inline constructor has an
  initialiser that is only `ret` (0x408530, `PATHSEARCH`).
* The objects of cl 8799 (not proven). Some objects have two decisions
  that no compiler revision that we hold (8168, 8447, 8966, 9044) makes:
  - A function that is defined after its caller is not inlined
    (`aitask.cpp`: `AttackRoomPriority` 0x40b830; `aipath.cpp`:
    `NodeCost` 0x408fd0, `CoverCost` 0x4090a0). Our compilers inline
    it, as retail does in `action.cpp`. `#pragma auto_inline(off)` around
    the function gives the retail code.
  - At the end of a `while` loop the code jumps back to the test of the
    loop (`FindNodePath` 0x408927, `FindCoverPath` 0x408e17). Our
    compilers copy the test to the end of the loop (also with `goto`).
  These are not the 8799 objects: `aipath.cpp`, `aitask.cpp` and
  `aiteam.cpp` compile to the same objects with SP4 (8799) as with SP5
  (8966), with `/Ob2` and with `/Ob1` (and `/Ob1` loses functions). The
  cause of the two decisions is not known yet; the pragma stays.
* `_stricmp` (0x5c3570) is a call; `strcmp` is the intrinsic. The task
  classes compare their names with `_stricmp`, `SetPlayerTeamSpacing`
  (0x40e400) with `strcmp`.

Known so far:

| Range | File | State |
|---|---|---|
| 0x401000..0x401fd0 | `action.cpp`: the action table (particles, sound sets, control-register fades, delays, animations, functions) and its script parser. `.bss` 0x6632a0..0x67ac8c, strings 0x61f380..0x61f4aa | 12 functions: 10 identical, 2 near (`UpdateFades`, `ParseAction`) |
| 0x401fd0..0x406690 | `objtype.cpp`: the table of the 32 object types (by the 4-letter tag of the map, `.data` 0x61f4b0..0x61f7b4) and the update functions of the types that it defines (`bldg`, `ibom`, `flag`, `gnrc`/`gnrl`/`gnl2`, `loco`, `org0`/`org1`, `plyr`, `brrl`, `schg`, `smok`, `envs`, `tree`, `bld2`, `cran`, `towr`, `target`, `door`, `sgul`, `peng`, `slgt`, `prnh`), `SetObjectType`, `SetTeamOrder`. Strings 0x61f7b4..0x61f834; no `.bss` of its own was found. Shared structures: `object.h`, `objtype.h` | 39 functions: 32 identical, 6 near (`PlayerUpdate`, `DoorUpdate`, `FindTarget`, `KeepHeight`, `PrnhAttack`, `GenericInit`), `PengUpdate` near but unplaced (todo) |
| 0x406690..0x408530 | `ainode.cpp`: the AI nodes of the map (the `.ain` file: "NAI2", "NAI1", "NAI0" and the first format with no magic), the k-d tree that finds the nearest node, the node lists of the 256 teams, the node variables. Two `POS3` globals with constructors (0x406690, 0x4066b0), `<string>` guard 0x408510. `.bss` 0x67ac90..0x680d6c, `.data` 0x61f838..0x61f86c. Shared structures: `ainode.h` | 21 functions: 16 identical (4 of them below the size that the scorer counts), 5 near (`SplitNodeTree`, `NodeCover`, `FindNearestNode`, `CompareNodes`, `FindNodeLink`; register allocation; the scorer does not place them) |
| 0x408530..0x409640 | `aipath.cpp`: the A* path search over the AI nodes: the state of the search (`g_Search`, 0x680d88: the records and the open heap; its empty constructor is the initialiser 0x408530), the visited flags (0x6839b0), the extra costs of the links that decay with time (0x680da8), the path of each object (`OBJPATH`, 0x6819a8, `aipath.h`) to a node or to the node of best cover from a threat. `.bss` 0x680d88..0x6839b8. Guard 0x409620 | 12 rows: 7 identical (and the small initialiser), 4 near (`FindNodePath`, `FindCoverPath`: the end of the search loop; `CoverCost`: one exit; `PopRecord`, not placed: registers). A candidate for cl 8799 (see the facts) |
| 0x409640..0x409e00 | `aibrain.cpp`: `CAIBrain`, the brain of a soldier (OBJINFO+0x180): its task, the hurt events to its team, the save and load of all brains. The inline `_AITaskThrowGrenade` is emitted here. Guard 0x409de0. Shared structures: `ai.h` | 17 rows: 12 identical (and 1 small), 3 near (`Think`, `ThrowGrenade`, `SaveBrains`), `LoadBrains` near but not placed |
| 0x409e00..0x40d740 | `aitask.cpp`: `_AITask` and its classes (guard, guard a teammate, go to, follow, overwatch, throw a grenade) and the team tasks (`_AITeamTask`: follow the leader, attack a room, attack the rooms by themselves), their save records and the factories, the pending room (`.data` 0x61f884). Strings 0x61f870..0x61f940. Guard 0x40d720 | 76 rows: 47 identical (and 15 small), 6 near (`_AITask::Save`, `_AITaskGuard::Update`, `_AITaskFollow::Update`, `_AITeamTask::Save`; `_AITaskThrowGrenade::Update` 0x40a980 and `_AITeamTaskFollowLeader::Update` 0x40b320: the loops end with a jump back to their test, and in `Leader()` retail calls the out-of-line `vector::size`), 4 near but not placed (`ChooseTeamTask`, `CreateTask`, `CreateTeamTask`; the out-of-line `vector::size` 0x40d700 has no user of ours: our compiler inlines it), `AttackRoomPriority` under `#pragma auto_inline(off)` (identical with `_AITeamTaskAttackRoom::Priority`), the `Update` of attack a room (0x40b8f0, 2392 bytes) and attack the rooms by themselves (0x40c580, 2896 bytes) todo |
| 0x40d740..0x40f280 | `aiteam.cpp`: `CAITeam` and the table of the 64 teams (`.bss` 0x6839b8..0x683bbc), the members and their order, the team task, the orders of the player to his team, the voice messages of a team (`TeamEvent`), the save and load of the teams; the COMDATs `std::vector<CAIBrain *>::~vector` and `insert` (0x40f020, 0x40f050). Guard 0x40f260 | 45 rows: 17 identical (and 5 small), 13 near (the users of the inline `PlayerTeam` loop), 10 near but not placed (`RemoveBrain`, `SaveTeams`, `LoadTeams`, `CompactTeams`, three more users of `PlayerTeam`; `Arrange` 0x40dbf0: retail calls the out-of-line `vector::size` in `Leader()`; `ThrowTeamGrenade` 0x40e510: `PlayerTeam`) |
| 0x40f280..0x4114b0 | `ammodef.cpp` (its name is in its error messages): the ammunition definitions (`AMMODEF`, 0xcc bytes, `.bss` 0x683ee8; `ammodef.h`), the ammo file read in two passes by the token parser 0x4c6230 (count, then parse), the defaults from the first definition, the effects of an impact (24 kinds; `g_DefaultEffects` 0x683d68, the parsed ones 0x683be4). `.bss` 0x683bc0..0x683ef0, strings 0x61fd8c..0x6201f8. No `<string>` guard | 12 rows: 7 identical, 4 near (`LoadAmmoDefs`, `AmmoEffect`, `NewAmmoDef`: shrink-wrapping; `SetAmmoEffects`, not placed), the parser `ParseAmmoDef` (0x40f860, 6703 bytes) todo |
| 0x4114b0..0x414c20 | `animmap.c` (its name is in its error messages: "animmap.c ln:78"): a C object. The table of the animation names (`g_AnimNames`, `.data` 0x6201f8, 158 entries of 0x28 bytes, then the count 0x621aa8), the name to id map `AnimId` (0x4114f0; 0x41217f is inside it), the `.adm`/`.bad` animation map files (`.bss` 0x683f04..0x683f0c). `animmap.h` | 2 of 19 rows written: `AnimName` identical, `AnimId` (6857 bytes) near (retail reloads `id` from its stack slot); the map files (0x412fc0..0x414bd0) todo |
| 0x414c20..0x416fb0 | `items.cpp` (the name is not known): the items of the map (people, vehicles, static things: "OITEMS", "MITEMS", "DITEMS", the `.nfo` file, the "PeopleNames"/"WPNames" strings), the one block of the object arrays (`AllocObjects`, at a random offset), the data blocks of the objects (`g_ObjInfos` 0x683f18, 1456 of 0x184 bytes), the counts of the groups (`g_Groups` 0x714430, `GROUPSTATE` in `objtype.h`), the "BMS" map headers. A C++ object: its empty initialiser is 0x414c20, guard 0x416f90. `.bss` from 0x683f10 (`g_NumObjects`) | 14 of about 30 rows written, all 14 identical (0x416880..0x416e80); 0x414c30..0x416870 and 0x416eb0 todo |
| 0x416fb0..0x4170f0 | `bonefile.cpp` ("bonefile.cpp line: 81"): `LoadBonesFile`, the bones file in one block whose offsets become pointers | 1 row: identical |
| 0x4170f0..0x418190 | `bone.cpp` ("bone.cpp ln: 178"): the matrices and points of the bones (`.bss` 0x715918..0x71592c), the animation state of a model (`ANIMSTATE`, 0x38 bytes: one animation or a blend of two) | 5 of 8 functions written: 2 identical (`FreeBones`, `InitAnimState`), 3 near (`InitBones`, `SetAnimChannel`, `BlendAnim`: scheduling); 0x4171a0, 0x417450 (with its interior rows) and 0x418060 todo |

## The work

The game is divided into packages of address ranges. A package is one or
more source files in `src/dfbhd/`. Its functions are written in address
order. A package records its state in this file's table above.

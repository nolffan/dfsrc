# What built each binary

This file gives the toolchain of each retail binary. The evidence is the
Rich header of each image (`ext/tools/richhdr.py`) and the `@comp.id` of
the static libraries that the images link (`ext/tools/compid.py`). The
toolchains are in `ext/toolchains/` (`ext/toolchains/COMPILERS.md`).

A Rich header row is a tool, its build number and a count of objects. The
row with the most objects of NovaLogic's code names the compiler. Rows
that match a library that the image links (the C runtime, D3DX) are that
library's.

## Summary

| Binary | Compiler (Rich header) | Linker | Toolchain | Status |
|---|---|---|---|---|
| `dfbhd.exe` | cl 12.00.**8966** C++ ×167, C ×40 | link 6.00.8447 | `msvc-6.00-8966` | Provisional |
| `dfbhdlc.exe` | cl 12.00.**8966** C++ ×167, C ×39 | link 6.00.8447 | `msvc-6.00-8966` | Provisional |
| `dfbhdmed.exe` | cl 12.00.**8966** C++ ×20, C ×52; C 8168 ×2 | link 6.00 (no row) | `msvc-6.00-8966` | Provisional |
| `CMPRSSH1.DLL` | cl 12.00.**8168** C ×24, C++ ×1 | link 6.00.8168 | `msvc-6.00-8168` | **Proven**: 7 / 7 functions |
| `REVUPDAT.EXE` | cl 12.00.**8168** C ×44, C++ ×1; one object without a row | (no row) | `msvc-6.00-8168`; `msvc-5.00-7303` for `process.c` | **Proven**: 4 / 5 functions |
| `IBrowse.dll` | cl 13.10.**3077** C ×148, C++ ×33 | link 7.10.3077 | `msvc-7.10-3077`; `msvc-6.00-8966` for libpng and zlib | **Proven** for cl 13.10: 499 / 632 functions (`src/IBrowse/`) |
| `IBGL.dll` | cl 13.10.**3077** C ×113, C++ ×8; C 8799 ×13 | link 7.10.3077 | `msvc-7.10-3077`; `msvc-6.00-8799` for the xn library | **Proven** for both compilers (identical functions of each) |
| `UPDATE.EXE` | cl 13.00.**9466** C ×146, C++ ×2; C 8168 ×3; one object without a row | link 7.00 | `msvc-7.00-9466`; `msvc-6.00-8168` for three C files, `msvc-5.00-7303` for `novaftp.c` | **Proven** for the three compilers (identical functions of each) |
| `pack.exe` | cl 13.00.**9466** C ×117, C++ ×2 | link 7.00 | `msvc-7.00-9466` (`/O2 /Ob1`, `libc.lib`) | **Proven**: see the scoreboard |
| `df4oed.exe` | cl 13.00.**9466** C ×166, C++ ×70 | link 7.00 | `msvc-7.00-9466`, plus D3DX from `dxsdk-8.1` | **Proven** (`/O2 /Gy`, `libcmt.lib`, `libcpmt.lib`): see the scoreboard |
| `TrnGen.exe` | cl 12.00.**8966** C++ ×10; C++ 8168 ×7 | (no row) | `msvc-6.00-8966`, static MFC 6 | **Proven** for its first files: 68 / 210 functions |
| `TextTool.exe` | cl 12.00.**8966** C ×7 | (no row) | `msvc-6.00-8966` | **Proven**: 69 / 90 functions |
| `nlascexp.dle` | cl 12.00.**8168** C++ ×6, C ×4 | link 6.00.8447 | `msvc-6.00-8168`, `msvc-6.00-8447` (link), `maxsdk-5.1` | **Proven**: see the scoreboard |

"Provisional" means that the Rich header names the toolchain, and no
function has been compiled with it yet. A row becomes "proven" when the
build matches functions with it.

Not scored, because they are third-party: `binkw32.dll` (RAD Game Tools,
cl 13.00.9466), `APIClient.dll` (Ideazon's client of the Zboard keyboard
software: its `WM_ZBOARD_*` messages and `SOFTWARE\Ideazon\Zboard`; VC6
SP5, 26 February 2003) and `MSVCRT.DLL` (Microsoft). The modern build
replaces `binkw32.dll` with an open-source Bink player, and
`APIClient.dll` with a stub.

## The game: `dfbhd.exe`, `dfbhdlc.exe`

The two images are the same source. They have the same Rich header, except
that `dfbhdlc.exe` has one C object fewer and no `implib 7.10` row. Its
import table does not name `IBrowse.dll` (the in-game browser), and the
`implib 7.10` row is the import library of `IBrowse.dll` (which is built
with Visual C++ .NET 2003). The link times are 21:02:46 and 21:10:23 on 14
January 2004.

| Rows | What they are |
|---|---|
| cl 12.00.8966 C++ ×167, C ×40 | NovaLogic's code: Visual C++ 6.0 SP5 |
| cl 12.00.8047 C ×176, C++ ×26; masm 6.13.7299 ×40; AliasObj 6.0.7291 ×10 | the static C runtime and C++ library of `msvc-6.00-8966` (`libcmt.lib`, `libcpmt.lib`: their objects are 8047) |
| cl 13.00.9178 C++ ×77, C ×3; masm 6.14.8444 ×3; implib 7.00.9210 ×8 | the DirectX 8.1 SDK: `d3dx8.lib` (9178, 8444), `dinput8.lib` (9210) and `dxguid.lib` (9178) |
| 13 objects without `@comp.id` | 8 of them are `d3dx8.lib`'s Intel-compiled SSE objects (`d3dxmathsse*.obj`, `d3dxquatsse*.obj`, `d3dxtrigsse*.obj`, `ssefasttable*.obj`). The other 5 are not identified. The `_text` and `_TEXT` sections (172 KB) show hand-written assembly; an assembler other than MASM gives objects without `@comp.id` |
| cl 12.00.8799 C++ ×17, C ×4 | **not identified**. No held toolchain emits build 8799. `IBGL.dll` also has 13 C objects of build 8799. nolfsrc's `NOLF.exe` has objects of 8797 and 8799 too. These can be objects of a static library that was compiled with a VC6 build between SP3 and SP5 |
| implib 7.00.9466 ×2 | an import library made with Visual C++ .NET 2002: probably `binkw32.lib` (RAD builds Bink with 9466) |
| implib 7.10.3077 ×2 (`dfbhd.exe` only) | the import library of `IBrowse.dll` |
| linker 5.12.8034 ×17 | the import libraries of VC6's Platform SDK |
| link 6.00.8447 | VC6's linker (SP3 to SP5) |
| cvtres 5.00.1735 | VC6's resource converter |

The image has no PDB path and no source-file names.

## The mission editor: `dfbhdmed.exe`

Visual C++ 6.0 SP5 (`msvc-6.00-8966`), with the same CRT and D3DX rows as
the game. Two C objects of build 8168 (VC6 RTM) are possibly from a static
library. The link time is 22:30:09 on 22 December 2003.

## The mod tools

The *Team Sabre* disc has a `MODTools` folder. `make retail` copies it to
`modtools/`. Its `pack.exe` is the same file as the game directory's.

* `df4oed.exe`, the object editor (22 July 2003): Visual C++ .NET 2002
  (9466). It links D3DX (cl 13.00.9178, masm 6.14.8444, 8 objects without
  `@comp.id`) like the game. Three C++ objects of build 9044 (VC6 SP5 with
  the Processor Pack, `msvc-6.00-9044`) are possibly from a static library.
  The game's C library and GLib2 compile identical with cl 13.00 at
  `/O2` (`src/df4oed`); one function (VecToD3D) needs the float
  consistency of `/Op`, and some call `cos` and `sin` as functions.
* `TrnGen.exe`, the terrain generator (15 October 2003): an MFC
  application. The 55 C++ objects of build 8569 are the static MFC 6
  (`nafxcw.lib` of `msvc-6.00-8966` is 8569). NovaLogic's code is 8966
  ×10 and 8168 ×7; 18 objects have no `@comp.id`.
* `TextTool.exe` (17 January 2003): VC6 SP5 and its static CRT. 5 objects
  have no `@comp.id`.
* `nlascexp.dle` (29 April 2003): a 3ds Max exporter plug-in. VC6 RTM
  (8168), with the C runtime as `MSVCRT.dll`. Its `LibVersion` returns
  0x13ec0800: `MAX_RELEASE` 5100, `MAX_API_NUM` 8. It needs the 3ds Max
  5.1 SDK: `ext/toolchains/maxsdk-5.1` is the 3ds Max 5 SDK with
  `MAX_RELEASE` 5100 (`docs/NLASCEXP.md`). The `implib 7.10.2179` rows
  are the SDK's import libraries. The four C objects are the startup code
  of `msvcrt.lib`.

## The DLLs and the updaters

* `CMPRSSH1.DLL` (5 November 2000) and `REVUPDAT.EXE` (26 February 1999):
  VC6 RTM (`msvc-6.00-8168`) and its static CRT, `/O2`. **Proven** by the
  build (`src/CMPRSSH1/`, `src/REVUPDAT/`): the other revisions that we
  hold (8447, 8966) give the same code for these sources, so the Rich
  header decides. `CMPRSSH1.DLL` links to the retail file except for the
  link time and two `KERNEL32` imports in each other's IAT slots (as
  nolfsrc's `ltmsg.dll`, with the same linker). `REVUPDAT.EXE`'s Rich
  header also has one object without a `@comp.id`: `RunProcess`
  (`src/REVUPDAT/process.c`), compiled with Visual C++ 5.0
  (`msvc-5.00-7303`), as `UPDATE.EXE`'s `novaftp.c`. It stays near by
  one instruction (its source tells why).
* `IBrowse.dll` (17 December 2003) and `IBGL.dll` (15 January 2004):
  Visual C++ .NET 2003 (`msvc-7.10-3077`) with its static CRT. Each also
  has VC6 C objects (8966 ×19 in `IBrowse.dll`, 8799 ×13 in `IBGL.dll`):
  probably static libraries. In `IBrowse.dll` they are libpng 1.2.1 and
  zlib 1.1.3 (`src/IBrowse/libpng/`, `src/IBrowse/zlib/`, `/O1`). Every
  function of `IBrowse.dll` is written: the C++ files compile identical
  with `/O2 /GX`, and the link is the retail one (`/OPT:REF /OPT:ICF`,
  docs/IBROWSE.md). In `IBGL.dll` they are NovaLogic's "xn"
  network library (`src/IBGL/xn/`, a static library of its own);
  `msvc-6.00-8799` compiles most of its functions identical
  (docs/IBGL.md).
* `UPDATE.EXE` (`src/UPDATE/`): its C++ files and one C file are cl
  13.00.9466; `ini.c`, `wizard.c` and `xfer.c` are the three C objects of
  cl 12.00.8168 (their literals are in `.data`); `novaftp.c`, the FTP
  client, is the object without a `@comp.id` row: Visual C++ 5.0 (cl
  11.00.7303, `ext/toolchains/msvc-5.00-7303`). No revision of VC6 gives
  its code; VC5 does (`src/UPDATE/README.md`).
* `UPDATE.EXE` and `pack.exe`: Visual C++ .NET 2002 (cl 13.00.9466). The
  rows of tools 0x27, 0x3d, 0x3f, 0x40 and 0x45 are tools of Visual C++
  .NET 2002 that `ext/tools/richhdr.py` does not name yet. The toolchain
  is `ext/toolchains/msvc-7.00-9466` (Visual Studio .NET 2002
  Professional, RTM). `pack.exe` is compiled with `/O2 /Ob1` (with `/O2`
  alone, the compiler puts small functions inline that the retail code
  calls) and links the single-threaded static CRT, `libc.lib`
  (`ext/tools/libscan.py` finds 179 of its functions from 0x403f58).

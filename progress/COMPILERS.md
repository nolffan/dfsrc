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
| `APIClient.dll` | cl 12.00.**8966** C++ ×3 | link 6.00.8447 | `msvc-6.00-8966` | Provisional |
| `CMPRSSH1.DLL` | cl 12.00.**8168** C ×24, C++ ×1 | link 6.00.8168 | `msvc-6.00-8168` | Provisional |
| `REVUPDAT.EXE` | cl 12.00.**8168** C ×44, C++ ×1 | (no row) | `msvc-6.00-8168` | Provisional |
| `IBrowse.dll` | cl 13.10.**3077** C ×148, C++ ×33 | link 7.10.3077 | `msvc-7.10-3077` | Provisional |
| `IBGL.dll` | cl 13.10.**3077** C ×113, C++ ×8 | link 7.10.3077 | `msvc-7.10-3077` | Provisional |
| `UPDATE.EXE` | cl 13.00.**9466** C ×146, C++ ×2 | link 7.00 | **not held**: Visual C++ .NET 2002 | Needed |
| `pack.exe` | cl 13.00.**9466** C ×117, C++ ×2 | link 7.00 | **not held**: Visual C++ .NET 2002 | Needed |

"Provisional" means that the Rich header names the toolchain, and no
function has been compiled with it yet. A row becomes "proven" when the
build matches functions with it.

Not scored: `binkw32.dll` (RAD Game Tools, cl 13.00.9466) and
`MSVCRT.DLL` (Microsoft). The modern build replaces `binkw32.dll` with an
open-source Bink player.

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

## The DLLs and the updaters

* `APIClient.dll` (26 February 2003): VC6 SP5 and its static CRT.
* `CMPRSSH1.DLL` (5 November 2000) and `REVUPDAT.EXE`: VC6 RTM
  (`msvc-6.00-8168`) and its static CRT.
* `IBrowse.dll` (17 December 2003) and `IBGL.dll` (15 January 2004):
  Visual C++ .NET 2003 (`msvc-7.10-3077`) with its static CRT. Each also
  has VC6 C objects (8966 ×19 in `IBrowse.dll`, 8799 ×13 in `IBGL.dll`):
  probably static libraries.
* `UPDATE.EXE` and `pack.exe`: Visual C++ .NET 2002 (cl 13.00.9466). The
  rows of tools 0x27, 0x3d, 0x3f, 0x40 and 0x45 are tools of Visual C++
  .NET 2002 that `ext/tools/richhdr.py` does not name yet. We do not have
  this toolchain. It must be added to `ext/toolchains/` before these two
  binaries can be built.

# The clang build (step 1)

`build/clang/` builds the game, `dfbhd.exe` (the modern build,
`/D DFSRC_MODERN`), with LLVM: clang-cl compiles, lld-link links. Both
run natively on Linux, without Docker and without Wine. This is step 1
of README.md's direction: the source on a modern compiler.

The target is still 32-bit Windows (`i686-pc-windows-msvc`). The code
still calls Win32 and DirectX 8 and links Visual C++ 6's runtime, and the
game still runs under Wine. Taking those out is step 2.

```sh
git submodule update --init      # ext/toolchains: the VC6 headers and libraries, the DirectX 8.1 SDK
build/clang/build.sh             # compile and link: out/clang/dfbhd.exe
build/clang/build.sh compile     # only the compiles (out/clang/obj/, a log each in out/clang/log/)
build/clang/build.sh link        # only the link
FORCE=1 build/clang/build.sh     # compile every file again
```

It needs `clang-cl`, `lld-link`, `llvm-rc` and `llvm-dlltool` (LLVM 17 or
later; tested with LLVM 18.1 on Ubuntu 24.04: `apt install clang lld llvm`),
and Python 3. A full build takes about 40 s on two cores.

## Status

* All 194 C and C++ files of `src/dfbhd/dfbhd.dsp` compile, and the game
  links with no function stubs.
* **Not run yet.** The image has not been started under Wine with the game
  data. To try it, put `out/clang/dfbhd.exe` in the place of `dfbhd.exe`
  in the game directory of the modern build (`make modern`,
  `out/dfbhd-modern/`): that directory has the other DLLs (the modern
  `binkw32.dll`, `IBrowse.dll`) and the data.
* As in `build/link.sh`, the globals that no file of upstream defines yet
  get 0x1000 bytes of `.bss` each (`out/clang/stubs.txt`: 79 now). A
  function stub would be reported as a warning.

## What is different from the Visual C++ 6 build

The flags (`build/clang/build.sh`): those of dfbhd.dsp's Release
configuration, with `-fms-compatibility-version=12.00` (the dialect of
cl 12.00), `/Zc:wchar_t-` (VC6's `wchar_t` is `unsigned short`, as its
libraries' names have it) and `-fdelayed-template-parsing`, and:

* **No C++ exceptions** (`/EHs-c-` in place of `/GX`). clang's tables need
  `__CxxFrameHandler3`, which VC6's `libcmt.lib` does not have. The game
  has one `try`/`catch (...)` (`aitask.cpp`), which catches an access
  violation (VC6's `catch (...)` catches structured exceptions): with
  `DFSRC_CLANG` it is `__try`/`__except`.
* **No `/GS`**: VC6 has no security cookie.
* Warnings are off (`-Wno-everything`) for now.

The C++ library headers of VC6 (1998) do not compile with clang as they
are. `build/clang/stlfix.sh` writes edited copies into
`out/clang/include/` at each build (nothing of the toolchain is changed or
committed): default template arguments given twice, explicit
specializations without `template<>`, names of a dependent base
(`ios_base::in`, `ios_base::hex`, ...), the explicit instantiations of the
facets' ids that `libcpmt.lib` already has, and `vector<bool>`'s packed
specialization (the game does not use it).

`build/clang/shim.cpp` gives `operator new[]` and `delete[]`, which VC6's
runtime does not have.

The link (`build/clang/link.sh`):

* the import libraries of `src/dfbhd/implib/*.def` by `llvm-dlltool`, then
  `build/implibfix.py`, as `build/link.sh` does with `lib.exe`;
* `shlwapi.lib` from `build/clang/shlwapi.def` (the 3 functions that the
  game calls): lld-link fails on VC6's (`section larger than 4 GiB`);
* the resources by `llvm-rc` from a copy of `dfbhd.rc` with `/` in its
  file names and without `MENU 114`, which llvm-rc cannot compile;
  `build/clang/resmenu.py` then writes the menu into the template of the
  dialog `CINE_EDITOR`;
* no SafeSEH table (`/safeseh:no`: VC6's objects have none), the entry
  `WinMainCRTStartup`.

## Changes to the source

Each one also compiles with cl 12.00 and gives the same code there:

* `src/dfsrc/dfsrc_compat.h`: `DFSRC_SPEC` and `DFSRC_SPEC_INIT`, for the
  definitions of the static members of templates for one type
  (`gpm.cpp`, `rstream2.cpp`, `rstream3.cpp`, `shadow.cpp`). Empty with
  cl.
* `script.cpp`: the local variable `not` is `negate` (`not` is a keyword
  of C++).
* `vidtest.cpp`, `gameloop.cpp`: local `const char *` for string
  literals.
* `airweapons.cpp`, `glass.cpp`: a second declaration of a global without
  `extern "C"`, after the header's with it, removed.
* `aitask.cpp`: `__try`/`__except` with `DFSRC_CLANG` (above).

## Next

* Run the image under Wine with the game data; compare with the modern
  build of Visual C++.
* Turn the warnings on and work through them; then compile as plain C and
  C++ (not clang-cl): the start of step 2.

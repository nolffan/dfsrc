# Porting off Windows (step 2)

How the game is to run as a native Linux program, and later on Android
(the Meta Quest), and where that work stands. `docs/CLANG.md` is step 1.

## The design

The game's code stays as it is. What it calls is given to it on Linux:

| The game calls | On Linux | Where |
|---|---|---|
| Direct3D 8 | **DXVK Native** (`libdxvk_d3d8.so`, Vulkan): the same COM interfaces, natively | `ext/dxvk` (headers now; the library later) |
| D3DX 8 (math, shader assembler, textures) | our own implementation | `src/platform/d3dx8/` |
| Win32 (kernel32, user32, gdi32, advapi32, shlwapi, winmm) | a compatibility layer on SDL2 and POSIX: the functions that the game imports, with Win32's types and values | `src/platform/linux/` |
| Winsock 1.1 | POSIX sockets | `src/platform/linux/include/winsock.h` |
| DirectInput 8 | SDL2 (keyboard, mouse, game controllers) | to do |
| DirectPlay (`DPLAYX`) | none: the modem, serial and IPX sessions and the lobby are left out; the game's own TCP/UDP code (`netsock.cpp`, `socket.cpp`) does the network | to do |
| Bink (`binkw32.dll`) | the modern build's open-source player (`src/modern/binkw32`, FFmpeg), built for Linux | to do |
| the C library of MSVC | glibc, with `dfsrc_crt.h` for the names it lacks | `src/platform/linux/include/` |

Why this way:

* **Few changes to the game's source.** It is upstream's decompilation, and
  upstream still works on it. Each change to it is a change to merge again.
  A layer under the game keeps the source close to upstream.
* **No renderer to write first.** The game draws through Direct3D 8 in 51
  files (72,000 lines). DXVK runs Direct3D 8 on Vulkan, also as a native
  Linux library (DXVK Native: Portal 2 and others use it), so the drawing
  code can stay.
* **The Quest later.** The Quest 3 runs Android with Vulkan. Whether DXVK
  runs well on its Vulkan driver is not known yet; if not, a smaller
  Direct3D 8 on OpenGL ES or Vulkan for the subset the game uses (`gdevice.cpp`,
  `glib.cpp` and their callers) can replace it under the same interfaces.
  The Win32, input and D3DX layers serve Android as well.

The first Linux build is **32-bit x86** (i686): the game's 58 or so files with
MSVC inline assembly still compile there (clang's `-fasm-blocks`), and the
code's assumptions of 32-bit pointers still hold. 64-bit and ARM are
step 3.

## What the game uses

From the imports of `out/clang/dfbhd.exe` (step 1's build) and the source:

* **kernel32**: 123 functions; about half are the C library's (heap,
  locale, TLS), which glibc replaces. The game's own: files (`CreateFile`,
  the `_lopen` family, `FindFirstFile`, file mappings), time
  (`GetTickCount`, `QueryPerformanceCounter`), threads, mutexes and
  critical sections, `GetPrivateProfileString`, `VirtualAlloc`.
* **user32**: 51 (the window, the message loop, the cursor, the dialogs of
  the video test and of the cinematic editor). **gdi32**: 14 (text drawn
  into a DIB section for fonts).
* **winmm**: the timers (`timeSetEvent`) and the joystick (`joyGetPosEx`).
* **D3DX 8**: the math (31 functions), `D3DXAssembleShader` (vs.1.x and
  ps.1.x text assembled at run time: `vshaders.cpp` builds shader text),
  texture creation and loading from memory (image decoding, mip filters).
* **Direct3D 8** through `Direct3DCreate8`; **DirectInput 8** through
  `DirectInput8Create` (keyboard, mouse, joystick, force feedback).
* **Winsock** (`wsock32`, by ordinal): UDP and TCP, `select`,
  `gethostbyname`.

## The probe

`build/linux/probe.sh` compiles each file of the game for 32-bit Linux with
these headers and links nothing. It prints how many files compile, the
headers that are missing and the names that nothing declares yet: the list
of the work.

```sh
git submodule update --init ext/dxvk
build/linux/probe.sh
```

Needs clang and the 32-bit C/C++ headers (`apt install clang g++-multilib`).

## Status

* **174 of 194 files compile** for Linux (`build/linux/probe.sh`). The
  headers declare what the game uses of Win32, Winsock, winmm and D3DX.
* **D3DX 8 math: done and tested** (`src/platform/d3dx8/math.c`,
  `tests/d3dx8/run.sh`: 43 checks against the documentation's formulas
  and identities, 32- and 64-bit).
* Nothing is implemented yet of Win32, the shader assembler, the textures
  or the input. Nothing links yet.

The 20 files that do not compile yet:

* `dplay.cpp`, `dsound.c`, `joystick.c`, `keyboard.c`, `reverb.c` (and a
  few that include them): the headers of DirectPlay, DirectSound and
  DirectInput (`dplay.h`, `dsound.h`, `dinput.h`), to write.
* `aitask.cpp`, `sysmgr.c`: `__try`/`__except` (structured exceptions),
  which clang has only on Windows. On Linux: signal handlers
  (`sigsetjmp`) for the cases that catch an access violation.
* `models.cpp`: inline assembly that needs more registers than clang has
  free.
* `airweapons.cpp`, `bms.cpp`, `credits.cpp`, `mnumain.cpp`, `neticon.cpp`,
  `netsock.cpp`, `particle.cpp`, `ptlfiles.cpp`, `que.cpp`, `socket.cpp`,
  `sysinfo.cpp`, `tiles.cpp`: one or two errors each (types that differ
  between glibc and MSVC's library, an `abs` of a type C++ cannot choose,
  a cast of a member function to `void *`).

## Next, in order

1. The last 20 files: the three DirectX headers, the structured
   exceptions, the small errors.
2. The Win32 layer (`src/platform/linux/`): files, time, threads, the
   window and messages on SDL2, the profile files; with tests where it can
   be tested without the game.
3. D3DX: the shader assembler (vs.1.1, ps.1.1-1.4: the game's shaders are
   in its source, so each can be checked against the SDK's assembler's
   output) and the textures (image decoding, mipmaps).
4. DirectInput on SDL2; DirectPlay as "no sessions".
5. Link with DXVK Native's `libdxvk_d3d8.so` and SDL2: the first Linux
   binary. Then run it with the game data.

## Notes

* DXVK Native defines `__stdcall` and `WINAPI` as nothing, so on Linux
  every function, COM methods too, is cdecl. Inline assembly of the game
  that calls a `__stdcall` function by hand would need a look.
* DXVK's `MEMORYSTATUS` has 2 of the 8 fields; `src/platform/linux/include/windows.h`
  renames it out of the way.
* `u_long` is glibc's (64 bits on 64-bit Linux); Winsock's has 32 bits.
  It matters for `ioctlsocket` only, in step 3.

# dfsrc-lin

A fork of [nolffan/dfsrc](https://github.com/nolffan/dfsrc) that takes
the rebuilt source of *Delta Force: Black Hawk Down* off Windows: a native
Linux build first, then other platforms (Android/ARM64, aiming at
standalone VR headsets such as the Meta Quest 3).

Upstream's goal is a byte-exact rebuild of the retail binaries. This fork
does not keep that goal: its code may change freely, and its build will
not match retail. All the reconstruction work is upstream's; everything
below the line describes upstream's project as it was when this fork was
made, and stays here as the reference for it.

## Direction

1. **Build with a modern toolchain.** Compile the game with GCC or Clang
   on Linux (x86-64), in place of Visual C++ 6 under Wine. Under way:
   `build/clang/build.sh` compiles and links the game with clang-cl and
   lld-link, still for 32-bit Windows ([`docs/CLANG.md`](docs/CLANG.md)).
2. **Take out Windows.** Replace the Win32, Direct3D 8, DirectInput,
   DirectSound, DirectPlay and Winsock code with portable layers (SDL2,
   OpenGL or Vulkan, BSD sockets). The modern build's SDL2 sound and C
   mixer are the start. Under way: Direct3D 8 through DXVK Native, a Win32
   layer on SDL2 and POSIX, our own D3DX
   ([`docs/PORTING.md`](docs/PORTING.md)). A 32-bit Linux build now links
   and starts; it is not yet tested with the game's data
   ([`docs/LINUX.md`](docs/LINUX.md)).
3. **64-bit and portable C.** Remove the inline x86 assembly, and the
   assumptions of a 32-bit pointer and of retail's memory layout.
4. **Android and ARM64.** Cross-compile for Android; then VR through
   OpenXR.

Work happens on branches; `master` holds this README and upstream's tree.

## Game data

As upstream: this repository holds no data of the game. You need your own
copy of *Delta Force: Black Hawk Down* and *Team Sabre*
([`docs/LICENSE_NOTES.md`](docs/LICENSE_NOTES.md)).

---

# dfsrc (upstream)

Delta Force: Black Hawk Down (NovaLogic, 2003) and its expansion Team
Sabre (2004), rebuilt from source, for preservation. The legacy build is
to compile to exactly the machine code of the retail game; the modern
build is to make it playable on modern machines.

The retail game is *Delta Force: Black Hawk Down* (USA, V1.5.0.11) with
*Team Sabre* (USA, V1.2.0.0) installed over it. This repository holds no
part of its data: `make retail` installs it from your own images of the
two discs (`docs/BUILDING.md`).

## Status

* `dfbhd.exe`, the game, links from our source and runs under Wine
  (`build/run.sh` and the steps of `build/run-steps/`: the missions, the
  movies, multiplayer). The functions that are not written yet are
  stubs. `progress/README.md` gives how much of each binary compiles to
  the exact bytes of the retail game.
* The modern build (`docs/MODERN.md`) has no disc check, plays the movies
  with an open-source Bink player (on FFmpeg), outputs the sound through
  SDL2, and fixes retail bugs (`docs/RETAIL_BUGS.md`). It keeps its
  settings and saved games in its own directory.
* The release archives also hold our builds of the LAN client
  (`dfbhdlc.exe`), the mission editor (`dfbhdmed.exe`), the in-game
  browser (`IBrowse.dll`, `IBGL.dll`, `CMPRSSH1.DLL`) and the mod tools
  (`pack.exe`, `TrnGen.exe`, `TextTool.exe`, `nlascexp.dle`) and the
  object editor (`df4oed.exe`), in the place of the retail files
  (`build/shipped.txt`). `build/medrun.sh`, `build/oedrun.sh` and
  `build/tooltest.sh` compare the editors and the tools with retail.

## Play

Download a release (or the nightly) and install it from your own discs,
disc images or installed game: [`docs/INSTALL.md`](docs/INSTALL.md). It
runs on Windows, and on Linux, Steam Deck and macOS with Wine, Proton or
CrossOver. A release contains no data of the game
([`docs/LICENSE_NOTES.md`](docs/LICENSE_NOTES.md)).

## Build

Needs Linux with Docker (`docs/BUILDING.md`).

```sh
git submodule update --init
ln <your disc images> isos/     # the redump .7z files (isos/SHA256SUMS)
make retail                     # install the retail game into out/retail/
make                            # build every binary that has source
make modern                     # the modern build: out/dfbhd-modern/linux-run.sh
make progress                   # score our build against the retail binaries
make help                       # everything else
```

Without the discs, `make NODISCS=1 modern` (or `game-dir`, `debug`,
`modern-debug`) makes the same binaries and a release archive,
`out/dfbhd-modern-release-public.tar.gz`, as CI does
(`.github/workflows/ci.yml`). `make progress-ci` then checks the build
against the recorded hashes of `progress/hashes/`, without the retail
binaries.

## Progress

How much of each binary compiles to exactly the bytes of the retail game,
function by function, and how the scoring works:
[`progress/README.md`](progress/README.md).

## Layout

* `src/` -- our source: a Visual C++ 6 project per binary
  (`src/<binary>/`); the outputs go in `src/built/`.
* `build/` -- the build scripts (`build/build.mk`, `build/compile.sh`:
  the build; `build/discs.py`: the retail install;
  `build/reference.sh`, `build/progress.sh`: the scoreboard;
  `build/variant.sh`, `build/package.sh`, `build/mkinstall.py`: the game
  directories and the release archives).
* `progress/` -- the scoreboard's baseline and evidence
  (`progress/targets.py`: what is scored; `progress/COMPILERS.md`: what
  built each binary).
* `docs/` -- `BUILDING.md`, `INSTALL.md`, `MODERN.md`, `PLAN.md`,
  `LICENSE_NOTES.md` and the notes on each binary.
* `ext/tools/`, `ext/toolchains/` -- the reconstruction tools and the
  compilers (submodules).
* `isos/` -- your disc images (not committed; `isos/SHA256SUMS` is).
* `.github/` -- CI and the releases.

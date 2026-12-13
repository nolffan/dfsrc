# dfsrc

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
  (`pack.exe`, `TrnGen.exe`, `TextTool.exe`, `nlascexp.dle`), in the place
  of the retail files (`build/shipped.txt`). `build/medrun.sh` and
  `build/tooltest.sh` compare the editor and the tools with retail. The
  object editor (`df4oed.exe`) is not finished: its link still has stubs.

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

# dfsrc

Delta Force: Black Hawk Down (NovaLogic, 2003) and its expansion Team
Sabre (2004), rebuilt from source, for preservation. The legacy build is
to compile to exactly the machine code of the retail game; the modern
build is to make it playable on modern machines.

The retail game is *Delta Force: Black Hawk Down* (USA, V1.5.0.11) with
*Team Sabre* (USA, V1.2.0.0) installed over it. This repository holds no
part of it: `make retail` installs it from your own images of the two
discs (`docs/BUILDING.md`).

```sh
git submodule update --init
ln <your disc images> isos/     # the redump .7z files (isos/SHA256SUMS)
make retail                     # install the retail game into out/retail/
make                            # build every binary that has source
make progress                   # score our build against the retail binaries
make help                       # everything else
```

## Progress

How much of each binary compiles to exactly the bytes of the retail game,
function by function, and how the scoring works:
[`progress/README.md`](progress/README.md).

## Layout

* `src/` -- our source: a Visual C++ 6 project per binary
  (`src/<binary>/`); the outputs go in `src/built/`.
* `build/` -- the build scripts (`build/build.mk`, `build/compile.sh`:
  the build; `build/discs.py`: the retail install;
  `build/reference.sh`, `build/progress.sh`: the scoreboard).
* `progress/` -- the scoreboard's baseline and evidence
  (`progress/targets.py`: what is scored; `progress/COMPILERS.md`: what
  built each binary).
* `docs/` -- `BUILDING.md`, `PLAN.md`.
* `ext/tools/`, `ext/toolchains/` -- the reconstruction tools and the
  compilers (submodules).
* `isos/` -- your disc images (not committed; `isos/SHA256SUMS` is).

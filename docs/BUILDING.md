# Building

This file tells what the build needs and what `make retail` does.

## What you need

* **Linux with Docker.** Each step runs in a container (`docker/Dockerfile`).
  The host needs nothing else.
* **The submodules**: `git submodule update --init`.
  * `ext/toolchains/`, the compilers (`progress/COMPILERS.md` tells which).
  * `ext/tools/`, the reconstruction tools.
* **Your own images of the two discs.** This repository does not supply
  them. Put them in `isos/` at the root of the checkout, or set
  `DFSRC_ISOS=<directory>` (make mounts that directory read-only in the
  container). The directory must hold the files, not symbolic links to
  files outside it: the container cannot follow those. A hard link is
  good and uses no more disk: `ln <image> isos/`.

  The images must be the redump dumps:

  * `Delta Force - Black Hawk Down (USA) (v1.5.0.5)`
  * `Delta Force - Black Hawk Down - Team Sabre (USA) (v1.5.0.5)`

  Each one can be:

  * the redump `.7z` (it is read in place; nothing is unpacked to the disk);
  * its `.bin` (2352-byte MODE1 sectors), with or without its `.cue`;
  * a `.iso` made from the `.bin` (2048-byte sectors).

  `isos/SHA256SUMS` gives the SHA-256 of each of these files. `make retail`
  hashes each image that it uses and stops if the image is not in that
  list. `DFSRC_IMAGE_CHECK=0` accepts a different image; then the install
  is correct only if each installed file is correct, which is always
  checked. To check your files yourself:

  ```sh
  cd isos && sha256sum -c --ignore-missing SHA256SUMS
  ```

* **About 6 GB of disk**: 2.6 GB for the docker image, 1.3 GB for the two
  `.7z` files in `isos/` (none if they are hard links), 1.3 GB for the
  installed game in `out/retail/`, and 0.6 GB for the Wine prefix.

## `make retail`

`make retail` installs the retail game into `out/retail/dfbhd-ts-usa/`.
It does this one time; later runs only check the files.

* `game/` is the game directory: *Black Hawk Down* as its setup installs
  it ("Large Install"), with *Team Sabre* installed over it.
* `cd/DFBHD/` holds the three movies (`DFBHDi.bik`, `DFBHDm.bik`,
  `DFBHDo.bik`). The game plays them from the disc; no setup installs
  them.

`build/discs.py` does the install. It does not run the setups. It reads
the bytes of each file from the disc images, as `build/retail-files.txt`
gives them, and checks the size and SHA-256 of each file.
`build/retail-files.txt` holds no game data. `make retail-list` (`build/discs.py
scan`) writes it again from the discs: it reads the ISO 9660 file system
and the InstallShield headers (`data1.hdr`) of the two setups.

### What the setups install

| Disc | Setup type | Files |
|---|---|---|
| *Black Hawk Down* | "Large Install" | the "Program Executable Files" group (25 files, compressed in `data2.cab`) and the "Data" group (`dfbhdlc.exe`, on the disc) |
| *Team Sabre* | "Small Install" (its only one) | its "Program Executable Files" group (6 files, in `data2.cab`). Its `menumus.sbf`, `Startup.htm` and `UPDATE.WIZ` replace those of *Black Hawk Down* |

"Small Install" of *Black Hawk Down* is the same as "Large Install",
without `dfbhdlc.exe`.

### The movies on the disc

The disc directory gives a false size for each movie, approximately ten
times the real size. Thus the files overlap each other and the files after
them on the disc. The real size is in the Bink header. Each movie ends
where the next file on the disc starts. Both discs have the same three
movies.

## The scoreboard

`make progress` scores our build against the retail binaries
(`progress/README.md`). It copies the binaries into `out/reference/` the
first time (`build/reference.sh`).

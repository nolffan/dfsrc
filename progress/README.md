# progress/ -- how much of the build is byte-identical to the retail game

The legacy build must compile to exactly the machine code of the retail
game: *Delta Force: Black Hawk Down* V1.5.0.11 with *Team Sabre* V1.2.0.0.
This directory holds the record of the work, the description of what is
scored, and the evidence that the scoring needs. The scoreboard writes
the table in the top-level `README.md` from it.

```sh
make                       # build (the scoring reads its output)
make progress              # score it; fails on a regression
make progress-update       # record the score here and in README.md
make progress-ci           # the check without the retail game
```

The tools are in `ext/tools/` (`progress.py`, `ratchet.py`, ...). The
walk-through is `ext/tools/guides/14_progress.md`.

## What is scored

`targets.py` gives each shipped binary, where its own code is, and where
our build of it is. `ext/tools/progress.py` and `ext/tools/ratchet.py`
know no binary by name. To add a binary, add it in `targets.py`, with the
evidence for its ranges.

| Binary | Compared against | Our side |
|---|---|---|
| `dfbhd.exe`, `dfbhdlc.exe`, `dfbhdmed.exe`, `APIClient.dll`, `IBrowse.dll`, `IBGL.dll`, `CMPRSSH1.DLL`, `UPDATE.EXE`, `REVUPDAT.EXE`, `pack.exe` | the retail binaries, copied from the installed game into `out/reference/` (`build/reference.sh`) and checked against `reference.sha256` | the image that the build makes, and each object and library of ours that its link reads (the response file beside the image). A binary with no build yet scores as all unwritten, and is counted |

The retail images have no symbols. Thus the scoreboard finds their
functions from the code (call targets, vtables, callbacks, exports, ...)
and searches for each of our compiled functions in the image. A function
is **identical** when our bytes are the retail bytes at all locations,
except where the linker writes an address (relocations).

Each retail function gets one status (`out/progress/functions.csv`):

| Status | Meaning |
|---|---|
| `identical` | our code is the retail code, relocations aside |
| `near` | we have the function, but the bytes are different |
| `small` | we have it, but it is almost all relocations: reconstructed, not verified |
| `attempted` | no match, but the source cites the address |
| `todo` | we have no code for it yet |
| `crt` | outside the binary's own code (`app` in `targets.py`): the static C runtime and C++ library, the import thunks. Listed, not counted |
| `middleware` | third-party code inside the binary's own code. Listed, not counted |

Three more statuses are for functions of OURS. They are not counted:

| Status | Meaning |
|---|---|
| `unplaced` | written and linked, but no shipped function is placed for it |
| `unlinked` | compiled, but our link does not use it |
| `driver` | emitted only by a scoring driver (none here) |

The bars in `README.md` are identical bytes divided by all counted bytes.

### What is not counted

* **The C runtime.** Every scored binary links the C runtime statically
  (`libcmt.lib`, and `libcpmt.lib` in the game). It is after the binary's
  own code. `targets.py` gives the boundary of each binary and how it was
  found (`ext/tools/libscan.py`). Each boundary is provisional until our
  `.map` gives it.
* **D3DX** (`middleware`). The game, `dfbhdlc.exe` and the mission editor
  link `d3dx8.lib` of the DirectX 8.1 SDK as one block inside their own
  code. D3DX includes its own copies of the IJG JPEG library and zlib.
* **Bink and the Microsoft runtime**: `binkw32.dll` and `MSVCRT.DLL` are
  not scored.
* **The hand-written assembly** of the game (the `_text` and `_TEXT`
  sections) is not in `app` yet. Add it when its objects are known.

## The files

| File | What it is |
|---|---|
| `targets.py` | the scored binaries and their regions, with the evidence |
| `COMPILERS.md` | the toolchain of each binary, from its Rich header |
| `identical.txt` | each function verified identical (`target<TAB>function`); `make progress` fails if one stops matching |
| `summary.json` | the figures of the recorded run, from which `README.md`'s table is made |
| `reference.sha256` | the retail images that are scored |
| `hashes/` | what `make progress-ci` checks against, without the retail game |
| `evidence.json` | what the recorded run used (the retail images, the builds, the toolchains) |

## The first baseline

The first baseline has no build: 13,209 functions, all unwritten, in
3,833,857 bytes of counted code.

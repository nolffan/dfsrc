<!--
The text of each release (the job "release" of .github/workflows/ci.yml).
{{TAG}}, {{ARCHIVE}} and {{REPO}} are replaced; this comment is removed.
-->
## Download

| File | What it is |
|---|---|
| `dfsrc-{{ARCHIVE}}.tar.gz` | **Use this one.** *Delta Force: Black Hawk Down* with *Team Sabre*, built from source, with the fixes and features of the modern build. |
| `dfsrc-debug-{{ARCHIVE}}.tar.gz` | The same build with debug information. Use it to report a crash. |

**The archives do not contain the data of the game.** The install scripts in each archive copy the data from your own copy of the game, and check each file:

- the two US discs (in a drive or mounted), or their images (`.iso`, `.bin`/`.cue`, `.img`, `.mdf`; unpack a `.7z` first). The redump dumps are:
  - `Delta Force - Black Hawk Down (USA) (v1.5.0.5)`
  - `Delta Force - Black Hawk Down - Team Sabre (USA) (v1.5.0.5)`
- or an installed game directory (Black Hawk Down with Team Sabre, US, 1.5.0.5). The movies are on the disc only: give the disc too, to get them.

The full guide is [INSTALL.md](https://github.com/{{REPO}}/blob/{{TAG}}/docs/INSTALL.md).

**What the archive holds.** All the programs are built from this source:

| File | What it is |
|---|---|
| `dfbhd.exe` | the game |
| `dfbhdlc.exe` | the LAN client (the game for LAN play only) |
| `dfbhdmed.exe` | the mission editor |
| `IBrowse.dll`, `IBGL.dll`, `CMPRSSH1.DLL` | the in-game browser, its game list and its compression library |
| `pack.exe` | the tool for PFF resource files (also in `modtools/`) |
| `modtools/TrnGen.exe`, `modtools/TextTool.exe`, `modtools/nlascexp.dle` | the terrain generator, the text tool and the 3ds Max export plugin of the *Team Sabre* mod tools |
| `modtools/df4oed.exe` | the object editor of the mod tools (it reads `.ASE` and `.3da` models and exports `.3DI` models) |

The install scripts copy only the data and two third-party DLLs (`APIClient.dll`, `MSVCRT.DLL`) from your copy of the game.

**Each release is the full game, not a patch.** For a first install, unpack it into a new, empty directory and run the install script. To upgrade, copy the files of the new archive over the installed game (on Linux: `tar xzf <archive> --strip-components=1 -C <game directory>`). Do not run the install script again: the data from your discs, your settings and your saved games stay.

### Windows

Unpack the archive. Drop the two disc images (or the mounted discs, or the folder of an installed game) onto `windows-install.bat`. Then start `dfbhd.exe`.

### Linux and Steam Deck

The game runs with Wine or Proton.

```sh
tar xzf dfsrc-{{ARCHIVE}}.tar.gz
cd dfsrc-{{ARCHIVE}}
./linux-install.sh /path/to/bhd.cue /path/to/teamsabre.cue
./linux-run.sh
```

On a Steam Deck, add `dfbhd.exe` as a non-Steam game and select a Proton version in its compatibility settings.

### Mac

The game runs in CrossOver (or another Wine for macOS). Unpack the archive, mount the two disc images (or put them in the folder of the game) and double-click `mac-install.command`. Then start `dfbhd.exe` in a CrossOver bottle with "Run Command". If macOS does not open the script, [INSTALL.md](https://github.com/{{REPO}}/blob/{{TAG}}/docs/INSTALL.md#mac-crossover-whisky) tells what to do.

## What the modern build adds

- No disc check: the movies play from the game directory.
- Movies through an open-source Bink player (FFmpeg), and sound through SDL2: no proprietary libraries.
- Settings and saved games in the game directory, not in the registry.
- Fixes for bugs of the retail game ([RETAIL_BUGS.md](https://github.com/{{REPO}}/blob/{{TAG}}/docs/RETAIL_BUGS.md)).

All of it is in [MODERN.md](https://github.com/{{REPO}}/blob/{{TAG}}/docs/MODERN.md). What is ours and what is open source: [LICENSE_NOTES.md](https://github.com/{{REPO}}/blob/{{TAG}}/docs/LICENSE_NOTES.md).

## Testing

The game is a 32-bit Windows program. It is tested on Linux with Wine; Windows and macOS had less testing. Report problems in the [issues](https://github.com/{{REPO}}/issues). Tell your system, and attach `dfsrc.log` from the game directory if the debug build wrote one.

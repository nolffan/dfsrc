# dfbhd.exe: notes for the modern build

This file records retail behaviour that is not a bug, but that the modern
build of the game must examine. Each item gives what the retail code does
and the address of the function. The modern build can keep, change or
remove the behaviour; record the decision here.

## To review for the modern build

* Clears and copies of blocks of separate globals. These functions clear
  or copy one block that starts at the first global of a group:
  * `InitClient` 0x4258d0: 0x71f4b8, 0xa7d94 bytes (done).
  * `InitHud` 0x500bd0: 0xbf0058, 0x22c bytes (done: see "Decisions").
  * `WinMain` 0x569e60: 0xf654e0, 0xbc bytes, and 0xf655a0, 0x28 bytes.
  * `MakeGameStats` 0x4a3960: 0x9f72e0, 0x2bb8 bytes.
  * `InitGSys` 0x4f90c0: 0xb7fe60, 0x8b8 bytes (done).
  * `ClearItems` 0x414c30: 0x714410, 0x1000 bytes (done).
  * `LodStorageStream::LodStorageStream` 0x538990: 0xe5d750, 0x201c bytes.
  * `StartMission` 0x4b9460: 0x9f52a0, 0x18 bytes (done).
  * `ApplyGameOptions` 0x4daf30: a copy to 0x9f20b4, 0xa dwords (done).

  In retail each block is one object. In our source the block is a
  group of separate globals, so the clear or copy is correct only when
  our link puts the globals in retail's order. The modern build must make
  each group one structure. `ext/tools/structscan.py` lists them
  (`out/gen/structscan-dfbhd.txt`).
* `g_NwGate` (0x9ddb10, `novaworld.cpp`) is one structure of 0x194
  bytes in retail. `g_StatusLobby`, `g_StatusPort`, `g_StatusLabel` and
  `g_StatusAddr` (0x9ddc10..0x9ddca0) are its fields at +0x100..+0x190, but
  our source declares them as separate globals. Thus what the code writes
  through one name, the other name does not see. The modern build must
  make them fields of `g_NwGate` (multiplayer).
* The server always gives a slot to one address (`netsock.cpp`,
  `netsock_HandleJoin` 0x5befe0 and `netsock_ReuseConn` 0x5bef00): when
  the server is full, a join request from the address 65.211.238.x with
  the port 0xdead gets the slot 1, and the client that had the slot 1 is
  disconnected.

## Decisions

* No CD check (`main.cpp`, `CheckCD` 0x4699d0 and `GameStart`). Retail
  reads the drive letter of the disc from `assets.cd` into `g_GameDir`.
  `CheckCD` then sets `g_HaveCD` only when `dfbhd\dfbhdi.BIK` on that
  drive has 300000000 bytes or more and the volume is a CDFS volume with
  the name DFBHD. On the disc the file has 30888360 bytes. Thus the
  directory of the disc must give a false size, as a protection from
  copies. Without `g_HaveCD` the main menu makes Single Player and
  Multiplayer grey. The modern build sets `g_HaveCD` to 1, and
  `g_GameDir` to `.`: the game reads the files of the disc (the movies)
  from `dfbhd\` in its own directory. `build/variant.sh` puts them there.
* The block of the HUD globals, 0xbf0058..0xbf0284 (`hudblock.h`).
  `InitHud` and `Unknown501fc0` clear 0x22c bytes from `g_bf0058`, and
  `Hook467970` fills fields of the block by their offsets. In our link
  `g_bf0058` has 0x14 bytes: the clear set `g_MapObj` to 0 and wrote
  over the table of the HUD hits, and `UpdateHudHits` failed in the first
  frame of a mission. The modern build gives `g_bf0058` the 0x22c bytes,
  and each name of the block is a field at its retail offset.
* The other blocks of globals (`dfsrc_blocks.h`, `src/dfbhd/blocks.c`,
  `build/blocks.py`): `InitClient`, `ClearItems`, `StartMission`,
  `InitGSys` and `ApplyGameOptions`. The modern build clears (or copies
  into) each member of the block, at our address, in place of one
  memset (or copy) from the first member. After the link,
  `build/blocks.py` writes the table of the members into the exe; it finds
  them from the retail address in the comment of each definition.
  `build/blocks.py <exe> --list` shows the table. Before, the memset of
  `InitClient` cleared 0xa7d94 bytes after our `g_ClientDone`, over the
  globals of other modules.

## The sound mixer

The scored build links NovaLogic's assembly mixer (`src/dfbhd/mixer.asm`,
docs/DFBHD.md, "How the mixer works"). The assembly uses MMX and changes
its own code. The modern build uses a C version of it,
`src/dfbhd/mixc.c` (with `mixc.h`), and does not link `mixer.obj`.

* `mixc.c` has the state and the algorithm of the assembly: 24 channels,
  each with a current sound, a loop sound and a queue of 16 sounds; the
  mix at 22050 Hz; each output sample is the mean of 4 reads of the
  sound; the gains come from the two pan tables of the assembly (copied
  into `mixc.c`) and from the volume squared; the output stage has a
  64-sample delay, a 128-sample low band and the two-tap echo of the
  reverb settings. It calculates with 16-bit words and saturates them as
  the MMX instructions do.
* It sets `g_Ticks60a924` and `g_Unknown60a928` (the level of channel 0)
  each 1024 samples, as the assembly does. The game reads them.
* It also defines the other names that `mixer.asm` exports: `g_DsRate`,
  `g_DsBlockAlign`, `g_DsMode`, `g_DsChannels`, `mix_Reset`,
  `mix_Queued`, `SoundDoneThunk`, `dsnd_Restore` and `dsnd_Suspend`.
* The functions have C arguments. `audiowav.c` and `sndbank.c` call
  them under `#ifdef DFSRC_MODERN`. The retail `__asm` calls with
  registers stay in the `#else` branch, thus the scored objects do not
  change.
* The game calls the mixer from its main thread. The audio thread of
  SDL calls `mixc_Fill`. A critical section keeps the state of the mixer.
  (The assembly used two flags, and a fill wrote nothing while a flag
  was set.)
* The output is the same as the output of the assembly.
  `make mixtest` (`build/mixtest.sh`) builds one scenario
  (`build/mixtest.c`) two times, with `mixer.obj` and with `mixc.c`:
  sounds of each format, loops, stops, changes of the parameters, music
  blocks, the 4 reverb settings of the retail `reverb.def`, 2 and 6
  output channels. The output samples and the levels must be identical,
  bit for bit. The differences are only in cases
  that the retail game does not have:
  * A sound of 0 samples: the assembly loops without end. `mixc.c` plays
    nothing on that channel.
  * A read after the 4 guard samples (only at a very high pitch): the
    assembly reads the memory after the sound. `mixc.c` reads from the
    start of the sound.
  * A `g_SndMode` that is not 0..19: the assembly reads after its table
    of settings. `mixc.c` uses the setting 0.
  * A fault in `reverb.def`: the assembly shows a fatal error. `mixc.c`
    stops the parse and keeps the settings that it has. (The retail game
    does not read `reverb.def`: docs/RETAIL_BUGS.md.)
* `build/link.sh` removes `mixer.obj` from the objects of the link when
  `DFSRC_CFLAGS` has `/D DFSRC_MODERN`, and does not give
  `/SECTION:_text,ERW`. In the scored build `mixc.c` has no code: its
  whole text is in `#ifdef DFSRC_MODERN`. (In the modern build, `lib.exe`
  shows LNK4006 for the names that `mixc.obj` and `mixer.obj` both
  define. The library is not linked; ignore these warnings.)

## The sound output: SDL2

The scored build plays the mix through DirectSound (`dsound.c`): the
timer thread fills a DirectSound buffer. The modern build uses SDL2 (an
open-source library, zlib licence) in place of DirectSound.

* `dsound.c` loads `SDL2.dll` at run time (`LoadLibrary` and
  `GetProcAddress`). It has its own declarations of the 7 functions and of
  `SDL_AudioSpec`. VC6 does not compile the headers of SDL.
* `dsound_Open` opens the audio device of SDL: 16-bit samples,
  `g_DsRate` (22050 Hz), `g_DsChannels` (2 or 6), buffers of 512
  samples. SDL converts the output to the format of the device. The
  callback of SDL calls `mixc_Fill`. `dsound_Update` (the timer) does
  nothing.
* When the game is not active (`WM_ACTIVATEAPP`), `dsnd_Suspend` pauses
  the device, and `dsnd_Restore` starts it again. Retail has the same
  result: a DirectSound buffer without the global focus is silent, and
  the timer does not fill it. If the mixer started while the game was
  not active, `dsnd_Restore` opens the device.
* If `SDL2.dll` is not there, or SDL cannot open a device, the game runs
  without sound. The modern debug build writes the cause in `dfsrc.log`.
* `build/variant.sh` puts `SDL2.dll` and its licence, `README-SDL.txt`,
  into the game directory of a modern variant. It takes them from the
  official release `SDL2-2.32.10-win32-x86.zip` (sha256
  `d72b0728a315ab25ad43123b89baa2ab6fd7c335a43f737213685d29fd2aa4fe`).
  It keeps the zip in `out/`, and downloads it when it is not there. It
  stops if the sha256 is not correct. The repository does not contain the
  DLL.
* To test without an audio device (for example in the build container),
  set `SDL_AUDIODRIVER=disk`: SDL then writes the output (16-bit
  little-endian samples) into the file that `SDL_DISKAUDIOFILE` gives.
  Wine gives the environment to the game.

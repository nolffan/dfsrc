# dfbhd.exe: notes for the modern build

This file records retail behaviour that is not a bug, but that the modern
build of the game must examine. Each item gives what the retail code does
and the address of the function. The modern build can keep, change or
remove the behaviour; record the decision here.

## To review for the modern build

* The movies of Options > Credits (docs/TOUR.md, the second tour,
  `build/run-steps/movies.txt`): our Bink player shows the same frames
  as retail, but some frames later (the pictures at 3 s, 10 s and 30 s of
  the movie of the end and of "Irene"). Examine the start time of the
  player and its frame clock.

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
* The blocks of globals (`src/dfbhd/gblocks.h`). In retail some groups
  of globals are one object: a function clears the group, or copies into
  it, from its first address. Before, our source declared each member as
  a separate global. Thus the clear or the copy wrote over the globals of
  other modules in our link: for example, the memset of `InitClient`
  cleared 0xa7d94 bytes after our `g_ClientDone`. Now each group is one
  object in the source, in all builds, and the old names are macros to
  its fields (the scored code does not change):

  | Block | Bytes | The function | Header |
  |---|--:|---|---|
  | 0x71f4b8 `g_ClientBlock` | 0xa7d94 | `InitClient` 0x4258d0 | `blk_client.h` |
  | 0x714410 `g_ItemBlock` | 0x1000 | `ClearItems` 0x414c30 | `blk_items.h` |
  | 0x9f52a0 `g_Sums` | 0x18 | `StartMission` 0x4b9460 | `blk_sums.h` |
  | 0x9f20b4 `g_Details` | 0x28 | `ApplyGameOptions` 0x4daf30 (a copy) | `blk_detail.h` |
  | 0xb7fe60 `g_Unknownb7fe60` | 0x8b8 | `InitGSys` 0x4f90c0 | `blk_gsys.h` |
  | 0x9f3660 `g_TextColors` | 0x28 | a table: `StartMission`, `overlay.cpp` | `blk_colors.h` |
  | 0x9ddb10 `g_NwGate` | 0x194 | `NwGateLogin` 0x485640 | `nwgate.h` |
  | 0xbf0058 `g_bf0058` | 0x22c | `InitHud` 0x500bd0, `Hook467970` | `hudblock.h` |

  These were one structure before: 0x96c290 `g_PlayerState` (0xe48),
  0x9f72e0 `g_GameStats` (0x2bb8, `MakeGameStats`), 0xa11730 `g_Credits`
  (0x24), 0xf64ec0 `g_Keys` (0x610), 0xf654e0 `g_Sys` (0xbc, `WinMain`)
  and 0xf655a0 `g_Timer` (0x28, `WinMain`). `structscan.py` also gives
  0xe5d750 (0x201c bytes, `LodStorageStream::LodStorageStream` 0x538990):
  this is not a block. The constructor clears its own object
  (`memset(this, 0, sizeof(*this))`), and the scan takes the address in
  `ecx` from the function before it.
* The block of the HUD globals, 0xbf0058..0xbf0284 (`hudblock.h`).
  `InitHud` and `Unknown501fc0` clear 0x22c bytes from `g_bf0058`, and
  `Hook467970` fills fields of the block by their offsets. In our link
  `g_bf0058` has 0x14 bytes: the clear set `g_MapObj` to 0 and wrote
  over the table of the HUD hits, and `UpdateHudHits` failed in the first
  frame of a mission. The modern build gives `g_bf0058` the 0x22c bytes,
  and each name of the block is a field at its retail offset.
* The other blocks of globals: `InitClient`, `ClearItems`,
  `StartMission`, `InitGSys` and `ApplyGameOptions` clear (or copy into)
  their blocks of the table above. An earlier modern build cleared each
  member at our address (`dfsrc_blocks.h`, `src/dfbhd/blocks.c`,
  `build/blocks.py`). Those files are removed: each block is now one
  object in all builds (the table above), thus the one memset (or copy)
  of retail is correct.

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

## The Bink player (no proprietary Bink library)

Retail plays its movies with `binkw32.dll`, the Bink library of RAD Game
Tools. This library is proprietary. The modern build replaces it with
our `binkw32.dll` (`src/modern/binkw32/`), which uses the Bink decoders
of FFmpeg. The game code does not change: `dfbhd.exe` of the modern
build imports the same eight functions from `binkw32.dll`.

### What the game uses

* `PlayBink` (`credits.cpp`, 0x4d6750) is the only caller. It plays a
  movie on the full screen. `PlayMovie` (`keyremap.cpp`, 0x4e6890)
  finds the file: in the current directory, else in `dfbhd\` of
  `g_GameDir`.
* The movies: `dfbhdi.BIK` (the intro, `menus_Init`), `dfbhdo.BIK` (the
  end of the campaigns, `mnusingle.cpp`), and the `PARAM1` movie of a
  campaign with the flag `PLAY_BINK` (`newgame_Start`), or of a button
  `play_bink_now`. The data names `dfbhdi.bik`, `dfbhdm.bik` and
  `dfbhdo.bik` (`localres.pff`), and `GP.BIK` (`resource.pff`).
  `menus_Init` also tries `prolog.BIK`. The discs have only the three
  `DFBHD*.bik` files (Bink version `i`, 640 x 480, 30 frames each
  second, one stereo audio track at 22050 Hz). A movie that is not
  there does not play.
* The eight imports: `BinkOpenDirectSound`, `BinkSetSoundSystem`,
  `BinkOpen`, `BinkWait`, `BinkDoFrame`, `BinkCopyToBufferRect`,
  `BinkNextFrame` and `BinkClose`, all `__stdcall`, with the decorated
  names (`_BinkOpen@8`, ...). The game reads only `Width`, `Height`,
  `Frames` and `FrameNum` (+0x00..+0x0c) of the `BINK` structure.
  `PlayBink` stops when `FrameNum` is `Frames`, or on the key Escape or
  Space.
* The surface types of `BinkCopyToBufferRect`: 3 (X8R8G8B8), 10
  (R5G6B5), 9 (X1R5G5B5), 5 (A8R8G8B8), 7 (A4R4G4B4) and 8 (A1R5G5B5).
  The game uses the first one that the device can use as a texture.

### The design

We selected a replacement DLL (a "drop-in" `binkw32.dll`), not new
game code under `DFSRC_MODERN`. These are the reasons:

* The game code and the import table do not change. Thus the modern
  build and the release build use the same `PlayBink`, and the release
  build does not change.
* VC6 cannot compile the headers of FFmpeg (C99). A DLL that is
  compiled with mingw-w64 can use them directly.
* The user can put the retail DLL back. The retail `dfbhd.exe` imports
  the same eight functions.
* `nolfsrc` uses the same design for its Bink movies.

`build/bink.sh` does these steps (`build/variant.sh` runs it for the
variants `modern` and `modern-debug`):

1. It gets the FFmpeg 8.1.3 source release from `ffmpeg.org` into
   `out/bink/`, one time. It stops if the SHA-256 is not the one in the
   script. The repository holds no binary.
2. It compiles FFmpeg as DLLs with the mingw-w64 compiler of the build
   image (`gcc-mingw-w64-i686-win32`, `docker/Dockerfile`):
   `avcodec-62.dll`, `avformat-62.dll`, `avutil-60.dll` and
   `swscale-9.dll`. It enables only the `bink` demuxer, the `bink`,
   `binkaudio_rdft` and `binkaudio_dct` decoders and the `file`
   protocol. It does not use `--enable-gpl` or `--enable-nonfree`, and
   it stops if `configure` does not say "LGPL version 2.1 or later". The
   build takes less than one minute. It is done again only when the
   source, the compiler or the options change.
3. It compiles `binkw32.dll`, which links the FFmpeg DLLs dynamically,
   and `binktest.exe` (`build/binktest.c`, the test below). The PE
   headers have no time stamp.
4. It puts `binkw32.dll`, the four FFmpeg DLLs, `COPYING.LGPLv2.1` (the
   licence of FFmpeg) and `README-FFmpeg.txt` (the version, the URL and
   the SHA-256 of the source, and the `configure` options) in the game
   directory. It removes each file before it copies, because the game
   directory has hard links of the retail install.

### The player

* `BinkOpen` opens the file with `avformat` and the video decoder. It
  gives the size, the number of frames and the frame rate from the
  stream. It decodes the first frame.
* The frames use a clock that starts at the first `BinkWait`.
  `BinkWait` returns 1 while the time of the frame `FrameNum` has not
  come. `BinkDoFrame` decodes the frame `FrameNum`.
  `BinkCopyToBufferRect` converts the frame (YUV 4:2:0) with `swscale`
  into the texture of the game, in its surface type. For the 16-bit
  types with alpha, it sets the alpha bits to 1.
* `BinkNextFrame` goes to the next frame. When the game is late, it goes
  to the frame for the time now (not after `Frames`). The frames
  between are decoded but not shown. Thus the picture stays with the
  sound, as with the player of RAD.

### The sound of the movies

Retail gives `BinkOpenDirectSound` to `BinkSetSoundSystem`, and the Bink
library plays the sound through its own DirectSound object. Our player
does not use DirectSound. `BinkOpen` decodes all of the first audio
track to 16-bit PCM (approximately 15 MB for the intro) and opens
`waveOut` (`winmm`). The first `BinkWait` starts the sound and the clock
of the frames at the same time. If `waveOut` cannot open (no audio
device), the movie plays without sound. This is the simplest output
that works on Windows and in Wine. It is independent of the sound of
the game (DirectSound now, SDL2 later). Thus a change of the sound
output of the game does not change the movies.

`DFSRC_BINK_LOG=<file>` (environment): the player writes one line for
each movie that it opens and closes: the size, the frames, the sound
format, the `waveOut` result and the number of frames that it did not
show.

### Tests

* `binktest.exe` plays a movie through the eight functions and writes
  the frames that you select as PPM files. We ran it on `DFBHDi.bik`
  under Wine with our DLL and with the retail DLL (frames 1, 2, 30,
  300, 600, 1000, 1500, 2000, 2516, 2517). The black frames are equal.
  The other frames have a PSNR of 49 dB to 50 dB, with a maximum
  difference of 7 of 255 in a channel: the YUV to RGB conversion of
  `swscale` rounds differently. Our DLL decodes all 2517 frames in
  1.2 s, RAD's DLL in 1.5 s.
* The game: `build/run-steps/intro-movie.txt` starts the game in a new
  game directory and takes pictures while the intro plays.
  We ran it with `out/dfbhd-modern/` and with a copy that has the retail
  `binkw32.dll`. The pictures at each time show the same frames. The
  log shows all 2517 frames in 83.9 s, with 1 frame not shown.
* The sound: with an ALSA `file` device (in `$HOME/.asoundrc`), Wine
  writes the sound of `binktest.exe -play` into a file. With our DLL
  `waveOut` opens, and the file has the sound of the movie (a peak RMS
  level of 10824, RAD: 10228). The `null` device of ALSA has no clock.
  Thus this test does not compare the sound sample by sample, and it
  does not test the sync of the sound with the picture.

### Open items

* Listen to the movies on a machine with an audio device (Windows, and
  Wine with PulseAudio or PipeWire), and check the sync.
* `dfbhdm.bik` and `dfbhdo.bik` were not played in the game; they use
  the same path, and they are of the same format as `dfbhdi.bik`.
* The FFmpeg DLLs import `msvcrt.dll`. On Windows, the system
  `msvcrt.dll` is always used (a known DLL). The tests above ran under
  Wine with the retail `MSVCRT.DLL` in the same directory. Test the
  DLLs on Windows.

* `g_NwGate` (0x9ddb10, `novaworld.cpp`) is one structure of 0x194
  bytes, as in retail. `g_StatusLobby`, `g_StatusPort`, `g_StatusLabel`
  and `g_StatusAddr` (0x9ddc10..0x9ddca0) are its fields at
  +0x100..+0x190 (`src/dfbhd/nwgate.h`, in all builds). Before, our
  source declared them as separate globals, and a NovaWorld server sent
  its reports to the address 0.
* No reserved slot (`netsock_HandleJoin` 0x5befe0, `netsock_ReuseConn`
  0x5bef00). Retail gives the slot 1 of a full server to a join request
  from 65.211.238.x with the port 0xdead (NovaLogic's network), and
  disconnects the client that had it. That network is not NovaLogic's
  now. The modern build refuses that request as "full".
* The network settings are in `network.cfg` in the game directory
  (`netcfg.cpp`; `docs/MULTIPLAYER.md`): a master server, servers for a
  direct IP search, the NovaWorld gate. The search for "LAN IP" games also
  asks these servers. A "LAN IP" server reports to the master server
  (`ServerReport` 0x4ad230) and answers its echo request (the NAT help).
  `tools/dfmaster.py` is the master server. `network.cfg` replaces the
  gate of `_devnova.txt`.

## The display

The modern build changes the display of the game: the screen modes, the
window modes, the wide screen, the antialiasing and the anisotropic
filter. The code is in `src/dfbhd/display.cpp` (with `display.h`). The
game files call it only in `#ifdef DFSRC_MODERN`. The scored build does not
change.

### The settings

The game writes its settings in `dfv.cfg`, in the directory of the game
(the current directory: `linux-run.sh` and the game start there). The game
does not use the registry or APPDATA. Its other files are also in that
directory: `dfvplr.sav` (the players and their saves), `network.cfg`,
`ghw.txt` (the log of GLib2). The modern build adds the section
`// MODERN DISPLAY` to `dfv.cfg`. A retail `dfv.cfg` is correct for the
modern build: the keys that are not in it get their defaults. Retail
ignores the new keys (`ParseOptions2` does not know them).

| Key | Default | Values |
|---|---|---|
| `windowed` (a retail key) | 2 | 0 full screen (exclusive), 1 a window with a frame, 2 a borderless window on all of the screen. The command line `/w` gives 1. |
| `screen_width`, `screen_height` | 0, 0 | the size of the back buffer. 0 0 is the size of the desktop. A size that is not a mode of the adapter becomes the desktop. Options > General > Resolution sets them. |
| `antialias_mode` (a retail key) | 1 | the samples of the multisampling: 1 (off), 2, 4 or 8. Options > General > Full Screen Antialias sets it. |
| `anisotropy` | 16 | the anisotropic filter: 1 (off), 2, 4, 8 or 16. The device can make it smaller (`D3DCAPS8.MaxAnisotropy`). |
| `fov` | 0 | the horizontal field of view of the normal view of the player, in degrees across a 4:3 screen (50..130). 0 is the field of view of the mission. |
| `movies_4x3` | 1 | 1: the movies keep their aspect (black bars at the sides). 0: the movies fill the screen (retail). |
| `menus_4x3` | 1 | 1: the menus are 4:3 in the centre (black bars at the sides). 0: the menus fill the screen (retail: they become wider). |
| `hud_4x3` | 0 | 0: the HUD keeps its aspect, at the edges of the screen. 1: the HUD keeps its aspect, in a 4:3 part in the centre. |
| `bit_depth` (a retail key) | 3 | always 3 (32-bit colour) in the modern build. |

### The screen modes

Retail gives the menu a fixed list of resolutions: 512 x 384 to
2048 x 1536 (`game_res` 3..10, `SetVideoMode` 0x46aa10). The video test
(`VideoResTest` 0x4c8210) starts a full-screen device of 640 x 480,
800 x 600, 1024 x 768 and 1280 x 1024 (and 1600 x 1200 for some cards),
and only the sizes that pass are in the menu. Thus the menu had at most
1280 x 1024 (or 1600 x 1200), only 4:3 and 5:4 sizes. Also 1280 x 1024 and
larger set the antialiasing to off (`menus_SetVideo` 0x4e6b10), and the
button of the antialiasing was grey for them (`CB_FSAntiAlias` 0x4e6ca0).

The modern build:

* `game_res` is an index of the list of the screen modes of the adapter:
  each size of the 32-bit modes (`IDirect3D8::EnumAdapterModes`,
  `D3DFMT_X8R8G8B8`) one time, 640 x 480 or larger, smallest first, and
  the desktop. `SetResolutions` makes the list from `screen_width` and
  `screen_height`. The button of the resolution shows the size (for
  example "1920x1080"): `display_ResString` gives `button_DrawAll` the
  text in place of the strings `RES_*` of the menu file.
* The video test does not test the sizes with a full-screen device. (A
  system that cannot change the mode, as Wine on a virtual display, made
  each test fail, and then the game stopped.) It makes its device in a
  window. It sets the bit depth to 32 bits; the button of the bit depth is
  grey (`hw3d_matchz` 1).
* If a mode fails, `menus_SetVideo` tries the next smaller mode of the
  list.
* The antialiasing can be on at each size; the menu gives up to 8 samples
  (`DefaultVideo2`: retail gives up to 4). `GHW::CheckAAModes` gives the
  sample counts that the device can use.

### The window modes

`SetVideoMode` (modern) sets the style of the window for the mode, then
makes the device:

* Full screen: a window without a frame and an exclusive Direct3D device.
* A window: a frame and a title, and a client area of the size of the
  mode, in the centre of the work area. If the window is larger than
  the work area, the client area becomes smaller, with the same aspect:
  Present scales the back buffer to it. (Retail kept a client area of
  640 x 480, and its clamp of the place was wrong: docs/RETAIL_BUGS.md.)
  `Ghw_Init` sets the size of the window to the back buffer, thus
  `SetVideoMode` places the window again after `Ghw_Init`.
* A borderless window: a window without a frame on all of the primary
  screen, and a Direct3D device in a window. Present scales the back
  buffer to the window. Thus a mode that is smaller than the desktop is
  scaled up. The positions of the mouse are given in pixels of the back
  buffer (`display_MapMouse` in the window procedure).

The multisampling works in each mode: in a window with multisampling
`GHW::Init` uses `D3DSWAPEFFECT_DISCARD` (retail does this already), not
`D3DSWAPEFFECT_COPY`.

### The anisotropic filter

Retail sets `D3DTSS_MAXANISOTROPY` 2, but it uses only the filters
`D3DTEXF_POINT` and `D3DTEXF_LINEAR` (`GHW::Flush`), with mipmaps
`D3DTEXF_POINT`. In the modern build `GHW::Flush` calls
`display_SetFilter`: a stage with the linear filter gets
`D3DTEXF_ANISOTROPIC` for the minification, `D3DTSS_MAXANISOTROPY` from
`anisotropy` (not more than the caps of the device), and linear mipmaps.

### The wide screen

* The 3D view is Hor+: the vertical field of view is the one of a 4:3
  view, and the horizontal field of view is wider. The field of view of
  the game is horizontal. `SetViewMatrix` and `SetViewMatrixAt`
  (`texcache.cpp`) calculate the vertical field of view with the factor
  `display_Aspect` ((w / h) / (4 / 3), 1 for a view that is not wider than
  4:3). `SetCamera` (`chardefs.cpp`) makes the planes of the view, which
  remove the objects that are not in the view, with the same factor.
  The scopes and the other views in render targets are square: they do
  not change.
* The menus (800 x 600 units) are 4:3 in the centre of the screen
  (`menus_4x3`). `mnu_Init` gives them the scale of the height for x and
  y. `mnu_Draw` moves the 2D vertices of GLib2 by the left bar
  (`display_Begin2D`: `GVertexBuffer::Lock` and `Unlock` add it to the x
  of each vertex of `g_VB`). The mouse of the menus (`button.c`,
  `scrollbar.c`, `cursor.c`, `mnucursor.cpp`) subtracts it. The 3D models
  of the menus (`menuctrl.cpp`) get the same offset.
* The HUD (1024 x 768 units, `ViewPoint` and `DrawViewText` in
  `vshaders.cpp`) uses the scale of the height for x and y. A point in the
  left third of the units stays at the same distance from the left edge,
  a point in the right third from the right edge, and the centre stays in
  the centre (`display_HudPoint`). The x 0 and 1024 are the edges of the
  screen: a picture of all of the screen (a fade, a flash) stays on all
  of the screen. The fonts of the game (`LoadGameFonts`), the boxes of the
  texts and the scope ring use the width of a 4:3 screen of the same
  height (`display_Width43`).
* `LoadGameFonts` had fonts only for a width of 640, 800 or 1024 and
  more. A 4:3 width of 641..1023 (for example 960 for 1280 x 720) gets
  the fonts of 800.
* The movies (`VideoUpdate`, `credits.cpp`) keep their aspect in the
  centre of the screen (`movies_4x3`).
* The loading screen and the briefing (the picture of the mission with
  the bar of the load, the errors and "Continue": `DrawLoadScreen`
  0x4b8ba0 and `StartMission`) are 4:3 in the centre with `menus_4x3`, as
  the menus. `display_LoadRect` gives the rectangle of the picture, and
  `display_Load43` puts the HUD units of the bar and of the texts in the
  4:3 part. The sides are cleared to black (retail clears with the last
  clear colour, which the picture hides).
* The scope: `DrawScopeRing` draws the lens as a circle (retail: an
  ellipse on a screen that is not 4:3, docs/RETAIL_BUGS.md), and the
  dark ring around it goes to the corners of the screen
  (`display_ScopeOuter`, also in `DrawShaderPass`).

### Tests

`build/run.sh` takes `RUN_SCREEN=<w>x<h>`, the size of the virtual
display (default 1024x768). In the modern build it is the desktop.
`build/run-steps/widescreen.txt` (the menus) and
`build/run-steps/widescreen-scope.txt` (the steps of `scope.txt` for
1920 x 1080: the view, the HUD, the scope, the night vision and the map)
`build/run-steps/widescreen-sniper.txt` (the same with the M24 and its
scope) and `build/run-steps/widescreen-night.txt` ("Radio Aidid", the
night vision) take the pictures at 1920 x 1080.

The results at 1920 x 1080 (Wine, llvmpipe):

* The menus, the loading screen and the briefing are 4:3 in the centre,
  with black sides. The mouse is correct.
* The HUD keeps its aspect at the edges. The small map is round.
* The scope of the M24 is a circle. The dark ring covers the corners.
* The night vision covers all of the screen.
* `anisotropy` 16 against 1: the planks of the dock at a low angle stay
  sharp; with 1 they become blurred, with a visible step between the
  mipmaps.
* `antialias_mode` 4: the device has 4 samples (`ghw.txt`: `aa4`).
* `windowed` 0, 1 and 2 start. With 0 the device is full screen at the
  size of the desktop (`ghw.txt`: `Fullscreen`).
* Wine on a virtual display (Xvfb) cannot change the display mode, and
  the adapter gives only the size of the display. Thus the tests do not
  show a full-screen mode of another size, or the step to the next
  smaller mode when a mode fails.

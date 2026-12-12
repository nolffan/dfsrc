# build/cmp: the comparison of our builds with retail

* `build/retail-run.sh retail|ours [seconds]` runs retail's exe (or our
  legacy link) with a fake disc. Use it in the build container, as
  `build/run.sh`.
* `png.py x0,y0,x1,y1 a.png b.png ...` gives the mean RGB of a region.
* `grid.py a.png b.png` gives the difference of the mean brightness in an
  8 x 6 grid.
* `deadcount.py <run dir> [our map]` counts the objects of the world that
  are alive and dead, for each side. It reads a run of `RUN_DUMP=1`
  (`heap.bin` and `mem.bin`). Without a map, the addresses are retail's.
* `unlock.py <dfvplr.sav> [player]` opens all missions (also those of
  Team Sabre) for the first pilot. It gives the pilot the name of the
  text `Menu/CS_SUPERFUZZY` of `game.bin`, "Vendela": for that pilot
  `ListCampaignMissions` (0x4e08d0) opens each mission of `MisList.txt`.
  It also sets `PLAYER+0x3544` to 1; without it, `initnewgame` shows the
  credits and the movie of the end one time. Then all missions are in the
  list INSTANT ACTION of the menu Single Player. This works for retail,
  legacy and modern. The game writes `dfvplr.sav` at the first run.
  (A player can also type the name "Vendela" in Player Info.)
* `build/run-steps/tour-<mission>.txt`: the tour (docs/TOUR.md). Each
  file starts one mission from the list INSTANT ACTION (the pilot of
  `unlock.py`) and takes pictures at fixed times while the player does not
  move.
* `build/run-steps/sp-mission1-long.txt` goes into the first mission and
  takes screenshots up to 200 seconds.
* `tour-run.sh retail|legacy|modern <steps> <name> [seconds]` runs one
  build with a steps file (the second tour, docs/TOUR.md). Before the
  run it copies `dfvplr.sav` and `dfv.cfg` from `$TOUR_INIT` (default
  `out/tour2/init`). Each build has its own run directory and Wine
  prefix in `out/tour2`. After the run it moves the pictures, the logs,
  `audio.raw` and the dumps to `out/tour2/<name>`. With `RUN_AUDIO=pulse`
  it uses the image `dfsrc-audio` (docker/audio).
* `memhack.py` reads and changes the memory of the running game for the
  steps `patch`, `getpos`, `setpos` and `chan` of `build/run.sh`. It
  finds a hex pattern (`??` is any byte) in the exe file, and uses that
  address in the game: the exes have no relocations. Do not read all the
  image of the game through `/proc/<pid>/mem`: this stops the game for
  some seconds, and in a multiplayer test the other side loses the
  server.
  * The win and the loss of a mission: `ServerCheckGameOver` (0x4a2ba0)
    tests the end of the game with `f64020040f84????????6a02e8`. The
    steps files `end-win.txt` and `end-lose.txt` change this test.
  * `getpos <file>` and `setpos <file> <metres>`: the place of the
    player (`g_PlayerState.player`, OBJECT+0x08). In a multiplayer test
    (`mp-face-host.txt`, `mp-face-join.txt`) the client writes its place,
    and the host goes 5 m in front of it and turns to it.
  * `chan <hex address>`: the sounds of the channels of the mixer
    (0x60ae40 in retail, 0x609e40 in legacy).
* `audio.py <audio.raw>... [--seg <mark> <mark>]` gives the length, the
  start of the sound, the peak, the RMS, the RMS of each second and the
  energy in 8 octave bands. `--seg` uses the marks of the step `mark` in
  the `steps.log` beside the file.
* `same.py a.png b.png` gives the count of the pixels that are not the
  same. `sheet.sh <out.png> <columns> <png>...` makes one picture of many
  (ImageMagick of the build image).

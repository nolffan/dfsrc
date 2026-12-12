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

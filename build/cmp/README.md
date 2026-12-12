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
* `unlock.py <dfvplr.sav>` sets the flag of the cheat pilot. This flag
  alone does not open the missions (to examine).
* `build/run-steps/sp-mission1-long.txt` goes into the first mission and
  takes screenshots up to 200 seconds.

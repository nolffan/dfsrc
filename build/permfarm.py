#!/usr/bin/env python3
"""The permuter farm for dfbhd.exe: ext/tools/permfarm.py with this
project's target, image, sources and objects.

  build/permfarm.py list           out/permfarm/queue.tsv (the near functions)
  build/permfarm.py run [--jobs 5] [--workers 3] [--time 480]
  build/permfarm.py report         the results, identical first

The runs are in /var/tmp/dfsrc-permfarm/<addr>/ ($PERMFARM_DIR). Do not
change the sources of dfbhd while the farm runs: it compiles them. The
guide is ext/tools/guides/22_permuter.md (section 7).
"""
import os
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(REPO)
args = sys.argv[1:]
if args[:1] == ["list"]:
    args += ["--target", "dfbhd.exe", "--image", "out/reference/dfbhd.exe",
             "--src", "src/dfbhd", "--objs", "src/built/Release/dfbhd/*.obj"]
os.execvp("python3", ["python3", "-I", "ext/tools/permfarm.py"] + args)

#!/usr/bin/env bash
# Copy the retail binaries that the scoreboard scores (progress/targets.py)
# from the installed retail game (build/retail.sh) into out/reference/,
# with their function and vtable tables (<stem>-functions.csv,
# <stem>-vtables.csv), for the checks that compare our build against them.
# Nothing in the build reads them, and nothing in out/reference/ is ever run.
#
#   build/reference.sh            (in the build container, or on a host with
#                                  Python 3; no Wine involved)
set -e
cd "$(dirname "${BASH_SOURCE[0]}")/.."
source build/retail.sh
game="$(retail_dir)/game"

# <stem>:<file>, as progress/targets.py names them. binkw32.dll (RAD's) and
# MSVCRT.DLL (Microsoft's) are not scored.
IMAGES="dfbhd:dfbhd.exe dfbhdlc:dfbhdlc.exe dfbhdmed:dfbhdmed.exe APIClient:APIClient.dll
        IBGL:IBGL.dll IBrowse:IBrowse.dll CMPRSSH1:CMPRSSH1.DLL REVUPDAT:REVUPDAT.EXE
        UPDATE:UPDATE.EXE pack:pack.exe"

mkdir -p out/reference
for pair in $IMAGES; do
    cp -f "$game/${pair#*:}" "out/reference/${pair#*:}"
done

# The function table of each image (ext/tools/enumfuncs.py --csv): addr,
# size, how the start was found, and the name an export gives it. The
# reconstruction tools read these; like the images, they are derived, never
# committed.
for pair in $IMAGES; do
    python3 ext/tools/enumfuncs.py "out/reference/${pair#*:}" \
        --csv "out/reference/${pair%%:*}-functions.csv" | tail -1
done
# ... and the vtables of the C++ images, one row per slot
# (ext/tools/vtabaudit.py), which ext/tools/vtabcheck.py compares our
# linked images against.
for pair in dfbhd:dfbhd.exe dfbhdlc:dfbhdlc.exe dfbhdmed:dfbhdmed.exe; do
    python3 ext/tools/vtabaudit.py "out/reference/${pair#*:}" \
        --csv="out/reference/${pair%%:*}-vtables.csv" | tail -1
done

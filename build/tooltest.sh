#!/usr/bin/env bash
# Run the mod tools of ours and of retail in the same way, and compare
# the results (inside the build container: Wine, Xvfb).
#
#   docker run ... dfsrc-build bash build/tooltest.sh
#
# pack.exe:   packs three files of the retail "Sample Files" into a new
#             PFF, then lists it (/DUMP); the PFF and the list of ours
#             must be the same as those of retail.
# TrnGen.exe, TextTool.exe: start on a virtual display; a picture of the
#             screen after 10 s. The pictures of ours and of retail must
#             be the same.
#
# The outputs are in out/tooltest/<ours|retail>/. The result is the last
# line: "tooltest: ok", or the names of the tests that are different.
set -uo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO"
mt=$(ls -d out/retail/*/modtools 2>/dev/null | head -1)
[ -n "$mt" ] || { echo "tooltest.sh: no retail mod tools in out/retail (make retail)" >&2; exit 1; }
B=src/built/Release
declare -A OURS=([pack.exe]=$B/pack/pack.exe [TrnGen.exe]=$B/TrnGen/TrnGen.exe
                 [TextTool.exe]=$B/TextTool/TextTool.exe)
export WINEDEBUG=-all WINEPREFIX=$REPO/out/tooltest/prefix
mkdir -p "$WINEPREFIX"
Xvfb :98 -screen 0 1024x768x24 >/dev/null 2>&1 &
xpid=$!
export DISPLAY=:98
sleep 2
for which in ours retail; do
    d=out/tooltest/$which
    rm -rf "$d"; mkdir -p "$d"
    for t in "${!OURS[@]}"; do
        if [ $which = ours ]; then cp "${OURS[$t]}" "$d/$t"; else cp "$mt/$t" "$d/$t"; fi
    done
    # (a fixed time: the entry table of a PFF holds the time of each file)
    for f in Sample.tga Sample_f.pcx Shed.3di; do
        cp "$mt/Sample Files/$f" "$d/"; touch -d '2003-08-22 12:00:00' "$d/$f"
    done
    ( cd "$d"
      for f in Sample.tga Sample_f.pcx Shed.3di; do
          timeout 60 wine pack.exe test.pff "+$f" > "pack-$f.log" 2>&1
      done
      timeout 60 wine pack.exe test.pff /DUMP > dump.log 2>&1 )
    for t in TrnGen.exe TextTool.exe; do
        ( cd "$d" && exec timeout 20 wine "$t" ) > "$d/${t%.exe}.log" 2>&1 &
        p=$!
        sleep 10
        import -window root "$d/shot-${t%.exe}.png" 2>/dev/null
        kill $p 2>/dev/null; wineserver -k 2>/dev/null; wait $p 2>/dev/null
    done
done
kill $xpid 2>/dev/null
bad=
cmp -s out/tooltest/ours/test.pff out/tooltest/retail/test.pff || bad="$bad pack(test.pff)"
diff -q <(tr -d '\r' < out/tooltest/ours/dump.log) <(tr -d '\r' < out/tooltest/retail/dump.log) >/dev/null || bad="$bad pack(dump)"
[ -s out/tooltest/ours/test.pff ] || bad="$bad pack(no output)"
for s in TrnGen TextTool; do
    n=$(compare -metric AE "out/tooltest/ours/shot-$s.png" "out/tooltest/retail/shot-$s.png" null: 2>&1)
    [ "$n" = 0 ] || bad="$bad $s($n pixels)"
done
if [ -n "$bad" ]; then echo "tooltest: different:$bad"; exit 1; fi
echo "tooltest: ok"

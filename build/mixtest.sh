#!/usr/bin/env bash
# Test the C mixer of the modern build (src/dfbhd/mixc.c) against the
# assembly mixer (src/built/Release/dfbhd/mixer.obj, `make` first).
#
#   build/mixtest.sh      (inside the build container)
#
# build/mixtest.c is built two times, with mixer.obj and with mixc.c in its
# retail form (/D DFSRC_MIX_RETAIL), in out/mixtest/; each plays one
# scenario and writes its output. The two outputs must be identical. Then
# mixtest.c is built with /D FIXTEST and mixc.c as the modern build has it
# (the retail bugs fixed, docs/RETAIL_BUGS.md): it checks the fixes. The
# test passes when both parts pass. reverb.def comes from the retail
# localres.pff (out/retail, `make retail`).
set -euo pipefail
source "$(dirname "$0")/env.sh"
cd "$REPO"
[ -f src/built/Release/dfbhd/mixer.obj ] || { echo "mixtest.sh: build first (make)" >&2; exit 1; }
T=out/mixtest
mkdir -p "$T"
export DFSRC_TOOLS_PREFIX="$REPO/$T/wine"
pff=$(ls out/retail/*/game/localres.pff 2>/dev/null | head -1)
[ -n "$pff" ] || { echo "mixtest.sh: no retail localres.pff (make retail)" >&2; exit 1; }
# reverb.def: the text from "<;reverb def" to the line "< end of reverb"
python3 -I -c 'import sys
d = open(sys.argv[1], "rb").read()
s = d.index(b"<;reverb def")
e = d.index(b"\r\n", d.index(b"< end of reverb", s)) + 2
open(sys.argv[2], "wb").write(d[s:e])' "$pff" "$T/reverb.def"
W() { dfsrc_wpath "$1"; }
cd "$T"
run_cl /nologo /O2 /c /DUSE_ASM /Fomixtest-asm.obj "$(W "$REPO/build/mixtest.c")" >/dev/null
run_link /nologo /SUBSYSTEM:CONSOLE /SECTION:_text,ERW /OUT:mixtest-asm.exe mixtest-asm.obj \
  "$(W "$REPO/src/built/Release/dfbhd/mixer.obj")"
run_cl /nologo /O2 /c /I"$(W "$REPO/src/dfbhd")" /I"$(W "$REPO/src/dfsrc")" /Fomixtest-c.obj \
  "$(W "$REPO/build/mixtest.c")" >/dev/null
run_cl /nologo /O2 /c /DDFSRC_MODERN /DDFSRC_MIX_RETAIL /I"$(W "$REPO/src/dfbhd")" \
  /I"$(W "$REPO/src/dfsrc")" /Fomixc-retail.obj "$(W "$REPO/src/dfbhd/mixc.c")" >/dev/null
run_link /nologo /SUBSYSTEM:CONSOLE /OUT:mixtest-c.exe mixtest-c.obj mixc-retail.obj
run_cl /nologo /O2 /c /DFIXTEST /I"$(W "$REPO/src/dfbhd")" /I"$(W "$REPO/src/dfsrc")" \
  /Fomixtest-fix.obj "$(W "$REPO/build/mixtest.c")" >/dev/null
run_cl /nologo /O2 /c /DDFSRC_MODERN /I"$(W "$REPO/src/dfbhd")" /I"$(W "$REPO/src/dfsrc")" \
  /Fomixc.obj "$(W "$REPO/src/dfbhd/mixc.c")" >/dev/null
run_link /nologo /SUBSYSTEM:CONSOLE /OUT:mixtest-fix.exe mixtest-fix.obj mixc.obj
( dfsrc_tools_env && wine mixtest-asm.exe asm.bin && wine mixtest-c.exe c.bin ) >/dev/null
fail=0
if cmp -s asm.bin c.bin; then
    echo "PASS: mixc.c (retail form) and mixer.obj give the same output ($(stat -c %s c.bin) bytes, $T/)"
else
    echo "FAIL: mixc.c (retail form) and mixer.obj differ: $(cmp asm.bin c.bin)" >&2
    fail=1
fi
( dfsrc_tools_env && wine mixtest-fix.exe ) 2>/dev/null | tr -d '\r' || fail=1
exit $fail

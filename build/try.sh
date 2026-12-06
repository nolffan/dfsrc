#!/usr/bin/env bash
# The fast loop of the reconstruction: compile ONE source file of dfbhd and
# compare every function in it with the retail game, in a few seconds.
#
#   build/try.sh <file.cpp|file.c> [<tag>]
#
# It compiles src/dfbhd/<file> with the flags that the build uses for that
# file (the rule in .build/dfbhd.mk, which any build writes), into
# out/try/<tag>/, with the Wine prefix out/tools-wine-<tag>. It does not take
# out/build.lock and does not write src/built/: it is for one agent's own
# file, while other agents build. <tag> is the agent's own name (default:
# $DFSRC_TAG, else "try"); use one tag, so one prefix (582 MB), per agent.
#
# Then ext/tools/exematch.py lists each function of the object: MATCH (the
# retail code, relocations aside) or not. For each function that does not
# match, and that has a "// 0xADDR" (or "/* 0xADDR") comment above it, one line
# of ext/tools/fndiff.py tells how far it is.
#
# A function that matches here is not recorded: the full build and
# `make progress-update` record it (build/compile.sh; out/gen/build1.sh).
set -e
REPO="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO"
f=${1:?usage: build/try.sh <file.cpp|file.c> [tag]}
f=${f##*/}
tag=${2:-${DFSRC_TAG:-try}}
base=${f%.*}
out=out/try/$tag
mkdir -p "$out"
rule=$(grep -F ",src/dfbhd,.\\$f," .build/dfbhd.mk 2>/dev/null | head -1)
[ -n "$rule" ] || { echo "try.sh: no rule for $f in .build/dfbhd.mk (run a build once, or check the name)" >&2; exit 2; }
# the flags: the 6th argument of the compile call, without the shared .pch
# and with our own output
flags=$(python3 -c '
import sys, re
r = sys.argv[1]
# ...,$(or $(CL_x),$(CL_proj),$(CL)),<flags>,wine-drives))
m = re.search(r"\$\(CL\)\),(.*),wine-drives\)\)", r)
fl = m.group(1) if m else ""
fl = re.sub(r"\s/(YX|Yu\S*|Yc\S*|Fp\S+|Fo\S+)", "", " " + fl).strip()
print(fl)' "$rule")
rm -f "$out/$base.obj"
docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp/home \
  -e DFSRC_TOOLS_PREFIX=/repo/out/tools-wine-$tag -v "$PWD":/repo dfsrc-build bash -c "
cd /repo && source build/env.sh >/dev/null
cd /repo/src/dfbhd && run_cl $flags /Fo\"\$(dfsrc_wpath /repo/$out/$base.obj)\" $f 2>&1 \
  | tr -d '\r' | grep -vx '$f' | grep -v 'warning C4' || true"
[ -f "$out/$base.obj" ] || { echo "try.sh: $f did not compile" >&2; exit 1; }
python3 -I ext/tools/exematch.py out/reference/dfbhd.exe "$out/$base.obj" > "$out/$base.match" 2>&1 || true
grep -E '^ *MATCH' "$out/$base.match" | wc -l | xargs echo "identical:"
grep -E '^ *(----|MISS|NOMATCH)' "$out/$base.match" | sed 's/^ *//' > "$out/$base.miss" || true
# one fndiff line for each function that does not match and has an address
python3 - "$f" "$out/$base.obj" "$out/$base.miss" <<'EOF'
import re, subprocess, sys
src, obj, miss = sys.argv[1:]
lines = open('src/dfbhd/' + src, encoding='latin-1').read().splitlines()
names = {}
shorts = {}
# the scorer's sizes (the function table with its corrections), when there is a run
size = {}
try:
    import csv
    for r in csv.DictReader(open('out/progress/functions.csv')):
        if r['target'] == 'dfbhd.exe' and r['function'].startswith('sub_'):
            size['0x' + r['function'][4:]] = r['size']
except OSError:
    pass
for i, l in enumerate(lines):
    m = re.match(r'^(?://|/\*) (0x[0-9a-f]{6})\b', l)
    if not m: continue
    for j in range(i + 1, min(i + 15, len(lines))):
        t = lines[j].lstrip()
        if t.startswith(('//', '/*', '*')) or not t: continue
        mm = re.search(r'([A-Za-z_][\w]*(?:::~?[A-Za-z_]\w*)?)\s*\(', lines[j])
        if mm:
            q = mm.group(1)
            names.setdefault(q, m.group(1))                 # Class::Method or a C name
            shorts.setdefault(q.split('::')[-1].lstrip('~'), set()).add(m.group(1))
        break
for l in open(miss):
    m = re.match(r'----\s+(\S+)', l)
    if not m: continue
    sym = m.group(1)
    short = re.sub(r'^[_?]', '', sym).split('@')[0]
    # a member's class from the decorated name (?Load@CTextFade@@...): the
    # qualified name first, the short one only when one function has it
    cm = re.match(r'^\?(\w+)@(\w+)@@', sym)
    addr = names.get(cm.group(2) + '::' + cm.group(1)) if cm else None
    if not addr and len(shorts.get(short, ())) == 1:
        addr = next(iter(shorts[short]))
    if not addr:
        print(f'  not identical  {sym}  (no "// 0xADDR" comment found)'); continue
    end = ['--end=+' + size[addr]] if addr in size else []
    r = subprocess.run(['python3', '-I', 'ext/tools/fndiff.py', addr, obj, sym,
                        '--image=out/reference/dfbhd.exe'] + end, capture_output=True, text=True)
    first = next((x.strip() for x in r.stdout.splitlines() if x.strip()), r.stderr.strip()[:100])
    print(f'  not identical  {addr} {short}: {first[:110]}')
EOF

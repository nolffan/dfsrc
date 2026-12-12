#!/usr/bin/env bash
# The fast loop of the reconstruction: compile ONE source file of dfbhd and
# compare every function in it with the retail game, in a few seconds.
#
#   build/try.sh <file.cpp|file.c> [<tag>]
#
# (dfbhdmed/<file>, IBGL/<file> and IBGL/xn/<file> select the other
# projects: see below.)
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
# of ext/tools/fndiff.py tells how far it is. The comment can be any distance
# above the function: notes, #define and #pragma lines, declarations and
# inline helpers may stand between them (only an address at the start of a
# comment block counts). A "note" line is a function that
# matches at another address than its comment gives (the same bytes as
# another function, or a wrong comment), or one that matches at an address
# no comment names (an out-of-line copy of an inline helper, a template):
# such a match is not proof that the function is identical.
#
# A function that matches here is not recorded: the full build and
# `make progress-update` record it (build/compile.sh; out/gen/build1.sh).
set -e
REPO="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO"
f=${1:?usage: build/try.sh [dfbhdmed/|UPDATE/|nlascexp/|IBGL/|IBGL/xn/|IBrowse/|IBrowse/libpng/|IBrowse/zlib/]<file.cpp|file.c> [tag]}
# the project: dfbhd (the game), or dfbhdmed (the mission editor) when the
# file is given as dfbhdmed/<file> or src/dfbhdmed/<file>
# IBGL/<file> (IBGL.dll, cl 13.10) and IBGL/xn/<file> (its xn library,
# cl 12.00.8799) are the projects of src/IBGL/IBGL.dsw
proj=dfbhd; image=dfbhd.exe; mk=dfbhd; pdir=src/dfbhd; rev=; lc=
case "$f" in
  # df4oed/<file>: df4oed.exe, the object editor (cl 13.00)
  *df4oed/*)   proj=df4oed; image=df4oed.exe; mk=df4oed; pdir=src/df4oed; rev=7.00 ;;
  *dfbhdmed/*) proj=dfbhdmed; image=dfbhdmed.exe; mk=dfbhdmed; pdir=src/dfbhdmed ;;
  *IBGL/xn/*)  proj=xn; image=IBGL.dll; mk=IBGL; pdir=src/IBGL/xn; rev=8799 ;;
  *IBGL/*)     proj=IBGL; image=IBGL.dll; mk=IBGL; pdir=src/IBGL; rev=7.10 ;;
  # IBrowse/<file> (IBrowse.dll, cl 13.10); IBrowse/libpng/<file> and
  # IBrowse/zlib/<file> (its libpng 1.2.1 and zlib 1.1.3, cl 12.00.8966)
  *IBrowse/libpng/*) proj=libpng; image=IBrowse.dll; mk=IBrowse; pdir=src/IBrowse/libpng ;;
  *IBrowse/zlib/*)   proj=zlib; image=IBrowse.dll; mk=IBrowse; pdir=src/IBrowse/zlib ;;
  *IBrowse/*)  proj=IBrowse; image=IBrowse.dll; mk=IBrowse; pdir=src/IBrowse; rev=7.10 ;;
  *dfbhdlc/*)  image=dfbhdlc.exe; lc=1 ;;
  # UPDATE/<file> (UPDATE.EXE): its C++ files are cl 13.00, its C files
  # cl 12.00.8168 (build/build.mk's UPDATE_VC6), novaftp.c cl 11.00,
  # process.c cl 13.00
  # nlascexp/<file> (nlascexp.dle, the 3ds Max 5.1 exporter): cl 12.00.8168
  *nlascexp/*) proj=nlascexp; image=nlascexp.dle; mk=nlascexp; pdir=src/nlascexp; rev=8168 ;;
  *UPDATE/process.c) proj=UPDATE; image=UPDATE.EXE; mk=UPDATE; pdir=src/UPDATE; rev=7.00 ;;
  *UPDATE/novaftp.c) proj=UPDATE; image=UPDATE.EXE; mk=UPDATE; pdir=src/UPDATE; rev=5.00 ;;
  *UPDATE/*.c) proj=UPDATE; image=UPDATE.EXE; mk=UPDATE; pdir=src/UPDATE; rev=8168 ;;
  *UPDATE/*)   proj=UPDATE; image=UPDATE.EXE; mk=UPDATE; pdir=src/UPDATE; rev=7.00 ;;
esac
# dfbhdlc/<file>: the file of dfbhd compiled /D DFSRC_LC, against dfbhdlc.exe
# (the game without the in-game browser; its addresses are not the ones of
# the comments, so the fndiff lines are left out)
f=${f##*/}
rev=${TRY_REV:-$rev}   # TRY_REV=<rev>: another toolchain, for a test
tag=${2:-${DFSRC_TAG:-try}}
base=${f%.*}
out=out/try/$tag${lc:+-lc}
mkdir -p "$out"
rule=$(grep -F ",$pdir,.\\$f," .build/$mk.mk 2>/dev/null | head -1)
[ -n "$rule" ] || { echo "try.sh: no rule for $f in .build/$mk.mk (add it to $pdir/$proj.dsp and run a build once, or check the name)" >&2; exit 2; }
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
[ -z "$lc" ] || flags="$flags /D DFSRC_LC"
# the flags pass through `bash -c` unquoted: keep the backslashes of paths
flags=${flags//\\/\\\\}
rm -f "$out/$base.obj"
docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp/home ${rev:+-e CL_REV=$rev} \
  -e DFSRC_TOOLS_PREFIX=/repo/out/tools-wine-$tag -v "$PWD":/repo dfsrc-build bash -c "
cd /repo && source build/env.sh >/dev/null
cd /repo/$pdir && run_cl $flags /Fo\"\$(dfsrc_wpath /repo/$out/$base.obj)\" $f 2>&1 \
  | tr -d '\r' | grep -vx '$f' | grep -v 'warning C4' || true"
[ -f "$out/$base.obj" ] || { echo "try.sh: $f did not compile" >&2; exit 1; }
python3 -I ext/tools/exematch.py out/reference/$image "$out/$base.obj" > "$out/$base.match" 2>&1 || true
grep -E '^ *MATCH' "$out/$base.match" | wc -l | xargs echo "identical:"
grep -E '^ *(----|MISS|NOMATCH)' "$out/$base.match" | sed 's/^ *//' > "$out/$base.miss" || true
if [ -n "$lc" ]; then cat "$out/$base.miss"; exit 0; fi
# one fndiff line for each function that does not match and has an address
TRY_PDIR=$pdir TRY_IMAGE=$image python3 - "$f" "$out/$base.obj" "$out/$base.miss" <<'EOF'
import os, re, subprocess, sys
src, obj, miss = sys.argv[1:]
lines = open(os.environ['TRY_PDIR'] + '/' + src, encoding='latin-1').read().split('\n')  # not splitlines(): string literals hold 0x1c-0x1e
names = {}
shorts = {}
# the scorer's sizes (the function table with its corrections), when there is a run
size = {}
try:
    import csv
    for r in csv.DictReader(open('out/progress/functions.csv')):
        if r['target'] == os.environ['TRY_IMAGE'] and r['function'].startswith('sub_'):
            size['0x' + r['function'][4:]] = r['size']
except OSError:
    pass
# The address of each function: the header comment ("// 0xADDR" or
# "/* 0xADDR", a code address followed by the end of the line, ':', ' (',
# '. ' or ' */'; the first such line of a comment block) nearest above it
# after the end of the definition before it. So notes, #define and #pragma
# lines and declarations may stand between the comment and the function,
# and an address that a note quotes in its text ("0x4b9d71 is", "0x433010,
# 0x433020") is not taken. An inline helper with no address
# comment of its own gives the comment above it to the next definition.
INLINE = re.compile(r'\b(inline|__inline|__forceinline)\b')
ADDR = re.compile(r'^(?://|/\*) (0x[45][0-9a-f]{5}|0x100[0-2][0-9a-f]{4})(?=\s*$|:|\s\(|\s\*/|\.\s|\.$)')   # a code address, as a header
# each line without its string and character literals and its comments
# (also the lines of a /* */ comment that spans lines), for the counts of
# braces and parentheses
def _strip(ls):
    out, inc = [], False
    for l in ls:
        r, i = [], 0
        while i < len(l):
            if inc:
                e = l.find('*/', i)
                if e < 0: i = len(l); break
                inc, i = False, e + 2; continue
            c = l[i]
            if c in '"\'':
                i += 1
                while i < len(l) and l[i] != c:
                    i += 2 if l[i] == '\\' else 1
                i += 1; r.append(' '); continue
            if l.startswith('//', i): break
            if l.startswith('/*', i): inc, i = True, i + 2; continue
            r.append(c); i += 1
        out.append(''.join(r))
    return out
_code = _strip(lines)
def code(k):
    return _code[k]
def statement(j):
    """the text from line j up to the first '{' or ';' outside parentheses,
    and the line and the character of that end"""
    depth, text = 0, []
    for k in range(j, len(lines)):
        l = code(k)
        for x, c in enumerate(l):
            if c == '(': depth += 1
            elif c == ')': depth -= 1
            elif c in '{;' and depth <= 0:
                text.append(l[:x])
                return ' '.join(text), k, c
        text.append(l)
    return ' '.join(text), len(lines) - 1, ''
def body_end(k):
    """the line of the '}' that closes the first '{' from line k"""
    depth, seen = 0, False
    for m in range(k, len(lines)):
        l = code(m)
        depth += l.count('{') - l.count('}')
        seen = seen or '{' in l
        if seen and depth <= 0:
            return m
    return len(lines) - 1
heads, defs = [], []            # (line, address); (first line, last line, name, inline)
j = 0
in_block = False
while j < len(lines):
    t = lines[j].strip()
    if t.startswith('//'):
        m = ADDR.match(lines[j])
        if m and not in_block:                   # the first header of a comment block
            heads.append((j, m.group(1)))
            in_block = True
        j += 1; continue
    in_block = False
    if not t or t.startswith(('*', '*/', '}')):
        j += 1; continue
    if t.startswith('/*'):
        m = ADDR.match(lines[j])
        if m: heads.append((j, m.group(1)))
        while j < len(lines) and '*/' not in lines[j]: j += 1
        j += 1; continue
    if t.startswith('#'):
        while j < len(lines) and lines[j].rstrip().endswith('\\'): j += 1
        j += 1; continue
    text, k, end = statement(j)
    if end == '{' and re.match(r'\s*(extern\s*"C(\+\+)?"\s*\{?\s*$|namespace\b)', re.sub(r'//.*', '', lines[j])):
        j = k + 1; continue                      # a linkage block: its contents are top level
    if end == '{':
        e = body_end(k)
        mm = re.search(r'([A-Za-z_]\w*(?:::~?[A-Za-z_]\w*)?)\s*\(', text)
        if mm and not re.match(r'\s*(struct|class|union|enum|typedef)\b', text):
            defs.append((j, e, mm.group(1), bool(INLINE.search(text))))
        j = e + 1; continue
    j = k + 1
prev_end, carry = -1, None
for n, (a, e, q, inl) in enumerate(defs):
    mine = [h for h in heads if prev_end < h[0] < a]
    addr = mine[-1][1] if mine else carry
    carry = None
    if inl and mine:
        nxt = defs[n + 1] if n + 1 < len(defs) else None
        if nxt and not any(e < h[0] < nxt[0] for h in heads):
            carry, addr = addr, None             # a helper between the comment and its function
    if addr:
        names.setdefault(q, addr)                # Class::Method or a C name
        shorts.setdefault(q.split('::')[-1].lstrip('~'), set()).add(addr)
    prev_end = e
# a match at an address that no comment of this file names: an out-of-line
# copy of an inline helper, a template, or a body equal to another function.
# Such a match does not show that the function of the comment is identical.
known = set(names.values())
match_file = miss.replace('.miss', '.match')
for l in open(match_file):
    m = re.match(r'\s*MATCH (0x[0-9a-f]+)\+?\s+(\S+)', l)
    if not m: continue
    a, sym = m.groups()
    short = re.sub(r'^[_?]', '', sym).split('@')[0]
    own = shorts.get(short)
    if own and a not in own:
        print(f'  note  {sym} matches at {a}, its comment says {"/".join(sorted(own))} (the same bytes as another function, or a wrong comment)')
    elif not own and a not in known and not sym.startswith(('_$', '??_', '?_')) \
            and '?$' not in sym and '@std@@' not in sym:        # templates and the library
        print(f'  note  {sym} matches at {a}, an address with no comment in this file')
for l in open(miss):
    m = re.match(r'----\s+(\S+)', l)
    if not m: continue
    sym = m.group(1)
    short = re.sub(r'^[_?]', '', sym).split('@')[0]
    # a member's class from the decorated name (?Load@CTextFade@@...): the
    # qualified name first, the short one only when one function has it
    cm = re.match(r'^\?(\w+)@(\w+)@@', sym)
    ct = re.match(r'^\?\?([01])(\w+)@@', sym)    # ??0X@@ constructor, ??1X@@ destructor
    if ct:
        short = ('~' if ct.group(1) == '1' else '') + ct.group(2)
        addr = names.get(ct.group(2) + '::' + short)
        short = short.lstrip('~')
    else:
        addr = names.get(cm.group(2) + '::' + cm.group(1)) if cm else None
    if not addr and len(shorts.get(short, ())) == 1:
        addr = next(iter(shorts[short]))
    if not addr:
        print(f'  not identical  {sym}  (no "// 0xADDR" comment found)'); continue
    end = ['--end=+' + size[addr]] if addr in size else []
    r = subprocess.run(['python3', '-I', 'ext/tools/fndiff.py', addr, obj, sym,
                        '--image=out/reference/' + os.environ['TRY_IMAGE']] + end, capture_output=True, text=True)
    first = next((x.strip() for x in r.stdout.splitlines() if x.strip()), r.stderr.strip()[:100])
    print(f'  not identical  {addr} {short}: {first[:110]}')
EOF

#!/usr/bin/env python3
"""build/linux/ptrcasts.py -- the casts between pointers and 32-bit ints, for
the 64-bit build (docs/PORTING.md): for each one, the declaration whose
type must hold a pointer (a field, a variable, a parameter, a function's
result), found with clang's AST.

  build/linux/ptrcasts.py out/ptr64 [files...]   (out/ptr64: the logs of
      clang -Wpointer-to-int-cast -Wint-to-pointer-cast ..., one per file)

Writes out/ptr64/decls.tsv (a declaration: file, line, column, kind, name,
type, the number of casts) and out/ptr64/sites.tsv (a cast: file, line,
column, direction, what it meets, the declaration).
"""
import os
import re
import sys
from collections import defaultdict

import clang.cindex as ci
from clang.cindex import CursorKind as K

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def flags():
    # the 64-bit build's flags (build/linux/flags.sh), without the ones
    # libclang does not take
    import subprocess
    out = subprocess.check_output(
        ['bash', '-c', 'cd "%s"; DXVK=ext/dxvk/include/native; DFSRC_ARCH=x86_64; '
         'source build/linux/flags.sh; printf "%%s\\n" "${FLAGS[@]}"; pkg-config --cflags sdl2' % ROOT],
        text=True)
    args = []
    for a in out.split():
        if a in ('-gline-tables-only', '-gdwarf-4', '-funwind-tables', '-O2'):
            continue
        args.append(a)
    return args + ['-I', 'src/dfbhd', '-w']


WARN = re.compile(r'^(src/dfbhd/[^:]+):(\d+):(\d+): warning: cast (to smaller integer type|to .* from smaller integer type)')


def describe(cur):
    if cur is None:
        return None
    loc = cur.location
    f = loc.file.name if loc.file else '?'
    return (os.path.relpath(f, ROOT) if os.path.isabs(f) else f, loc.line, loc.column,
            cur.kind.name, cur.spelling, cur.type.spelling)


def strip(c):
    # through parentheses and implicit casts
    while c is not None and c.kind in (K.PAREN_EXPR, K.UNEXPOSED_EXPR):
        ch = list(c.get_children())
        if len(ch) != 1:
            break
        c = ch[0]
    return c


def decl_of(e):
    """the declaration that an expression reads or writes (a field, a
    variable, a function's result), or None"""
    e = strip(e)
    if e is None:
        return None
    if e.kind in (K.MEMBER_REF_EXPR, K.DECL_REF_EXPR):
        return e.referenced
    if e.kind == K.ARRAY_SUBSCRIPT_EXPR:
        return decl_of(list(e.get_children())[0])
    if e.kind == K.CALL_EXPR:
        return e.referenced
    if e.kind == K.UNARY_OPERATOR:
        ch = list(e.get_children())
        return decl_of(ch[0]) if ch else None
    return None


def main():
    logdir = sys.argv[1]
    only = set(sys.argv[2:])
    sites_by_file = defaultdict(list)
    for name in sorted(os.listdir(logdir)):
        if not name.endswith('.log'):
            continue
        for line in open(os.path.join(logdir, name), errors='replace'):
            m = WARN.match(line)
            if m:
                d = 'p2i' if m.group(4).startswith('to smaller') else 'i2p'
                src = name[:-4]
                sites_by_file[src].append((m.group(1), int(m.group(2)), int(m.group(3)), d))
    idx = ci.Index.create()
    args = flags()
    decls = defaultdict(int)
    decl_info = {}
    rows = []
    os.chdir(ROOT)
    for src, sites in sorted(sites_by_file.items()):
        if only and src not in only:
            continue
        path = 'src/dfbhd/' + src
        lang = ['-x', 'c'] if src.endswith('.c') else ['-x', 'c++']
        tu = idx.parse(path, args=lang + args)
        want = {(f, l, c): d for (f, l, c, d) in sites}
        # the parents of each node, and the casts at the sites
        parent = {}
        found = {}

        def walk(n, p):
            for ch in n.get_children():
                parent[ch.hash] = n
                if ch.kind == K.CSTYLE_CAST_EXPR and ch.location.file:
                    f = os.path.relpath(ch.location.file.name, ROOT) if os.path.isabs(ch.location.file.name) else ch.location.file.name
                    k = (f, ch.location.line, ch.location.column)
                    if k in want:
                        found[k] = ch
                walk(ch, n)
        walk(tu.cursor, None)
        for k, d in want.items():
            cast = found.get(k)
            if cast is None:
                rows.append((k[0], k[1], k[2], d, 'unfound', None))
                continue
            ch = list(cast.get_children())
            operand = ch[-1] if ch else None
            target = None
            how = 'other'
            if d == 'i2p':
                target = decl_of(operand)
                how = 'reads'
            else:
                # where the int goes: the parent of the cast (through parens)
                c, p = cast, parent.get(cast.hash)
                while p is not None and p.kind in (K.PAREN_EXPR, K.UNEXPOSED_EXPR):
                    c, p = p, parent.get(p.hash)
                if p is None:
                    how = 'top'
                elif p.kind == K.BINARY_OPERATOR or p.kind == K.COMPOUND_ASSIGNMENT_OPERATOR:
                    kids = list(p.get_children())
                    toks = [t.spelling for t in p.get_tokens()]
                    if len(kids) == 2 and kids[1].hash == c.hash and '=' in toks:
                        target = decl_of(kids[0])
                        how = 'assign'
                    else:
                        how = 'arith'
                elif p.kind == K.VAR_DECL:
                    target = p
                    how = 'init'
                elif p.kind == K.CALL_EXPR:
                    callee = p.referenced
                    kids = [x for x in p.get_children()]
                    argi = [i for i, x in enumerate(kids) if x.hash == c.hash]
                    how = 'arg'
                    if callee is not None and argi:
                        # (the first child of a call is the callee itself)
                        n = argi[0] - 1
                        params = [x for x in callee.get_children() if x.kind == K.PARM_DECL]
                        if 0 <= n < len(params):
                            target = params[n]
                elif p.kind == K.RETURN_STMT:
                    fn = p
                    while fn is not None and fn.kind not in (K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR):
                        fn = parent.get(fn.hash)
                    target = fn
                    how = 'return'
                elif p.kind == K.INIT_LIST_EXPR:
                    how = 'initlist'
                    # the field: the position in the list of the record
                    kids = list(p.get_children())
                    pos = [i for i, x in enumerate(kids) if x.hash == c.hash]
                    rec = p.type.get_declaration()
                    fields = [x for x in rec.get_children() if x.kind == K.FIELD_DECL]
                    if pos and pos[0] < len(fields):
                        target = fields[pos[0]]
                else:
                    how = p.kind.name.lower()
            info = describe(target)
            if info:
                key = info[:3]
                decls[key] += 1
                decl_info[key] = info
            rows.append((k[0], k[1], k[2], d, how, info))
    with open(os.path.join(logdir, 'sites.tsv'), 'w') as f:
        for r in rows:
            f.write('\t'.join(map(str, r[:5])) + '\t' + ('\t'.join(map(str, r[5])) if r[5] else '-') + '\n')
    with open(os.path.join(logdir, 'decls.tsv'), 'w') as f:
        for key, n in sorted(decls.items(), key=lambda kv: -kv[1]):
            f.write('\t'.join(map(str, decl_info[key])) + '\t%d\n' % n)
    hows = defaultdict(int)
    for r in rows:
        hows[(r[3], r[4], r[5] is not None)] += 1
    print('casts: %d; declarations: %d' % (len(rows), len(decls)))
    for k, n in sorted(hows.items(), key=lambda kv: -kv[1]):
        print('  %-4s %-12s %-10s %d' % (k[0], k[1], 'decl' if k[2] else 'no decl', n))


main()

#!/usr/bin/env python3
"""build/linux/ptrfix.py -- the 64-bit build's ints that hold pointers
(docs/PORTING.md): from clang's warnings for x86-64 (the logs of
-Wpointer-to-int-cast -Wint-to-pointer-cast ..., one per file), finds by
clang's AST the declaration that each cast fills or reads (a field, a
variable, a parameter, a function's result), every declaration of the
same entity in the game (by its USR; a parameter by its function's USR and
its place), and gives each the type of src/dfsrc/dfint.h: int -> DFINT,
unsigned int -> DFUINT, DWORD -> DFDWORD. The casts that fill such a
declaration change with it ((int) -> (DFINT), ...). Where pointers are 4
bytes, these are the same types: the code does not change.

  build/linux/ptrfix.py out/ptr64            prints the plan (no change)
  build/linux/ptrfix.py out/ptr64 --apply    edits the files

What it cannot do by itself (a declaration of another type, a cast
written in a macro, a cast whose int goes nowhere declared) is listed in
out/ptr64/manual.tsv, to do by hand.
"""
import os
import re
import subprocess
import sys
from collections import defaultdict

import clang.cindex as ci
from clang.cindex import CursorKind as K

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
WARN = re.compile(r'^(src/dfbhd/[^:]+):(\d+):(\d+): warning: cast (to smaller integer type|to .* from smaller integer type)')
# (a DFINT's value put in an int: the int takes a pointer too)
NARROW = re.compile(r"^(src/dfbhd/[^:]+):(\d+):(\d+): warning: implicit conversion loses integer precision: '(DFINT|DFUINT|DFDWORD)'")
INTWORDS = {'int', 'unsigned', 'signed', 'long', 'DWORD'}
FUNCS = (K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.FUNCTION_TEMPLATE)


def flags():
    out = subprocess.check_output(
        ['bash', '-c', 'cd "%s"; DXVK=ext/dxvk/include/native; DFSRC_ARCH=x86_64; '
         'source build/linux/flags.sh; printf "%%s\\n" "${FLAGS[@]}"; pkg-config --cflags sdl2' % ROOT],
        text=True)
    return [a for a in out.split() if a not in ('-gline-tables-only', '-gdwarf-4', '-funwind-tables', '-O2')] \
        + ['-I', 'src/dfbhd', '-w']


def rel(f):
    return os.path.relpath(f, ROOT) if os.path.isabs(f) else os.path.normpath(f)


def ours(cur):
    f = cur.location.file
    return f is not None and rel(f.name).startswith('src/dfbhd/')


def strip(c):
    while c is not None and c.kind in (K.PAREN_EXPR, K.UNEXPOSED_EXPR):
        ch = list(c.get_children())
        if len(ch) != 1:
            break
        c = ch[0]
    return c


def decl_of(e):
    e = strip(e)
    if e is None:
        return None
    if e.kind in (K.MEMBER_REF_EXPR, K.DECL_REF_EXPR):
        return e.referenced
    if e.kind == K.ARRAY_SUBSCRIPT_EXPR:
        return decl_of(list(e.get_children())[0])
    if e.kind == K.CALL_EXPR:
        return e.referenced
    return None


def key_of(d):
    """an entity: ('usr', usr) or ('param', function usr, index) or None"""
    if d is None:
        return None
    if d.kind == K.PARM_DECL:
        fn = d.semantic_parent
        if fn is None or fn.kind not in FUNCS:
            return None
        params = [x for x in fn.get_children() if x.kind == K.PARM_DECL]
        for i, x in enumerate(params):
            if x.location.line == d.location.line and x.location.column == d.location.column:
                return ('param', fn.get_usr(), i)
        return None
    if d.kind in (K.VAR_DECL, K.FIELD_DECL) + FUNCS:
        u = d.get_usr()
        return ('usr', u) if u else None
    return None


def type_tokens(cur, name_needed=True):
    """the tokens of the int type of a declaration (before its name):
    [(file, line, col, spelling)], or None"""
    toks = list(cur.get_tokens())
    out = []
    for t in toks:
        if name_needed and t.spelling == cur.spelling and t.location.line == cur.location.line \
                and t.location.column == cur.location.column:
            break
        if t.kind.name == 'PUNCTUATION' and t.spelling in ('(', ',', ')', ';', '=', '['):
            if out:
                break
            continue
        if t.spelling in INTWORDS:
            out.append(t)
        elif out:
            break
    return out or None


PLAIN = ('int', 'unsigned int', 'DWORD', 'unsigned long', 'long', 'signed int', 'unsigned')


def plain_int(cur):
    """the declaration's own type is a plain int (not a pointer, an array)"""
    t = cur.result_type.spelling if cur.kind in FUNCS else cur.type.spelling
    return t in PLAIN


def new_type(words):
    w = ' '.join(t.spelling for t in words)
    if w == 'DWORD':
        return 'DFDWORD'
    if w in ('int', 'signed', 'signed int', 'long', 'long int', 'signed long'):
        return 'DFINT'
    if w in ('unsigned', 'unsigned int', 'unsigned long', 'unsigned long int'):
        return 'DFUINT'
    return None


def main():
    logdir = sys.argv[1]
    apply = '--apply' in sys.argv
    os.chdir(ROOT)
    sites = defaultdict(list)
    for name in sorted(os.listdir(logdir)):
        if name.endswith('.log'):
            for line in open(os.path.join(logdir, name), errors='replace'):
                m = WARN.match(line)
                if m:
                    d = 'p2i' if m.group(4).startswith('to smaller') else 'i2p'
                    sites[name[:-4]].append((m.group(1), int(m.group(2)), int(m.group(3)), d))
                m = NARROW.match(line)
                if m:
                    sites[name[:-4]].append((m.group(1), int(m.group(2)), int(m.group(3)), 'nar'))
    srcs = [l.strip() for l in subprocess.check_output(
        ['bash', '-c', "tr -d '\\r' < src/dfbhd/dfbhd.dsp | sed -n 's/^SOURCE=\\.\\\\//p' | grep -iE '\\.(c|cpp)$' | grep -v '^dplay.cpp$'"],
        text=True).split()]
    idx = ci.Index.create()
    args = flags()
    targets = set()             # the entities to change
    casts = {}                  # (file, line, col) -> (text, new type) of a cast's type
    manual = []                 # (file, line, col, why)
    decls = defaultdict(set)    # entity -> {(file, line, col, kind)} of its declarations
    tokens_at = {}              # (file, line, col) -> the int type's tokens of a declaration
    for n, src in enumerate(srcs):
        path = 'src/dfbhd/' + src
        tu = idx.parse(path, args=(['-x', 'c'] if src.endswith('.c') else ['-x', 'c++']) + args)
        want = {(f, l, c): d for (f, l, c, d) in sites.get(src, [])}
        parent = {}
        found = {}

        def visit(node):
            for ch in node.get_children():
                if not ours(ch):
                    continue
                parent[ch.hash] = node
                loc = (rel(ch.location.file.name), ch.location.line, ch.location.column)
                if ch.kind == K.CSTYLE_CAST_EXPR and loc in want:
                    found[loc] = ch
                elif loc in want and want[loc] == 'nar' and loc not in found and ch.kind.is_expression():
                    found[loc] = ch
                if ch.kind in (K.VAR_DECL, K.FIELD_DECL) + FUNCS:
                    k = key_of(ch)
                    if k:
                        decls[k].add(loc + (ch.kind.name,))
                        tokens_at.setdefault(loc, type_tokens(ch) if plain_int(ch) else None)
                    if ch.kind in FUNCS:
                        for i, p in enumerate(x for x in ch.get_children() if x.kind == K.PARM_DECL):
                            if p.location.file is None:
                                continue
                            ploc = (rel(p.location.file.name), p.location.line, p.location.column)
                            decls[('param', ch.get_usr(), i)].add(ploc + ('PARM_DECL',))
                            tokens_at.setdefault(ploc, type_tokens(p, name_needed=bool(p.spelling))
                                                 if plain_int(p) else None)
                visit(ch)
        visit(tu.cursor)
        for loc, d in want.items():
            cast = found.get(loc)
            if cast is None:
                manual.append(loc + ('cast not found (a macro?)',))
                continue
            ch = list(cast.get_children())
            operand = ch[-1] if ch else None
            narrow = d == 'nar'
            if d == 'i2p':
                t = decl_of(operand)
                k = key_of(t)
                ttype = (t.result_type.spelling if t is not None and t.kind in FUNCS
                         else t.type.spelling if t is not None else '')
                if k and ttype in ('int', 'unsigned int', 'DWORD', 'unsigned long', 'long'):
                    targets.add(k)
                elif t is not None:
                    manual.append(loc + ('reads %s %s (%s)' % (t.kind.name, t.spelling, t.type.spelling),))
                else:
                    manual.append(loc + ('reads an expression',))
                continue
            # p2i: where the int goes
            c, p = cast, parent.get(cast.hash)
            while p is not None and p.kind in (K.PAREN_EXPR, K.UNEXPOSED_EXPR):
                c, p = p, parent.get(p.hash)
            t = None
            if p is not None and p.kind in (K.BINARY_OPERATOR, K.COMPOUND_ASSIGNMENT_OPERATOR):
                kids = list(p.get_children())
                if len(kids) == 2 and kids[1].hash == c.hash and '=' in [x.spelling for x in p.get_tokens()]:
                    t = decl_of(kids[0])
                else:
                    continue        # arithmetic, a comparison: the int goes nowhere
            elif p is not None and p.kind == K.VAR_DECL:
                t = p
            elif p is not None and p.kind == K.CALL_EXPR:
                callee = p.referenced
                kids = list(p.get_children())
                pos = [i for i, x in enumerate(kids) if x.hash == c.hash]
                if callee is not None and pos:
                    params = [x for x in callee.get_children() if x.kind == K.PARM_DECL]
                    if 0 <= pos[0] - 1 < len(params):
                        t = params[pos[0] - 1]
            elif p is not None and p.kind == K.RETURN_STMT:
                fn = p
                while fn is not None and fn.kind not in FUNCS:
                    fn = parent.get(fn.hash)
                t = fn
            elif p is not None and p.kind == K.INIT_LIST_EXPR:
                kids = list(p.get_children())
                pos = [i for i, x in enumerate(kids) if x.hash == c.hash]
                rec = p.type.get_declaration()
                fields = [x for x in rec.get_children() if x.kind == K.FIELD_DECL]
                if pos and pos[0] < len(fields):
                    t = fields[pos[0]]
            k = key_of(t)
            if not k:
                manual.append(loc + ('the int goes to %s' % (p.kind.name if p is not None else '?'),))
                continue
            ttype = t.result_type.spelling if t.kind in FUNCS else t.type.spelling
            if ttype not in ('int', 'unsigned int', 'DWORD', 'unsigned long', 'long'):
                manual.append(loc + ('goes to %s %s (%s)' % (t.kind.name, t.spelling, ttype),))
                continue
            targets.add(k)
            if narrow:
                continue
            cw = type_tokens(cast, name_needed=False)
            nt = new_type(cw) if cw else None
            if nt:
                casts[(cw[0].location.line, cw[0].location.column, rel(cw[0].location.file.name))] = (cw, nt)
            else:
                manual.append(loc + ('the cast\'s type',))
        sys.stderr.write('\r%d/%d %s          ' % (n + 1, len(srcs), src))
    sys.stderr.write('\n')
    # the edits: [(file, line, col, old text, new text)]
    edits = {}
    for k in targets:
        for (f, l, c, kind) in decls.get(k, ()):
            toks = tokens_at.get((f, l, c))
            nt = new_type(toks) if toks else None
            if not nt:
                manual.append((f, l, c, 'declaration %s: its type is not a plain int' % (k,)))
                continue
            t0, t1 = toks[0], toks[-1]
            edits[(rel(t0.location.file.name), t0.location.line, t0.location.column)] = \
                (' '.join(t.spelling for t in toks), nt, t1.location.line, t1.location.column + len(t1.spelling))
    for (l, c, f), (toks, nt) in casts.items():
        t1 = toks[-1]
        edits[(f, l, c)] = (' '.join(t.spelling for t in toks), nt, t1.location.line, t1.location.column + len(t1.spelling))
    # apply (each edit within a line; its old text checked)
    by_file = defaultdict(list)
    for (f, l, c), (old, nt, l2, c2) in edits.items():
        by_file[f].append((l, c, l2, c2, old, nt))
    changed = 0
    for f, es in sorted(by_file.items()):
        lines = open(f, encoding='latin-1').read().split('\n')
        for (l, c, l2, c2, old, nt) in sorted(es, reverse=True):
            if l != l2:
                manual.append((f, l, c, 'a type over two lines'))
                continue
            text = lines[l - 1][c - 1:c2 - 1]
            if ' '.join(text.split()) != old:
                manual.append((f, l, c, 'the text is "%s", not "%s" (a macro?)' % (text, old)))
                continue
            lines[l - 1] = lines[l - 1][:c - 1] + nt + lines[l - 1][c2 - 1:]
            changed += 1
        if apply:
            s = '\n'.join(lines)
            if '#include "dfint.h"' not in s:
                s = include_dfint(s)
            open(f, 'w', encoding='latin-1').write(s)
    with open(os.path.join(logdir, 'manual.tsv'), 'w') as out:
        for m in sorted(set(manual)):
            out.write('\t'.join(map(str, m)) + '\n')
    print('entities: %d; edits: %d in %d files (%s); by hand: %d (manual.tsv)'
          % (len(targets), changed, len(by_file), 'applied' if apply else 'not applied', len(set(manual))))


def include_dfint(s):
    """#include "dfint.h" before the first #include, or after a guard"""
    lines = s.split('\n')
    for i, l in enumerate(lines):
        if l.startswith('#include'):
            lines.insert(i, '#include "dfint.h"')
            return '\n'.join(lines)
    for i, l in enumerate(lines):
        if l.startswith('#define') and i > 0 and lines[i - 1].startswith('#ifndef'):
            lines.insert(i + 1, '#include "dfint.h"')
            return '\n'.join(lines)
    return '#include "dfint.h"\n' + s


main()

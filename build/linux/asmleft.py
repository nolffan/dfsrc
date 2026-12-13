#!/usr/bin/env python3
"""build/linux/asmleft.py -- the inline assembly left in the C versions.

Reads the preprocessed output (clang -E -DDFSRC_NOASM) of game files and
prints, for each of the game's own files, the lines that still have
MSVC's inline assembly (__asm or _asm): the blocks not yet given a C
version (docs/PORTING.md). System headers (/usr/...) are left out.

  build/linux/asmleft.py out/x/*.i      prints "file:line" and a total
"""
import re
import sys

# MSVC's forms: __asm { ... } and __asm <instruction> (GCC's __asm(...),
# __asm volatile, __asm__ are other things: <cpuid.h>'s, for one)
ASM = re.compile(r'(?<![A-Za-z0-9_])_?_asm(?![A-Za-z0-9_])\s*(\{|(?!volatile\b|goto\b|inline\b)[a-z])')
MARK = re.compile(r'^# (\d+) "([^"]*)"')

found = {}
for path in sys.argv[1:]:
    cur, line = None, 0
    with open(path, errors='replace') as f:
        for text in f:
            m = MARK.match(text)
            if m:
                line, cur = int(m.group(1)), m.group(2)
                continue
            if cur and not cur.startswith('/usr/') and not cur.startswith('<') and ASM.search(text):
                found.setdefault(cur, set()).add(line)
            line += 1
total = 0
for name in sorted(found):
    lines = sorted(found[name])
    total += len(lines)
    print('%-40s %4d  (lines %s)' % (name, len(lines), ', '.join(map(str, lines[:8])) + (' ...' if len(lines) > 8 else '')))
print('lines with inline assembly left: %d, in %d files' % (total, len(found)))

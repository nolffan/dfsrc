#!/usr/bin/env python3
"""addrdups.py -- two definitions of globals with the same retail address.

    build/addrdups.py <source dir>...

Each definition of a global in the source has the retail address in its
comment (`int g_Name;  // 0xADDR`). Two definitions with different names
and the same address are two objects in our link, but one object in
retail: a function that uses one name does not see the values that the
other functions write with the other name. A near function does not go
through build/dataextent.py, thus only the source shows this (hud.cpp's
g_HitMat was 0xbf6b84, the material of g_DamageTex). Use a macro to the
one object. The exit status is 1 when there is such a pair.

A name that no file defines (an `extern` with the retail address in its
comment, `extern int g_Name;  // 0xADDR`, that its file uses) gets a stub of its own in the
link (build/link.sh). It counts as a definition here: when it has the
address of another name, the two are two objects in our link too
(gameloop.cpp's g_SvrStatus, links.cpp's g_Unknown9f22a8, overlay.cpp's
g_ChatMacros).
"""
import collections
import os
import re
import sys

DEF = re.compile(r'^(?!extern|#|\s|//|typedef|return)([A-Za-z_][\w \*]*?[\s\*]+)(\w+)\s*'
                 r'(?:\[[^\]]*\]\s*)*(?:=[^;]*)?;\s*//\s*(0x[0-9a-fA-F]{6})\b')
EXT = re.compile(r'^extern\s+(?:"C\+?\+?"\s+)?(?!")([A-Za-z_][\w \*]*?[\s\*]+)(\w+)\s*'
                 r'(?:\[[^\]]*\]\s*)*;\s*//\s*(0x[0-9a-fA-F]{6})\b')
at = collections.defaultdict(list)
defined = set()
externs = []
for d in sys.argv[1:]:
    for f in sorted(os.listdir(d)):
        if not f.endswith(('.c', '.cpp', '.h')):
            continue
        for i, line in enumerate(open(os.path.join(d, f), errors='replace'), 1):
            m = DEF.match(line)
            if m and '(' not in m.group(1):
                at[int(m.group(3), 16)].append('%s (%s:%d)' % (m.group(2), f, i))
                defined.add(m.group(2))
                continue
            m = EXT.match(line)
            if m and '(' not in m.group(1):
                externs.append((int(m.group(3), 16), m.group(2), f, i))
# an extern that its file does not use makes no stub
used = {}
for d in sys.argv[1:]:
    for f in os.listdir(d):
        if f.endswith(('.c', '.cpp', '.h')):
            used[f] = open(os.path.join(d, f), errors='replace').read()
seen = set()
for a, name, f, i in externs:
    if len(re.findall(r'\b%s\b' % name, used[f])) < 2:
        continue
    if name not in defined and (a, name) not in seen:
        seen.add((a, name))
        at[a].append('%s (%s:%d, no definition: a stub)' % (name, f, i))
bad = 0
for a, v in sorted(at.items()):
    if len({x.split()[0] for x in v}) > 1:
        print('DUP 0x%06x: %s' % (a, ', '.join(v)))
        bad += 1
sys.exit(1 if bad else 0)

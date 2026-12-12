#!/usr/bin/env python3
"""Open all the missions of the single player game for a pilot of dfvplr.sav.

    build/cmp/unlock.py <dfvplr.sav> [player 0..4] [--undo]

The game opens all missions for the pilot whose name is the text
Menu/CS_SUPERFUZZY of game.bin ("Vendela" in the US release):
ListCampaignMissions (0x4e08d0) gives each mission of MisList.txt the
flag "open" for that pilot. This works for retail, legacy and modern.

The script writes that name into the player (default 0, the first pilot;
dfv.cfg player_index selects the pilot), and sets PLAYER+0x3544 to 1.
Without +0x3544, initnewgame (0x4e1220) sees that all campaigns are open
for the first time, sets the flag, and goes to the credits and the movie
of the end (dfbhdo.bik) in place of the list of the missions.

The file: a header of 16 bytes ("FPBC", "0133"), 5 PLAYER records of
0x655c bytes (+0x04 the name, 16 bytes), then 8 bytes. The game writes it
when a pilot is made; run the game one time first.
"""
import struct
import sys

NAME = b'Vendela'
SIZE = 0x655c

args = [a for a in sys.argv[1:] if not a.startswith('--')]
if not args:
    sys.exit(__doc__)
path = args[0]
player = int(args[1]) if len(args) > 1 else 0
d = bytearray(open(path, 'rb').read())
if d[:8] != b'FPBC0133' or len(d) < 16 + 5 * SIZE:
    sys.exit('unlock.py: %s is not a dfvplr.sav of version 0133' % path)
base = 16 + player * SIZE
if '--undo' in sys.argv:
    name, flag = b'Mongoose', 0
else:
    name, flag = NAME, 1
d[base + 4:base + 0x14] = name.ljust(0x10, b'\0')
struct.pack_into('<i', d, base + 0x3544, flag)
open(path, 'wb').write(d)
print('%s: player %d is now "%s"' % (path, player, name.decode()))

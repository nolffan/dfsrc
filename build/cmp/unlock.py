# unlock the campaigns in a dfvplr.sav: the flag of the cheat pilot (+0x3544 = 1) for each player
import sys, struct
p=sys.argv[1]; d=bytearray(open(p,'rb').read()); n=0x655c
for i in range((len(d)-24)//n):
    struct.pack_into('<i', d, 16+i*n+0x3544, 1)
open(p,'wb').write(d); print('unlocked', p)

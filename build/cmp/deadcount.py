import sys, re, struct, collections
sys.path.insert(0,'build'); from heapread import Mem
run, mapf = sys.argv[1], sys.argv[2] if len(sys.argv)>2 else None
m = Mem(run)
if mapf:
    t=open(mapf).read()
    a=lambda s:int(re.search(r'\s'+re.escape(s)+r'\s+([0-9a-f]{8})',t).group(1),16)
    po, pn = a('?g_Objects@@3PAUOBJECT@@A'), a('?g_NumObjects@@3HA')
else: po, pn = 0x715900, 0x683f10
base, n = m.u32(po), m.u32(pn)
c=collections.Counter()
for i in range(n):
    o=base+i*0x29c
    try: used=m.u32(o); hp=struct.unpack('<h',m.read(o+0xe2,2))[0]; side=m.read(o+0xf6,1)[0]
    except KeyError: continue
    if not used: continue
    c[(side, 'dead' if hp<=0 else 'alive')]+=1
print(run, 'objects', n, sorted(c.items()))

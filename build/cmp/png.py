import zlib, struct, sys
def load(p):
    d=open(p,'rb').read(); i=8; idat=b''; 
    while i<len(d):
        n,t=struct.unpack('>I4s',d[i:i+8]); c=d[i+8:i+8+n]; i+=12+n
        if t==b'IHDR': w,h,bd,ct=struct.unpack('>IIBB',c[:10])
        elif t==b'IDAT': idat+=c
    bpp={2:3,6:4}[ct]; raw=zlib.decompress(idat); s=w*bpp; out=[]; prev=bytearray(s); o=0
    for y in range(h):
        f=raw[o]; o+=1; line=bytearray(raw[o:o+s]); o+=s
        for x in range(s):
            a=line[x-bpp] if x>=bpp else 0; b=prev[x]; c=prev[x-bpp] if x>=bpp else 0
            if f==1: line[x]=(line[x]+a)&255
            elif f==2: line[x]=(line[x]+b)&255
            elif f==3: line[x]=(line[x]+((a+b)>>1))&255
            elif f==4:
                pa,pb,pc=abs(b-c),abs(a-c),abs(a+b-2*c)
                line[x]=(line[x]+(a if pa<=pb and pa<=pc else b if pb<=pc else c))&255
        out.append(bytes(line)); prev=line
    return w,h,bpp,out
def mean(img,x0,y0,x1,y1):
    w,h,bpp,rows=img; s=[0,0,0]; n=0
    for y in range(y0,y1):
        r=rows[y]
        for x in range(x0,x1):
            for k in range(3): s[k]+=r[x*bpp+k]
            n+=1
    return [round(v/n,1) for v in s]
if __name__=='__main__':
    for p in sys.argv[2:]:
        print(p, mean(load(p),*map(int,sys.argv[1].split(','))))

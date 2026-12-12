import sys; sys.path.insert(0,'build/cmp'); from png import load
a=load(sys.argv[1]); b=load(sys.argv[2]); W,H=a[0],a[1]; gx,gy=8,6
def cell(img,i,j):
    w,h,bpp,rows=img; s=0; n=0
    for y in range(j*H//gy,(j+1)*H//gy,4):
        r=rows[y]
        for x in range(i*W//gx,(i+1)*W//gx,4):
            s+=r[x*bpp]+r[x*bpp+1]+r[x*bpp+2]; n+=3
    return s/n
worst=[]
for j in range(gy):
    line=[]
    for i in range(gx):
        d=cell(b,i,j)-cell(a,i,j); line.append('%+4d'%d); worst.append(abs(d))
    print(' '.join(line))
print('max', max(worst))

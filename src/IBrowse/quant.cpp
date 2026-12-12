/* quant.cpp -- IBrowse.dll: the colour quantizer. It makes a palette for
 * a 32-bit picture: a histogram of 16x16x16 cells, then a median cut that
 * always cuts the box with the largest variance (the boxes are in a heap),
 * then an inverse colour map (Spencer W. Thomas, "Efficient Inverse Color
 * Map Computation", Graphics Gems II: the simple form). 0x100174b0..
 * 0x100189d7 in the retail DLL.
 */
#include "ibrowse.h"

/* a box of the histogram */
typedef struct IBQBOX
{
    unsigned var;       /* the variance of the colours in the box */
    unsigned n;         /* the number of pixels */
    unsigned sq;        /* the sum of the squares of the colours */
    unsigned sr;        /* the sums of the colours */
    unsigned sg;
    unsigned sb;
    int r0, g0, b0;     /* the bounds (included) */
    int r1, g1, b1;
} IBQBOX;

IBQBOX **g_QHeap;               /* 0x1004861c */
IBQBOX *g_QBoxes;               /* 0x10048620 */
unsigned g_QHeapCount;          /* 0x10048624 */
int g_QBoxCount;                /* 0x10048628 */
unsigned *g_QHist;              /* 0x1004862c */

#define IBQ_HIST(r, g, b) g_QHist[((r) * 16 + (g)) * 16 + (b)]

#define IBQ_VAR(n, sq, r, g, b) \
    (unsigned)((double)(sq) - ((double)(r) * (double)(r) + \
        (double)(g) * (double)(g) + (double)(b) * (double)(b)) / (double)(n))

/* 0x100174b0: the smallest box that holds all the pixels of a box */
static void ibq_Shrink(int r0, int g0, int b0, int r1, int g1, int b1,
                       int *nr0, int *ng0, int *nb0, int *nr1, int *ng1, int *nb1)
{
    unsigned *lo = &IBQ_HIST(r0, g0, b0);
    unsigned *hi;
    unsigned *p1, *p2, *p3;
    int r, g, b;

    for (r = r0, p1 = lo; r <= r1; r++, p1 += 256)
        for (g = g0, p2 = p1; g <= g1; g++, p2 += 16)
            for (b = b0, p3 = p2; b <= b1; b++, p3++)
                if (*p3) {
                    *nr0 = r;
                    goto g0;
                }
g0:
    for (g = g0, p1 = lo; g <= g1; g++, p1 += 16)
        for (r = r0, p2 = p1; r <= r1; r++, p2 += 256)
            for (b = b0, p3 = p2; b <= b1; b++, p3++)
                if (*p3) {
                    *ng0 = g;
                    goto b0;
                }
b0:
    for (b = b0, p1 = lo; b <= b1; b++, p1++)
        for (r = r0, p2 = p1; r <= r1; r++, p2 += 256)
            for (g = g0, p3 = p2; g <= g1; g++, p3 += 16)
                if (*p3) {
                    *nb0 = b;
                    goto r1;
                }
r1:
    hi = &IBQ_HIST(r1, g1, b1);
    for (r = r1, p1 = hi; r >= r0; r--, p1 -= 256)
        for (g = g1, p2 = p1; g >= g0; g--, p2 -= 16)
            for (b = b1, p3 = p2; b >= b0; b--, p3--)
                if (*p3) {
                    *nr1 = r;
                    goto g1;
                }
g1:
    for (g = g1, p1 = hi; g >= g0; g--, p1 -= 16)
        for (r = r1, p2 = p1; r >= r0; r--, p2 -= 256)
            for (b = b1, p3 = p2; b >= b0; b--, p3--)
                if (*p3) {
                    *ng1 = g;
                    goto b1;
                }
b1:
    for (b = b1, p1 = hi; b >= b0; b--, p1--)
        for (g = g1, p2 = p1; g >= g0; g--, p2 -= 16)
            for (r = r1, p3 = p2; r >= r0; r--, p3 -= 256)
                if (*p3) {
                    *nb1 = b;
                    return;
                }
}

/* 0x10017790: move the top of the heap down to its place */
static void ibq_DownHeap(void)
{
    IBQBOX **heap = g_QHeap;
    IBQBOX *top = heap[1];
    unsigned var = top->var;
    unsigned n = g_QHeapCount;
    unsigned i, c;

    for (i = 1, c = 2; c <= n; i = c, c <<= 1) {
        if (c < n && heap[c]->var < heap[c + 1]->var)
            c++;
        if (var >= heap[c]->var)
            break;
        heap[i] = heap[c];
    }
    heap[i] = top;
}

/* 0x100177f0: the number of pixels and the sums of a box */
static void ibq_Stats(int r0, int g0, int b0, int r1, int g1, int b1,
                      unsigned *pn, unsigned *psq, unsigned *psr,
                      unsigned *psg, unsigned *psb)
{
    unsigned n = 0, sq = 0, sb = 0, sg = 0, sr = 0;
    unsigned *pr = &IBQ_HIST(r0, g0, b0);
    int r, g, b;

    for (r = r0; r <= r1; r++, pr += 256) {
        unsigned *pg = pr;
        int rr = r * r;
        for (g = g0; g <= g1; g++, pg += 16) {
            unsigned *pb = pg;
            int gg = g * g + rr;
            for (b = b0; b <= b1; b++, pb++)
                if (*pb) {
                    n += *pb;
                    sr += *pb * r;
                    sg += *pb * g;
                    sb += *pb * b;
                    sq += (b * b + gg) * *pb;
                }
        }
    }
    *pn = n;
    *psq = sq;
    *psr = sr;
    *psg = sg;
    *psb = sb;
}

/* 0x10017950: cut a box in two, where the sum of the variances of the two
 * parts is the smallest */
static void ibq_Split(IBQBOX *box)
{
    IBQBOX *nb = &g_QBoxes[g_QBoxCount++];
    unsigned n = box->n, sq = box->sq, sr = box->sr, sg = box->sg, sb = box->sb;
    unsigned ln, lsq, lsr, lsg, lsb;
    unsigned hn, hsq, hsr, hsg, hsb;
    unsigned cn, csq, csr, csg, csb;
    unsigned v, vr, vg, vb;
    int i, cr, cg, cb, axis;
    int lr0, lg0, lb0, lr1, lg1, lb1;
    int hr0, hg0, hb0, hr1, hg1, hb1;

    ln = lsq = lsr = lsg = lsb = 0;
    hn = n; hsq = sq; hsr = sr; hsg = sg; hsb = sb;
    vr = 0xffffffff;
    for (i = box->r0; i < box->r1; i++) {
        ibq_Stats(i, box->g0, box->b0, i, box->g1, box->b1,
                  &cn, &csq, &csr, &csg, &csb);
        ln += cn; lsq += csq; lsr += csr; lsg += csg; lsb += csb;
        hn -= cn; hsq -= csq; hsr -= csr; hsg -= csg; hsb -= csb;
        v = IBQ_VAR(ln, lsq, lsr, lsg, lsb) + IBQ_VAR(hn, hsq, hsr, hsg, hsb);
        if (v < vr) {
            vr = v;
            cr = i;
        }
    }

    ln = lsq = lsr = lsg = lsb = 0;
    hn = n; hsq = sq; hsr = sr; hsg = sg; hsb = sb;
    vg = 0xffffffff;
    for (i = box->g0; i < box->g1; i++) {
        ibq_Stats(box->r0, i, box->b0, box->r1, i, box->b1,
                  &cn, &csq, &csr, &csg, &csb);
        ln += cn; lsq += csq; lsr += csr; lsg += csg; lsb += csb;
        hn -= cn; hsq -= csq; hsr -= csr; hsg -= csg; hsb -= csb;
        v = IBQ_VAR(ln, lsq, lsr, lsg, lsb) + IBQ_VAR(hn, hsq, hsr, hsg, hsb);
        if (v < vg) {
            vg = v;
            cg = i;
        }
    }

    ln = lsq = lsr = lsg = lsb = 0;
    hn = n; hsq = sq; hsr = sr; hsg = sg; hsb = sb;
    vb = 0xffffffff;
    for (i = box->b0; i < box->b1; i++) {
        ibq_Stats(box->r0, box->g0, i, box->r1, box->g1, i,
                  &cn, &csq, &csr, &csg, &csb);
        ln += cn; lsq += csq; lsr += csr; lsg += csg; lsb += csb;
        hn -= cn; hsq -= csq; hsr -= csr; hsg -= csg; hsb -= csb;
        v = IBQ_VAR(ln, lsq, lsr, lsg, lsb) + IBQ_VAR(hn, hsq, hsr, hsg, hsb);
        if (v < vb) {
            vb = v;
            cb = i;
        }
    }

    axis = 0;
    if (vg < vr) {
        vr = vg;
        axis = 1;
    }
    if (vb < vr)
        axis = 2;

    lr0 = box->r0; lg0 = box->g0; lb0 = box->b0;
    lr1 = box->r1; lg1 = box->g1; lb1 = box->b1;
    hr0 = box->r0; hg0 = box->g0; hb0 = box->b0;
    hr1 = box->r1; hg1 = box->g1; hb1 = box->b1;
    switch (axis) {
    case 0:
        lr1 = cr;
        hr0 = cr + 1;
        break;
    case 1:
        lg1 = cg;
        hg0 = cg + 1;
        break;
    case 2:
        lb1 = cb;
        hb0 = cb + 1;
        break;
    }
    ibq_Shrink(lr0, lg0, lb0, lr1, lg1, lb1, &lr0, &lg0, &lb0, &lr1, &lg1, &lb1);
    ibq_Shrink(hr0, hg0, hb0, hr1, hg1, hb1, &hr0, &hg0, &hb0, &hr1, &hg1, &hb1);
    ibq_Stats(lr0, lg0, lb0, lr1, lg1, lb1, &ln, &lsq, &lsr, &lsg, &lsb);
    hn = n - ln; hsq = sq - lsq; hsr = sr - lsr; hsg = sg - lsg; hsb = sb - lsb;

    box->var = IBQ_VAR(ln, lsq, lsr, lsg, lsb);
    box->n = ln; box->sq = lsq; box->sr = lsr; box->sg = lsg; box->sb = lsb;
    box->r0 = lr0; box->g0 = lg0; box->b0 = lb0;
    box->r1 = lr1; box->g1 = lg1; box->b1 = lb1;
    nb->var = IBQ_VAR(hn, hsq, hsr, hsg, hsb);
    nb->n = hn; nb->sq = hsq; nb->sr = hsr; nb->sg = hsg; nb->sb = hsb;
    nb->r0 = hr0; nb->g0 = hg0; nb->b0 = hb0;
    nb->r1 = hr1; nb->g1 = hg1; nb->b1 = hb1;

    /* a box of one cell cannot be cut again: it is not in the heap */
    int k = 0;
    if ((lr1 - lr0) + (lg1 - lg0) + (lb1 - lb0))
        k = 2;
    if ((hr1 - hr0) + (hg1 - hg0) + (hb1 - hb0))
        k++;
    switch (k) {
    case 0:
        g_QHeap[1] = g_QHeap[g_QHeapCount--];
        if (g_QHeapCount)
            ibq_DownHeap();
        break;
    case 1:
        g_QHeap[1] = nb;
    case 2:
        ibq_DownHeap();
        break;
    case 3: {
        ibq_DownHeap();
        IBQBOX **heap = g_QHeap;
        unsigned var = nb->var;
        unsigned j = ++g_QHeapCount;
        while (j >> 1) {
            IBQBOX *p = heap[j >> 1];
            if (var <= p->var)
                break;
            heap[j] = p;
            j >>= 1;
        }
        heap[j] = nb;
        break;
    }
    }
}

/* 0x100184a0: the palette: the mean colour of each box */
static void ibq_Palette(unsigned long *pal)
{
    int count = g_QBoxCount;
    IBQBOX *b = g_QBoxes;

    for (int i = 0; i < count; i++, b++) {
        unsigned n = b->n;
        unsigned h = n >> 1;
        unsigned char cr = (unsigned char)((b->sr * 16 + h) / n);
        unsigned char cg = (unsigned char)((b->sg * 16 + h) / n);
        unsigned char cb = (unsigned char)((b->sb * 16 + h) / n);
        *pal++ = RGB(cr, cg, cb);
    }
}

/* 0x10018520: the heap and the first box, the whole histogram */
static int ibq_Init(int max)
{
    int r0, g0, b0, r1, g1, b1;
    unsigned n, sq, sr, sg, sb;
    IBQBOX *box;

    g_QHeap = (IBQBOX **)malloc((max + 1) * sizeof(IBQBOX *));
    if (!g_QHeap)
        return 1;
    g_QBoxes = box = (IBQBOX *)malloc(max * sizeof(IBQBOX));
    if (!box)
        return 1;
    ibq_Shrink(0, 0, 0, 15, 15, 15, &r0, &g0, &b0, &r1, &g1, &b1);
    ibq_Stats(r0, g0, b0, r1, g1, b1, &n, &sq, &sr, &sg, &sb);
    box->var = 1;
    box->n = n; box->sq = sq; box->sr = sr; box->sg = sg; box->sb = sb;
    box->r0 = r0; box->g0 = g0; box->b0 = b0;
    box->r1 = r1; box->g1 = g1; box->b1 = b1;
    g_QBoxCount = 1;
    g_QHeapCount = 0;
    if ((r1 - r0) + (g1 - g0) + (b1 - b0)) {
        g_QHeap[1] = box;
        g_QHeapCount = 1;
    }
    return 0;
}

/* 0x10018670: the median cut, to at most max colours */
int ibq_Median(unsigned *hist, int max, unsigned long *pal, int *count)
{
    int err;

    g_QHist = hist;
    g_QHeap = 0;
    g_QBoxes = 0;
    err = ibq_Init(max);
    IBQBOX **heap = g_QHeap;
    if (!err) {
        while (g_QBoxCount < max && g_QHeapCount && heap[1])
            ibq_Split(heap[1]);
        ibq_Palette(pal);
        *count = g_QBoxCount;
    }
    free(heap);
    free(g_QBoxes);
    return err;
}

/* 0x10018700: the inverse colour map: for each cell of a histogram of
 * 2^bits cells on each axis, the nearest colour of the palette */
void ibq_InvMap(int count, unsigned char *pal, int bits,
                       unsigned *dist, unsigned char *map)
{
    int max = 1 << bits;
    int nbits = 8 - bits;
    int xsqr = 1 << (nbits * 2);
    int x = 1 << nbits;
    int i, r, g, b;

    for (i = 0; i < count; i++, pal += 4) {
        int rd = pal[2] - x / 2;
        int gd = pal[1] - x / 2;
        int bd = pal[0] - x / 2;
        unsigned d = rd * rd + gd * gd + bd * bd;
        int rinc = 2 * (xsqr - (pal[2] << nbits));
        int ginc = 2 * (xsqr - (pal[1] << nbits));
        int binc = 2 * (xsqr - (pal[0] << nbits));
        unsigned *dp = dist;
        unsigned char *mp = map;
        unsigned rdist, gdist, bdist;
        int rxx, gxx, bxx;

        for (r = 0, rdist = d, rxx = rinc; r < max; rdist += rxx, r++, rxx += 2 * xsqr)
            for (g = 0, gdist = rdist, gxx = ginc; g < max; gdist += gxx, g++, gxx += 2 * xsqr)
                for (b = 0, bdist = gdist, bxx = binc; b < max; bdist += bxx, b++, dp++, mp++, bxx += 2 * xsqr)
                    if (i == 0 || *dp > bdist) {
                        *dp = bdist;
                        *mp = (unsigned char)i;
                    }
    }
}

/* 0x100188a0: make a palette of at most palsize colours for a 32-bit
 * picture, and the 8-bit picture */
int ib_Quantize(unsigned long *src, void *dst, int w, int h, void *pal, int palsize)
{
    unsigned *hist = (unsigned *)calloc(1, 0x4000);
    unsigned *dist = (unsigned *)calloc(1, 0x4000);
    unsigned char *map = (unsigned char *)calloc(1, 0x1000);
    unsigned char *p = (unsigned char *)src;
    unsigned char *d = (unsigned char *)dst;
    int x, y;

    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            hist[((p[2] >> 4) * 16 + (p[1] >> 4)) * 16 + (p[0] >> 4)]++;
            p += 4;
        }
    ibq_Median(hist, (unsigned short)palsize, (unsigned long *)pal, &palsize);
    ibq_InvMap(palsize, (unsigned char *)pal, 4, dist, map);
    p = (unsigned char *)src;
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            *d++ = map[((p[2] >> 4) * 16 + (p[1] >> 4)) * 16 + (p[0] >> 4)];
            p += 4;
        }
    free(hist);
    free(dist);
    free(map);
    return 1;
}

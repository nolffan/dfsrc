// rstream1.cpp -- the tables of the waves (sines, ramps and noise) that
// the animated textures read, the ripples of the water, and the stream of
// bits that the render streams are read from.
// Reconstructed for dfsrc from dfbhd.exe (0x536af0..0x537450).

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "render.h"
#include "sky.h"

// The tables of the waves (0xb00 bytes): its constructor makes them.
class CWaveTables {
public:
    unsigned char table[11][0x100];
    CWaveTables();                                              // 0x536b20
    ~CWaveTables() {}
    int Value(int wave, int phase);                             // 0x536dc0
};

CWaveTables g_WaveTables;                                    // 0xe142b0
int g_Ripples[0x140e];                                       // 0xe14db0
int g_RippleMode;                                            // 0xe19de0
BITPOS g_StreamPos;                                          // 0xe19de8

extern "C" {
void SinCos2(int angle, int *sin, int *cos);                 // 0x55e6e0 (fixmath.cpp)
void SinCos(int angle, int *sin, int *cos);                  // 0x55e750 (fixmath.cpp)
int RandomB(void);                                           // 0x55e780 (fixmath.cpp)
}

// The sun (0xe19db0): its height (in degrees), its direction and its
// distance, and its place.
struct SUN {
    int elev;                                   // 0xe19db0
    int angle;                                  // 0xe19db4
    int dist;                                   // 0xe19db8
    int r;                                      // 0xe19dbc
    int x;                                      // 0xe19dc0
    int y;                                      // 0xe19dc4
    int z;                                      // 0xe19dc8
    int hx;                                     // 0xe19dcc
    int hy;                                     // 0xe19dd0
};

SUN g_Sun;

// near: VC6 makes an induction variable of (0xff - i) * 2 (one
// more slot, and the tests of i < 0x80 on it); retail computes `mov $0xff,
// %eax; sub %ebx,%eax; shl $1,%eax` in the else arm at 0x536c00. All other
// instructions agree. `(int)(unsigned char)(0xff - i) * 2` stops the
// induction variable (then only `xor; or $0xff,%al; sub %bl,%al; and` in
// place of retail's three instructions differ), but retail has no byte
// arithmetic there. Tried, all with the induction variable: `<< 1`, 0xffu,
// `* 2u`, a cast of the whole `?:`, a local n in if/else, n -= i; n <<= 1.
// A cast of the two arms to unsigned char gives `imul %cl`. Wave 6 tried,
// all with the induction variable: an inline function for `* 2`, for
// `0xff - i` and for the whole expression, `-(i - 0xff) * 2`, `2 * (...)`,
// `0xffL`, a second counter j, `while` and `do` loops, `table[9][i++]`, a
// local `n = 0xff`, a pointer for table[3], and the loop without each of
// the other statements. `(i ^ 0xff) * 2` gives retail's code with `xor` in
// the place of `mov; sub`: only an expression that is not linear in i
// stops the induction variable.
// 0x536b20: the tables of the waves of 256 steps: 0 square, 1 sine,
// 2 cosine, 3 triangle, 4 and 5 saws, 6 smoothed noise, 7 half sine, 8 a
// short pulse, 9 a sine modulated by a sine.
CWaveTables::CWaveTables()
{
    int i;
    int r[256];
    int t[256];
    double s;

    for (i = 0; i < 256; i++) {
        double a = i * 0.024543692606171875;
        table[0][i] = i < 0x80 ? 0xff : 0;
        s = sin(a);
        table[1][i] = (int)((s + 1.0) * 127.5);
        table[2][i] = (int)((cos(a) + 1.0) * 127.5);
        table[3][i] = i < 0x80 ? i * 2 : (0xff - i) * 2;
        table[4][i] = i;
        table[5][i] = 0xff - i;
        table[7][i] = i < 0x80 ? (unsigned char)(int)(s * 255.0) : 0;
        table[8][i] = i < 0x40 ? (unsigned char)(int)(sin(i * 0.04908738521234375) * 255.0) : 0;
        table[9][i] = (int)((sin(i * 0.012271846303085938) * sin(i * 0.17180584824320314) + 1.0) * 127.5);
    }
    for (i = 0; i < 256; i++)
        r[i] = rand() & 0xfff;
    for (i = 0; i < 256; i += 2)
        r[i] = (r[(i - 1) & 0xff] + r[(i + 1) & 0xff]) >> 1;
    for (i = 0; i < 256; i++)
        t[i] = r[(i - 1) & 0xff] + r[i & 0xff] * 2 + r[(i + 1) & 0xff];
    for (i = 0; i < 256; i++)
        r[i] = t[(i - 1) & 0xff] + t[i & 0xff] * 2 + t[(i + 1) & 0xff];
    for (i = 0; i < 256; i++)
        table[6][i] = r[i] >> 8;
}

// 0x536dc0: the value of a wave at phase (16.8: 8 bits of fraction), in
// 0..0xffff; the waves 7 and 10 are interpolated, 6 is noise.
int CWaveTables::Value(int wave, int phase)
{
    unsigned char i = phase >> 8;
    int a, b;

    switch (wave & 0xf) {
    case 1:
        return table[0][i] << 8;
    case 2:
        return table[1][i] << 8;
    case 3:
        return table[3][i] << 8;
    case 4:
        return table[4][i] << 8;
    case 5:
        return table[5][i] << 8;
    case 6:
        return (rand() & 0xfff) << 4;
    case 7:
        a = table[6][i];
        b = table[6][(i + 1) & 0xff];
        return (b - a) * (phase & 0xff) + (a << 8);
    case 8:
        return table[7][i] << 8;
    case 9:
        return table[8][i] << 8;
    case 10:
        a = table[9][i];
        b = table[9][(i + 1) & 0xff];
        return (b - a) * (phase & 0xff) + (a << 8);
    case 15:
        return table[10][i] << 8;
    }
    return 0;
}

// 0x536f60
void ClearRipples(void)
{
    memset(g_Ripples, 0, sizeof(g_Ripples));
}

// 0x536f80
void SetRippleMode(int mode)
{
    g_RippleMode = mode;
}

// A ripple of the water (0x14 bytes, 1024 in g_Ripples).
struct RIPPLE {
    int x, y, z;
    int unknown0c;
    int active;                                 // +0x10
};

#define RIP ((RIPPLE *)g_Ripples)

int g_RippleX, g_RippleY, g_RippleZ;                         // 0xe19dd4..0xe19ddc

// 0x536f90: moves the ripples with the sun (the wind) and starts new ones
// near x, y, z: 5 a frame that sink (mode 1), 1 that sinks slowly (mode 2).
// The angle has a local of its own (a), not the x that SinCos writes. The
// `volatile` read of g_RippleZ keeps its load after the store of y.
// Identical in try.sh, near in the linked score: the end of the loop is
// g_Ripples + 0x5004, which is g_Sun + 4 in retail (the sun is directly
// after the 0x5000 bytes of the ripples; ClearRipples clears 0x5038 bytes,
// thus the ripples, the sun, the place and the mode are perhaps one
// structure). In our link g_Sun is not after g_Ripples: VC6 orders the
// .bss by the names, not by the definitions (a new order of the
// definitions changed nothing). g_Sun is also used by glass.cpp and
// ptlfiles.cpp, thus one structure needs a change in those files.
void UpdateRipples(int x, int y, int z)
{
    int n;
    int s;
    int limit;
    int wx, wy;
    int added, a;
    int i;

    added = 0;
    g_RippleX = x;
    g_RippleY = y;
    g_RippleZ = z;
    if (!g_RippleMode)
        return;
    wx = g_Sun.x;
    wy = g_Sun.y;
    z = 0;
    switch (g_RippleMode) {
    case 1:
        z = -0x5000;
        n = 5;
        break;
    case 2:
        z = -0x800;
        n = 1;
        break;
    }
    limit = g_Sky.water + 0x400;
    for (i = 0; i < 1024; i++) {
        if (RIP[i].active && RIP[i].z <= limit)
            RIP[i].active = 0;
        else if (RIP[i].active && RIP[i].z > -0x10000) {
            RIP[i].x += wx;
            RIP[i].y += wy;
            RIP[i].z += z;
        } else if (added < n) {
            a = RandomB() << 16;
            s = RandomB() << 6;
            SinCos(a, &y, &x);
            RIP[i].x = FixedMul22(s, x) + g_RippleX;
            RIP[i].y = FixedMul22(s, y) + g_RippleY;
            RIP[i].z = *(volatile int *)&g_RippleZ + 0x100000;
            RIP[i].active = 1;
            added++;
        }
    }
}

// 0x5370e0: the sun at the height elev (in degrees) and the distance
// dist.
void SetSun(int elev, int dist)
{
    int a;
    int r;

    a = (90 - elev) * 65536 / 360 << 16;
    g_Sun.dist = dist;
    g_Sun.elev = elev;
    r = ((dist * 1000) << 16) / 60 / 60 / 65;
    g_Sun.angle = a;
    {
        int c, s;

        SinCos2(a + 0x80000000, &s, &c);
        g_Sun.r = r;
        g_Sun.x = FixedMul22(c, r);
        g_Sun.y = FixedMul22(s, r);
    }
    g_Sun.z = 0;
    g_Sun.hx = g_Sun.x >> 1;
    g_Sun.hy = g_Sun.y >> 1;
}

// 0x5371d0: a sun at a random place.
void RandomSun(void)
{
    int elev, dist, a;
    int c, s;
    int r;

    elev = FixedMul(0x168, RandomB());
    dist = RandomB();
    a = ((90 - elev) * 65536 / 360) << 16;
    g_Sun.elev = elev;
    g_Sun.angle = a;
    g_Sun.dist = dist >> 11;
    SinCos2(a, &s, &c);
    r = (((dist >> 11) * 1000) << 16) / 60 / 60 / 65;
    g_Sun.r = r;
    g_Sun.x = FixedMul22(c, r);
    g_Sun.y = FixedMul22(s, r);
    g_Sun.z = 0;
    g_Sun.hx = g_Sun.x >> 1;
    g_Sun.hy = g_Sun.y >> 1;
}

// 0x5372d0
CBitStream::CBitStream(int n)
{
    memset(this, 0, sizeof(*this));
    if (n) {
        data = (char *)malloc(n);
        size = n;
        owned = 1;
        *data = 0;
    }
}

// 0x537310: reads from the memory p of n bytes.
void CBitStream::SetData(char *p, int n)
{
    if (data && owned) {
        free(data);
        data = 0;
    }
    data = p;
    size = n;
    owned = 0;
}

// 0x537350
void CBitStream::Seek(int byte, int bits)
{
    if (bits > 8) {
        byte += bits >> 3;
        bits &= 7;
    }
    pos = byte;
    bit = bits;
}

// 0x537390
BITPOS *CBitStream::Tell()
{
    g_StreamPos.pos = pos;
    g_StreamPos.bit = bit;
    return &g_StreamPos;
}

// 0x5373b0: to the start of the next byte.
void CBitStream::AlignByte()
{
    if (bit) {
        pos++;
        bit = 0;
    }
}

// 0x5373d0: to the start of the next dword.
void CBitStream::AlignDword()
{
    if (bit || (pos & 3)) {
        if (bit)
            pos++;
        pos = (pos + 3) & ~3;
        bit = 0;
    }
}

// 0x537400: n bytes from the start of the next byte.
void CBitStream::Read(void *dst, int n)
{
    AlignByte();
    memcpy(dst, data + pos, n);
    pos += n;
}

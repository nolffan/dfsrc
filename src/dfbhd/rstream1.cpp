// rstream1.cpp -- the tables of the waves (sines, ramps and noise) that
// the animated textures read, the ripples of the water, and the stream of
// bits that the render streams are read from.
// Reconstructed for dfsrc from dfbhd.exe (0x536af0..0x537450).

#include <stdlib.h>
#include <string.h>
#include "render.h"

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

// 0x537350 (near: retail loads byte before it shifts bits)
void CBitStream::Seek(int byte, int bits)
{
    if (bits > 8) {
        pos = byte + (bits >> 3);
        bit = bits & 7;
    } else {
        pos = byte;
        bit = bits;
    }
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

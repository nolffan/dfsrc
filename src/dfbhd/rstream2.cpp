// rstream2.cpp -- the render streams: a pool of four streams and the
// table of the streams of the keys.
// Reconstructed for dfsrc from dfbhd.exe (0x537450..0x538260).

#include <string.h>
#include "render.h"

// A render stream (0x8628 bytes).
struct RSTREAM {
    int data[0x218a];
    RSTREAM() { memset(this, 0, sizeof(*this)); }
    ~RSTREAM() {}
};

// The pool of the streams: the static member of a template (its
// destructor is guarded).
template <class T> class CStreamPool {
public:
    static T s_Items[4];
};

// An entry of the table of the keys (0x218 bytes).
struct RKEYS {
    char name[0x108];                           // +0x000
    char keys[4];                               // +0x108
    char unknown10c[0x218 - 0x10c];
};

RSTREAM CStreamPool<RSTREAM>::s_Items[4];                    // 0xe19df8
D3DXMATRIX g_StreamMatrix;                                   // (an empty constructor, 0x5374b0)
RKEYS g_StreamKeys[4];                                       // 0xe3b730

// 0x5374e0
void SetStreamKeys(RKEYS *keys)
{
    memcpy(g_StreamKeys, keys, sizeof(g_StreamKeys));
}

// 0x537500: the streams (one bit each) that the key c starts.
unsigned char StreamKeyMask(char c)
{
    unsigned char mask = 0;
    int i;

    if (!c)
        return 0;
    for (i = 0; i < 4; i++) {
        if (g_StreamKeys[i].name[0]) {
            if (c == g_StreamKeys[i].keys[0])
                mask |= 1 << i;
            if (c == g_StreamKeys[i].keys[1])
                mask |= 1 << i;
            if (c == g_StreamKeys[i].keys[2])
                mask |= 1 << i;
            if (c == g_StreamKeys[i].keys[3])
                mask |= 1 << i;
        }
    }
    return mask;
}

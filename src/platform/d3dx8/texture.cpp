// texture.cpp -- the textures of D3DX 8 that the game uses, for the builds
// without the DirectX 8.1 SDK: D3DXCreateTexture, the loads of a surface
// from memory or from another surface (with the conversion of formats,
// the palette of P8, the colour key and a change of size), the mipmaps
// (D3DXFilterTexture), and the textures made from a file: DDS (with its
// levels, DXT or not) by this file, the other images (TGA, BMP, PNG, JPG)
// by stb_image (src/platform/third_party, public domain or MIT).
//
// Every conversion goes through 8-bit ARGB: a row of the source to ARGB,
// the ARGB to the destination's format. DXT is decoded; it is written
// only as a copy of DXT of the same kind.
#include <windows.h>
#include "d3dx8.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_NO_STDIO
#define STBI_ONLY_TGA
#define STBI_ONLY_BMP
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "../third_party/stb_image.h"

extern "C" char *w32_path(const char *in, char *out, size_t size);

namespace {

void set_rect(RECT *r, int l, int t, int rr, int b)
{
    r->left = l;
    r->top = t;
    r->right = rr;
    r->bottom = b;
}

bool is_dxt(D3DFORMAT f)
{
    return f == D3DFMT_DXT1 || f == D3DFMT_DXT2 || f == D3DFMT_DXT3 || f == D3DFMT_DXT4 || f == D3DFMT_DXT5;
}

// bytes of a pixel (0: a block format)
int bpp(D3DFORMAT f)
{
    switch (f) {
    case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8: case D3DFMT_A2B10G10R10: case D3DFMT_G16R16:
        return 4;
    case D3DFMT_R8G8B8:
        return 3;
    case D3DFMT_R5G6B5: case D3DFMT_X1R5G5B5: case D3DFMT_A1R5G5B5: case D3DFMT_A4R4G4B4:
    case D3DFMT_X4R4G4B4: case D3DFMT_A8L8: case D3DFMT_A8R3G3B2: case D3DFMT_A8P8:
        return 2;
    case D3DFMT_A8: case D3DFMT_L8: case D3DFMT_P8: case D3DFMT_R3G3B2: case D3DFMT_A4L4:
        return 1;
    default:
        return 0;
    }
}

int expand(uint32_t v, int bits) // a field of bits bits to 0..255
{
    return bits == 8 ? (int)v : (int)((v * 255 + ((1u << bits) - 1) / 2) / ((1u << bits) - 1));
}

uint32_t pack(int v, int bits) // 0..255 to a field of bits bits, rounded
{
    return (uint32_t)((v * ((1 << bits) - 1) + 127) / 255);
}

// one pixel of format f at p to ARGB
uint32_t to_argb(D3DFORMAT f, const BYTE *p, const PALETTEENTRY *pal)
{
    uint32_t v;
    switch (f) {
    case D3DFMT_A8R8G8B8: memcpy(&v, p, 4); return v;
    case D3DFMT_X8R8G8B8: memcpy(&v, p, 4); return v | 0xff000000u;
    case D3DFMT_R8G8B8: return 0xff000000u | ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | p[0];
    case D3DFMT_R5G6B5:
        v = (uint32_t)(p[0] | (p[1] << 8));
        return 0xff000000u | ((uint32_t)expand(v >> 11, 5) << 16) | ((uint32_t)expand((v >> 5) & 63, 6) << 8)
               | (uint32_t)expand(v & 31, 5);
    case D3DFMT_X1R5G5B5: case D3DFMT_A1R5G5B5:
        v = (uint32_t)(p[0] | (p[1] << 8));
        return ((f == D3DFMT_X1R5G5B5 || (v & 0x8000)) ? 0xff000000u : 0)
               | ((uint32_t)expand((v >> 10) & 31, 5) << 16) | ((uint32_t)expand((v >> 5) & 31, 5) << 8)
               | (uint32_t)expand(v & 31, 5);
    case D3DFMT_A4R4G4B4: case D3DFMT_X4R4G4B4:
        v = (uint32_t)(p[0] | (p[1] << 8));
        return ((uint32_t)(f == D3DFMT_X4R4G4B4 ? 255 : expand(v >> 12, 4)) << 24)
               | ((uint32_t)expand((v >> 8) & 15, 4) << 16) | ((uint32_t)expand((v >> 4) & 15, 4) << 8)
               | (uint32_t)expand(v & 15, 4);
    case D3DFMT_A8: return (uint32_t)p[0] << 24;
    case D3DFMT_L8: return 0xff000000u | (uint32_t)p[0] * 0x010101u;
    case D3DFMT_A8L8: return ((uint32_t)p[1] << 24) | (uint32_t)p[0] * 0x010101u;
    case D3DFMT_A4L4: return ((uint32_t)expand(p[0] >> 4, 4) << 24) | (uint32_t)expand(p[0] & 15, 4) * 0x010101u;
    case D3DFMT_P8:
        if (!pal)
            return 0xff000000u | (uint32_t)p[0] * 0x010101u;
        return ((uint32_t)pal[p[0]].peFlags << 24) | ((uint32_t)pal[p[0]].peRed << 16)
               | ((uint32_t)pal[p[0]].peGreen << 8) | pal[p[0]].peBlue;
    case D3DFMT_A8P8:
        return ((uint32_t)p[1] << 24) | (pal ? ((uint32_t)pal[p[0]].peRed << 16)
               | ((uint32_t)pal[p[0]].peGreen << 8) | pal[p[0]].peBlue : (uint32_t)p[0] * 0x010101u);
    default:
        return 0;
    }
}

void from_argb(D3DFORMAT f, uint32_t c, BYTE *p)
{
    int a = (int)(c >> 24), r = (int)((c >> 16) & 255), g = (int)((c >> 8) & 255), b = (int)(c & 255);
    uint32_t v;
    switch (f) {
    case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8: memcpy(p, &c, 4); break;
    case D3DFMT_R8G8B8: p[0] = (BYTE)b; p[1] = (BYTE)g; p[2] = (BYTE)r; break;
    case D3DFMT_R5G6B5:
        v = (pack(r, 5) << 11) | (pack(g, 6) << 5) | pack(b, 5);
        p[0] = (BYTE)v; p[1] = (BYTE)(v >> 8); break;
    case D3DFMT_X1R5G5B5: case D3DFMT_A1R5G5B5:
        v = ((f == D3DFMT_X1R5G5B5 || a >= 128) ? 0x8000u : 0) | (pack(r, 5) << 10) | (pack(g, 5) << 5) | pack(b, 5);
        p[0] = (BYTE)v; p[1] = (BYTE)(v >> 8); break;
    case D3DFMT_A4R4G4B4: case D3DFMT_X4R4G4B4:
        v = ((f == D3DFMT_X4R4G4B4 ? 15u : pack(a, 4)) << 12) | (pack(r, 4) << 8) | (pack(g, 4) << 4) | pack(b, 4);
        p[0] = (BYTE)v; p[1] = (BYTE)(v >> 8); break;
    case D3DFMT_A8: p[0] = (BYTE)a; break;
    case D3DFMT_L8: p[0] = (BYTE)((r * 77 + g * 150 + b * 29 + 128) >> 8); break;
    case D3DFMT_A8L8: p[0] = (BYTE)((r * 77 + g * 150 + b * 29 + 128) >> 8); p[1] = (BYTE)a; break;
    case D3DFMT_A4L4: p[0] = (BYTE)((pack(a, 4) << 4) | pack((r * 77 + g * 150 + b * 29 + 128) >> 8, 4)); break;
    default: break;
    }
}

// --- DXT --------------------------------------------------------------------

void rgb565(uint16_t c, int *r, int *g, int *b)
{
    *r = expand(c >> 11, 5);
    *g = expand((c >> 5) & 63, 6);
    *b = expand(c & 31, 5);
}

// a 4x4 block to 16 ARGB pixels
void dxt_block(D3DFORMAT f, const BYTE *blk, uint32_t out[16])
{
    const BYTE *col = (f == D3DFMT_DXT1) ? blk : blk + 8;
    uint16_t c0 = (uint16_t)(col[0] | (col[1] << 8)), c1 = (uint16_t)(col[2] | (col[3] << 8));
    int r[4], g[4], b[4], a[4] = { 255, 255, 255, 255 };
    uint32_t idx = (uint32_t)col[4] | ((uint32_t)col[5] << 8) | ((uint32_t)col[6] << 16) | ((uint32_t)col[7] << 24);
    rgb565(c0, &r[0], &g[0], &b[0]);
    rgb565(c1, &r[1], &g[1], &b[1]);
    if (f != D3DFMT_DXT1 || c0 > c1) {
        r[2] = (2 * r[0] + r[1] + 1) / 3; g[2] = (2 * g[0] + g[1] + 1) / 3; b[2] = (2 * b[0] + b[1] + 1) / 3;
        r[3] = (r[0] + 2 * r[1] + 1) / 3; g[3] = (g[0] + 2 * g[1] + 1) / 3; b[3] = (b[0] + 2 * b[1] + 1) / 3;
    } else {
        r[2] = (r[0] + r[1]) / 2; g[2] = (g[0] + g[1]) / 2; b[2] = (b[0] + b[1]) / 2;
        r[3] = g[3] = b[3] = 0;
        a[3] = 0;
    }
    for (int i = 0; i < 16; i++) {
        int k = (int)((idx >> (2 * i)) & 3);
        out[i] = ((uint32_t)a[k] << 24) | ((uint32_t)r[k] << 16) | ((uint32_t)g[k] << 8) | (uint32_t)b[k];
    }
    if (f == D3DFMT_DXT2 || f == D3DFMT_DXT3) {         // explicit 4-bit alpha
        for (int i = 0; i < 16; i++) {
            int v = (blk[i / 2] >> ((i & 1) * 4)) & 15;
            out[i] = (out[i] & 0xffffff) | ((uint32_t)expand((uint32_t)v, 4) << 24);
        }
    } else if (f == D3DFMT_DXT4 || f == D3DFMT_DXT5) {  // interpolated alpha
        int al[8];
        al[0] = blk[0];
        al[1] = blk[1];
        if (al[0] > al[1]) {
            for (int i = 1; i < 7; i++)
                al[i + 1] = ((7 - i) * al[0] + i * al[1] + 3) / 7;
        } else {
            for (int i = 1; i < 5; i++)
                al[i + 1] = ((5 - i) * al[0] + i * al[1] + 2) / 5;
            al[6] = 0;
            al[7] = 255;
        }
        uint64_t bits = 0;
        for (int i = 0; i < 6; i++)
            bits |= (uint64_t)blk[2 + i] << (8 * i);
        for (int i = 0; i < 16; i++)
            out[i] = (out[i] & 0xffffff) | ((uint32_t)al[(bits >> (3 * i)) & 7] << 24);
    }
}

int block_bytes(D3DFORMAT f) { return f == D3DFMT_DXT1 ? 8 : 16; }

// --- an image in ARGB -------------------------------------------------------

struct Image {
    int w = 0, h = 0;
    std::vector<uint32_t> px;
};

// a w x h area of format f (pitch bytes a row; a block format: a row of
// blocks) to ARGB
void decode(D3DFORMAT f, const BYTE *src, int pitch, int w, int h, const PALETTEENTRY *pal, Image *out)
{
    out->w = w;
    out->h = h;
    out->px.assign((size_t)w * h, 0);
    if (is_dxt(f)) {
        for (int by = 0; by < (h + 3) / 4; by++)
            for (int bx = 0; bx < (w + 3) / 4; bx++) {
                uint32_t blk[16];
                dxt_block(f, src + by * pitch + bx * block_bytes(f), blk);
                for (int y = 0; y < 4; y++)
                    for (int x = 0; x < 4; x++)
                        if (bx * 4 + x < w && by * 4 + y < h)
                            out->px[(size_t)(by * 4 + y) * w + bx * 4 + x] = blk[y * 4 + x];
            }
        return;
    }
    int n = bpp(f);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            out->px[(size_t)y * w + x] = to_argb(f, src + y * pitch + x * n, pal);
}

// ARGB to a w x h area of format f (not DXT)
void encode(D3DFORMAT f, const Image &in, BYTE *dst, int pitch)
{
    int n = bpp(f);
    for (int y = 0; y < in.h; y++)
        for (int x = 0; x < in.w; x++)
            from_argb(f, in.px[(size_t)y * in.w + x], dst + y * pitch + x * n);
}

// to w x h: the same pixels (none: the image's corner, black beyond, as
// D3DX_FILTER_NONE), the nearest (POINT), or the mean of the covered
// pixels (BOX, LINEAR, TRIANGLE: a box filter for them all)
Image resize(const Image &in, int w, int h, DWORD filter)
{
    Image out;
    out.w = w;
    out.h = h;
    out.px.assign((size_t)w * h, 0);
    DWORD kind = filter & 0xffff;
    if (in.w == w && in.h == h) {
        out.px = in.px;
        return out;
    }
    if (kind == D3DX_FILTER_NONE) {
        for (int y = 0; y < h && y < in.h; y++)
            for (int x = 0; x < w && x < in.w; x++)
                out.px[(size_t)y * w + x] = in.px[(size_t)y * in.w + x];
        return out;
    }
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            if (kind == D3DX_FILTER_POINT || in.w < w || in.h < h) {
                int sx = (int)(((int64_t)x * in.w + in.w / 2) / w), sy = (int)(((int64_t)y * in.h + in.h / 2) / h);
                if (sx >= in.w) sx = in.w - 1;
                if (sy >= in.h) sy = in.h - 1;
                out.px[(size_t)y * w + x] = in.px[(size_t)sy * in.w + sx];
                continue;
            }
            int x0 = (int)((int64_t)x * in.w / w), x1 = (int)((int64_t)(x + 1) * in.w / w);
            int y0 = (int)((int64_t)y * in.h / h), y1 = (int)((int64_t)(y + 1) * in.h / h);
            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            uint32_t s[4] = { 0, 0, 0, 0 }, n = 0;
            for (int sy = y0; sy < y1; sy++)
                for (int sx = x0; sx < x1; sx++, n++) {
                    uint32_t c = in.px[(size_t)sy * in.w + sx];
                    for (int k = 0; k < 4; k++)
                        s[k] += (c >> (8 * k)) & 255;
                }
            uint32_t c = 0;
            for (int k = 0; k < 4; k++)
                c |= ((s[k] + n / 2) / n) << (8 * k);
            out.px[(size_t)y * w + x] = c;
        }
    return out;
}

HRESULT write_surface(IDirect3DSurface8 *dst, const RECT *dstrect, const Image &img, DWORD filter,
                      D3DCOLOR colorkey)
{
    D3DSURFACE_DESC d;
    D3DLOCKED_RECT lr;
    RECT r;
    if (FAILED(dst->GetDesc(&d)))
        return D3DERR_INVALIDCALL;
    if (dstrect)
        r = *dstrect;
    else
        set_rect(&r, 0, 0, (int)d.Width, (int)d.Height);
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0)
        return D3DERR_INVALIDCALL;
    Image out = resize(img, w, h, filter);
    if (colorkey)
        for (auto &c : out.px)
            if (c == colorkey)
                c = 0;
    if (is_dxt(d.Format) || !bpp(d.Format))
        return D3DERR_INVALIDCALL;  // DXT is written only as a copy (load_copy)
    if (FAILED(dst->LockRect(&lr, dstrect, 0)))
        return D3DERR_INVALIDCALL;
    encode(d.Format, out, (BYTE *)lr.pBits, lr.Pitch);
    dst->UnlockRect();
    return D3D_OK;
}

// the blocks of a DXT area into a surface of the same format and size
HRESULT copy_blocks(IDirect3DSurface8 *dst, const BYTE *src, int pitch, int w, int h)
{
    D3DSURFACE_DESC d;
    D3DLOCKED_RECT lr;
    dst->GetDesc(&d);
    if ((int)d.Width != w || (int)d.Height != h || FAILED(dst->LockRect(&lr, NULL, 0)))
        return D3DERR_INVALIDCALL;
    int row = (w + 3) / 4 * block_bytes(d.Format);
    for (int y = 0; y < (h + 3) / 4; y++)
        memcpy((BYTE *)lr.pBits + y * lr.Pitch, src + y * pitch, (size_t)row);
    dst->UnlockRect();
    return D3D_OK;
}

// --- files ------------------------------------------------------------------

struct Loaded {
    D3DFORMAT format = D3DFMT_UNKNOWN;     // of the data
    D3DXIMAGE_FILEFORMAT file = D3DXIFF_BMP;
    int w = 0, h = 0, levels = 1;
    std::vector<const BYTE *> level;        // DDS: the levels in the file
    std::vector<int> pitch;
    Image image;                            // the others: level 0 in ARGB
    bool alpha = false;
};

#pragma pack(push, 1)
struct DdsPixelFormat {
    DWORD size, flags, fourcc, rgbbits, rmask, gmask, bmask, amask;
};
struct DdsHeader {
    DWORD magic, size, flags, height, width, pitch, depth, mips;
    DWORD reserved[11];
    DdsPixelFormat pf;
    DWORD caps, caps2, caps3, caps4, reserved2;
};
#pragma pack(pop)

D3DFORMAT dds_format(const DdsPixelFormat &pf)
{
    if (pf.flags & 4) {     // DDPF_FOURCC
        switch (pf.fourcc) {
        case MAKEFOURCC('D', 'X', 'T', '1'): return D3DFMT_DXT1;
        case MAKEFOURCC('D', 'X', 'T', '2'): return D3DFMT_DXT2;
        case MAKEFOURCC('D', 'X', 'T', '3'): return D3DFMT_DXT3;
        case MAKEFOURCC('D', 'X', 'T', '4'): return D3DFMT_DXT4;
        case MAKEFOURCC('D', 'X', 'T', '5'): return D3DFMT_DXT5;
        default: return D3DFMT_UNKNOWN;
        }
    }
    bool a = (pf.flags & 1) != 0;   // DDPF_ALPHAPIXELS
    switch (pf.rgbbits) {
    case 32:
        if (pf.rmask == 0xff0000 && pf.gmask == 0xff00 && pf.bmask == 0xff)
            return a ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8;
        return D3DFMT_UNKNOWN;
    case 24:
        return D3DFMT_R8G8B8;
    case 16:
        if (pf.rmask == 0xf800) return D3DFMT_R5G6B5;
        if (pf.rmask == 0x7c00) return a ? D3DFMT_A1R5G5B5 : D3DFMT_X1R5G5B5;
        if (pf.rmask == 0x0f00) return a ? D3DFMT_A4R4G4B4 : D3DFMT_X4R4G4B4;
        if (pf.amask == 0xff00) return D3DFMT_A8L8;
        return D3DFMT_UNKNOWN;
    case 8:
        if (pf.flags & 0x20000) return D3DFMT_L8;   // DDPF_LUMINANCE
        if (pf.amask == 0xff) return D3DFMT_A8;
        return D3DFMT_UNKNOWN;
    default:
        return D3DFMT_UNKNOWN;
    }
}

int level_pitch(D3DFORMAT f, int w)
{
    return is_dxt(f) ? (w + 3) / 4 * block_bytes(f) : w * bpp(f);
}

int level_size(D3DFORMAT f, int w, int h)
{
    return is_dxt(f) ? level_pitch(f, w) * ((h + 3) / 4) : level_pitch(f, w) * h;
}

bool load(const void *data, UINT size, Loaded *l)
{
    const BYTE *p = (const BYTE *)data;
    if (size >= sizeof(DdsHeader) && !memcmp(p, "DDS ", 4)) {
        DdsHeader hd;
        memcpy(&hd, p, sizeof(hd));
        l->file = D3DXIFF_DDS;
        l->format = dds_format(hd.pf);
        if (l->format == D3DFMT_UNKNOWN || (hd.caps2 & 0x200))     // not a cube map
            return false;
        l->w = (int)hd.width;
        l->h = (int)hd.height;
        l->levels = (hd.flags & 0x20000) && hd.mips ? (int)hd.mips : 1;     // DDSD_MIPMAPCOUNT
        l->alpha = l->format != D3DFMT_X8R8G8B8 && l->format != D3DFMT_R5G6B5 && l->format != D3DFMT_R8G8B8;
        size_t off = sizeof(DdsHeader);
        int w = l->w, h = l->h;
        for (int i = 0; i < l->levels; i++) {
            size_t n = (size_t)level_size(l->format, w, h);
            if (off + n > size) {
                l->levels = i;
                break;
            }
            l->level.push_back(p + off);
            l->pitch.push_back(level_pitch(l->format, w));
            off += n;
            w = w > 1 ? w / 2 : 1;
            h = h > 1 ? h / 2 : 1;
        }
        return l->levels > 0;
    }
    int w, h, n;
    stbi_uc *px = stbi_load_from_memory(p, (int)size, &w, &h, &n, 4);
    if (!px)
        return false;
    l->file = (size >= 2 && p[0] == 'B' && p[1] == 'M') ? D3DXIFF_BMP
            : (size >= 4 && !memcmp(p + 1, "PNG", 3)) ? D3DXIFF_PNG
            : (size >= 2 && p[0] == 0xff && p[1] == 0xd8) ? D3DXIFF_JPG : D3DXIFF_TGA;
    l->w = w;
    l->h = h;
    l->alpha = n == 2 || n == 4;
    l->format = l->alpha ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8;
    l->image.w = w;
    l->image.h = h;
    l->image.px.resize((size_t)w * h);
    for (size_t i = 0; i < (size_t)w * h; i++)     // RGBA bytes to ARGB
        l->image.px[i] = ((uint32_t)px[i * 4 + 3] << 24) | ((uint32_t)px[i * 4] << 16)
                         | ((uint32_t)px[i * 4 + 1] << 8) | px[i * 4 + 2];
    stbi_image_free(px);
    return true;
}

int full_chain(int w, int h)
{
    int n = 1;
    while (w > 1 || h > 1) {
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
        n++;
    }
    return n;
}

int next_pow2(int v)
{
    int p = 1;
    while (p < v)
        p <<= 1;
    return p;
}

} // namespace

extern "C" {


// The size, the levels and the format adjusted to the device, as D3DX:
// D3DX_DEFAULT is 256; a power of two when the device needs it; 0 or
// D3DX_DEFAULT levels: the whole chain; a format the device has not:
// A8R8G8B8 (or X8R8G8B8 without alpha).
HRESULT D3DXCreateTexture(IDirect3DDevice8 *dev, UINT w, UINT h, UINT levels, DWORD usage,
                          D3DFORMAT fmt, D3DPOOL pool, IDirect3DTexture8 **out)
{
    D3DCAPS8 caps;
    if (!dev || !out)
        return D3DERR_INVALIDCALL;
    *out = NULL;
    if (w == D3DX_DEFAULT || !w) w = 256;
    if (h == D3DX_DEFAULT || !h) h = 256;
    if (SUCCEEDED(dev->GetDeviceCaps(&caps))) {
        if (caps.TextureCaps & D3DPTEXTURECAPS_POW2) {
            w = (UINT)next_pow2((int)w);
            h = (UINT)next_pow2((int)h);
        }
        if (caps.MaxTextureWidth && w > caps.MaxTextureWidth) w = caps.MaxTextureWidth;
        if (caps.MaxTextureHeight && h > caps.MaxTextureHeight) h = caps.MaxTextureHeight;
        if ((caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY) && w != h)
            w = h = w > h ? w : h;
    }
    if (levels == 0 || levels == D3DX_DEFAULT)
        levels = (UINT)full_chain((int)w, (int)h);
    if (fmt == D3DFMT_UNKNOWN)
        fmt = D3DFMT_A8R8G8B8;
    HRESULT hr = dev->CreateTexture(w, h, levels, usage, fmt, pool, out);
    if (FAILED(hr) && fmt != D3DFMT_A8R8G8B8 && !(usage & D3DUSAGE_RENDERTARGET))
        hr = dev->CreateTexture(w, h, levels, usage, D3DFMT_A8R8G8B8, pool, out);
    return hr;
}

HRESULT D3DXLoadSurfaceFromMemory(IDirect3DSurface8 *dst, const PALETTEENTRY *dstpal,
                                  const RECT *dstrect, LPCVOID src, D3DFORMAT srcfmt,
                                  UINT srcpitch, const PALETTEENTRY *srcpal,
                                  const RECT *srcrect, DWORD filter, D3DCOLOR colorkey)
{
    Image img;
    (void)dstpal;
    if (!dst || !src || !srcrect)
        return D3DERR_INVALIDCALL;
    if (!is_dxt(srcfmt) && !bpp(srcfmt))
        return D3DERR_INVALIDCALL;
    int w = srcrect->right - srcrect->left, h = srcrect->bottom - srcrect->top;
    const BYTE *s = (const BYTE *)src;
    if (is_dxt(srcfmt)) {
        D3DSURFACE_DESC d;
        dst->GetDesc(&d);
        s += (srcrect->top / 4) * srcpitch + (srcrect->left / 4) * block_bytes(srcfmt);
        if (d.Format == srcfmt && !dstrect)
            return copy_blocks(dst, s, (int)srcpitch, w, h);
    } else {
        s += srcrect->top * srcpitch + srcrect->left * bpp(srcfmt);
    }
    decode(srcfmt, s, (int)srcpitch, w, h, srcpal, &img);
    return write_surface(dst, dstrect, img, filter, colorkey);
}

HRESULT D3DXLoadSurfaceFromSurface(IDirect3DSurface8 *dst, const PALETTEENTRY *dstpal,
                                   const RECT *dstrect, IDirect3DSurface8 *src,
                                   const PALETTEENTRY *srcpal, const RECT *srcrect,
                                   DWORD filter, D3DCOLOR colorkey)
{
    D3DSURFACE_DESC d;
    D3DLOCKED_RECT lr;
    RECT r;
    if (!dst || !src || FAILED(src->GetDesc(&d)))
        return D3DERR_INVALIDCALL;
    if (srcrect)
        r = *srcrect;
    else
        set_rect(&r, 0, 0, (int)d.Width, (int)d.Height);
    if (FAILED(src->LockRect(&lr, NULL, D3DLOCK_READONLY)))
        return D3DERR_INVALIDCALL;
    HRESULT hr = D3DXLoadSurfaceFromMemory(dst, dstpal, dstrect, lr.pBits, d.Format, (UINT)lr.Pitch,
                                           srcpal, &r, filter, colorkey);
    src->UnlockRect();
    return hr;
}

// each level after srclevel from the one before it, the mean of 2x2
HRESULT D3DXFilterTexture(IDirect3DBaseTexture8 *base, const PALETTEENTRY *pal, UINT srclevel,
                          DWORD filter)
{
    IDirect3DTexture8 *tex = NULL;
    (void)pal;
    if (!base || base->GetType() != D3DRTYPE_TEXTURE)
        return D3DERR_INVALIDCALL;
    tex = (IDirect3DTexture8 *)base;
    if (srclevel == D3DX_DEFAULT)
        srclevel = 0;
    if (filter == D3DX_DEFAULT)
        filter = D3DX_FILTER_BOX;
    UINT n = tex->GetLevelCount();
    for (UINT i = srclevel + 1; i < n; i++) {
        IDirect3DSurface8 *a = NULL, *b = NULL;
        if (FAILED(tex->GetSurfaceLevel(i - 1, &a)) || FAILED(tex->GetSurfaceLevel(i, &b))) {
            if (a) a->Release();
            return D3DERR_INVALIDCALL;
        }
        HRESULT hr = D3DXLoadSurfaceFromSurface(b, NULL, NULL, a, NULL, NULL,
                                                (filter & 0xffff) == D3DX_FILTER_NONE ? D3DX_FILTER_BOX : filter, 0);
        a->Release();
        b->Release();
        if (FAILED(hr))
            return hr;
    }
    return D3D_OK;
}

HRESULT D3DXCreateTextureFromFileInMemoryEx(IDirect3DDevice8 *dev, LPCVOID data, UINT size,
                                            UINT w, UINT h, UINT levels, DWORD usage,
                                            D3DFORMAT fmt, D3DPOOL pool, DWORD filter,
                                            DWORD mipfilter, D3DCOLOR colorkey,
                                            D3DXIMAGE_INFO *info, PALETTEENTRY *pal,
                                            IDirect3DTexture8 **out)
{
    Loaded l;
    (void)pal;
    if (!dev || !data || !out)
        return D3DERR_INVALIDCALL;
    *out = NULL;
    if (!load(data, size, &l))
        return D3DXERR_INVALIDDATA;
    if (info) {
        info->Width = (UINT)l.w;
        info->Height = (UINT)l.h;
        info->Depth = 1;
        info->MipLevels = (UINT)l.levels;
        info->Format = l.format;
        info->ResourceType = D3DRTYPE_TEXTURE;
        info->ImageFileFormat = l.file;
    }
    if (w == D3DX_DEFAULT || !w) w = (UINT)l.w;
    if (h == D3DX_DEFAULT || !h) h = (UINT)l.h;
    if (fmt == D3DFMT_UNKNOWN)
        fmt = l.format;
    // a DDS keeps its levels when the size is the file's
    bool same_size = (int)w == l.w && (int)h == l.h;
    if ((levels == 0 || levels == D3DX_DEFAULT) && l.file == D3DXIFF_DDS && l.levels > 1 && same_size)
        levels = (UINT)l.levels;
    HRESULT hr = D3DXCreateTexture(dev, w, h, levels, usage, fmt, pool, out);
    if (FAILED(hr))
        return hr;
    IDirect3DTexture8 *t = *out;
    UINT made = t->GetLevelCount();
    UINT from_file = 1;
    for (UINT i = 0; i < made; i++) {
        IDirect3DSurface8 *s = NULL;
        if (FAILED(t->GetSurfaceLevel(i, &s)))
            break;
        D3DSURFACE_DESC d;
        s->GetDesc(&d);
        if (l.file == D3DXIFF_DDS && i < (UINT)l.levels) {
            int lw = l.w >> i, lh = l.h >> i;
            if (lw < 1) lw = 1;
            if (lh < 1) lh = 1;
            if ((int)d.Width == lw && (int)d.Height == lh) {
                RECT r;
                set_rect(&r, 0, 0, lw, lh);
                hr = D3DXLoadSurfaceFromMemory(s, NULL, NULL, l.level[i], l.format, (UINT)l.pitch[i], NULL, &r,
                                               D3DX_FILTER_NONE, colorkey);
                from_file = i + 1;
            } else if (i == 0) {
                RECT r;
                set_rect(&r, 0, 0, l.w, l.h);
                hr = D3DXLoadSurfaceFromMemory(s, NULL, NULL, l.level[0], l.format, (UINT)l.pitch[0], NULL, &r,
                                               filter == D3DX_DEFAULT ? D3DX_FILTER_BOX : filter, colorkey);
            }
        } else if (i == 0) {
            hr = write_surface(s, NULL, l.image, filter == D3DX_DEFAULT ? D3DX_FILTER_BOX : filter, colorkey);
        }
        s->Release();
        if (FAILED(hr)) {
            t->Release();
            *out = NULL;
            return hr;
        }
        if (i > 0 && i >= from_file)
            break;
    }
    if (made > from_file && mipfilter != D3DX_FILTER_NONE)
        D3DXFilterTexture(t, NULL, from_file - 1, mipfilter);
    return D3D_OK;
}

HRESULT D3DXCreateTextureFromFileExA(IDirect3DDevice8 *dev, LPCSTR file, UINT w, UINT h,
                                     UINT levels, DWORD usage, D3DFORMAT fmt, D3DPOOL pool,
                                     DWORD filter, DWORD mipfilter, D3DCOLOR colorkey,
                                     D3DXIMAGE_INFO *info, PALETTEENTRY *pal,
                                     IDirect3DTexture8 **out)
{
    char path[4096];
    FILE *f = fopen(w32_path(file, path, sizeof(path)), "rb");
    if (!f)
        return D3DXERR_INVALIDDATA;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    std::vector<BYTE> buf((size_t)(n > 0 ? n : 0));
    size_t got = fread(buf.data(), 1, buf.size(), f);
    fclose(f);
    if (got != buf.size())
        return D3DXERR_INVALIDDATA;
    return D3DXCreateTextureFromFileInMemoryEx(dev, buf.data(), (UINT)buf.size(), w, h, levels, usage,
                                               fmt, pool, filter, mipfilter, colorkey, info, pal, out);
}

} // extern "C"

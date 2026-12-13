/* d3dx8.h -- the part of D3DX 8 that the game uses, for the builds without
 * the DirectX 8.1 SDK (Linux, later Android): the math (d3dx8math.h,
 * math.c), the buffer of an assembled shader and its assembler, and the
 * textures. Only the math is implemented yet (docs/PORTING.md).
 * The values are the SDK's. */
#ifndef DFSRC_D3DX8_H
#define DFSRC_D3DX8_H

#include <limits.h>
#include "d3dx8math.h"

#define D3DX_DEFAULT ((UINT)-1)

/* the errors of D3DX (_FACDD 0x876) */
#define D3DXERR_INVALIDDATA ((HRESULT)0x88760b59)
#define D3DXERR_INVALIDMESH ((HRESULT)0x88760b54)

#define D3DX_FILTER_NONE (1 << 0)
#define D3DX_FILTER_POINT (2 << 0)
#define D3DX_FILTER_LINEAR (3 << 0)
#define D3DX_FILTER_TRIANGLE (4 << 0)
#define D3DX_FILTER_BOX (5 << 0)
#define D3DX_FILTER_MIRROR_U (1 << 16)
#define D3DX_FILTER_MIRROR_V (2 << 16)
#define D3DX_FILTER_MIRROR_W (4 << 16)
#define D3DX_FILTER_MIRROR (7 << 16)
#define D3DX_FILTER_DITHER (8 << 16)

#define D3DXASM_DEBUG (1 << 0)
#define D3DXASM_SKIPVALIDATION (1 << 4)

typedef enum _D3DXIMAGE_FILEFORMAT {
    D3DXIFF_BMP = 0,
    D3DXIFF_JPG = 1,
    D3DXIFF_TGA = 2,
    D3DXIFF_PNG = 3,
    D3DXIFF_DDS = 4,
    D3DXIFF_PPM = 5,
    D3DXIFF_DIB = 6,
    D3DXIFF_FORCE_DWORD = 0x7fffffff
} D3DXIMAGE_FILEFORMAT;

typedef struct _D3DXIMAGE_INFO {
    UINT Width;
    UINT Height;
    UINT Depth;
    UINT MipLevels;
    D3DFORMAT Format;
    D3DRESOURCETYPE ResourceType;
    D3DXIMAGE_FILEFORMAT ImageFileFormat;
} D3DXIMAGE_INFO;

/* ID3DXBuffer: the bytes of an assembled shader or of its errors */
#undef INTERFACE
#define INTERFACE ID3DXBuffer
DECLARE_INTERFACE_(ID3DXBuffer, IUnknown)
{
    STDMETHOD(QueryInterface)(THIS_ REFIID iid, void **ppv) PURE;
    STDMETHOD_(ULONG, AddRef)(THIS) PURE;
    STDMETHOD_(ULONG, Release)(THIS) PURE;
    STDMETHOD_(LPVOID, GetBufferPointer)(THIS) PURE;
    STDMETHOD_(DWORD, GetBufferSize)(THIS) PURE;
};
#undef INTERFACE
typedef ID3DXBuffer *LPD3DXBUFFER;

#ifdef __cplusplus
extern "C" {
#endif

HRESULT D3DXCreateBuffer(DWORD size, LPD3DXBUFFER *out);

/* vs.1.x and ps.1.x source to the tokens of IDirect3DDevice8::Create*Shader */
HRESULT D3DXAssembleShader(LPCVOID src, UINT len, DWORD flags, LPD3DXBUFFER *constants,
                           LPD3DXBUFFER *code, LPD3DXBUFFER *errors);

HRESULT D3DXCreateTexture(IDirect3DDevice8 *dev, UINT w, UINT h, UINT levels, DWORD usage,
                          D3DFORMAT fmt, D3DPOOL pool, IDirect3DTexture8 **out);
HRESULT D3DXCreateTextureFromFileExA(IDirect3DDevice8 *dev, LPCSTR file, UINT w, UINT h,
                                     UINT levels, DWORD usage, D3DFORMAT fmt, D3DPOOL pool,
                                     DWORD filter, DWORD mipfilter, D3DCOLOR colorkey,
                                     D3DXIMAGE_INFO *info, PALETTEENTRY *pal,
                                     IDirect3DTexture8 **out);
HRESULT D3DXCreateTextureFromFileInMemoryEx(IDirect3DDevice8 *dev, LPCVOID data, UINT size,
                                            UINT w, UINT h, UINT levels, DWORD usage,
                                            D3DFORMAT fmt, D3DPOOL pool, DWORD filter,
                                            DWORD mipfilter, D3DCOLOR colorkey,
                                            D3DXIMAGE_INFO *info, PALETTEENTRY *pal,
                                            IDirect3DTexture8 **out);
HRESULT D3DXLoadSurfaceFromMemory(IDirect3DSurface8 *dst, const PALETTEENTRY *dstpal,
                                  const RECT *dstrect, LPCVOID src, D3DFORMAT srcfmt,
                                  UINT srcpitch, const PALETTEENTRY *srcpal,
                                  const RECT *srcrect, DWORD filter, D3DCOLOR colorkey);
HRESULT D3DXLoadSurfaceFromSurface(IDirect3DSurface8 *dst, const PALETTEENTRY *dstpal,
                                   const RECT *dstrect, IDirect3DSurface8 *src,
                                   const PALETTEENTRY *srcpal, const RECT *srcrect,
                                   DWORD filter, D3DCOLOR colorkey);
HRESULT D3DXFilterTexture(IDirect3DBaseTexture8 *tex, const PALETTEENTRY *pal, UINT srclevel,
                          DWORD filter);
#define D3DXCreateTextureFromFileEx D3DXCreateTextureFromFileExA

#ifdef __cplusplus
}
#endif

#endif /* DFSRC_D3DX8_H */

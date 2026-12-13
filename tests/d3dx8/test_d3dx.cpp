// tests/d3dx8/test_d3dx.cpp -- checks of the shader assembler and the
// textures of src/platform/d3dx8 (shader.cpp, texture.cpp).
//
// The shader tokens are checked against Direct3D 8's encoding (d3d8types.h:
// the version, opcode, register type and number, write mask, swizzle and
// modifier fields), on instructions written out by hand; then every
// instruction line of the game's own shaders (tests/d3dx8/game_shader_lines.txt,
// made from src/dfbhd by tests/d3dx8/run.sh) must assemble. The textures
// are checked on surfaces and textures in memory that stand in for a
// device's.
//
//   tests/d3dx8/run.sh
#include <windows.h>
#include "d3dx8.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

static int g_Fail, g_Count;
static void check(bool ok, const char *what, int line)
{
    g_Count++;
    if (!ok) {
        g_Fail++;
        printf("FAIL line %d: %s\n", line, what);
    }
}
#define CHECK(x) check((x), #x, __LINE__)

// --- the assembler ------------------------------------------------------

static std::vector<DWORD> assemble(const char *text, HRESULT *hr = nullptr, std::string *err = nullptr)
{
    LPD3DXBUFFER code = nullptr, errors = nullptr;
    HRESULT r = D3DXAssembleShader(text, (UINT)strlen(text), 0, nullptr, &code, &errors);
    if (hr)
        *hr = r;
    std::vector<DWORD> t;
    if (code) {
        DWORD *p = (DWORD *)code->GetBufferPointer();
        t.assign(p, p + code->GetBufferSize() / 4);
        code->Release();
    }
    if (errors) {
        if (err)
            *err = (const char *)errors->GetBufferPointer();
        errors->Release();
    }
    return t;
}

static bool is(const std::vector<DWORD> &t, std::initializer_list<DWORD> want)
{
    std::vector<DWORD> w(want);
    if (t != w) {
        printf("  got:");
        for (DWORD d : t)
            printf(" %08x", d);
        printf("\n  want:");
        for (DWORD d : w)
            printf(" %08x", d);
        printf("\n");
        return false;
    }
    return true;
}

static void test_assembler()
{
    // mov oPos, v0: the most quoted vertex shader
    CHECK(is(assemble("vs.1.1\nmov oPos, v0\n"), { 0xfffe0101, 0x00000001, 0xc00f0000, 0x90e40000, 0x0000ffff }));
    // the pixel shader of a texture times the diffuse colour
    CHECK(is(assemble("ps.1.1\r\ntex t0\r\nmul r0, t0, v0\r\n"),
             { 0xffff0101, 0x00000042, 0xb00f0000, 0x00000005, 0x800f0000, 0xb0e40000, 0x90e40000, 0x0000ffff }));
    // _sat, a .rgb mask, _bx2 and its negation
    CHECK(is(assemble("ps.1.1\ndp3_sat r0.rgb, t0_bx2, -v0_bx2"),
             { 0xffff0101, 0x00000008, 0x80170000, 0xb4e40000, 0x95e40000, 0x0000ffff }));
    // a co-issued alpha instruction; .a replicates w
    CHECK(is(assemble("ps.1.1\nmov r0.rgb, t0\n+mov r0.a, t1.a"),
             { 0xffff0101, 0x00000001, 0x80070000, 0xb0e40000,
               0x40000001, 0x80080000, 0xb0ff0001, 0x0000ffff }));
    // _x2 (the shift of the destination), 1-x, _bias
    CHECK(is(assemble("ps.1.1\nmul_x2 r0, 1-r0, t3_bias"),
             { 0xffff0101, 0x00000005, 0x810f0000, 0x86e40000, 0xb2e40003, 0x0000ffff }));
    // c[a0.x + n]: the relative address of vs.1.1
    CHECK(is(assemble("vs.1.1\nmov a0.x, r9.w\nm4x3 r0, v0, c[ a0.x + 32 ]"),
             { 0xfffe0101, 0x00000001, 0xb0010000, 0x80ff0009,
               0x00000015, 0x800f0000, 0x90e40000, 0xa0e42020, 0x0000ffff }));
    // masks and swizzles of vertex shaders, the output registers
    CHECK(is(assemble("vs.1.1\ndp3 oT1.xy, -v9.zyx, c[4]\nmov oD1, c10.x\nmad oFog.x, -r1.x, c[20].y, c[20].z"),
             { 0xfffe0101, 0x00000008, 0xe0030001, 0x91060009, 0xa0e40004,
               0x00000001, 0xd00f0001, 0xa000000a,
               0x00000004, 0xc0010001, 0x81000001, 0xa0550014, 0xa0aa0014, 0x0000ffff }));
    // def: the register and four floats
    {
        auto t = assemble("ps.1.1\ndef c0, 0.5f, 1.0, 0.0, 0.25");
        float f[4];
        CHECK(t.size() == 8 && t[1] == 0x51 && t[2] == 0xa00f0000);
        if (t.size() == 8) {
            memcpy(f, &t[3], 16);
            CHECK(f[0] == 0.5f && f[1] == 1.0f && f[2] == 0.0f && f[3] == 0.25f);
        }
    }
    // comments, and texm3x2pad's source modifier
    CHECK(is(assemble("ps.1.1 ; the version\n// a comment\ntexm3x2pad t1, t0_bx2 ; pad"),
             { 0xffff0101, 0x00000047, 0xb00f0001, 0xb4e40000, 0x0000ffff }));
    // errors: a buffer of text, D3DXERR_INVALIDDATA
    {
        HRESULT hr;
        std::string err;
        assemble("vs.1.1\nfoo r0, r1", &hr, &err);
        CHECK(hr == D3DXERR_INVALIDDATA && err.find("foo") != std::string::npos);
        assemble("mov r0, r1", &hr, &err);
        CHECK(hr == D3DXERR_INVALIDDATA);
        assemble("ps.1.1\nmul r0, t0", &hr, &err);
        CHECK(hr == D3DXERR_INVALIDDATA);
    }
}

// every instruction line of the game's shaders assembles, as a vertex or
// a pixel shader's
static void test_game_lines(const char *file)
{
    FILE *f = fopen(file, "rb");
    char line[512];
    int n = 0, bad = 0;
    if (!f) {
        printf("(no %s: the game's lines are not checked)\n", file);
        return;
    }
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0])
            continue;
        std::string vs = std::string("vs.1.1\n") + line, ps = std::string("ps.1.1\n") + line;
        HRESULT a, b;
        auto t1 = assemble(vs.c_str(), &a);
        auto t2 = assemble(ps.c_str(), &b);
        n++;
        if (FAILED(a) && FAILED(b)) {
            bad++;
            printf("  does not assemble: %s\n", line);
        }
    }
    fclose(f);
    printf("  %d lines of the game's shaders\n", n);
    CHECK(n > 100 && bad == 0);
}

// --- surfaces and textures in memory ------------------------------------

static void set_rect(RECT *r, int l, int t, int rr, int b)
{
    r->left = l;
    r->top = t;
    r->right = rr;
    r->bottom = b;
}

class Surface final : public IDirect3DSurface8 {
public:
    Surface(D3DFORMAT f, UINT w, UINT h) : fmt(f), w(w), h(h)
    {
        pitch = (f == D3DFMT_DXT1) ? (w + 3) / 4 * 8 : (f == D3DFMT_DXT3 || f == D3DFMT_DXT5) ? (w + 3) / 4 * 16
              : w * (f == D3DFMT_A8R8G8B8 || f == D3DFMT_X8R8G8B8 ? 4 : f == D3DFMT_L8 || f == D3DFMT_A8 ? 1 : 2);
        bits.assign((size_t)pitch * ((f == D3DFMT_DXT1 || f == D3DFMT_DXT3 || f == D3DFMT_DXT5) ? (h + 3) / 4 : h), 0);
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void **) override { return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, const void *, DWORD, DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, void *, DWORD *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetContainer(REFIID, void **) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetDesc(D3DSURFACE_DESC *d) override
    {
        memset(d, 0, sizeof(*d));
        d->Format = fmt;
        d->Type = D3DRTYPE_SURFACE;
        d->Width = w;
        d->Height = h;
        return D3D_OK;
    }
    HRESULT STDMETHODCALLTYPE LockRect(D3DLOCKED_RECT *lr, const RECT *r, DWORD) override
    {
        int bp = fmt == D3DFMT_A8R8G8B8 || fmt == D3DFMT_X8R8G8B8 ? 4 : 2;
        lr->Pitch = (INT)pitch;
        lr->pBits = bits.data() + (r ? r->top * pitch + r->left * bp : 0);
        locks++;
        return D3D_OK;
    }
    HRESULT STDMETHODCALLTYPE UnlockRect() override { locks--; return D3D_OK; }
    DWORD px32(int x, int y) { DWORD v; memcpy(&v, &bits[y * pitch + x * 4], 4); return v; }
    WORD px16(int x, int y) { return (WORD)(bits[y * pitch + x * 2] | (bits[y * pitch + x * 2 + 1] << 8)); }

    D3DFORMAT fmt;
    UINT w, h, pitch;
    int locks = 0;
    std::vector<BYTE> bits;
};

class Texture : public IDirect3DTexture8 {
public:
    Texture(D3DFORMAT f, UINT w, UINT h, UINT levels)
    {
        for (UINT i = 0; i < levels; i++)
            lv.push_back(new Surface(f, w >> i ? w >> i : 1, h >> i ? h >> i : 1));
    }
    ~Texture() { for (auto *s : lv) delete s; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void **) override { return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice8 **) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, const void *, DWORD, DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, void *, DWORD *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID) override { return E_NOTIMPL; }
    DWORD STDMETHODCALLTYPE SetPriority(DWORD) override { return 0; }
    DWORD STDMETHODCALLTYPE GetPriority() override { return 0; }
    void STDMETHODCALLTYPE PreLoad() override {}
    D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override { return D3DRTYPE_TEXTURE; }
    DWORD STDMETHODCALLTYPE SetLOD(DWORD) override { return 0; }
    DWORD STDMETHODCALLTYPE GetLOD() override { return 0; }
    DWORD STDMETHODCALLTYPE GetLevelCount() override { return (DWORD)lv.size(); }
    HRESULT STDMETHODCALLTYPE GetLevelDesc(UINT l, D3DSURFACE_DESC *d) override { return lv[l]->GetDesc(d); }
    HRESULT STDMETHODCALLTYPE GetSurfaceLevel(UINT l, IDirect3DSurface8 **s) override
    {
        if (l >= lv.size())
            return D3DERR_INVALIDCALL;
        *s = lv[l];
        return D3D_OK;
    }
    HRESULT STDMETHODCALLTYPE LockRect(UINT l, D3DLOCKED_RECT *lr, const RECT *r, DWORD f) override { return lv[l]->LockRect(lr, r, f); }
    HRESULT STDMETHODCALLTYPE UnlockRect(UINT l) override { return lv[l]->UnlockRect(); }
    HRESULT STDMETHODCALLTYPE AddDirtyRect(const RECT *) override { return D3D_OK; }
    std::vector<Surface *> lv;
};

static void test_surfaces()
{
    RECT r;
    // A8R8G8B8 to R5G6B5: white, pure red, a grey
    DWORD src[4] = { 0xffffffff, 0xffff0000, 0xff808080, 0x00000000 };
    Surface s565(D3DFMT_R5G6B5, 2, 2);
    set_rect(&r, 0, 0, 2, 2);
    CHECK(SUCCEEDED(D3DXLoadSurfaceFromMemory(&s565, NULL, NULL, src, D3DFMT_A8R8G8B8, 8, NULL, &r, D3DX_FILTER_NONE, 0)));
    CHECK(s565.px16(0, 0) == 0xffff && s565.px16(1, 0) == 0xf800 && s565.px16(0, 1) == 0x8410 && s565.px16(1, 1) == 0);
    CHECK(s565.locks == 0);
    // A4R4G4B4 and A1R5G5B5 keep alpha
    Surface s4444(D3DFMT_A4R4G4B4, 2, 2), s1555(D3DFMT_A1R5G5B5, 2, 2);
    D3DXLoadSurfaceFromMemory(&s4444, NULL, NULL, src, D3DFMT_A8R8G8B8, 8, NULL, &r, D3DX_FILTER_NONE, 0);
    D3DXLoadSurfaceFromMemory(&s1555, NULL, NULL, src, D3DFMT_A8R8G8B8, 8, NULL, &r, D3DX_FILTER_NONE, 0);
    CHECK(s4444.px16(1, 0) == 0xff00 && s4444.px16(1, 1) == 0x0000 && s1555.px16(1, 0) == 0xfc00 && s1555.px16(1, 1) == 0);
    // P8 with a palette (peFlags is the alpha, as D3DX)
    PALETTEENTRY pal[256];
    memset(pal, 0, sizeof(pal));
    pal[1] = { 0x10, 0x20, 0x30, 0xff };
    pal[2] = { 0xff, 0x00, 0x00, 0x80 };
    BYTE p8[4] = { 1, 2, 0, 1 };
    Surface s32(D3DFMT_A8R8G8B8, 2, 2);
    D3DXLoadSurfaceFromMemory(&s32, NULL, NULL, p8, D3DFMT_P8, 2, pal, &r, D3DX_FILTER_NONE, 0);
    CHECK(s32.px32(0, 0) == 0xff102030 && s32.px32(1, 0) == 0x80ff0000 && s32.px32(0, 1) == 0);
    // the colour key: transparent black
    D3DXLoadSurfaceFromMemory(&s32, NULL, NULL, src, D3DFMT_A8R8G8B8, 8, NULL, &r, D3DX_FILTER_NONE, 0xffff0000);
    CHECK(s32.px32(1, 0) == 0 && s32.px32(0, 0) == 0xffffffff);
    // a smaller destination: the mean of 2x2 (BOX)
    Surface s1(D3DFMT_A8R8G8B8, 1, 1);
    DWORD quad[4] = { 0xff000000, 0xff0000fc, 0xff00fc00, 0xfffc0000 };
    D3DXLoadSurfaceFromMemory(&s1, NULL, NULL, quad, D3DFMT_A8R8G8B8, 8, NULL, &r, D3DX_FILTER_BOX, 0);
    CHECK(s1.px32(0, 0) == 0xff3f3f3f);
    // DXT1: a block of two colours, decoded; and copied as it is to DXT1
    BYTE dxt[8] = { 0x00, 0xf8, 0x1f, 0x00, 0x00, 0x55, 0xaa, 0xff };    // red, blue; rows 0 0 0 0 / 1 1 1 1 / 2 2 2 2 / 3 3 3 3
    Surface d4(D3DFMT_A8R8G8B8, 4, 4);
    set_rect(&r, 0, 0, 4, 4);
    CHECK(SUCCEEDED(D3DXLoadSurfaceFromMemory(&d4, NULL, NULL, dxt, D3DFMT_DXT1, 8, NULL, &r, D3DX_FILTER_NONE, 0)));
    CHECK(d4.px32(0, 0) == 0xffff0000 && d4.px32(3, 1) == 0xff0000ff);
    CHECK(d4.px32(0, 2) == 0xffaa0055 && d4.px32(0, 3) == 0xff5500aa);
    Surface dx(D3DFMT_DXT1, 4, 4);
    CHECK(SUCCEEDED(D3DXLoadSurfaceFromMemory(&dx, NULL, NULL, dxt, D3DFMT_DXT1, 8, NULL, &r, D3DX_FILTER_NONE, 0)));
    CHECK(!memcmp(dx.bits.data(), dxt, 8));
    // from a surface
    Surface back(D3DFMT_R5G6B5, 4, 4);
    CHECK(SUCCEEDED(D3DXLoadSurfaceFromSurface(&back, NULL, NULL, &d4, NULL, NULL, D3DX_FILTER_NONE, 0)));
    CHECK(back.px16(0, 0) == 0xf800 && back.px16(3, 1) == 0x001f);
}

static void test_textures()
{
    // mipmaps: each level the mean of the one before
    Texture t(D3DFMT_A8R8G8B8, 4, 4, 3);
    D3DLOCKED_RECT lr;
    t.LockRect(0, &lr, NULL, 0);
    for (int y = 0; y < 4; y++)
        for (int x = 0; x < 4; x++)
            ((DWORD *)((BYTE *)lr.pBits + y * lr.Pitch))[x] = (x + y) % 2 ? 0xffffffff : 0xff000000;
    t.UnlockRect(0);
    CHECK(SUCCEEDED(D3DXFilterTexture(&t, NULL, 0, D3DX_FILTER_BOX)));
    CHECK(t.lv[1]->px32(0, 0) == 0xff808080 && t.lv[2]->px32(0, 0) == 0xff808080);
}

int main(int argc, char **argv)
{
    test_assembler();
    test_game_lines(argc > 1 ? argv[1] : "out/tests/d3dx8/game_shader_lines.txt");
    test_surfaces();
    test_textures();
    printf("%d checks, %d failed\n", g_Count, g_Fail);
    return g_Fail != 0;
}

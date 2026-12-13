// tests/d3d8/test_d3d8.cpp -- the game's road to the screen, end to end:
// a window of our user32 (an SDL window), Direct3DCreate8 of dlls.c (DXVK
// Native, loaded beside the binary), a device on it, and drawing with what
// our D3DX makes: a vs.1.1 shader from D3DXAssembleShader, a texture from
// D3DXCreateTextureFromFileInMemoryEx (a DDS), D3DX's matrices. The frame
// is read back and its pixels checked.
//
// Needs a Vulkan driver: tests/d3d8/run.sh runs it on Mesa's lavapipe (the
// CPU's Vulkan) under Xvfb, so it needs no GPU.
#include <windows.h>
#include <d3d8.h>
#include <d3dx8.h>

#include <stdio.h>
#include <string.h>

static int g_Fail, g_Count;
#define CHECK(x) do { g_Count++; if (!(x)) { g_Fail++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

static LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    return DefWindowProcA(h, m, w, l);
}

enum { W = 64, H = 64 };

// the pixel at (x, y) of the back buffer, as 0xRRGGBB
static DWORD pixel(IDirect3DDevice8 *dev, int x, int y)
{
    IDirect3DSurface8 *bb = NULL;
    D3DLOCKED_RECT lr;
    DWORD c = 0xdeadbeef;
    if (FAILED(dev->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &bb)))
        return c;
    if (SUCCEEDED(bb->LockRect(&lr, NULL, D3DLOCK_READONLY))) {
        c = ((DWORD *)((BYTE *)lr.pBits + y * lr.Pitch))[x] & 0xffffff;
        bb->UnlockRect();
    }
    bb->Release();
    return c;
}

static bool near(DWORD a, DWORD b)
{
    for (int s = 0; s < 24; s += 8) {
        int d = (int)((a >> s) & 255) - (int)((b >> s) & 255);
        if (d < -3 || d > 3)
            return false;
    }
    return true;
}

// a 2x2 DDS, A8R8G8B8: red, green / blue, white
static void make_dds(BYTE *p, DWORD *size)
{
    DWORD hdr[32] = { 0 };
    static const DWORD texels[4] = { 0xffff0000, 0xff00ff00, 0xff0000ff, 0xffffffff };
    hdr[0] = 124;                    // dwSize
    hdr[1] = 0x1 | 0x2 | 0x4 | 0x1000; // CAPS HEIGHT WIDTH PIXELFORMAT
    hdr[2] = 2; hdr[3] = 2;          // height, width
    hdr[18] = 32;                    // ddpf.dwSize
    hdr[19] = 0x41;                  // DDPF_RGB | DDPF_ALPHAPIXELS
    hdr[21] = 32;                    // bits
    hdr[22] = 0xff0000; hdr[23] = 0xff00; hdr[24] = 0xff; hdr[25] = 0xff000000;
    hdr[26] = 0x1000;                // DDSCAPS_TEXTURE
    memcpy(p, "DDS ", 4);
    memcpy(p + 4, hdr, 124);
    memcpy(p + 128, texels, 16);
    *size = 128 + 16;
}

int main(void)
{
    HINSTANCE hi = GetModuleHandleA(NULL);
    WNDCLASSA wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = wndproc;
    wc.hInstance = hi;
    wc.lpszClassName = "d3d8test";
    CHECK(RegisterClassA(&wc) != 0);
    HWND hwnd = CreateWindowExA(0, "d3d8test", "d3d8 test", WS_OVERLAPPEDWINDOW, 0, 0, W, H, NULL, NULL, hi, NULL);
    CHECK(hwnd != NULL);
    RECT rc;
    GetClientRect(hwnd, &rc);

    // the game's way: Direct3DCreate8 through GetProcAddress is the same
    // function; dlls.c loads ./libdxvk_d3d8.so
    IDirect3D8 *d3d = Direct3DCreate8(D3D_SDK_VERSION);
    CHECK(d3d != NULL);
    if (!d3d) {
        printf("%d checks, %d failed\n", g_Count, g_Fail);
        return 1;
    }
    CHECK(d3d->GetAdapterCount() >= 1);
    D3DADAPTER_IDENTIFIER8 id;
    CHECK(SUCCEEDED(d3d->GetAdapterIdentifier(0, 0, &id)));
    D3DCAPS8 caps;
    CHECK(SUCCEEDED(d3d->GetDeviceCaps(0, D3DDEVTYPE_HAL, &caps)));
    CHECK(caps.VertexShaderVersion >= D3DVS_VERSION(1, 1));
    CHECK(caps.PixelShaderVersion >= D3DPS_VERSION(1, 1));
    D3DDISPLAYMODE dm;
    CHECK(SUCCEEDED(d3d->GetAdapterDisplayMode(0, &dm)));
    UINT nmodes = d3d->GetAdapterModeCount(0);
    CHECK(nmodes >= 1);

    D3DPRESENT_PARAMETERS pp;
    memset(&pp, 0, sizeof(pp));
    pp.Windowed = TRUE;
    pp.SwapEffect = D3DSWAPEFFECT_COPY;
    pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    pp.BackBufferWidth = W;
    pp.BackBufferHeight = H;
    pp.BackBufferCount = 1;
    pp.hDeviceWindow = hwnd;
    pp.EnableAutoDepthStencil = TRUE;
    pp.AutoDepthStencilFormat = D3DFMT_D24S8;
    pp.Flags = D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
    IDirect3DDevice8 *dev = NULL;
    HRESULT hr = d3d->CreateDevice(0, D3DDEVTYPE_HAL, hwnd, D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, &dev);
    CHECK(SUCCEEDED(hr) && dev);
    if (!dev) {
        printf("CreateDevice: 0x%08x\n%d checks, %d failed\n", (unsigned)hr, g_Count, g_Fail);
        return 1;
    }

    // 1. a clear
    CHECK(SUCCEEDED(dev->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xff204080, 1.0f, 0)));
    CHECK(near(pixel(dev, 5, 5), 0x204080));

    // 2. a triangle of pretransformed vertices (the HUD's way), in yellow,
    //    over the top-left half
    struct TLV { float x, y, z, rhw; DWORD c; };
    TLV tri[3] = { { 0, 0, 0.5f, 1, 0xffffff00 }, { W, 0, 0.5f, 1, 0xffffff00 }, { 0, H, 0.5f, 1, 0xffffff00 } };
    dev->SetRenderState(D3DRS_LIGHTING, FALSE);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetRenderState(D3DRS_ZENABLE, FALSE);
    dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    CHECK(SUCCEEDED(dev->BeginScene()));
    CHECK(SUCCEEDED(dev->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_DIFFUSE)));
    CHECK(SUCCEEDED(dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, tri, sizeof(TLV))));
    CHECK(SUCCEEDED(dev->EndScene()));
    CHECK(near(pixel(dev, 5, 5), 0xffff00));
    CHECK(near(pixel(dev, W - 5, H - 5), 0x204080));

    // 3. a vertex shader of our assembler, as the game's shaders.cpp makes
    //    them: c0-c3 the matrix (transposed), c4 a colour
    LPD3DXBUFFER code = NULL, errs = NULL;
    static const char vs[] =
        "vs.1.1\n"
        "dp4 oPos.x, v0, c0\n"
        "dp4 oPos.y, v0, c1\n"
        "dp4 oPos.z, v0, c2\n"
        "dp4 oPos.w, v0, c3\n"
        "mov oD0, c4\n";
    CHECK(SUCCEEDED(D3DXAssembleShader(vs, sizeof(vs) - 1, 0, NULL, &code, &errs)));
    DWORD decl[] = { D3DVSD_STREAM(0), D3DVSD_REG(0, D3DVSDT_FLOAT3), D3DVSD_END() };
    DWORD hvs = 0;
    if (code) {
        CHECK(SUCCEEDED(dev->CreateVertexShader(decl, (const DWORD *)code->GetBufferPointer(), &hvs, 0)));
        code->Release();
    }
    D3DXMATRIX m, mt;
    D3DXMatrixScaling(&m, 0.5f, 0.5f, 1.0f); // a quad of half the screen, centred
    D3DXMatrixTranspose(&mt, &m);
    float col[4] = { 1.0f, 0.0f, 1.0f, 1.0f }; // magenta
    struct V3 { float x, y, z; };
    V3 quad[4] = { { -1, -1, 0.5f }, { -1, 1, 0.5f }, { 1, -1, 0.5f }, { 1, 1, 0.5f } };
    dev->Clear(0, NULL, D3DCLEAR_TARGET, 0xff000000, 1.0f, 0);
    dev->BeginScene();
    CHECK(SUCCEEDED(dev->SetVertexShader(hvs)));
    dev->SetVertexShaderConstant(0, &mt, 4);
    dev->SetVertexShaderConstant(4, col, 1);
    CHECK(SUCCEEDED(dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(V3))));
    dev->EndScene();
    CHECK(near(pixel(dev, W / 2, H / 2), 0xff00ff));
    CHECK(near(pixel(dev, 3, 3), 0x000000));

    // 4. a texture from a DDS by our D3DX, point-sampled over the screen
    BYTE dds[256];
    DWORD ddssize;
    make_dds(dds, &ddssize);
    IDirect3DTexture8 *tex = NULL;
    CHECK(SUCCEEDED(D3DXCreateTextureFromFileInMemoryEx(dev, dds, ddssize, D3DX_DEFAULT, D3DX_DEFAULT, 1, 0,
        D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, D3DX_FILTER_NONE, D3DX_FILTER_NONE, 0, NULL, NULL, &tex)));
    if (tex) {
        D3DSURFACE_DESC sd;
        tex->GetLevelDesc(0, &sd);
        CHECK(sd.Width == 2 && sd.Height == 2);
        struct TLVT { float x, y, z, rhw, u, v; };
        TLVT q[4] = { { 0, 0, 0.5f, 1, 0, 0 }, { W, 0, 0.5f, 1, 1, 0 }, { 0, H, 0.5f, 1, 0, 1 }, { W, H, 0.5f, 1, 1, 1 } };
        dev->SetTexture(0, tex);
        dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_POINT);
        dev->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_POINT);
        dev->BeginScene();
        dev->SetVertexShader(D3DFVF_XYZRHW | D3DFVF_TEX1);
        CHECK(SUCCEEDED(dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(TLVT))));
        dev->EndScene();
        CHECK(near(pixel(dev, 8, 8), 0xff0000));
        CHECK(near(pixel(dev, W - 8, 8), 0x00ff00));
        CHECK(near(pixel(dev, 8, H - 8), 0x0000ff));
        CHECK(near(pixel(dev, W - 8, H - 8), 0xffffff));
        dev->SetTexture(0, NULL);
        tex->Release();
    }
    CHECK(SUCCEEDED(dev->Present(NULL, NULL, NULL, NULL)));

    // 5. a reset, as the game does on a change of resolution
    pp.BackBufferWidth = W * 2;
    pp.BackBufferHeight = H * 2;
    if (hvs)
        dev->DeleteVertexShader(hvs);
    CHECK(SUCCEEDED(dev->Reset(&pp)));
    dev->Clear(0, NULL, D3DCLEAR_TARGET, 0xff00ff00, 1.0f, 0);
    CHECK(near(pixel(dev, W * 2 - 2, H * 2 - 2), 0x00ff00));

    dev->Release();
    d3d->Release();
    DestroyWindow(hwnd);
    printf("%d checks, %d failed (%s)\n", g_Count, g_Fail, id.Description);
    return g_Fail != 0;
}

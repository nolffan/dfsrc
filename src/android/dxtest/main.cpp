/*
 * dxtest: proves the Quest chain before the game goes in. Direct3D 8 (DXVK,
 * on SDL2's window) draws a test scene each frame: a clear colour that
 * cycles, and a spinning triangle (red, green, blue corners). dfxr shows the
 * back buffer on a floating screen 2 m ahead. Logs: logcat tags "dfxr" and
 * "DXVK", and dfxr.log and DXVK's logs in the app's files folder.
 */
#include <SDL.h>
#include <jni.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <d3d8.h>

#include "dfxr.h"

enum { W = 1024, H = 768 };

/* This process's logcat (the Adreno driver logs from inside it, with the
   reason a pipeline fails) to <files>/logcat.txt: an app may read its own
   lines without any permission. */
static void save_logcat(const char *files, const char *name)
{
    if (!files) return;
    char cmd[640];
    snprintf(cmd, sizeof cmd, "logcat -d -b main,system,crash --pid=%d > '%s/%s' 2>&1",
             (int)getpid(), files, name);
    int rc = system(cmd);
    dfxr_log("logcat saved to %s/%s (%d)", files, name, rc);
}

/* The shader triangle's vertex and pixel shaders, vs.1.1 and ps.1.1 tokens
   (d3d8's bytecode, written out by hand):
     vs.1.1: mov oPos, v0 / mov oD0, v1      ps.1.1: mov r0, v0 */
static const DWORD s_VsDecl[] = {
    D3DVSD_STREAM(0),
    D3DVSD_REG(0, D3DVSDT_FLOAT4),          /* v0: clip-space position */
    D3DVSD_REG(1, D3DVSDT_D3DCOLOR),        /* v1: colour */
    D3DVSD_END()
};
static const DWORD s_VsCode[] = {
    D3DVS_VERSION(1, 1),
    0x00000001, 0xC00F0000, 0x90E40000,     /* mov oPos, v0 */
    0x00000001, 0xD00F0000, 0x90E40001,     /* mov oD0, v1 */
    0x0000FFFF
};
static const DWORD s_PsCode[] = {
    D3DPS_VERSION(1, 1),
    0x00000001, 0x800F0000, 0x90E40000,     /* mov r0, v0 */
    0x0000FFFF
};
struct ShaderVertex { float x, y, z, w; DWORD color; };

/* the pixel at (x, y) of a locked X8R8G8B8 surface */
static DWORD pixel_at(const D3DLOCKED_RECT &lr, int x, int y)
{
    return ((const DWORD *)((const char *)lr.pBits + y * lr.Pitch))[x] & 0xffffff;
}

struct Vertex { float x, y, z, rhw; DWORD color; };
#define FVF (D3DFVF_XYZRHW | D3DFVF_DIFFUSE)

extern "C" int SDL_main(int argc, char **argv)
{
    (void)argc; (void)argv;
    const char *files = SDL_AndroidGetExternalStoragePath();
    if (files) {
        setenv("DXVK_LOG_PATH", files, 1);
        setenv("DXVK_LOG_LEVEL", "info", 1);
        /* every shader DXVK makes, to check here what the driver refuses */
        static char dump[512];
        snprintf(dump, sizeof dump, "%s/shaders", files);
        mkdir(dump, 0755);
        setenv("DXVK_SHADER_DUMP_PATH", dump, 1);
    }
    setenv("DXVK_WSI_DRIVER", "SDL2", 1);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        dfxr_log("SDL_Init: %s", SDL_GetError());
        return 1;
    }
    SDL_Window *win = SDL_CreateWindow("dxtest", 0, 0, W, H,
                                       SDL_WINDOW_VULKAN | SDL_WINDOW_FULLSCREEN);
    if (!win) { dfxr_log("SDL_CreateWindow: %s", SDL_GetError()); return 1; }

    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    JavaVM *vm = NULL;
    env->GetJavaVM(&vm);
    jobject act = env->NewGlobalRef((jobject)SDL_AndroidGetActivity());
    if (dfxr_init(vm, act, "libmain.so", files) != 0) return 1;

    IDirect3D8 *d3d = Direct3DCreate8(D3D_SDK_VERSION);
    if (!d3d) { dfxr_log("Direct3DCreate8 failed"); return 1; }
    D3DADAPTER_IDENTIFIER8 id;
    if (SUCCEEDED(d3d->GetAdapterIdentifier(0, 0, &id)))
        dfxr_log("adapter: %s", id.Description);

    D3DPRESENT_PARAMETERS pp = {};
    pp.BackBufferWidth = W;
    pp.BackBufferHeight = H;
    pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    pp.BackBufferCount = 1;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.hDeviceWindow = (HWND)win;
    pp.Windowed = TRUE;
    pp.EnableAutoDepthStencil = TRUE;
    pp.AutoDepthStencilFormat = D3DFMT_D16;
    IDirect3DDevice8 *dev = NULL;
    HRESULT hr = d3d->CreateDevice(0, D3DDEVTYPE_HAL, (HWND)win,
                                   D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, &dev);
    if (FAILED(hr)) { dfxr_log("CreateDevice: 0x%08x", (unsigned)hr); return 1; }
    dfxr_log("d3d8 device made");
    if (dfxr_attach(dev, W, H) != 0) return 1;

    dev->SetVertexShader(FVF);
    dev->SetRenderState(D3DRS_LIGHTING, FALSE);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    /* the vertex colour alone: no texture is bound, and what an empty
       stage samples differs between drivers */
    dev->SetTexture(0, NULL);
    dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    dev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

    /* a lockable copy of the back buffer, to read pixels back */
    IDirect3DSurface8 *probe = NULL;
    hr = dev->CreateImageSurface(W, H, D3DFMT_X8R8G8B8, &probe);
    dfxr_log("CreateImageSurface: 0x%08x", (unsigned)hr);
    unsigned frame = 0;

    DWORD vs = 0, ps = 0;
    hr = dev->CreateVertexShader(s_VsDecl, s_VsCode, &vs, 0);
    dfxr_log("CreateVertexShader: 0x%08x (handle 0x%x)", (unsigned)hr, (unsigned)vs);
    hr = dev->CreatePixelShader(s_PsCode, &ps);
    dfxr_log("CreatePixelShader: 0x%08x (handle 0x%x)", (unsigned)hr, (unsigned)ps);

    bool quit = false;
    Uint32 t0 = SDL_GetTicks();
    while (!quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_QUIT) quit = true;

        float t = (SDL_GetTicks() - t0) / 1000.0f;
        D3DCOLOR clear = D3DCOLOR_XRGB((int)(60 + 50 * sinf(t)), (int)(60 + 50 * sinf(t + 2.1f)),
                                       (int)(60 + 50 * sinf(t + 4.2f)));
        dev->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, clear, 1.0f, 0);
        dev->BeginScene();
        static const DWORD colors[3] = { 0xffff0000, 0xff00ff00, 0xff0000ff };

        /* left: through vs.1.1 / ps.1.1 (DXVK translates these on the
           device); clip space, centred at x = -0.5 */
        HRESULT sr = E_FAIL;
        if (vs && ps) {
            ShaderVertex sv[3];
            for (int i = 0; i < 3; i++) {
                float a = t + i * 2.0944f;
                sv[i].x = -0.5f + 0.4f * cosf(a) * H / W;
                sv[i].y = 0.4f * sinf(a);
                sv[i].z = 0.5f;
                sv[i].w = 1.0f;
                sv[i].color = colors[i];
            }
            dev->SetVertexShader(vs);
            dev->SetPixelShader(ps);
            sr = dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, sv, sizeof(ShaderVertex));
            dev->SetPixelShader(0);
            dev->SetVertexShader(FVF);
        }

        /* right: fixed function, pre-transformed, centred at 3/4 width */
        Vertex v[3];
        for (int i = 0; i < 3; i++) {
            float a = t + i * 2.0944f;
            v[i].x = 3 * W / 4 + 150 * cosf(a);
            v[i].y = H / 2 + 150 * sinf(a);
            v[i].z = 0.5f;
            v[i].rhw = 1.0f;
            v[i].color = colors[i];
        }
        HRESULT dr = dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, v, sizeof(Vertex));
        dev->EndScene();

        IDirect3DSurface8 *bb = NULL;
        if (SUCCEEDED(dev->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &bb))) {
            /* every 120 frames: the pixel at the triangle's centre (the
               screen's centre) against a corner, which only the clear
               touches; equal means the triangle was not drawn */
            if (probe && frame % 120 == 0) {
                HRESULT cr = dev->CopyRects(bb, NULL, 0, probe, NULL);
                D3DLOCKED_RECT lr;
                if (SUCCEEDED(cr) && SUCCEEDED(probe->LockRect(&lr, NULL, D3DLOCK_READONLY))) {
                    DWORD left = pixel_at(lr, W / 4, H / 2);
                    DWORD right = pixel_at(lr, 3 * W / 4, H / 2);
                    DWORD corner = pixel_at(lr, 0, 0);
                    probe->UnlockRect();
                    dfxr_log("frame %u: corner %06x | shader triangle: draw 0x%08x, centre %06x %s"
                             " | fixed-function triangle: draw 0x%08x, centre %06x %s", frame,
                             (unsigned)corner, (unsigned)sr, (unsigned)left,
                             left != corner ? "(drawn)" : "(NOT drawn)",
                             (unsigned)dr, (unsigned)right,
                             right != corner ? "(drawn)" : "(NOT drawn)");
                } else {
                    dfxr_log("frame %u: CopyRects 0x%08x", frame, (unsigned)cr);
                }
            }
            if (dfxr_frame(bb)) quit = true;
            bb->Release();
        }
        /* after the first draws have failed or worked, and again later */
        if (frame == 5) save_logcat(files, "logcat-start.txt");
        if (frame == 1200) save_logcat(files, "logcat.txt");
        frame++;
    }

    dfxr_shutdown();
    if (probe) probe->Release();
    if (vs) dev->DeleteVertexShader(vs);
    if (ps) dev->DeletePixelShader(ps);
    dev->Release();
    d3d->Release();
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

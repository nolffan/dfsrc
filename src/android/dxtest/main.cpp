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
static void save_logcat(const char *files)
{
    if (!files) return;
    char cmd[640];
    snprintf(cmd, sizeof cmd, "logcat -d --pid=%d > '%s/logcat.txt' 2>&1", (int)getpid(), files);
    int rc = system(cmd);
    dfxr_log("logcat saved to %s/logcat.txt (%d)", files, rc);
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
        Vertex v[3];
        static const DWORD colors[3] = { 0xffff0000, 0xff00ff00, 0xff0000ff };
        for (int i = 0; i < 3; i++) {
            float a = t + i * 2.0944f;
            v[i].x = W / 2 + 300 * cosf(a);
            v[i].y = H / 2 + 300 * sinf(a);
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
                    const DWORD *row = (const DWORD *)((const char *)lr.pBits + (H / 2) * lr.Pitch);
                    DWORD centre = row[W / 2];
                    DWORD corner = ((const DWORD *)lr.pBits)[0];
                    probe->UnlockRect();
                    dfxr_log("frame %u: draw 0x%08x, centre %06x, corner %06x, clear %06x%s", frame,
                             (unsigned)dr, (unsigned)(centre & 0xffffff), (unsigned)(corner & 0xffffff),
                             (unsigned)(clear & 0xffffff),
                             (centre & 0xffffff) != (corner & 0xffffff) ? " (triangle drawn)" : " (NO triangle)");
                } else {
                    dfxr_log("frame %u: draw 0x%08x, CopyRects 0x%08x", frame, (unsigned)dr, (unsigned)cr);
                }
            }
            if (dfxr_frame(bb)) quit = true;
            bb->Release();
        }
        /* after the first draws have failed or worked, and again later */
        if (frame == 120 || frame == 1200) save_logcat(files);
        frame++;
    }

    dfxr_shutdown();
    if (probe) probe->Release();
    dev->Release();
    d3d->Release();
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

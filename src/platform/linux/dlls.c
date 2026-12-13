/* dlls.c -- Linux: the game's other DLLs.
 *
 *  - d3d8.dll: Direct3DCreate8 from DXVK Native's libdxvk_d3d8.so, loaded
 *    at run time (or another Direct3D 8 named by $DFSRC_D3D8), with SDL2 as
 *    its window system (the HWND is the SDL_Window: user32.c).
 *  - binkw32.dll: the Bink player of the modern build (src/modern/binkw32)
 *    built for Linux as libbinkw32.so, loaded at run time. Without it
 *    BinkOpen fails and the game plays no movie (credits.cpp goes on).
 *  - IBrowse.dll, the in-game web browser (its source is src/IBrowse):
 *    none yet. It shows nothing and opens nothing.
 *  - APIClient.dll, the Zboard keyboard's: none. The game does not register
 *    with it (main.cpp: InitDll fails).
 *  - CMPRSSH1.DLL, the compression of the network messages: its source
 *    (src/CMPRSSH1) is in this program, and LoadLibrary of its name gives
 *    this program (kernel32_sys.c), so socket.cpp finds its functions.
 */
#include "win32_internal.h"

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- Direct3D 8 -------------------------------------------------------- */

typedef void *(*create8_fn)(UINT);

void *Direct3DCreate8(UINT version)
{
    static create8_fn create;
    static int tried;
    if (!tried) {
        const char *names[] = { getenv("DFSRC_D3D8"), "./libdxvk_d3d8.so", "libdxvk_d3d8.so.0",
                                "libdxvk_d3d8.so", NULL };
        int i;
        tried = 1;
        /* DXVK Native draws into SDL2's windows (DXVK 2.4 and later read this) */
        setenv("DXVK_WSI_DRIVER", "SDL2", 0);
        for (i = 0; i < 4 && !create; i++) {
            void *h;
            if (!names[i] || !*names[i])
                continue;
            h = dlopen(names[i], RTLD_NOW);
            if (h)
                create = (create8_fn)dlsym(h, "Direct3DCreate8");
        }
        if (!create)
            fprintf(stderr, "dfbhd: no Direct3D 8: libdxvk_d3d8.so (DXVK Native) is not found "
                            "(docs/PORTING.md)\n");
    }
    return create ? create(version) : NULL;
}

/* --- Bink -------------------------------------------------------------- */

static void *s_Bink;
static int s_BinkTried;

static void *bink(const char *name)
{
    if (!s_BinkTried) {
        s_BinkTried = 1;
        /* (beside the program, by its RPATH of $ORIGIN; or in the game's
         * directory) */
        s_Bink = dlopen("libbinkw32.so", RTLD_NOW);
        if (!s_Bink)
            s_Bink = dlopen("./libbinkw32.so", RTLD_NOW);
        if (!s_Bink)
            fprintf(stderr, "dfbhd: no movies: %s\n", dlerror());
    }
    return s_Bink ? dlsym(s_Bink, name) : NULL;
}

#define BINKFN(ret, name, params, args, fail)                       \
    ret name params                                                  \
    {                                                                \
        typedef ret (*fn_t) params;                                  \
        static fn_t fn;                                              \
        if (!fn)                                                     \
            fn = (fn_t)bink(#name);                                  \
        return fn ? fn args : fail;                                  \
    }

BINKFN(void *, BinkOpenDirectSound, (unsigned int p), (p), NULL)
BINKFN(int, BinkSetSoundSystem, (void *open, unsigned int p), (open, p), 0)

/* The player is FFmpeg's, which opens the file itself: it gets the Linux
 * path of the game's. */
void *BinkOpen(const char *name, unsigned int flags)
{
    typedef void *(*fn_t)(const char *, unsigned int);
    static fn_t fn;
    char path[4096];
    if (!fn)
        fn = (fn_t)bink("BinkOpen");
    if (!fn || !name)
        return NULL;
    return fn(w32_path(name, path, sizeof(path)) ? path : name, flags);
}
BINKFN(int, BinkWait, (void *b), (b), 1)
BINKFN(int, BinkDoFrame, (void *b), (b), 0)
BINKFN(int, BinkCopyToBufferRect, (void *b, void *dest, int pitch, unsigned int h, unsigned int dx,
                                    unsigned int dy, unsigned int sx, unsigned int sy, unsigned int sw,
                                    unsigned int sh, unsigned int flags),
       (b, dest, pitch, h, dx, dy, sx, sy, sw, sh, flags), 0)

void BinkNextFrame(void *b)
{
    typedef void (*fn_t)(void *);
    static fn_t fn;
    if (!fn)
        fn = (fn_t)bink("BinkNextFrame");
    if (fn)
        fn(b);
}

void BinkClose(void *b)
{
    typedef void (*fn_t)(void *);
    static fn_t fn;
    if (!fn)
        fn = (fn_t)bink("BinkClose");
    if (fn)
        fn(b);
}

/* --- IBrowse: no browser ----------------------------------------------- */

int ibrowse_InitEx2(int width, int height, int bytes) { (void)width; (void)height; (void)bytes; return 0; }
int ibrowse_EnableRender(int on) { (void)on; return 0; }
int ibrowse_SetCallback(int which, void (*fn)(void)) { (void)which; (void)fn; return 0; }
int ibrowse_Sleep(void) { return 0; }
int ibrowse_Wake(void) { return 0; }
void ibrowse_OpenURL(const char *url) { (void)url; }
void ibrowse_Render(void *pixels) { (void)pixels; }
int ibrowse_OnMouse(int x, int y, int type) { (void)x; (void)y; (void)type; return 0; }
int ibrowse_OnKeyDown(int key) { (void)key; return 0; }
int ibrowse_OnKeyUp(int key) { (void)key; return 0; }
int ibrowse_OnChar(int c) { (void)c; return 0; }

void ibrowse_GetTitle(char *buf)
{
    if (buf)
        buf[0] = 0;
}

void ibrowse_GetMetaValue(char *name, char *buf, int size)
{
    (void)name;
    if (buf && size > 0)
        buf[0] = 0;
}

void ibrowse_GetCookieValue(char *name, char *buf, int size)
{
    (void)name;
    if (buf && size > 0)
        buf[0] = 0;
}

int ibrowse_GetCookieBufferData(char *name, char *buf, int size)
{
    (void)name;
    if (buf && size > 0)
        buf[0] = 0;
    return 0;
}

/* --- APIClient (Zboard): none ------------------------------------------ */

char InitDll(char (*a)(void), int (*b)(char, char, char), char (*c)(void))
{
    (void)a; (void)b; (void)c;
    return 0;
}

char GetActiveCover(void) { return 0; }
char RegisterClient(char on) { (void)on; return 0; }

/* --- CMPRSSH1.DLL: built in -------------------------------------------- */

void init_compression(void);
int compress_buffer(unsigned char *src, int length, unsigned char *dst);
int expand_buffer(unsigned char *src, unsigned char *dst);

FARPROC w32_dll_proc(const char *name)
{
    if (!strcmp(name, "init_compression"))
        return (FARPROC)init_compression;
    if (!strcmp(name, "compress_buffer"))
        return (FARPROC)compress_buffer;
    if (!strcmp(name, "expand_buffer"))
        return (FARPROC)expand_buffer;
    return NULL;
}

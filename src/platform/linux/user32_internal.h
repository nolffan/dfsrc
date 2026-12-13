/* user32_internal.h -- what user32.c, keymap.c and gdi32.c share. */
#ifndef DFSRC_USER32_INTERNAL_H
#define DFSRC_USER32_INTERNAL_H

#include "win32_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* SDL's scan code to Windows' virtual key and set-1 scan code */
int w32_key(int sdl_scancode, BYTE *vk, WORD *scan);

/* the window of the desktop: GetDesktopWindow's (not an SDL window) */
#define W32_DESKTOP ((HWND)(uintptr_t)0x10010)

#ifdef __cplusplus
}
#endif

#endif

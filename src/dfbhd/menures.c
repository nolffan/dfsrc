/* menures.c -- the menu resource files: the init and the end of all the
 * primitives of the menus, the parse of a file (the token parser gives
 * each block to mnu_ParseBlock, which gives it to the parse of its
 * primitive), the update and the draw of each frame, and the sounds of the
 * menus ([SOUND]: a sound bank and the sounds of the buttons and of the
 * screens).
 * Reconstructed for dfsrc from dfbhd.exe (0x56f560..0x56fe00); a C object
 * of NovaLogic's C library.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nlib.h"
#include "display.h"

GHWAPI g_MnuGhw;
int g_MnuWidth;
int g_MnuHeight;
float g_MnuScaleX;
float g_MnuScaleY;
float g_MouseScaleX;
float g_MouseScaleY;
int g_MnuFrames;
int g_MnuDraws;
int g_ScreenChanged;
/* the GHWCAPS of the device (0x84 bytes, glib.h), which g_MnuGhw.fn[4]
 * copies in mnu_Init: 0x21 ints. With 0x20, the last one was written on
 * the next common (g_MnuScaleY in our link), and the menus drew nothing. */
int g_MnuGhwState[0x21];
char g_SndFile[32];
char g_SndStart[32];
char g_SndDown[32];
char g_SndHoverIn[32];
char g_SndHoverOut[32];
char g_SndNewScreen[24];
char g_SndBank[0xd0];
int g_SndLoaded;
MNUPLAYFUNC g_SndPlay;

/* 0x56f560 */
void mnu_ResetClip(void)
{
    mnu_Clip(0, 0, g_MnuWidth - 1, g_MnuHeight - 1);
}

/* 0x56f580: the menus at a screen of w x h pixels (the resource files
 * have 800 x 600). */
int mnu_Init(int w, int h)
{
    mnu_Nop();
    Ghw_GetInterface(&g_MnuGhw, 3);
    g_MnuFrames = 0;
    g_MnuDraws = 0;
#ifdef DFSRC_MODERN
    /* the menus keep 4:3 in the centre of a wide screen (display.cpp):
     * g_MnuWidth is the width of the 4:3 part, g_MnuOffsetX its left */
    display_MenuScale(w, h, &g_MnuScaleX, &g_MnuScaleY, &g_MouseScaleX, &g_MouseScaleY);
    g_MnuWidth = w - 2 * g_MnuOffsetX;
    g_MnuHeight = h;
#else
    g_MnuScaleX = (float)w * 0.00125f;
    g_MnuWidth = w;
    g_MnuHeight = h;
    g_MnuScaleY = (float)h * (1.0f / 600.0f);
    g_MouseScaleX = 800.0f / (float)w;
    g_MouseScaleY = 600.0f / (float)h;
#endif
    g_MnuGhw.fn[4](g_MnuGhwState);
    mnu_ResetClip();
    mouse_Center();
    wnd_Init();
    rgb_Init();
    font_Init();
    txt_Init();
    string_Init();
    image_Init();
    sprite_Init();
    cursor_Init();
    button_Init();
    scroll_Init();
    elem_Init();
    screen_Init();
    return 1;
}

/* 0x56f650 */
void mnu_DestroyAll(void)
{
    wnd_DestroyAll();
    rgb_DestroyAll();
    font_DestroyAll();
    txt_DestroyAll();
    string_DestroyAll();
    image_DestroyAll();
    sprite_DestroyAll();
    cursor_DestroyAll();
    button_DestroyAll();
    scroll_DestroyAll();
    elem_DestroyAll();
    screen_DestroyAll();
    g_ScreenChanged = 1;
}

/* 0x56f6a0: a block of a menu resource file, by its name. */
int mnu_ParseBlock(MNUBLOCK *b)
{
#ifdef DFSRC_MODERN
    unsigned int i;

    /* The modern build has no updater: the button that runs update.exe
     * (bOPT_Update, the tab "Update" of the options) is not made. The
     * NovaLogic update servers are gone, and the install has no
     * UPDATE.EXE (docs/MODERN.md). */
    if (!_stricmp(b->type, "BUTTON"))
        for (i = 0; i < b->count; i++)
            if (!_stricmp(b->pair[i].key, "CALLBACK") && !_stricmp(b->pair[i].value, "update_game"))
                return 1;
#endif
    if (!_stricmp(b->type, "BUTTON"))
        return button_Parse(b);
    if (!_stricmp(b->type, "ESCAPECB"))
        return button_ParseEscape(b);
    if (!_stricmp(b->type, "ENTERCB"))
        return button_ParseEnter(b);
    if (!_stricmp(b->type, "TEXT"))
        return txt_Parse(b);
    if (!_stricmp(b->type, "WND"))
        return wnd_Parse(b);
    if (!_stricmp(b->type, "SCREEN"))
        return screen_Parse(b);
    if (!_stricmp(b->type, "CURSOR"))
        return cursor_Parse(b);
    if (!_stricmp(b->type, "SPRITE"))
        return sprite_Parse(b);
    if (!_stricmp(b->type, "FONT"))
        return font_Parse(b);
    if (!_stricmp(b->type, "IMAGE"))
        return image_Parse(b);
    if (!_stricmp(b->type, "RGB"))
        return rgb_Parse(b);
    if (!_stricmp(b->type, "SCROLL"))
        return scroll_Parse(b);
    if (!_stricmp(b->type, "LIST"))
        return elem_Parse(b);
    if (!_stricmp(b->type, "STRING_RESOURCE"))
        return string_Parse(b);
    if (!_stricmp(b->type, "SOUND"))
        return mnu_ParseSound(b);
    if (!_stricmp(b->type, "VERSION")) {
        if (b->count != 1)
            return 0;
        if (_stricmp(b->pair[0].key, "VERSION"))
            return 0;
        if (atoi(b->pair[0].value) > 1.0)
            return 0;
    }
    return 1;
}

/* 0x56f8e0: loads a menu resource file (after the end of the menus that
 * are loaded). */
int mnu_Load(char *file)
{
    int ok;
    int size;
    char *data;

    mnu_DestroyAll();
    ok = 0;
    size = file_FileSizeEx(file);
    data = file_LoadFileEx(file);
    if (data) {
        if (token_Parse(data, size, mnu_ParseBlock)) {
            mnu_LoadSounds();
            ok = 1;
        }
        fmem_Free(data);
    }
    if (!ok)
        Print("ERROR - Menu resource file (%s) could not be opened.", file);
    else
        g_ScreenChanged = 0;
    return ok;
}

/* 0x56f960: the work of the menus in each frame. */
void mnu_Update(void)
{
    g_ScreenChanged = 0;
    g_MnuFrames++;
    wnd_UpdateAll();
    button_Timer();
    if (!g_ScreenChanged) {
        cursor_Update();
        screen_Pump();
    }
}

/* 0x56f9a0 */
void mnu_Draw(void)
{
    g_MnuDraws++;
#ifdef DFSRC_MODERN
    /* the 2D of the menus moves to the 4:3 part in the centre */
    display_Begin2D(g_MnuOffsetX);
#endif
    wnd_DrawAll();
    screen_Render();
    cursor_Draw();
#ifdef DFSRC_MODERN
    display_End2D();
#endif
}

/* 0x56f9c0: gives the callbacks of the game (by their names) to the
 * buttons, the screens and the images. */
void mnu_Bind(void *cb)
{
    button_Bind(cb);
    screen_Bind(cb);
    image_Bind(cb);
}

/* 0x56f9e0 */
void mnu_SetSoundFunc(MNUPLAYFUNC f)
{
    mnu_SetPlay(f);
}

/* 0x56f9f0 */
void mnu_Clear(void *p, int size)
{
    memset(p, 0, size);
}

/* 0x56fa10 */
void mnu_AllocRaw(void *out, int size, int unused, char *name, int id)
{
    *(void **)out = fmem_AllocAlign(size, unused, 0, name, id);
}

/* 0x56fa40: a block of memory set to zero. */
void mnu_Alloc(void *out, int size, int unused, char *name, int id)
{
    mnu_AllocRaw(out, size, unused, name, id);
    if (*(void **)out)
        mnu_Clear(*(void **)out, size);
}

/* 0x56fa80: a block [SOUND]: the sound bank (FILE) and the sounds of the
 * start, of the buttons and of a new screen. */
int mnu_ParseSound(MNUBLOCK *b)
{
    unsigned int i;

    g_SndDown[0] = 0;
    g_SndHoverIn[0] = 0;
    g_SndHoverOut[0] = 0;
    g_SndNewScreen[0] = 0;
    g_SndStart[0] = 0;
    g_SndFile[0] = 0;
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "FILE"))
            strcpy(g_SndFile, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "SSTART"))
            strcpy(g_SndStart, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "SBUTTONDOWN"))
            strcpy(g_SndDown, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "SBUTTONHOVERIN"))
            strcpy(g_SndHoverIn, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "SBUTTONHOVEROUT"))
            strcpy(g_SndHoverOut, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "SNEWSCREEN"))
            strcpy(g_SndNewScreen, b->pair[i].value);
    }
    return 1;
}

/* 0x56fc40 */
void mnu_LoadSounds(void)
{
    if (!LoadSoundBank(g_SndFile, g_SndBank)) {
        g_SndLoaded = 0;
        return;
    }
    g_SndLoaded = 1;
    mnu_SoundStart();
}

/* 0x56fc70: the sound of the button, else the default one ("NO_SOUND":
 * none). */
void mnu_SoundDown(BUTTONPRIM *b)
{
    if (b->sndDown[0]) {
        if (_stricmp(b->sndDown, "NO_SOUND"))
            mnu_Play(b->sndDown, g_SndBank);
    } else if (g_SndDown[0])
        mnu_Play(g_SndDown, g_SndBank);
}

/* 0x56fcd0 */
void mnu_SoundHoverIn(BUTTONPRIM *b)
{
    if (b->sndHoverIn[0]) {
        if (_stricmp(b->sndHoverIn, "NO_SOUND"))
            mnu_Play(b->sndHoverIn, g_SndBank);
    } else if (g_SndHoverIn[0])
        mnu_Play(g_SndHoverIn, g_SndBank);
}

/* 0x56fd30 */
void mnu_SoundHoverOut(BUTTONPRIM *b)
{
    if (b->sndHoverOut[0]) {
        if (_stricmp(b->sndHoverOut, "NO_SOUND"))
            mnu_Play(b->sndHoverOut, g_SndBank);
    } else if (g_SndHoverOut[0])
        mnu_Play(g_SndHoverOut, g_SndBank);
}

/* 0x56fd90 */
void mnu_SoundStart(void)
{
    if (g_SndStart[0])
        mnu_Play(g_SndStart, g_SndBank);
}

/* 0x56fdb0 */
void mnu_SoundNewScreen(void)
{
    if (g_SndNewScreen[0])
        mnu_Play(g_SndNewScreen, g_SndBank);
}

/* 0x56fdd0: the function that plays a sound of the bank (the game's). */
void mnu_SetPlay(MNUPLAYFUNC f)
{
    g_SndPlay = f;
}

/* 0x56fde0 */
void mnu_Play(char *name, char *bank)
{
    if (g_SndPlay)
        g_SndPlay(name, bank);
}

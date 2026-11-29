/* button.c -- the buttons of the menus ([BUTTON], *_CALLBACK): their
 * groups, the focus of the keys, the clicks of the mouse.
 * Reconstructed for dfsrc from dfbhd.exe (0x570fb0..0x572ea0); a C object
 * of NovaLogic's C library. Only the small functions are written: the
 * others (0x571000..0x5720b0, 0x572120..0x572620, 0x572670..0x572ea0)
 * are todo.
 */

#include <stdlib.h>
#include <string.h>
#include "nlib.h"

int g_ButtonFocus = 0;
static int s_Lock = 0;
static unsigned int s_ClickTime = 0;
static int s_Buttons = 0;

PRIMLIST g_MnuButtons;

/* 0x570fb0 */
void button_Init(void)
{
    g_MnuButtons.items = 0;
    g_MnuButtons.count = 0;
    g_MnuButtons.capacity = 0;
}

/* 0x570fd0: the keys go to the text entry (1), not to the buttons. */
void button_SetFocus(int focus)
{
    g_ButtonFocus = focus;
}

/* 0x570fe0 */
void button_Lock(int lock)
{
    s_Lock = lock;
    button_SetFocus(lock);
}

/* 0x5720b0 */
void button_DestroyAll(void)
{
    Print("[BUTTON] - %d primatives were destroyed.", prim_Destroy(&g_MnuButtons));
}

/* 0x5720d0: the destroy function of a button: its image. */
void button_Destroy(void *b)
{
    image_Free(((BUTTONPRIM *)b)->img);
}

/* 0x5720f0 */
BUTTONPRIM *button_Find(char *name)
{
    PRIM *p = prim_Find(&g_MnuButtons, name);

    if (p)
        return p->data;
    Print("ERROR - [BUTTON] primative (%s) was not found.", name);
    return 0;
}

/* 0x572620: the end of a double click (30 frames) and the buttons of the
 * mouse of the last frame. */
void button_Timer(void)
{
    if (s_ClickTime && g_MnuFrames - s_ClickTime > 30)
        s_ClickTime = 0;
    s_Buttons = g_Mouse.buttons;
}

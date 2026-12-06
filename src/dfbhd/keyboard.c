/* keyboard.c -- the keyboard of the game: the state of each key, a queue
 * of 128 key events (the key, its character, the shift states), the lock
 * keys; and the fatal error box.
 * Reconstructed for dfsrc from dfbhd.exe (0x56a200..0x56a540); a C object
 * of NovaLogic's C library.
 */

#include <string.h>
#include "nlib.h"

KEYSTATE g_Keys;

/* SendInput and its INPUT (the headers of VC6 have them only for
 * Windows 2000); the call goes through the import thunk. */
typedef struct KEYINPUT {
    DWORD type;
    WORD wVk;
    WORD wScan;
    DWORD dwFlags;
    DWORD time;
    DWORD dwExtraInfo;
    DWORD unused[2];                    /* the size of a MOUSEINPUT */
} KEYINPUT;
UINT WINAPI SendInput(UINT count, KEYINPUT *in, int size);

/* 0x56a200: a fatal error: the message, then sys_Exit. */
void sys_Error(char *text)
{
    input_ForceCursor();
    MessageBox(g_hWnd, text, "Software Error", MB_OK);
    sys_Exit();
}

/* 0x56a230: WM_KEYUP. */
void key_Up(WPARAM key, LPARAM data)
{
    if (data & 0x1000000) {
        g_Keys.down[key & 0xff] = 0;
        if (key == VK_CONTROL)
            g_Keys.down[VK_CONTROL] = 0;
    } else
        g_Keys.down[key & 0xff] = 0;
}

/* 0x56a270: WM_KEYDOWN: the state and a new event in the queue. */
void key_Down(WPARAM key, LPARAM data)
{
    KEYEVENT *e;

    g_Keys.down[key & 0xff] = 1;
    if (!g_Keys.noQueue) {
        e = &g_Keys.queue[g_Keys.tail];
        g_Keys.tail = (g_Keys.tail + 1) & 0x7f;
        g_Keys.last = e;
        e->key = (BYTE)key;
        e->ch = 0;
        e->flags = 0;
        if (g_Keys.down[VK_CONTROL])
            e->flags = 0x800;
        if (g_Keys.down[VK_SHIFT])
            e->flags += 0x200;
        if (data & 0x1000000)
            e->flags += 0x100;
        if (data & 0x40000000)
            e->flags += 0x80;
    }
}

/* 0x56a300: WM_CHAR: the character of the last event. */
void key_Char(WPARAM c)
{
    if (g_Keys.last)
        g_Keys.last->ch = (BYTE)c;
}

/* 0x56a320: the next event of the queue (0 if it is empty). */
int key_Any(void)
{
    KEYEVENT *e;

    if (g_Keys.head != g_Keys.tail) {
        e = &g_Keys.queue[g_Keys.head];
        g_Keys.head = (g_Keys.head + 1) & 0x7f;
        return *(int *)e;
    }
    return 0;
}

/* 0x56a350 */
void key_Init(void)
{
    memset(&g_Keys, 0, sizeof(g_Keys));
}

/* 0x56a370 */
void key_Clear(void)
{
    memset(g_Keys.down, 0, sizeof(g_Keys.down));
}

/* 0x56a390 */
void key_Flush(void)
{
    g_Keys.head = 0;
    g_Keys.tail = 0;
}

/* 0x56a3a0 */
int key_ScrollLock(void)
{
    BYTE keys[256];

    if (!GetKeyboardState(keys))
        return 0;
    return keys[VK_SCROLL] != 0;
}

/* 0x56a3e0 */
void key_ScrollLockOff(void)
{
    key_SetToggle(VK_SCROLL, 0);
}

/* 0x56a3f0 */
int key_CapsLock(void)
{
    BYTE keys[256];

    if (!GetKeyboardState(keys))
        return 0;
    return keys[VK_CAPITAL] != 0;
}

/* 0x56a420 */
void key_CapsLockOff(void)
{
    key_SetToggle(VK_CAPITAL, 0);
}

/* 0x56a430 */
void key_SetNumLock(int on)
{
    key_SetToggle(VK_NUMLOCK, on);
}

/* 0x56a450 */
int key_NumLock(void)
{
    BYTE keys[256];

    if (!GetKeyboardState(keys))
        return 0;
    return keys[VK_NUMLOCK] != 0;
}

/* near: registers (retail keeps vk in edx and *k in al, and makes the
 * WORD with "xor ax,ax; mov al,dl"; ours has vk in eax, *k in dl and a
 * movzx). The order of the stores is retail's. Tried: a BYTE parameter
 * (with nlib.h), a BYTE local for vk, keys[vk & 0xff] in the test,
 * keys[(BYTE)vk], (WORD)(vk & 0xff). */
/* 0x56a490: sets a lock key on or off (a press and a release of the
 * key through SendInput). */
void key_SetToggle(int vk, int on)
{
    KEYINPUT in[2];
    BYTE keys[256];
    BYTE *k;

    if (!GetKeyboardState(keys))
        return;
    k = &keys[vk & 0xff];
    if ((*k && on) || (!*k && !on))
        return;
    in[0].type = 1;
    in[1].type = 1;
    in[0].wVk = in[0].wScan = (BYTE)vk;
    in[0].dwExtraInfo = 0;
    in[0].dwFlags = 0;
    in[0].time = 0;
    in[1].wVk = in[1].wScan = (BYTE)vk;
    in[1].dwExtraInfo = 0;
    in[1].dwFlags = 2;                  /* KEYEVENTF_KEYUP */
    in[1].time = 10;
    SendInput(2, in, sizeof(KEYINPUT));
    *k = (BYTE)on;
    sys_Pump();
}

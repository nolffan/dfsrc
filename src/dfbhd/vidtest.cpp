// vidtest.cpp -- the video test: the report of the video card that the
// test chose, the dialog of the test, the resolution test.
// Reconstructed for dfsrc from dfbhd.exe (0x4c7bf0..0x4c8b70). The name
// of the file is ours. Todo: the dialog procedure 0x4c7e50 and the
// resolution test 0x4c8210.

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "game.h"

extern "C" {
char *MenuText(char *section, char *key);                    // 0x4b4e50

void VideoReport(HWND dlg, char *text);
}

extern VIDEOCARD g_VideoCards[];                             // 0xa04998
extern int g_TestCard;                                       // 0xa05340

// 0x4c7bf0: the report of the chosen video card in the dialog dlg (text
// is the buffer).
void VideoReport(HWND dlg, char *text)
{
    VIDEOCAPS *caps;

    caps = &g_VideoCards[g_TestCard].caps;
    *text = 0;
    sprintf(text, "\r\n%s:\r\n\r\n", g_TestCard >= 0 ? &g_VideoCards[g_TestCard] : 0);
    if (caps->vshaders && caps->pshaders)
        strcat(text, MenuText("Vidtest", "HAS_SHADERS"));
    if (caps->textures < 2)
        strcat(text, MenuText("Vidtest", "NO_MULTITEXTURES"));
    if (!caps->directx8)
        strcat(text, MenuText("Vidtest", "NO_DIRECTX8"));
    if (!caps->tnl)
        strcat(text, MenuText("Vidtest", "NO_TNL"));
    if (caps->win2k)
        strcat(text, MenuText("Vidtest", "RUNNING_WIN2K"));
    if (!caps->whql)
        strcat(text, MenuText("Vidtest", "NO_WHQL"));
    if (g_VideoCards[g_TestCard].caps.directx8 && g_VideoCards[g_TestCard].caps.textures > 1)
        strcat(text, MenuText("Vidtest", "MEETS_REQUIREMENTS"));
    SetDlgItemText(dlg, 0x4b1, text);
}

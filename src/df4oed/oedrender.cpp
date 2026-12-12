// oedrender.cpp -- the object editor: the rendered view. The editor
// writes the models to temprend.3di and loads that file with the 3D
// code of the game.
// Reconstructed for dfsrc from df4oed.exe (0x412650..). The name of the
// file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "oed.h"

#pragma auto_inline(off)

#define IDC_RENDER_OFF          1040            // the radio buttons of the frame
#define IDC_RENDER_CURRENT      1041
#define IDC_RENDER_ALL          1042
#define IDC_STATUS_TEXT         3700

extern int g_RenderMode;                        // 0x14d5cd0, 0: off, 1: the current model, 2: all
void RenderHookA(void);                         // 0x411c20 (empty)
void RenderHookB(void);                         // 0x411c20 (empty)
void RenderInit(void);                          // 0x439bb0
void *RenderLoad3di(char *name);                // 0x439b10
void RenderFree3di(void);                       // 0x439b80
void RenderShutdown(void);                      // 0x439ae0
void RenderSetup(void);                         // 0x4122a0
void RenderFreeFont(void *font);                // 0x47ed10

// The bits of the threshold of a model (the retail code copies them as an
// integer).
#define THRESHOLD_BITS(n) (*(DWORD *)&g_Models[n].threshold)

void *g_RenderObj;                              // 0x4de408
void *g_RenderFont;                             // 0x4de40c
char g_Render3diName[256];                      // 0x4de418

// 0x412650
void RenderFreeHooks(void)
{
    RenderHookA();
    RenderHookB();
}

// 0x412660: writes temprend.3di (mode 1: the four models; mode 2: the
// current model first, without its threshold; mode 3: the file that is
// there) and loads it.
BOOL RenderTemp(int mode)
{
    DWORD t;
    HWND hDlg;
    BOOL ok;

    if (mode != 3) {
        if (mode == 1) {
            ok = Export3di("temprend.3di", &g_Models[0], &g_Models[1], &g_Models[2], &g_Models[3], 16);
        } else {
            switch (g_CurModel) {
            case 0:
                t = THRESHOLD_BITS(0);
                THRESHOLD_BITS(0) = 0;
                ok = Export3di("temprend.3di", &g_Models[0], &g_Models[1], &g_Models[2], &g_Models[3], 16);
                THRESHOLD_BITS(0) = t;
                break;
            case 1:
                t = THRESHOLD_BITS(1);
                THRESHOLD_BITS(1) = 0;
                ok = Export3di("temprend.3di", &g_Models[1], &g_Models[2], &g_Models[3], &g_Models[0], 16);
                THRESHOLD_BITS(1) = t;
                break;
            case 2:
                t = THRESHOLD_BITS(2);
                THRESHOLD_BITS(2) = 0;
                ok = Export3di("temprend.3di", &g_Models[2], &g_Models[3], &g_Models[0], &g_Models[1], 16);
                THRESHOLD_BITS(2) = t;
                break;
            case 3:
                t = THRESHOLD_BITS(3);
                THRESHOLD_BITS(3) = 0;
                ok = Export3di("temprend.3di", &g_Models[3], &g_Models[0], &g_Models[1], &g_Models[2], 16);
                THRESHOLD_BITS(3) = t;
                break;
            default:
                goto load;
            }
        }
        if (!ok) {
            MessageBox(g_hFrameWnd, "Unable to save temprend.3di", NULL, MB_OK);
            return FALSE;
        }
    }
load:
    hDlg = CreateDialogParam(g_hInstance, "StatusDialog", g_hFrameWnd, StatusDlgProc, 0);
    SetDlgItemText(hDlg, IDC_STATUS_TEXT, "Loading binary model temprend.3di");
    RenderInit();
    g_RenderObj = RenderLoad3di("temprend");
    if (!g_RenderObj) {
        DestroyWindow(hDlg);
        MessageBox(g_hFrameWnd, "Unable to load temprend.3di", NULL, MB_OK);
        return FALSE;
    }
    RenderSetup();
    DestroyWindow(hDlg);
    return TRUE;
}

// 0x412830: asks for a .3di file and renders it.
BOOL RenderOpen3di(HWND hwnd)
{
    Ask3diDlg(hwnd, g_Render3diName);
    RenderInit();
    g_RenderObj = RenderLoad3di(g_Render3diName);
    if (!g_RenderObj) {
        MessageBox(g_hFrameWnd, "Unable to load 3di", NULL, MB_OK);
        return FALSE;
    }
    RenderSetup();
    return TRUE;
}

// 0x412880
void RenderStop(void)
{
    if (g_RenderMode) {
        if (g_RenderFont) {
            RenderFreeFont(g_RenderFont);
            g_RenderFont = NULL;
        }
        RenderFreeHooks();
        RenderFree3di();
        RenderShutdown();
        g_RenderMode = 0;
    }
}

// 0x4128c0: loads the rendered view again (after a change of the model).
void RenderRestart(void)
{
    if (!g_RenderMode)
        return;
    g_RenderMode = 0;
    RenderStop();
    if (IsDlgButtonChecked(g_hFrameWnd, IDC_RENDER_CURRENT)) {
        g_RenderMode = RenderTemp(2);
    } else if (IsDlgButtonChecked(g_hFrameWnd, IDC_RENDER_ALL)) {
        g_RenderMode = RenderTemp(1);
        if (g_RenderMode) {
            g_RenderMode = 2;
            return;
        }
        goto off;
    }
    if (g_RenderMode)
        return;
off:
    CheckRadioButton(g_hFrameWnd, IDC_RENDER_CURRENT, IDC_RENDER_OFF, IDC_RENDER_OFF);
    InvalidateRect(g_hViewWnd, NULL, TRUE);
}

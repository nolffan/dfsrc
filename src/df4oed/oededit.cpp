// oededit.cpp -- the object editor: the dialogs EditPartAnimation,
// EditLighting and EditMaterials.
// Reconstructed for dfsrc from df4oed.exe (0x4087f0..0x40cba0). The name
// of the file and the names of the functions are ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "oed.h"

#pragma auto_inline(off)

extern int g_DlgX, g_DlgY;                      // 0x4bef00 (oedmodeless.cpp)
extern FUNCGEN g_EditGen;                       // 0x4bf0c0 (oedmodeless.cpp)
extern int g_EditGenAlpha;                      // 0x4bf22c (oedmodeless.cpp)
extern int g_EditGenInt;                        // 0x4bf29c (oedmodeless.cpp)
extern RGBGEN g_EditRgbGen;                     // 0x4bf230 (oedmodeless.cpp)
BOOL CALLBACK EditScalarGenDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);    // 0x406060
BOOL CALLBACK EditRgbGenDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);       // 0x406790
extern int g_RgbDlgX, g_RgbDlgY;                // 0x4bf0b4 (oedmodeless.cpp)
char *RgbGenText(RGBGEN *g);                    // 0x402ab0 (oedmatdlg.cpp)

// The controls of EditPartAnimation.
#define IDC_PA_ENABLE       0x439
#define IDC_PA_LIST         0x43a
#define IDC_PA_YAWRATE      0x43c
#define IDC_PA_PITCHRATE    0x43d
#define IDC_PA_ROLLRATE     0x43e
#define IDC_PA_ROTATE       0x43f       // 0x43f..0x443: rotate_type 0..4
#define IDC_PA_YAW          0x457
#define IDC_PA_PITCH        0x458
#define IDC_PA_ROLL         0x459
#define IDC_PA_SCALETYPE    0x479       // 0x479..0x47b: scale_type 0..2
#define IDC_PA_SCALEX       0x47d
#define IDC_PA_SCALEY       0x47f
#define IDC_PA_SCALEZ       0x481
#define IDC_PA_SCALE        0x483
#define IDC_PA_OBJECT       0x484
#define IDC_PA_PARENT       0x485
#define IDC_PA_TRANSFORM    0x486
#define IDC_PA_REVERSE      0x4a0

int g_PartBusy;                                 // 0x4d13f8, the controls are being set
int g_PartCur;                                  // 0x4d13fc, the selected object
PARTANIM g_PartAnims[64];                       // 0x4d1400
int g_PartAnimEnable;                           // 0x4dae00
MODEL *g_PartModel;                             // 0x4dae04

// Edits a function of time of the selected part animation with the
// EditScalarGen dialog, at the place of its control.
#define PA_EDITGEN(id, gen, ints) \
    g_EditGen = g_PartAnims[g_PartCur].gen; \
    GetWindowRect(GetDlgItem(hDlg, (id)), &rc); \
    g_DlgX = rc.left; \
    g_DlgY = rc.top; \
    g_EditGenInt = (ints); \
    g_EditGenAlpha = !(ints); \
    DialogBoxParam(g_hInstance, "EditScalarGen", hDlg, EditScalarGenDlgProc, 0); \
    g_PartAnims[g_PartCur].gen = g_EditGen; \
    texts = 1; \
    ret = 1

// 0x4087f0: the dialog EditPartAnimation: the animation of each object of
// the current model.
BOOL CALLBACK PartAnimDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    BOOL ret = FALSE;
    int list = 0;
    int enable = 0;
    int texts = 0;
    int tabs[4];
    RECT rc;
    POINT pt;
    char text[256];
    char rtext[256];
    char stext[256];
    int en, e;
    int i;

    tabs[0] = 0x48;
    tabs[1] = 0x60;
    tabs[2] = 0x80;
    tabs[3] = 0xa0;
    switch (msg) {
    case WM_INITDIALOG:
        g_PartModel = &g_Models[g_CurModel];
        for (i = 0; g_CtrlRegPresets[i][0]; i++)
            AddCtrlRegName(g_CtrlRegPresets[i]);
        g_PartAnimEnable = g_PartModel->partanimenable;
        for (i = 0; i < g_PartModel->nobjects; i++)
            g_PartAnims[i] = g_PartModel->partanims[i];
        g_PartBusy = 1;
        SendDlgItemMessage(hDlg, IDC_PA_LIST, LB_RESETCONTENT, 0, 0);
        SendDlgItemMessage(hDlg, IDC_PA_LIST, LB_SETCURSEL, 0, 0);
        SendDlgItemMessage(hDlg, IDC_PA_TRANSFORM, CB_RESETCONTENT, 0, 0);
        g_PartCur = 0;
        for (i = 0; i < g_PartModel->nobjects; i++) {
            sprintf(text, g_PartModel->objects[i].name);
            SendDlgItemMessage(hDlg, IDC_PA_TRANSFORM, CB_ADDSTRING, 0, (LPARAM)text);
        }
        SendDlgItemMessage(hDlg, IDC_PA_TRANSFORM, CB_SETCURSEL, 0, 0);
        CheckDlgButton(hDlg, IDC_PA_ENABLE, g_PartAnimEnable != 0);
        RegFreeAll();
        RegAdd(hDlg, IDC_PA_YAW, NULL, 0);
        RegAdd(hDlg, IDC_PA_PITCH, NULL, 0);
        RegAdd(hDlg, IDC_PA_ROLL, NULL, 0);
        RegAdd(hDlg, IDC_PA_SCALE, NULL, 0);
        RegAdd(hDlg, IDC_PA_SCALEX, NULL, 0);
        RegAdd(hDlg, IDC_PA_SCALEY, NULL, 0);
        RegAdd(hDlg, IDC_PA_SCALEZ, NULL, 0);
        RegSet(RegFind(IDC_PA_YAW), &g_PartAnims[g_PartCur].yaw, sizeof(FUNCGEN), 1);
        RegSet(RegFind(IDC_PA_PITCH), &g_PartAnims[g_PartCur].pitch, sizeof(FUNCGEN), 1);
        RegSet(RegFind(IDC_PA_ROLL), &g_PartAnims[g_PartCur].roll, sizeof(FUNCGEN), 1);
        RegSet(RegFind(IDC_PA_SCALE), &g_PartAnims[g_PartCur].scale, sizeof(FUNCGEN), 1);
        RegSet(RegFind(IDC_PA_SCALEX), &g_PartAnims[g_PartCur].scalex, sizeof(FUNCGEN), 1);
        RegSet(RegFind(IDC_PA_SCALEY), &g_PartAnims[g_PartCur].scaley, sizeof(FUNCGEN), 1);
        RegSet(RegFind(IDC_PA_SCALEZ), &g_PartAnims[g_PartCur].scalez, sizeof(FUNCGEN), 1);
        list = 1;
        enable = 1;
        texts = 1;
        ret = 1;
        goto update;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            g_PartModel->partanimenable = g_PartAnimEnable;
            for (i = 0; i < g_PartModel->nobjects; i++)
                g_PartModel->partanims[i] = g_PartAnims[i];
            RegFreeAll();
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            RegFreeAll();
            EndDialog(hDlg, 0);
            return TRUE;
        case IDC_PA_YAW:
            PA_EDITGEN(IDC_PA_YAW, yaw, 1);
            break;
        case IDC_PA_PITCH:
            PA_EDITGEN(IDC_PA_PITCH, pitch, 1);
            break;
        case IDC_PA_ROLL:
            PA_EDITGEN(IDC_PA_ROLL, roll, 1);
            break;
        case IDC_PA_SCALE:
            PA_EDITGEN(IDC_PA_SCALE, scale, 0);
            break;
        case IDC_PA_SCALEX:
            PA_EDITGEN(IDC_PA_SCALEX, scalex, 0);
            break;
        case IDC_PA_SCALEY:
            PA_EDITGEN(IDC_PA_SCALEY, scaley, 0);
            break;
        case IDC_PA_SCALEZ:
            PA_EDITGEN(IDC_PA_SCALEZ, scalez, 0);
            break;
        case 40071:
            RegSaveSelected();
            texts = 1;
            ret = 1;
            break;
        case 40072:
            RegRestoreSelected();
            texts = 1;
            ret = 1;
            break;
        }
        break;
    case WM_RBUTTONUP:
        pt.x = LOWORD(lParam);
        pt.y = HIWORD(lParam);
        ClientToScreen(hDlg, &pt);
        RegMenu(hDlg, pt.x, pt.y, 0, NULL);
        return TRUE;
    case WM_USER + 0x20:
        texts = 1;
        ret = 1;
        break;
    }

    if (!g_PartBusy && msg == WM_COMMAND) {
        switch (LOWORD(wParam)) {
        case IDC_PA_ENABLE:
            g_PartAnimEnable = IsDlgButtonChecked(hDlg, IDC_PA_ENABLE) == BST_CHECKED;
            enable = 1;
            ret = 1;
            break;
        case IDC_PA_LIST:
            if (HIWORD(wParam) == LBN_SELCHANGE) {
                g_PartCur = SendMessage(GetDlgItem(hDlg, IDC_PA_LIST), LB_GETCURSEL, 0, 0);
                RegSet(RegFind(IDC_PA_YAW), &g_PartAnims[g_PartCur].yaw, sizeof(FUNCGEN), 1);
                RegSet(RegFind(IDC_PA_PITCH), &g_PartAnims[g_PartCur].pitch, sizeof(FUNCGEN), 1);
                RegSet(RegFind(IDC_PA_ROLL), &g_PartAnims[g_PartCur].roll, sizeof(FUNCGEN), 1);
                RegSet(RegFind(IDC_PA_SCALE), &g_PartAnims[g_PartCur].scale, sizeof(FUNCGEN), 1);
                RegSet(RegFind(IDC_PA_SCALEX), &g_PartAnims[g_PartCur].scalex, sizeof(FUNCGEN), 1);
                RegSet(RegFind(IDC_PA_SCALEY), &g_PartAnims[g_PartCur].scaley, sizeof(FUNCGEN), 1);
                RegSet(RegFind(IDC_PA_SCALEZ), &g_PartAnims[g_PartCur].scalez, sizeof(FUNCGEN), 1);
                enable = 1;
                texts = 1;
            }
            ret = 1;
            break;
        case IDC_PA_ROTATE:
            g_PartAnims[g_PartCur].rotatetype = 0;
            list = 1;
            enable = 1;
            ret = 1;
            break;
        case IDC_PA_ROTATE + 1:
            g_PartAnims[g_PartCur].rotatetype = 1;
            list = 1;
            enable = 1;
            ret = 1;
            break;
        case IDC_PA_ROTATE + 2:
            g_PartAnims[g_PartCur].rotatetype = 2;
            if (g_PartAnims[g_PartCur].yaw.rate == 0.0f)
                g_PartAnims[g_PartCur].yaw.rate = 1.0f;
            if (g_PartAnims[g_PartCur].pitch.rate == 0.0f)
                g_PartAnims[g_PartCur].pitch.rate = 1.0f;
            if (g_PartAnims[g_PartCur].roll.rate == 0.0f)
                g_PartAnims[g_PartCur].roll.rate = 1.0f;
            list = 1;
            enable = 1;
            ret = 1;
            break;
        case IDC_PA_ROTATE + 3:
            g_PartAnims[g_PartCur].rotatetype = 3;
            list = 1;
            enable = 1;
            ret = 1;
            break;
        case IDC_PA_ROTATE + 4:
            g_PartAnims[g_PartCur].rotatetype = 4;
            list = 1;
            enable = 1;
            ret = 1;
            break;
        case IDC_PA_SCALETYPE:
            g_PartAnims[g_PartCur].scaletype = 0;
            list = 1;
            enable = 1;
            ret = 1;
            break;
        case IDC_PA_SCALETYPE + 1:
            g_PartAnims[g_PartCur].scaletype = 1;
            if (g_PartAnims[g_PartCur].scale.rate == 0.0f) {
                g_PartAnims[g_PartCur].scale.start = 1.0f;
                g_PartAnims[g_PartCur].scale.end = 1.0f;
                g_PartAnims[g_PartCur].scale.rate = 1.0f;
            }
            list = 1;
            enable = 1;
            ret = 1;
            break;
        case IDC_PA_SCALETYPE + 2:
            g_PartAnims[g_PartCur].scaletype = 2;
            if (g_PartAnims[g_PartCur].scalex.rate == 0.0f) {
                g_PartAnims[g_PartCur].scalex.start = 1.0f;
                g_PartAnims[g_PartCur].scalex.end = 1.0f;
                g_PartAnims[g_PartCur].scalex.rate = 1.0f;
            }
            if (g_PartAnims[g_PartCur].scaley.rate == 0.0f) {
                g_PartAnims[g_PartCur].scaley.start = 1.0f;
                g_PartAnims[g_PartCur].scaley.end = 1.0f;
                g_PartAnims[g_PartCur].scaley.rate = 1.0f;
            }
            if (g_PartAnims[g_PartCur].scalez.rate == 0.0f) {
                g_PartAnims[g_PartCur].scalez.start = 1.0f;
                g_PartAnims[g_PartCur].scalez.end = 1.0f;
                g_PartAnims[g_PartCur].scalez.rate = 1.0f;
            }
            list = 1;
            enable = 1;
            ret = 1;
            break;
        case IDC_PA_YAWRATE:
            GetDlgItemText(hDlg, IDC_PA_YAWRATE, text, 16);
            g_PartAnims[g_PartCur].yawrate = (float)atof(text);
            ret = 1;
            break;
        case IDC_PA_PITCHRATE:
            GetDlgItemText(hDlg, IDC_PA_PITCHRATE, text, 16);
            g_PartAnims[g_PartCur].pitchrate = (float)atof(text);
            ret = 1;
            break;
        case IDC_PA_ROLLRATE:
            GetDlgItemText(hDlg, IDC_PA_ROLLRATE, text, 16);
            g_PartAnims[g_PartCur].rollrate = (float)atof(text);
            ret = 1;
            break;
        case IDC_PA_REVERSE:
            if (IsDlgButtonChecked(hDlg, IDC_PA_REVERSE) == BST_CHECKED)
                g_PartAnims[g_PartCur].reverserotate = 1;
            else
                g_PartAnims[g_PartCur].reverserotate = 0;
            enable = 1;
            ret = 1;
            break;
        case IDC_PA_TRANSFORM:
            if (HIWORD(wParam) == CBN_SELCHANGE)
                g_PartAnims[g_PartCur].transformas = SendMessage(GetDlgItem(hDlg, IDC_PA_TRANSFORM), CB_GETCURSEL, 0, 0);
            list = 1;
            ret = 1;
            break;
        }
    }

update:
    g_PartBusy = 1;
    if (list) {
        SendDlgItemMessage(hDlg, IDC_PA_LIST, LB_RESETCONTENT, 0, 0);
        SendDlgItemMessage(hDlg, IDC_PA_LIST, LB_SETTABSTOPS, 4, (LPARAM)tabs);
        for (i = 0; i < g_PartModel->nobjects; i++) {
            if (g_PartAnims[i].rotatetype == 0)
                strcpy(rtext, "-");
            else if (g_PartAnims[i].rotatetype == 1)
                strcpy(rtext, "RFixed");
            else if (g_PartAnims[i].rotatetype == 2)
                strcpy(rtext, "RFunc");
            else if (g_PartAnims[i].rotatetype == 3)
                strcpy(rtext, "RFace");
            else if (g_PartAnims[i].rotatetype == 4)
                strcpy(rtext, "RFaceXZ");
            if (g_PartAnims[i].scaletype == 0)
                strcpy(stext, "-");
            else if (g_PartAnims[i].scaletype == 1)
                strcpy(stext, "SAll");
            else if (g_PartAnims[i].scaletype == 2)
                strcpy(stext, "SIndv");
            sprintf(text, "%s [%02ld] %s %s", g_PartModel->objects[i].name,
                g_PartAnims[i].transformas + 1, rtext, stext);
            SendDlgItemMessage(hDlg, IDC_PA_LIST, LB_ADDSTRING, 0, (LPARAM)text);
        }
        SendDlgItemMessage(hDlg, IDC_PA_LIST, LB_SETCURSEL, g_PartCur, 0);
    }
    if (enable) {
        EnableWindow(GetDlgItem(hDlg, IDC_PA_ENABLE), g_PartModel->name[0] != 0);
        en = g_PartAnimEnable != 0;
        EnableWindow(GetDlgItem(hDlg, IDC_PA_ROTATE), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_ROTATE + 1), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_ROTATE + 2), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_ROTATE + 3), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_ROTATE + 4), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_SCALETYPE), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_SCALETYPE + 1), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_SCALETYPE + 2), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_LIST), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_TRANSFORM), en);
        EnableWindow(GetDlgItem(hDlg, 0x487), en);
        EnableWindow(GetDlgItem(hDlg, 0x488), en);
        EnableWindow(GetDlgItem(hDlg, 0x489), en);
        EnableWindow(GetDlgItem(hDlg, 0x48a), en);
        EnableWindow(GetDlgItem(hDlg, 0x48b), en);
        EnableWindow(GetDlgItem(hDlg, 0x48c), en);
        e = g_PartAnims[g_PartCur].rotatetype == 1 ? en : 0;
        EnableWindow(GetDlgItem(hDlg, IDC_PA_YAWRATE), e);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_PITCHRATE), e);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_ROLLRATE), e);
        EnableWindow(GetDlgItem(hDlg, 0x45a), e);
        EnableWindow(GetDlgItem(hDlg, 0x45b), e);
        EnableWindow(GetDlgItem(hDlg, 0x45c), e);
        e = g_PartAnims[g_PartCur].rotatetype == 2 ? en : 0;
        EnableWindow(GetDlgItem(hDlg, IDC_PA_YAW), e);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_PITCH), e);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_ROLL), e);
        EnableWindow(GetDlgItem(hDlg, 0x476), e);
        EnableWindow(GetDlgItem(hDlg, 0x477), e);
        EnableWindow(GetDlgItem(hDlg, 0x478), e);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_REVERSE), e);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_SCALE),
            g_PartAnims[g_PartCur].scaletype == 1 ? en : 0);
        en = g_PartAnims[g_PartCur].scaletype == 2 ? en : 0;
        EnableWindow(GetDlgItem(hDlg, IDC_PA_SCALEX), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_SCALEY), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_SCALEZ), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_SCALEX + 1), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_SCALEY + 1), en);
        EnableWindow(GetDlgItem(hDlg, IDC_PA_SCALEZ + 1), en);
    }
    if (texts) {
        if (g_PartModel->objects) {
            sprintf(text, g_PartModel->objects[g_PartCur].name);
            SetDlgItemText(hDlg, IDC_PA_OBJECT, text);
            sprintf(text, "%s", g_PartModel->objects[g_PartModel->objects[g_PartCur].parent].name);
            SetDlgItemText(hDlg, IDC_PA_PARENT, text);
            SendMessage(GetDlgItem(hDlg, IDC_PA_TRANSFORM), CB_SETCURSEL, g_PartAnims[g_PartCur].transformas, 0);
        }
        CheckRadioButton(hDlg, IDC_PA_ROTATE, IDC_PA_ROTATE + 4, IDC_PA_ROTATE + g_PartAnims[g_PartCur].rotatetype);
        CheckRadioButton(hDlg, IDC_PA_SCALETYPE, IDC_PA_SCALETYPE + 2, IDC_PA_SCALETYPE + g_PartAnims[g_PartCur].scaletype);
        sprintf(text, "%1.3f", g_PartAnims[g_PartCur].yawrate);
        SetDlgItemText(hDlg, IDC_PA_YAWRATE, text);
        sprintf(text, "%1.3f", g_PartAnims[g_PartCur].pitchrate);
        SetDlgItemText(hDlg, IDC_PA_PITCHRATE, text);
        sprintf(text, "%1.3f", g_PartAnims[g_PartCur].rollrate);
        SetDlgItemText(hDlg, IDC_PA_ROLLRATE, text);
        strcpy(text, FuncGenText(&g_PartAnims[g_PartCur].yaw, 1, 1));
        SetDlgItemText(hDlg, IDC_PA_YAW, text);
        strcpy(text, FuncGenText(&g_PartAnims[g_PartCur].pitch, 1, 1));
        SetDlgItemText(hDlg, IDC_PA_PITCH, text);
        strcpy(text, FuncGenText(&g_PartAnims[g_PartCur].roll, 1, 1));
        SetDlgItemText(hDlg, IDC_PA_ROLL, text);
        CheckDlgButton(hDlg, IDC_PA_REVERSE, g_PartAnims[g_PartCur].reverserotate != 0);
        strcpy(text, FuncGenText(&g_PartAnims[g_PartCur].scale, 0, 1));
        SetDlgItemText(hDlg, IDC_PA_SCALE, text);
        strcpy(text, FuncGenText(&g_PartAnims[g_PartCur].scalex, 0, 1));
        SetDlgItemText(hDlg, IDC_PA_SCALEX, text);
        strcpy(text, FuncGenText(&g_PartAnims[g_PartCur].scaley, 0, 1));
        SetDlgItemText(hDlg, IDC_PA_SCALEY, text);
        strcpy(text, FuncGenText(&g_PartAnims[g_PartCur].scalez, 0, 1));
        SetDlgItemText(hDlg, IDC_PA_SCALEZ, text);
    }
    g_PartBusy = 0;
    return ret;
}

// The controls of EditLighting.
#define IDC_EL_LIST         0x422
#define IDC_EL_INTENS       0x424
#define IDC_EL_RED          0x425
#define IDC_EL_GREEN        0x426
#define IDC_EL_BLUE         0x427
#define IDC_EL_RADIUS1      0x428
#define IDC_EL_RADIUS2      0x429
#define IDC_EL_AMBIENT      0x4b4
#define IDC_EL_COLOR        0x4b5
#define IDC_EL_COLORBAR     0x4b6
#define IDC_EL_AMBIENTBAR   0x4b7
#define IDC_EL_DIRECT       0x4b8
#define IDC_EL_DIRECTBAR    0x4b9

int g_LightBusy;                                // 0x4dae08, the controls are being set
RGBGEN g_EditDirect;                            // 0x4dae10
RGBGEN g_EditAmbient;                           // 0x4dae78
OEDLIGHT g_EditLights[64];                      // 0x4daee0
int g_LightCur;                                 // 0x4dd9e0, the selected light

// Edits a function of time of a colour with the EditRgbGen dialog, at the
// place of its button; then the bar of the colour is drawn again.
#define EL_EDITRGB(id, gen, bar) \
    GetWindowRect(GetDlgItem(hDlg, (id)), &rc); \
    g_EditRgbGen = (gen); \
    g_RgbDlgX = rc.left; \
    g_RgbDlgY = rc.top; \
    DialogBoxParam(g_hInstance, "EditRgbGen", hDlg, EditRgbGenDlgProc, 0); \
    (gen) = g_EditRgbGen; \
    texts = 1; \
    InvalidateRect(GetDlgItem(hDlg, (bar)), NULL, TRUE); \
    ret = 1

// 0x409e70: the dialog EditLighting: the lights of the first model (the
// colour of each light, the ambient and the direct light).
BOOL CALLBACK EditLightingDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    BOOL ret = FALSE;
    int enable = 0;
    int texts = 0;
    char text[1024];
    RECT rc;
    DRAWITEMSTRUCT *dis;
    LOGBRUSH lb;
    RGBGEN *gen;
    HGDIOBJ pen, brush;
    COLORREF color;
    int r0, g0, b0, r1, g1, b1;
    int dr, dg, db, ar, ag, ab;
    int w, x, x2, n;
    int i;

    switch (msg) {
    case WM_DRAWITEM:
        lb.lbStyle = BS_SOLID;
        lb.lbColor = 0xff;
        lb.lbHatch = 0;
        if (!g_Models[0].name[0])
            return TRUE;
        if (wParam == IDC_EL_COLORBAR)
            gen = &g_EditLights[g_LightCur].color;
        else if (wParam == IDC_EL_AMBIENTBAR)
            gen = &g_EditAmbient;
        else if (wParam == IDC_EL_DIRECTBAR)
            gen = &g_EditDirect;
        else
            return TRUE;
        if (!gen->style)
            return FALSE;
        r0 = r1 = gen->start[0];
        g0 = g1 = gen->start[1];
        b0 = b1 = gen->start[2];
        if (gen->style != 0x18) {
            r1 = gen->end[0];
            g1 = gen->end[1];
            b1 = gen->end[2];
        }
        dis = (DRAWITEMSTRUCT *)lParam;
        w = dis->rcItem.right - dis->rcItem.left;
        x = 0;
        ab = 0;
        ag = 0;
        ar = 0;
        db = b1 - b0;
        dg = g1 - g0;
        dr = r1 - r0;
        for (n = 17; n; n--) {
            color = RGB((ar >> 4) + r0, (ag >> 4) + g0, (ab >> 4) + b0);
            pen = SelectObject(dis->hDC, CreatePen(PS_SOLID, 1, color));
            lb.lbColor = color;
            brush = SelectObject(dis->hDC, CreateBrushIndirect(&lb));
            x2 = x + w;
            Rectangle(dis->hDC, dis->rcItem.left + x / 17, dis->rcItem.top,
                dis->rcItem.right + x2 / 17, dis->rcItem.bottom);
            DeleteObject(SelectObject(dis->hDC, pen));
            DeleteObject(SelectObject(dis->hDC, brush));
            ar += dr;
            ag += dg;
            ab += db;
            x = x2;
        }
        return TRUE;
    case WM_INITDIALOG:
        for (i = 0; i < g_Models[0].nlights; i++)
            g_EditLights[i] = g_Models[0].lights[i];
        g_EditAmbient = g_Models[0].ambient;
        g_EditDirect = g_Models[0].direct;
        for (i = 0; g_CtrlRegPresets[i][0]; i++)
            AddCtrlRegName(g_CtrlRegPresets[i]);
        SendMessage(GetDlgItem(hDlg, IDC_EL_LIST), LB_RESETCONTENT, 0, 0);
        for (i = 0; i < g_Models[0].nlights; i++) {
            sprintf(text, g_EditLights[i].name);
            SendMessage(GetDlgItem(hDlg, IDC_EL_LIST), LB_ADDSTRING, 0, (LPARAM)text);
        }
        SendMessage(GetDlgItem(hDlg, IDC_EL_LIST), LB_SETCURSEL, 0, 0);
        g_LightCur = 0;
        strcpy(text, RgbGenText(&g_EditAmbient));
        SetWindowText(GetDlgItem(hDlg, IDC_EL_AMBIENT), text);
        strcpy(text, RgbGenText(&g_EditDirect));
        SetWindowText(GetDlgItem(hDlg, IDC_EL_DIRECT), text);
        texts = 1;
        enable = 1;
        ret = 1;
        break;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            for (i = 0; i < g_Models[0].nlights; i++)
                g_Models[0].lights[i] = g_EditLights[i];
            g_Models[0].ambient = g_EditAmbient;
            g_Models[0].direct = g_EditDirect;
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        case IDC_EL_LIST:
            if (HIWORD(wParam) == LBN_SELCHANGE) {
                g_LightCur = SendMessage(GetDlgItem(hDlg, IDC_EL_LIST), LB_GETCURSEL, 0, 0);
                texts = 1;
                InvalidateRect(GetDlgItem(hDlg, 0x444), NULL, TRUE);
                InvalidateRect(GetDlgItem(hDlg, 0x445), NULL, TRUE);
            }
            ret = 1;
            break;
        }
        break;
    }

    if (!g_LightBusy && msg == WM_COMMAND) {
        switch (LOWORD(wParam)) {
        case IDC_EL_AMBIENT:
            EL_EDITRGB(IDC_EL_AMBIENT, g_EditAmbient, IDC_EL_AMBIENTBAR);
            break;
        case IDC_EL_COLOR:
            EL_EDITRGB(IDC_EL_COLOR, g_EditLights[g_LightCur].color, IDC_EL_COLORBAR);
            break;
        case IDC_EL_DIRECT:
            EL_EDITRGB(IDC_EL_DIRECT, g_EditDirect, IDC_EL_DIRECTBAR);
            break;
        }
    }

    g_LightBusy = 1;
    if (enable) {
        EnableWindow(GetDlgItem(hDlg, IDC_EL_AMBIENT), FALSE);
        EnableWindow(GetDlgItem(hDlg, IDC_EL_DIRECT), FALSE);
        enable = g_EditDirect.style != 0;
        EnableWindow(GetDlgItem(hDlg, 0x42e), enable);
        EnableWindow(GetDlgItem(hDlg, 0x42f), enable);
    }
    if (texts && g_Models[0].nlights && g_LightCur < g_Models[0].nlights) {
        sprintf(text, "%i", (int)(g_EditLights[g_LightCur].asecolor[0] * 255.0f));
        SetDlgItemText(hDlg, IDC_EL_RED, text);
        sprintf(text, "%i", (int)(g_EditLights[g_LightCur].asecolor[1] * 255.0f));
        SetDlgItemText(hDlg, IDC_EL_GREEN, text);
        sprintf(text, "%i", (int)(g_EditLights[g_LightCur].asecolor[2] * 255.0f));
        SetDlgItemText(hDlg, IDC_EL_BLUE, text);
        sprintf(text, "%1.2f", g_EditLights[g_LightCur].intens);
        SetDlgItemText(hDlg, IDC_EL_INTENS, text);
        sprintf(text, "%1.2f", g_EditLights[g_LightCur].radius1);
        SetDlgItemText(hDlg, IDC_EL_RADIUS1, text);
        sprintf(text, "%1.2f", g_EditLights[g_LightCur].radius2);
        SetDlgItemText(hDlg, IDC_EL_RADIUS2, text);
        strcpy(text, RgbGenText(&g_EditLights[g_LightCur].color));
        SetWindowText(GetDlgItem(hDlg, IDC_EL_COLOR), text);
    }
    g_LightBusy = 0;
    return ret;
}

// The descriptions of the shader types (MATERIAL.shader).
char g_ShaderDescs[21][256] = {                 // 0x4b25b8
    "No advanced shading",
    "Bump Diffuse lighting only.\r\n\r\nStage1:color = base color\r\nStage1:alpha = bump map",
    "Bump Diffuse & specular lighting, fixed exponent.\r\n\r\nStage1:color = base color\r\nStage1:alpha = bump map",
    "Bump Diffuse and white specular only.\r\nStage1 alpha used as bump map.",
    "Bump Diffuse and specular environment lighting.\r\n\r\nStage1:color = base color\r\nStage1:alpha = bump map",
    "Reflective environment only.\r\n\r\nStage1:alpha = bump map\r\nStage1:color = gloss map",
    "Diffuse and specular environment lighting.\r\n\r\nStage1:color = fallback\r\nStage1:alpha = bump map\r\nStage2:color = base color\r\nStage2:alpha = gloss map.",
    "Phong lighting without bumpmap.\r\nDiffuse only, no specular.",
    "Bump Diffuse lighting only.\r\n\r\nStage1:color = base color\r\nMDT file derived from Stage1 filename.",
    "",
    "Bump Diffuse & Phong Variable Specular\r\n\r\nStage1:color = base color\r\nMDT file derived from Stage1 filename.",
    "Bump Diffuse & Phong Variable Specular 2\r\n\r\nStage1:color = base color\r\nMDT file derived from Stage1 filename.",
    "Bump Diffuse & Phong Variable Specular 2\r\n\r\nStage1:color = base color\r\nMDT file derived from Stage1 filename.\r\nOBJECT RENDERTARGET USED",
    "",
    "Use for solid tracers etc.",
    "Bump Diffuse lighting only\r\n\r\nStage1:color = base color\r\nStage1:alpha = bump map\r\nStage2:color = optional detail texture",
    "Bump Diffuse & Phong Variable Specular\r\n\r\nStage1:color = base color\r\nbump placement T.B.D.",
    "",
    "",
    "",
    "Reflective environment with overlay.\r\n\r\nStage1:alpha = bump map\r\nStage1:color = gloss map\r\nStage2:color = overlay color\r\nStage2:alpha = overlay alpha",
};

// The controls of the page of the effects of a material.
#define IDC_FX_REFLECT      0x420
#define IDC_FX_REFALPHA     0x421
#define IDC_FX_ACTIONPLANE  0x422
#define IDC_FX_PROJECTOR    0x423
#define IDC_FX_RGB          0x48d
#define IDC_FX_COLOR        0x48e
#define IDC_FX_PROJYAW      0x495
#define IDC_FX_PROJPITCH    0x496
#define IDC_FX_SHADER       0x4a9
#define IDC_FX_SHADERDESC   0x4aa

int g_PageX, g_PageY;                           // 0x4bf2a0, the screen place of the page
MATERIAL g_EditMat;                             // 0x4d03a8, the material of EditMaterials
RECT g_FxParentRect;                            // 0x4dd9e4
RECT g_FxRect;                                  // 0x4dd9f4
CHOOSECOLOR g_FxChooseColor;                    // 0x4dda04
int g_FxBusy;                                   // 0x4dda28, the controls are being set
MATERIAL g_FxMat;                               // 0x4dda30

// 0x40a7c0: the page of the effects of the material of EditMaterials (the
// reflection, the action plane, the projector and the shader).
BOOL CALLBACK MaterialFxDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    BOOL ret = FALSE;
    int enable = 0;
    char text[256];
    COLORREF custom[16];
    DRAWITEMSTRUCT *dis;
    LOGBRUSH lb;
    HGDIOBJ pen, brush;
    int e;

    switch (msg) {
    case WM_DRAWITEM:
        lb.lbStyle = BS_SOLID;
        lb.lbColor = 0xd0d0d0;
        lb.lbHatch = 0;
        if (wParam == IDC_FX_COLOR) {
            if (!g_FxMat.reflecttype)
                return TRUE;
            lb.lbColor = RGB(g_FxMat.reflect[0], g_FxMat.reflect[1], g_FxMat.reflect[2]);
        }
        dis = (DRAWITEMSTRUCT *)lParam;
        pen = SelectObject(dis->hDC, CreatePen(PS_SOLID, 1, 0));
        brush = SelectObject(dis->hDC, CreateBrushIndirect(&lb));
        Rectangle(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right, dis->rcItem.bottom);
        DeleteObject(SelectObject(dis->hDC, pen));
        DeleteObject(SelectObject(dis->hDC, brush));
        return TRUE;
    case WM_INITDIALOG:
        GetWindowRect(hDlg, &g_FxRect);
        GetWindowRect(GetParent(hDlg), &g_FxParentRect);
        MoveWindow(hDlg, g_PageX - g_FxParentRect.left,
            g_PageY - g_FxParentRect.top - g_FxRect.bottom + g_FxRect.top,
            g_FxRect.right - g_FxRect.left, g_FxRect.bottom - g_FxRect.top, TRUE);
        g_FxMat = g_EditMat;
        g_FxBusy = 1;
        ComboFillDlg(hDlg, IDC_FX_REFLECT, g_ReflectTypes);
        ComboSelectData(hDlg, IDC_FX_REFLECT, g_FxMat.reflecttype);
        ComboFillDlg(hDlg, IDC_FX_ACTIONPLANE, g_ActionPlaneTypes);
        ComboSelectData(hDlg, IDC_FX_ACTIONPLANE, g_FxMat.actionplane);
        ComboFillDlg(hDlg, IDC_FX_PROJECTOR, g_ProjectorTypes);
        ComboSelectData(hDlg, IDC_FX_PROJECTOR, g_FxMat.projector);
        sprintf(text, "%i,%i,%i", g_FxMat.reflect[0], g_FxMat.reflect[1], g_FxMat.reflect[2]);
        SetDlgItemText(hDlg, IDC_FX_RGB, text);
        CheckDlgButton(hDlg, IDC_FX_REFALPHA, g_FxMat.reflectalpha != 0);
        sprintf(text, "%i", g_FxMat.projyaw);
        SetDlgItemText(hDlg, IDC_FX_PROJYAW, text);
        sprintf(text, "%i", g_FxMat.projpitch);
        SetDlgItemText(hDlg, IDC_FX_PROJPITCH, text);
        if (g_Models[g_CurModel].attributes & 4)
            ComboFillDlg(hDlg, IDC_FX_SHADER, g_SkinShaderTypes);
        else
            ComboFillDlg(hDlg, IDC_FX_SHADER, g_ShaderTypes);
        ComboSelectData(hDlg, IDC_FX_SHADER, g_FxMat.shader);
        enable = 1;
        ret = 1;
        goto update;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            GetDlgItemText(hDlg, IDC_FX_PROJYAW, text, 10);
            g_FxMat.projyaw = atoi(text);
            GetDlgItemText(hDlg, IDC_FX_PROJPITCH, text, 10);
            g_FxMat.projpitch = atoi(text);
            g_EditMat = g_FxMat;
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        case IDC_FX_REFLECT:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                g_FxMat.reflecttype = ComboGetDataDlg(hDlg, IDC_FX_REFLECT);
                enable = 1;
                InvalidateRect(GetDlgItem(hDlg, IDC_FX_COLOR), NULL, TRUE);
            }
            ret = 1;
            break;
        case IDC_FX_ACTIONPLANE:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                g_FxMat.actionplane = ComboGetDataDlg(hDlg, IDC_FX_ACTIONPLANE);
                enable = 1;
            }
            ret = 1;
            break;
        case IDC_FX_PROJECTOR:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                g_FxMat.projector = ComboGetDataDlg(hDlg, IDC_FX_PROJECTOR);
                enable = 1;
            }
            ret = 1;
            break;
        case IDC_FX_SHADER:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                g_FxMat.shader = ComboGetDataDlg(hDlg, IDC_FX_SHADER);
                enable = 1;
            }
            ret = 1;
            break;
        case IDC_FX_COLOR:
            memset(&g_FxChooseColor, 0, sizeof(g_FxChooseColor));
            g_FxChooseColor.hwndOwner = NULL;
            g_FxChooseColor.rgbResult = RGB(g_FxMat.reflect[0], g_FxMat.reflect[1], g_FxMat.reflect[2]);
            g_FxChooseColor.lStructSize = sizeof(CHOOSECOLOR);
            g_FxChooseColor.Flags = CC_RGBINIT | CC_FULLOPEN | CC_ENABLETEMPLATE;
            g_FxChooseColor.lpCustColors = custom;
            g_FxChooseColor.hInstance = (HWND)g_hInstance;
            g_FxChooseColor.lpTemplateName = "MYCHOOSECOLOR";
            if (ChooseColor(&g_FxChooseColor)) {
                g_FxMat.reflect[0] = GetRValue(g_FxChooseColor.rgbResult);
                g_FxMat.reflect[1] = GetGValue(g_FxChooseColor.rgbResult);
                g_FxMat.reflect[2] = GetBValue(g_FxChooseColor.rgbResult);
                sprintf(text, "%i,%i,%i", g_FxMat.reflect[0], g_FxMat.reflect[1], g_FxMat.reflect[2]);
                SetDlgItemText(hDlg, IDC_FX_RGB, text);
                InvalidateRect(GetDlgItem(hDlg, IDC_FX_COLOR), NULL, TRUE);
            }
            return TRUE;
        }
        break;
    }

    if (!g_FxBusy && msg == WM_COMMAND && LOWORD(wParam) == IDC_FX_REFALPHA) {
        g_FxMat.reflectalpha = IsDlgButtonChecked(hDlg, IDC_FX_REFALPHA) == BST_CHECKED;
        ret = 1;
    }

update:
    g_FxBusy = 1;
    if (enable) {
        e = g_FxMat.reflecttype != 0;
        EnableWindow(GetDlgItem(hDlg, IDC_FX_COLOR), e);
        EnableWindow(GetDlgItem(hDlg, IDC_FX_REFALPHA), e);
        e = g_FxMat.projector != 0;
        EnableWindow(GetDlgItem(hDlg, IDC_FX_PROJYAW), e);
        EnableWindow(GetDlgItem(hDlg, IDC_FX_PROJPITCH), e);
        EnableWindow(GetDlgItem(hDlg, 0x497), e);
        EnableWindow(GetDlgItem(hDlg, 0x498), e);
        EnableWindow(GetDlgItem(hDlg, 0x499), e);
        EnableWindow(GetDlgItem(hDlg, 0x49a), e);
        SetDlgItemText(hDlg, IDC_FX_SHADERDESC, g_ShaderDescs[g_FxMat.shader]);
    }
    g_FxBusy = 0;
    return ret;
}

// The controls of EditMaterials (the others are in oedmatdlg.cpp).
#define IDC_EM_COLORTYPE    0x3ea
#define IDC_EM_ALPHATYPE    0x3eb
#define IDC_EM_BLENDING     0x3ef
#define IDC_EM_USEALPHA     0x3f0
#define IDC_EM_USEALPHA2    0x3f1
#define IDC_EM_ALPHAREFTXT  0x3fc
#define IDC_EM_PHYSICAL     0x3fd
#define IDC_EM_REFALPHA     0x421
#define IDC_EM_MAPU         0x44b
#define IDC_EM_MAPV         0x44c
#define IDC_EM_MAPU2        0x44d
#define IDC_EM_MAPV2        0x44e
#define IDC_EM_RGBGEN       0x452
#define IDC_EM_ALPHAGEN     0x453
#define IDC_EM_ADVANCED     0x454
#define IDC_EM_RGBBAR       0x455
#define IDC_EM_LIST         0x7d0
#define IDC_EM_PREVIEW      0x7d1
#define IDC_EM_ALPHAPCX     0x7d5
#define IDC_EM_ALPHAPCX2    0x7de
#define IDC_EM_ALPHATEST    0x7e0
#define IDC_EM_ALPHAREF     0x7e7
#define IDC_EM_NEW          0x7fc
#define IDC_EM_DELETE       0x7fd
#define IDC_EM_APPLY        0x800
#define IDC_EM_ALPHATYPE1   0x80a
#define IDC_EM_IMPORTPCX    0x815
#define EM_TIMER            0x1234

// A picture in memory (as in oedmatdlg.cpp).
struct IMAGEFILE {
    char name[0x10];                            // +0x00
    int size;                                   // +0x10, pixels
    unsigned int flags;                         // +0x14
    int wmask;                                  // +0x18
    int hmask;                                  // +0x1c
    short width;                                // +0x20
    short height;                               // +0x22
    short wbits;                                // +0x24
    short hbits;                                // +0x26
    unsigned char *data;                        // +0x28
};
struct TEXSEQ;
void AddTexSequence(MODEL *m, struct TEXSEQ *s, MATERIAL *tmpl);       // 0x422200 (oedconv.cpp)
void DeleteMaterial(MODEL *m, int i);                           // 0x422520 (oedconv.cpp)
void MaterialDlgWrite(HWND hDlg, MATERIAL *sel);                // 0x402e20 (oedmatdlg.cpp)
void MaterialPreview(HWND hDlg, IMAGEFILE *img, MATERIAL *sel); // 0x403750 (oedmatdlg.cpp)
void FreeImage(IMAGEFILE *img);                                 // 0x414ba0 (dxt.cpp)
void PreviewSetMaterial(MATERIAL *mat);                         // 0x407e70 (oedprev.cpp)
void PreviewDraw(HWND hwnd);                                    // 0x4082f0 (oedprev.cpp)
void ImportPcxDlg(HWND hwnd);                                   // 0x411530
extern char g_NewMatName[128];                  // 0x4bf118 (oedmodeless.cpp), the start of a TEXSEQ
extern int g_NewMatCancel;                      // 0x4bf228 (oedmodeless.cpp)

POINT g_MatPt;                                  // 0x4de1e8
int g_MatPass2;                                 // 0x4de1f0, the material has a second pass
RECT g_MatRect;                                 // 0x4de1f4
IMAGEFILE g_MatImage;                           // 0x4de204, the picture of the preview
int g_MatBusy;                                  // 0x4de230
int g_MatCur;                                   // 0x4de234, the selected line of the list
int g_MatSel;                                   // 0x4de238, its first pass
MODEL *g_MatModel;                              // 0x4de23c

#define MATCUR (&g_MatModel->mats[g_MatCur])
#define MATSEL (&g_MatModel->mats[g_MatSel])

// The list of the materials: the texture and the name of each pass.
#define EM_FILLLIST(hDlg) \
    for (i = 0; i < g_MatModel->nmats; i++) { \
        len = strlen(g_MatModel->mats[i].texture); \
        if (!len) \
            sprintf(text, " 1 %s", g_MatModel->mats[i].name); \
        else if (g_MatModel->mats[i].multitexture == 2) \
            sprintf(text, " 2 %s", g_MatModel->mats[i].name); \
        else \
            sprintf(text, "%s: 1 %s", g_MatModel->mats[i].texture, g_MatModel->mats[i].name); \
        SendMessage(GetDlgItem(hDlg, IDC_EM_LIST), LB_ADDSTRING, 0, (LPARAM)text); \
    }

// The functions of time of the selected material to the registers. Retail
// bug: the register of the v function of the second pass gets its u
// function (docs/RETAIL_BUGS.md).
#define EM_SETREGS() \
    m = MATSEL; \
    RegSet(RegFind(IDC_EM_RGBGEN), &m->rgbgen, sizeof(RGBGEN), 2); \
    RegSet(RegFind(IDC_EM_ALPHAGEN), &m->alphagen, sizeof(RGBGEN), 1); \
    RegSet(RegFind(IDC_EM_MAPU), &m->mapu, sizeof(RGBGEN), 1); \
    RegSet(RegFind(IDC_EM_MAPV), &m->mapv, sizeof(RGBGEN), 1); \
    RegSet(RegFind(IDC_EM_MAPU2), &m[1].mapu, sizeof(RGBGEN), 1); \
    RegSet(RegFind(IDC_EM_MAPV2), &m[1].mapu, sizeof(RGBGEN), 1)

// Edits a function of time of the selected material with the
// EditScalarGen dialog.
#define EM_EDITGEN(id, gen, ints) \
    g_EditGen = (gen); \
    GetWindowRect(GetDlgItem(hDlg, (id)), &g_MatRect); \
    g_DlgX = g_MatRect.left; \
    g_DlgY = g_MatRect.top; \
    g_EditGenInt = (ints); \
    g_EditGenAlpha = 0; \
    DialogBoxParam(g_hInstance, "EditScalarGen", hDlg, EditScalarGenDlgProc, 0); \
    (gen) = g_EditGen; \
    MaterialDlgWrite(hDlg, MATCUR); \
    MaterialWaves(MATSEL); \
    return TRUE

// 0x40ae70: the dialog EditMaterials: the materials of the current model.
BOOL CALLBACK EditMaterialsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char text[100];
    int tabs[6];
    DRAWITEMSTRUCT *dis;
    LOGBRUSH lb;
    RGBGEN *gen;
    HGDIOBJ pen, brush;
    COLORREF color;
    MATERIAL *m;
    int r0, g0, b0, r1, g1, b1;
    int dr, dg, db, ar, ag, ab;
    int w, x, x2, n;
    int on;
    int len;
    int i;

    tabs[0] = 0x48;
    tabs[1] = 0x50;
    tabs[2] = 0x58;
    tabs[3] = 0x60;
    tabs[4] = 0x68;
    tabs[5] = 0x70;
    switch (msg) {
    case WM_INITDIALOG:
        SetTimer(hDlg, EM_TIMER, 40, NULL);
        ComboFillDlg(hDlg, IDC_EM_COLORTYPE, g_ColorTypes);
        ComboFillDlg(hDlg, IDC_EM_ALPHATYPE, g_AlphaTypes);
        ComboFillDlg(hDlg, IDC_EM_BLENDING, g_BlendModes);
        ComboFillDlg(hDlg, IDC_EM_PHYSICAL, g_PhysicalTypes);
        SendDlgItemMessage(hDlg, IDC_EM_LIST, LB_SETTABSTOPS, 6, (LPARAM)tabs);
        g_MatModel = &g_Models[g_CurModel];
        EM_FILLLIST(hDlg);
        for (i = 0; g_CtrlRegPresets[i][0]; i++)
            AddCtrlRegName(g_CtrlRegPresets[i]);
        // Retail bug: the registers of the selected material only, once
        // for each material.
        for (i = 0; i < g_MatModel->nmats; i++) {
            if (MATSEL->alphagen.style > 0x70)
                AddCtrlRegName(MATSEL->alphagen.ctrlreg);
            if (MATSEL->rgbgen.style > 0x70)
                AddCtrlRegName(MATSEL->rgbgen.ctrlreg);
            if (MATSEL->mapu.style > 0x70)
                AddCtrlRegName(MATSEL->mapu.ctrlreg);
            if (MATSEL->mapv.style > 0x70)
                AddCtrlRegName(MATSEL->mapv.ctrlreg);
        }
        if (g_MatCur > g_MatModel->nmats) {
            g_MatCur = 0;
            g_MatSel = 0;
        }
        SendMessage(GetDlgItem(hDlg, IDC_EM_LIST), LB_SETCURSEL, g_MatCur, 0);
        g_MatBusy = 1;
        PreviewSetMaterial(MATCUR);
        MaterialPreview(hDlg, &g_MatImage, MATCUR);
        MaterialDlgWrite(hDlg, MATCUR);
        MaterialDlgEnable(hDlg, MATCUR);
        on = MATCUR->multitexture == 1;
        MaterialDlgEnableMain(hDlg, MATSEL, on);
        MaterialDlgEnablePhys(hDlg, MATSEL, g_MatModel->polycollision ? on : 0);
        RegFreeAll();
        RegAdd(hDlg, IDC_EM_RGBGEN, NULL, 0);
        RegAdd(hDlg, IDC_EM_ALPHAGEN, NULL, 0);
        RegAdd(hDlg, IDC_EM_MAPU, NULL, 0);
        RegAdd(hDlg, IDC_EM_MAPV, NULL, 0);
        RegAdd(hDlg, IDC_EM_MAPU2, NULL, 0);
        RegAdd(hDlg, IDC_EM_MAPV2, NULL, 0);
        EM_SETREGS();
        g_MatBusy = 0;
        return TRUE;
    case WM_DESTROY:
        KillTimer(hDlg, EM_TIMER);
        return TRUE;
    case WM_DRAWITEM:
        dis = (DRAWITEMSTRUCT *)lParam;
        if (dis->CtlID == IDC_EM_PREVIEW) {
            PreviewDraw(GetDlgItem(hDlg, IDC_EM_PREVIEW));
            FrameRect(dis->hDC, &dis->rcItem, (HBRUSH)GetStockObject(BLACK_BRUSH));
            return TRUE;
        }
        lb.lbStyle = BS_SOLID;
        lb.lbColor = 0xff;
        lb.lbHatch = 0;
        if (wParam != IDC_EM_RGBBAR)
            return FALSE;
        gen = &MATSEL->rgbgen;
        if (!gen->style)
            return FALSE;
        r0 = r1 = gen->start[0];
        g0 = g1 = gen->start[1];
        b0 = b1 = gen->start[2];
        if (gen->style != 0x18) {
            r1 = gen->end[0];
            g1 = gen->end[1];
            b1 = gen->end[2];
        }
        w = dis->rcItem.right - dis->rcItem.left;
        x = 0;
        ab = 0;
        ag = 0;
        ar = 0;
        db = b1 - b0;
        dg = g1 - g0;
        dr = r1 - r0;
        for (n = 17; n; n--) {
            color = RGB((ar >> 4) + r0, (ag >> 4) + g0, (ab >> 4) + b0);
            pen = SelectObject(dis->hDC, CreatePen(PS_SOLID, 1, color));
            lb.lbColor = color;
            brush = SelectObject(dis->hDC, CreateBrushIndirect(&lb));
            x2 = x + w;
            Rectangle(dis->hDC, dis->rcItem.left + x / 17, dis->rcItem.top,
                dis->rcItem.right + x2 / 17, dis->rcItem.bottom);
            DeleteObject(SelectObject(dis->hDC, pen));
            DeleteObject(SelectObject(dis->hDC, brush));
            ar += dr;
            ag += dg;
            ab += db;
            x = x2;
        }
        return TRUE;
    case WM_TIMER:
        if (wParam == EM_TIMER)
            PreviewDraw(GetDlgItem(hDlg, IDC_EM_PREVIEW));
        return TRUE;
    case WM_RBUTTONUP:
        g_MatPt.x = LOWORD(lParam);
        g_MatPt.y = HIWORD(lParam);
        ClientToScreen(hDlg, &g_MatPt);
        RegMenu(hDlg, g_MatPt.x, g_MatPt.y, 0, NULL);
        return TRUE;
    case WM_USER + 0x20:
        MaterialDlgWrite(hDlg, MATCUR);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            MaterialDlgRead(hDlg, MATCUR);
            FreeImage(&g_MatImage);
            RegFreeAll();
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_EM_COLORTYPE:
            if (HIWORD(wParam) != CBN_SELCHANGE)
                return TRUE;
            MATSEL->colortype = ComboGetDataDlg(hDlg, IDC_EM_COLORTYPE);
            PreviewSetMaterial(MATCUR);
            MaterialPreview(hDlg, &g_MatImage, MATCUR);
            return TRUE;
        case IDC_EM_ALPHATYPE:
            if (HIWORD(wParam) != CBN_SELCHANGE)
                return TRUE;
            MATSEL->alphatype = ComboGetDataDlg(hDlg, IDC_EM_ALPHATYPE);
            EnableWindow(GetDlgItem(hDlg, IDC_EM_ALPHATYPE1), MATSEL->alphatype == 1 ? 1 : 0);
            PreviewSetMaterial(MATCUR);
            MaterialPreview(hDlg, &g_MatImage, MATCUR);
            MaterialWaves(MATSEL);
            return TRUE;
        case IDC_EM_BLENDING:
            if (HIWORD(wParam) != CBN_SELCHANGE)
                return TRUE;
            MATSEL->blending = ComboGetDataDlg(hDlg, IDC_EM_BLENDING);
            PreviewSetMaterial(MATCUR);
            return TRUE;
        case IDC_EM_USEALPHA:
            if (IsDlgButtonChecked(hDlg, IDC_EM_USEALPHA) == BST_CHECKED) {
                EnableWindow(GetDlgItem(hDlg, IDC_EM_ALPHAPCX), TRUE);
                m = MATSEL;
                m->alphapcx = 1;
                if ((m->multitexture & 1) && !m->alphatype && m->blending == 1) {
                    ComboSelectData(hDlg, IDC_EM_ALPHATYPE, 2);
                    MATSEL->alphatype = 2;
                    ComboSelectData(hDlg, IDC_EM_BLENDING, 2);
                    MATSEL->blending = 2;
                }
            } else {
                EnableWindow(GetDlgItem(hDlg, IDC_EM_ALPHAPCX), FALSE);
                MATSEL->alphapcx = 0;
            }
            PreviewSetMaterial(MATCUR);
            MaterialPreview(hDlg, &g_MatImage, MATCUR);
            return TRUE;
        case IDC_EM_USEALPHA2:
            if (MATSEL[1].multitexture & 2) {
                if (IsDlgButtonChecked(hDlg, IDC_EM_USEALPHA2) == BST_CHECKED) {
                    EnableWindow(GetDlgItem(hDlg, IDC_EM_ALPHAPCX2), TRUE);
                    MATSEL[1].alphapcx = 1;
                } else {
                    EnableWindow(GetDlgItem(hDlg, IDC_EM_ALPHAPCX2), FALSE);
                    MATSEL[1].alphapcx = 0;
                }
            }
            PreviewSetMaterial(MATCUR);
            MaterialPreview(hDlg, &g_MatImage, MATCUR);
            return TRUE;
        case IDC_EM_PHYSICAL:
            if (HIWORD(wParam) != CBN_SELCHANGE)
                return TRUE;
            MATSEL->physical &= ~0x70e0f;
            MATSEL->physical |= ComboGetDataDlg(hDlg, IDC_EM_PHYSICAL);
            return TRUE;
        case IDC_EM_REFALPHA:
            if (IsDlgButtonChecked(hDlg, IDC_EM_REFALPHA) == BST_CHECKED)
                MATSEL->reflectalpha = 1;
            else
                MATSEL->reflectalpha = 0;
            return TRUE;
        case IDC_EM_MAPU:
            EM_EDITGEN(IDC_EM_MAPU, MATSEL->mapu, 0);
        case IDC_EM_MAPV:
            EM_EDITGEN(IDC_EM_MAPV, MATSEL->mapv, 0);
        case IDC_EM_MAPU2:
            EM_EDITGEN(IDC_EM_MAPU2, MATSEL[1].mapu, 0);
        case IDC_EM_MAPV2:
            EM_EDITGEN(IDC_EM_MAPV2, MATSEL[1].mapv, 0);
        case IDC_EM_ALPHAGEN:
            EM_EDITGEN(IDC_EM_ALPHAGEN, *(FUNCGEN *)&MATSEL->alphagen, 1);
        case IDC_EM_RGBGEN:
            GetWindowRect(GetDlgItem(hDlg, IDC_EM_RGBGEN), &g_MatRect);
            g_RgbDlgX = g_MatRect.left;
            g_RgbDlgY = g_MatRect.top;
            g_EditRgbGen = MATSEL->rgbgen;
            DialogBoxParam(g_hInstance, "EditRgbGen", hDlg, EditRgbGenDlgProc, 0);
            MATSEL->rgbgen = g_EditRgbGen;
            MaterialDlgWrite(hDlg, MATCUR);
            InvalidateRect(GetDlgItem(hDlg, IDC_EM_RGBBAR), NULL, TRUE);
            MaterialWaves(MATSEL);
            return TRUE;
        case IDC_EM_ADVANCED:
            GetWindowRect(GetDlgItem(hDlg, IDC_EM_ADVANCED), &g_MatRect);
            g_PageX = g_MatRect.left;
            g_PageY = g_MatRect.bottom;
            g_EditMat = *MATSEL;
            DialogBoxParam(g_hInstance, "EditMaterialAdvanced", hDlg, MaterialFxDlgProc, 0);
            *MATSEL = g_EditMat;
            MaterialDlgWrite(hDlg, MATCUR);
            return TRUE;
        case IDC_EM_ALPHATEST:
            if (IsDlgButtonChecked(hDlg, IDC_EM_ALPHATEST) == BST_CHECKED) {
                EnableWindow(GetDlgItem(hDlg, IDC_EM_ALPHAREF), TRUE);
                EnableWindow(GetDlgItem(hDlg, IDC_EM_ALPHAREFTXT), TRUE);
                sprintf(text, "%i", MATSEL->alphatest);
                SetWindowText(GetDlgItem(hDlg, IDC_EM_ALPHAREF), text);
                MATSEL->render |= MR_ALPHATEST;
            } else {
                EnableWindow(GetDlgItem(hDlg, IDC_EM_ALPHAREF), FALSE);
                EnableWindow(GetDlgItem(hDlg, IDC_EM_ALPHAREFTXT), FALSE);
                SetWindowText(GetDlgItem(hDlg, IDC_EM_ALPHAREF), "");
                MATSEL->render &= ~MR_ALPHATEST;
            }
            if (!g_MatBusy)
                PreviewSetMaterial(MATCUR);
            return TRUE;
        case IDC_EM_LIST:
            if (HIWORD(wParam) == LBN_SELCHANGE) {
                if (!g_MatBusy)
                    MaterialDlgRead(hDlg, MATCUR);
                else
                    g_MatBusy = 0;
                g_MatCur = SendMessage(GetDlgItem(hDlg, IDC_EM_LIST), LB_GETCURSEL, 0, 0);
                g_MatSel = (MATCUR->multitexture & 2) ? g_MatCur - 1 : g_MatCur;
                g_MatPass2 = MATSEL->multitexture && (MATSEL[1].multitexture & 2);
                MaterialPreview(hDlg, &g_MatImage, MATCUR);
                PreviewSetMaterial(MATCUR);
                MaterialDlgWrite(hDlg, MATCUR);
                MaterialDlgEnable(hDlg, MATCUR);
                on = MATCUR->multitexture == 1;
                MaterialDlgEnableMain(hDlg, MATSEL, on);
                MaterialDlgEnablePhys(hDlg, MATSEL, g_MatModel->polycollision ? on : 0);
                EM_SETREGS();
                InvalidateRect(GetDlgItem(hDlg, IDC_EM_RGBBAR), NULL, TRUE);
                return TRUE;
            }
            if (g_MatBusy) {
                PreviewSetMaterial(MATCUR);
                MaterialPreview(hDlg, &g_MatImage, MATCUR);
                MaterialDlgWrite(hDlg, MATCUR);
                MaterialDlgEnable(hDlg, MATCUR);
                on = MATCUR->multitexture == 1;
                MaterialDlgEnableMain(hDlg, MATSEL, on);
                MaterialDlgEnablePhys(hDlg, MATSEL, g_MatModel->polycollision ? on : 0);
                g_MatBusy = 0;
            }
            return TRUE;
        case IDC_EM_NEW:
            DialogBoxParam(g_hInstance, "NewMaterials", hDlg, NewMaterialsDlgProc, 0);
            if (g_NewMatCancel)
                return TRUE;
            MaterialDlgRead(hDlg, MATCUR);
            AddTexSequence(g_MatModel, (struct TEXSEQ *)g_NewMatName, MATCUR);
            SendMessage(GetDlgItem(hDlg, IDC_EM_LIST), LB_RESETCONTENT, 0, 0);
            EM_FILLLIST(hDlg);
            SendMessage(GetDlgItem(hDlg, IDC_EM_LIST), LB_SETCURSEL, 0, 0);
            g_MatCur = 0;
            g_MatBusy = 1;
            PreviewSetMaterial(MATCUR);
            MaterialPreview(hDlg, &g_MatImage, MATCUR);
            MaterialDlgWrite(hDlg, MATCUR);
            MaterialDlgEnable(hDlg, MATCUR);
            g_MatBusy = 0;
            return TRUE;
        case IDC_EM_DELETE:
            if (MessageBox(hDlg, "Whoa!?  You sure you want to delete this material?", "Delete",
                    MB_YESNO | MB_ICONQUESTION) == IDNO)
                return TRUE;
            MaterialDlgRead(hDlg, MATCUR);
            DeleteMaterial(g_MatModel, g_MatCur);
            SendMessage(GetDlgItem(hDlg, IDC_EM_LIST), LB_RESETCONTENT, 0, 0);
            EM_FILLLIST(hDlg);
            if (g_MatCur >= g_MatModel->nmats)
                g_MatCur = g_MatModel->nmats - 1;
            SendMessage(GetDlgItem(hDlg, IDC_EM_LIST), LB_SETCURSEL, g_MatCur, 0);
            g_MatBusy = 1;
            PreviewSetMaterial(MATCUR);
            MaterialPreview(hDlg, &g_MatImage, MATCUR);
            MaterialDlgWrite(hDlg, MATCUR);
            g_MatBusy = 0;
            return TRUE;
        case IDC_EM_APPLY:
            MaterialDlgRead(hDlg, MATCUR);
            PreviewSetMaterial(MATCUR);
            return TRUE;
        case IDC_EM_IMPORTPCX:
            ImportPcxDlg(g_hFrameWnd);
            return TRUE;
        case 40071:
            RegSaveSelected();
            MaterialDlgWrite(hDlg, MATCUR);
            PreviewSetMaterial(MATCUR);
            return TRUE;
        case 40072:
            RegRestoreSelected();
            MaterialDlgWrite(hDlg, MATCUR);
            PreviewSetMaterial(MATCUR);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

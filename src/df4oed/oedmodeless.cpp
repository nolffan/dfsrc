// oedmodeless.cpp -- the object editor: the modeless dialogs and the
// registers of a dialog.
// Reconstructed for dfsrc from df4oed.exe (0x4077c0..). The name of the
// file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <commctrl.h>
#include "oed.h"

#pragma auto_inline(off)
#pragma optimize("p", on)

// d = 16.16 of a part 0..1.
#define SETFIX16(d, v) \
    if ((v) < 0.0f) (d) = 0; else if ((v) <= 1.0f) (d) = (int)((v) * 65536.0f); else (d) = 0x10000

#define IDC_CTRL_REG0           1191
#define IDC_CTRL_SLIDER0        1192
#define IDC_CTRL_REG1           1193
#define IDC_CTRL_SLIDER1        1194
#define IDC_CTRL_REG2           1195
#define IDC_CTRL_SLIDER2        1196
#define IDC_CTRL_REG3           1197
#define IDC_CTRL_SLIDER3        1198

HWND g_hCtrlTestDlg;                            // 0x10fe308
char g_CtrlTestText[256];                       // 0x4d12d8
int g_CtrlTestReg[4];                           // 0x4d13d8
float g_CtrlTestValue[4];                       // 0x4d13e8

// 0x405ff0: adds a name to g_CtrlRegList if it is not there.
void AddCtrlRegName(char *name)
{
    int i;

    if (!*name)
        return;
    for (i = 0; i < g_CtrlRegCount; i++)
        if (!_stricmp(name, g_CtrlRegList[i]))
            return;
    strcpy(g_CtrlRegList[g_CtrlRegCount], name);
    g_CtrlRegCount++;
}

#define IDC_NEWMAT_NAME         4000
#define IDC_NEWMAT_REPEAT       4001
#define IDC_NEWMAT_NUMBERS      4002
#define IDC_NEWMAT_LETTERS      4003
#define IDC_NEWMAT_DESC         4004
#define IDC_NEWMAT_START        4006
#define IDC_NEWMAT_PCX          4007
#define IDC_NEWMAT_TGA          4008
#define IDC_NEWMAT_NOTE         1009

char g_NewMatName[128];                         // 0x4bf118
char g_NewMatDesc[128];                         // 0x4bf198
int g_NewMatRepeat;                             // 0x4bf218
int g_NewMatLetters;                            // 0x4bf21c, 1: the start value is a letter
int g_NewMatTga;                                // 0x4bf220, 1: .tga, 0: .pcx
int g_NewMatStart;                              // 0x4bf224
int g_NewMatCancel;                             // 0x4bf228

// 0x407100: the New Material(s) dialog (NEWMATERIALS).
BOOL CALLBACK NewMaterialsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char text[20];

    switch (msg) {
    case WM_INITDIALOG:
        SetDlgItemText(hDlg, IDC_NEWMAT_NAME, g_NewMatName);
        SetDlgItemText(hDlg, IDC_NEWMAT_DESC, g_NewMatDesc);
        sprintf(text, "%i", g_NewMatRepeat);
        SetDlgItemText(hDlg, IDC_NEWMAT_REPEAT, text);
        CheckRadioButton(hDlg, IDC_NEWMAT_NUMBERS, IDC_NEWMAT_LETTERS, IDC_NEWMAT_NUMBERS + g_NewMatLetters);
        CheckRadioButton(hDlg, IDC_NEWMAT_PCX, IDC_NEWMAT_TGA, IDC_NEWMAT_PCX + g_NewMatTga);
        if (g_NewMatLetters)
            sprintf(text, "%c", g_NewMatStart + 'A');
        else
            sprintf(text, "%i", g_NewMatStart);
        SetDlgItemText(hDlg, IDC_NEWMAT_START, text);
        SetDlgItemText(hDlg, IDC_NEWMAT_NOTE,
            "NOTE: If \"Repeat x\" is 0, the Material Name will be added as is.  However, if the repeat value is more than 1, then a number/letter will automatically be added to the Material Name and Description for each new material, starting from the value in Start Value.");
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            GetDlgItemText(hDlg, IDC_NEWMAT_NAME, g_NewMatName, 18);
            GetDlgItemText(hDlg, IDC_NEWMAT_DESC, g_NewMatDesc, 32);
            GetDlgItemText(hDlg, IDC_NEWMAT_REPEAT, text, 18);
            g_NewMatRepeat = atol(text);
            if (g_NewMatRepeat > 0) {
                if (g_NewMatLetters) {
                    GetDlgItemText(hDlg, IDC_NEWMAT_START, text, 2);
                    g_NewMatStart = text[0] - 'A';
                } else {
                    g_NewMatStart = GetDlgItemInt(hDlg, IDC_NEWMAT_START, NULL, FALSE);
                }
            }
            g_NewMatCancel = 0;
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            g_NewMatCancel = 1;
            EndDialog(hDlg, 0);
            return TRUE;
        case IDC_NEWMAT_NUMBERS:
            g_NewMatLetters = 0;
            CheckRadioButton(hDlg, IDC_NEWMAT_NUMBERS, IDC_NEWMAT_LETTERS, IDC_NEWMAT_NUMBERS);
            sprintf(text, "%i", g_NewMatStart);
            SetDlgItemText(hDlg, IDC_NEWMAT_START, text);
            return TRUE;
        case IDC_NEWMAT_LETTERS:
            g_NewMatLetters = 1;
            CheckRadioButton(hDlg, IDC_NEWMAT_NUMBERS, IDC_NEWMAT_LETTERS, IDC_NEWMAT_LETTERS);
            sprintf(text, "%c", g_NewMatStart + 'A');
            SetDlgItemText(hDlg, IDC_NEWMAT_START, text);
            return TRUE;
        case IDC_NEWMAT_PCX:
            g_NewMatTga = 0;
            CheckRadioButton(hDlg, IDC_NEWMAT_PCX, IDC_NEWMAT_TGA, IDC_NEWMAT_PCX);
            return TRUE;
        case IDC_NEWMAT_TGA:
            g_NewMatTga = 1;
            CheckRadioButton(hDlg, IDC_NEWMAT_PCX, IDC_NEWMAT_TGA, IDC_NEWMAT_TGA);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

#define IDC_INFO_NAME           4100
#define IDC_INFO_OBJECTS        4102
#define IDC_INFO_MATERIALS      4103
#define IDC_INFO_ATTACH         4104
#define IDC_INFO_OBJLIST        4105
#define IDC_INFO_MATLIST        4106
#define IDC_INFO_ATTLIST        4107
#define IDC_INFO_VERTS          4108
#define IDC_INFO_POLYS          4109
#define IDC_INFO_SAVE           4110
#define IDC_INFO_CENTERS        4111
#define IDC_INFO_CENLIST        4112

// 0x407430: the information dialog of the current model.
BOOL CALLBACK ModelInfoDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char text[120];
    MODEL *m;
    OEDOBJECT *o;
    OEDVERT *v;
    int verts, polys, stretchy;
    int nv, np;
    int i, j;

    switch (msg) {
    case WM_INITDIALOG:
        sprintf(text, "Graphic Object Name: %s", g_Models[g_CurModel].name);
        SetDlgItemText(hDlg, IDC_INFO_NAME, text);
        m = &g_Models[g_CurModel];
        sprintf(text, "Objects (%i)", m->nobjects);
        SetDlgItemText(hDlg, IDC_INFO_OBJECTS, text);
        sprintf(text, "Materials (%i)", m->nmats);
        SetDlgItemText(hDlg, IDC_INFO_MATERIALS, text);
        sprintf(text, "Attachment Points (%i)", m->nattach);
        SetDlgItemText(hDlg, IDC_INFO_ATTACH, text);
        sprintf(text, "Center Points (%i)", m->ncenters);
        SetDlgItemText(hDlg, IDC_INFO_CENTERS, text);
        polys = 0;
        verts = 0;
        for (i = 0; i < m->nobjects; i++) {
            nv = m->objects[i].nverts;
            np = m->objects[i].npolys;
            sprintf(text, "%s %5i %5i", m->objects[i].name, nv, np);
            SendMessage(GetDlgItem(hDlg, IDC_INFO_OBJLIST), LB_ADDSTRING, 0, (LPARAM)text);
            verts += nv;
            polys += np;
        }
        stretchy = 0;
        for (i = 0; i < m->nobjects; i++) {
            o = &m->objects[i];
            v = o->verts;
            for (j = 0; j < o->nverts; j++, v++)
                if (v->bone0 != i || v->bone1 != i)
                    stretchy++;
        }
        for (i = 0; i < m->nmats; i++)
            SendMessage(GetDlgItem(hDlg, IDC_INFO_MATLIST), LB_ADDSTRING, 0, (LPARAM)m->mats[i].name);
        for (i = 0; i < m->nattach; i++)
            SendMessage(GetDlgItem(hDlg, IDC_INFO_ATTLIST), LB_ADDSTRING, 0, (LPARAM)m->attach[i].name);
        for (i = 0; i < m->ncenters; i++)
            SendMessage(GetDlgItem(hDlg, IDC_INFO_CENLIST), LB_ADDSTRING, 0, (LPARAM)m->centers[i].name);
        if (stretchy)
            sprintf(text, "Total Vertices: %i, (%i stretchy)", verts, stretchy);
        else
            sprintf(text, "Total Vertices: %i", verts);
        SetDlgItemText(hDlg, IDC_INFO_VERTS, text);
        sprintf(text, "Total Polys: %i", polys);
        SetDlgItemText(hDlg, IDC_INFO_POLYS, text);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_INFO_SAVE:
            SaveModelInfo(hDlg, &g_Models[g_CurModel]);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// 0x4077c0
void OpenDestroyDlg(void)
{
    if (!g_hDestroyDlg)
        g_hDestroyDlg = CreateDialogParam(g_hInstance, "OBJDESTROY", g_hFrameWnd, DestroyDlgProc, 0);
}

// 0x407da0
void OpenResultsDlg(void)
{
    if (!g_hResultsDlg)
        g_hResultsDlg = CreateDialogParam(g_hInstance, "RESULTS", g_hFrameWnd, ResultsDlgProc, 0);
}

// 0x407dd0: makes a control of a dialog a register of the value data.
REGCTRL *RegAdd(HWND hDlg, int id, void *data, int size)
{
    REGCTRL *r;
    HWND hwnd;

    r = &g_Regs[g_RegCount++];
    hwnd = GetDlgItem(hDlg, id);
    r->parent = hDlg;
    r->id = id;
    r->hwnd = hwnd;
    r->data = data;
    r->size = size;
    r->type = 0;
    r->saved = NULL;
    r->oldproc = (WNDPROC)SetWindowLong(hwnd, GWL_WNDPROC, (LONG)RegWndProc);
    SetWindowLong(hwnd, GWL_USERDATA, (LONG)r);
    GetWindowRect(hwnd, &r->client);
    r->frame.left = 0;
    r->frame.top = 0;
    r->frame.right = r->client.right - r->client.left;
    r->frame.bottom = r->client.bottom - r->client.top;
    r->selected = 0;
    return r;
}

// 0x4077f0: the Test Control Registers dialog (CTRLREGTEST): four
// registers, each with a slider 0..1.
BOOL CALLBACK CtrlTestDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int sliders[4];
    BOOL changed;
    volatile BOOL ret;          // (retail keeps it in memory)
    char *name;
    int i;

    changed = FALSE;
    sliders[0] = IDC_CTRL_SLIDER0;
    sliders[1] = IDC_CTRL_SLIDER1;
    sliders[2] = IDC_CTRL_SLIDER2;
    sliders[3] = IDC_CTRL_SLIDER3;
    ret = FALSE;
    switch (msg) {
    case WM_INITDIALOG:
        for (name = g_CtrlRegPresets[0]; *name; name += 256)
            AddCtrlRegName(name);
        SendMessage(GetDlgItem(hDlg, IDC_CTRL_REG0), CB_RESETCONTENT, 0, 0);
        SendMessage(GetDlgItem(hDlg, IDC_CTRL_REG1), CB_RESETCONTENT, 0, 0);
        SendMessage(GetDlgItem(hDlg, IDC_CTRL_REG2), CB_RESETCONTENT, 0, 0);
        SendMessage(GetDlgItem(hDlg, IDC_CTRL_REG3), CB_RESETCONTENT, 0, 0);
        for (i = 0; i < g_CtrlRegCount; i++) {
            SendMessage(GetDlgItem(hDlg, IDC_CTRL_REG0), CB_ADDSTRING, 0, (LPARAM)g_CtrlRegList[i]);
            SendMessage(GetDlgItem(hDlg, IDC_CTRL_REG1), CB_ADDSTRING, 0, (LPARAM)g_CtrlRegList[i]);
            SendMessage(GetDlgItem(hDlg, IDC_CTRL_REG2), CB_ADDSTRING, 0, (LPARAM)g_CtrlRegList[i]);
            SendMessage(GetDlgItem(hDlg, IDC_CTRL_REG3), CB_ADDSTRING, 0, (LPARAM)g_CtrlRegList[i]);
        }
        SendDlgItemMessage(hDlg, IDC_CTRL_SLIDER0, TBM_SETRANGE, TRUE, MAKELONG(0, 256));
        SendDlgItemMessage(hDlg, IDC_CTRL_SLIDER0, TBM_SETTICFREQ, 64, 0);
        SendDlgItemMessage(hDlg, IDC_CTRL_SLIDER1, TBM_SETRANGE, TRUE, MAKELONG(0, 256));
        SendDlgItemMessage(hDlg, IDC_CTRL_SLIDER1, TBM_SETTICFREQ, 64, 0);
        SendDlgItemMessage(hDlg, IDC_CTRL_SLIDER2, TBM_SETRANGE, TRUE, MAKELONG(0, 256));
        SendDlgItemMessage(hDlg, IDC_CTRL_SLIDER2, TBM_SETTICFREQ, 64, 0);
        SendDlgItemMessage(hDlg, IDC_CTRL_SLIDER3, TBM_SETRANGE, TRUE, MAKELONG(0, 256));
        SendDlgItemMessage(hDlg, IDC_CTRL_SLIDER3, TBM_SETTICFREQ, 64, 0);
        return ret;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            DestroyWindow(hDlg);
            g_hCtrlTestDlg = NULL;
            return TRUE;
        case IDC_CTRL_REG0:
            GetDlgItemText(hDlg, IDC_CTRL_REG0, g_CtrlTestText, 64);
            g_CtrlTestReg[0] = FindCtrlReg(g_CtrlTestText);
            ret = TRUE;
            return ret;
        case IDC_CTRL_REG1:
            GetDlgItemText(hDlg, IDC_CTRL_REG1, g_CtrlTestText, 64);
            g_CtrlTestReg[1] = FindCtrlReg(g_CtrlTestText);
            ret = TRUE;
            return ret;
        case IDC_CTRL_REG2:
            GetDlgItemText(hDlg, IDC_CTRL_REG2, g_CtrlTestText, 64);
            g_CtrlTestReg[2] = FindCtrlReg(g_CtrlTestText);
            ret = TRUE;
            return ret;
        case IDC_CTRL_REG3:
            GetDlgItemText(hDlg, IDC_CTRL_REG3, g_CtrlTestText, 64);
            g_CtrlTestReg[3] = FindCtrlReg(g_CtrlTestText);
            ret = TRUE;
            return ret;
        }
        return ret;

    case WM_HSCROLL:
        if ((HWND)lParam == GetDlgItem(hDlg, IDC_CTRL_SLIDER0))
            i = 0;
        else if ((HWND)lParam == GetDlgItem(hDlg, IDC_CTRL_SLIDER1))
            i = 1;
        else if ((HWND)lParam == GetDlgItem(hDlg, IDC_CTRL_SLIDER2))
            i = 2;
        else if ((HWND)lParam == GetDlgItem(hDlg, IDC_CTRL_SLIDER3))
            i = 3;
        else
            goto done;
        g_CtrlTestValue[i] = (float)SendDlgItemMessage(hDlg, sliders[i], TBM_GETPOS, 0, 0) * (1.0f / 256.0f);
        changed = TRUE;
        break;
    default:
        return ret;
    }
done:
    ret = TRUE;
    if (changed) {
        SETFIX16(g_CtrlRegs[g_CtrlTestReg[0]], g_CtrlTestValue[0]);
        SETFIX16(g_CtrlRegs[g_CtrlTestReg[1]], g_CtrlTestValue[1]);
        SETFIX16(g_CtrlRegs[g_CtrlTestReg[2]], g_CtrlTestValue[2]);
        SETFIX16(g_CtrlRegs[g_CtrlTestReg[3]], g_CtrlTestValue[3]);
    }
    return ret;
}

// 0x40ae40
void OpenCtrlTestDlg(void)
{
    if (!g_hCtrlTestDlg)
        g_hCtrlTestDlg = CreateDialogParam(g_hInstance, "CTRLREGTEST", g_hFrameWnd, CtrlTestDlgProc, 0);
}

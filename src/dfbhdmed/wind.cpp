// wind.cpp -- the tables of the waves (a copy of the game's rstream1.cpp
// CWaveTables), a filter of 32-bit pixels in MMX, and the dialog of the
// winds of the mission.
// Reconstructed for dfsrc from dfbhdmed.exe (0x451970..0x4523d0).

#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// The text of a key of a section of the texts (textbin.c, another range).
extern "C" char *textbin_Find(char *section, char *key);  // 0x444c60

// The documents (missions) of the editor (other ranges).
extern "C" char g_38a25a0[][0x1951ec8];                 // 0x38a25a0
extern "C" int g_849833c;                               // 0x849833c: the current document

// 0x451970: make the pixels (32 bits, w * h) half as bright and invert
// them with 0x7f in the alpha byte (MMX).
extern "C" void ShadePixels(void *p, int w, int h)
{
    __asm {
        pushad
        mov esi, p
        mov ecx, w
        mov eax, h
        mov ebp, 0x7f000000
        movd mm7, ebp
        movd mm6, ebp
        mul ecx
        punpcklbw mm7, mm7
        mov ecx, eax
    next:
        movd mm4, [esi]
        punpcklbw mm4, mm4
        psrlw mm4, 1
        movq mm5, mm4
        punpckhwd mm5, mm5
        punpckhdq mm5, mm5
        por mm5, mm7
        pmulhw mm4, mm5
        psrlw mm4, 7
        packuswb mm4, mm4
        pxor mm4, mm6
        movd [esi], mm4
        add esi, 4
        dec ecx
        jnz next
        popad
        emms
    }
}

// The tables of the waves (0xb00 bytes): its constructor makes them.
class CWaveTables {
public:
    unsigned char table[11][0x100];
    CWaveTables();                                              // 0x451a00
    ~CWaveTables() {}
};

CWaveTables g_WaveTables;                                       // 0x5c1368

// near: VC6 makes an induction variable for (0xff - i) * 2 (see the
// note of the game's copy, rstream1.cpp 0x536b20); it takes ebp, thus
// `this` is not in ebp as in retail.
// 0x451a00: the tables of the waves of 256 steps: 0 square, 1 sine,
// 2 cosine, 3 triangle, 4 and 5 saws, 6 smoothed noise, 7 half sine, 8 a
// short pulse, 9 a sine modulated by a sine.
CWaveTables::CWaveTables()
{
    int i;
    int r[256];
    int t[256];

    for (i = 0; i < 256; i++) {
        double a = i * 0.024543692606171875;
        table[0][i] = i < 0x80 ? 0xff : 0;
        table[1][i] = (int)((sin(a) + 1.0) * 127.5);
        table[2][i] = (int)((cos(a) + 1.0) * 127.5);
        table[3][i] = i < 0x80 ? i * 2 : (0xff - i) * 2;
        table[4][i] = i;
        table[5][i] = 0xff - i;
        table[7][i] = i < 0x80 ? (unsigned char)(int)(sin(a) * 255.0) : 0;
        table[8][i] = i < 0x40 ? (unsigned char)(int)(sin(i * 0.04908738521234375) * 255.0) : 0;
        table[9][i] = (int)((sin(i * 0.012271846303085938) * sin(i * 0.17180584824320314) + 1.0) * 127.5);
    }
    for (i = 0; i < 256; i++)
        r[i] = rand() & 0xfff;
    for (i = 0; i < 256; i += 2)
        r[i] = (r[(i - 1) & 0xff] + r[(i + 1) & 0xff]) >> 1;
    for (i = 0; i < 256; i++)
        t[i] = r[(i - 1) & 0xff] + r[i & 0xff] * 2 + r[(i + 1) & 0xff];
    for (i = 0; i < 256; i++)
        r[i] = t[(i - 1) & 0xff] + t[i & 0xff] * 2 + t[(i + 1) & 0xff];
    for (i = 0; i < 256; i++)
        table[6][i] = r[i] >> 8;
}

// A wind of the mission (0x2c bytes): a list in the document.
typedef struct WIND {
    char name[0x16];            // 0x00
    char _pad16[2];
    long start;                 // 0x18
    long end;                   // 0x1c
    short dir;                  // 0x20: 0..255 (360 degrees)
    short speed;                // 0x22
    int f24;                    // 0x24
    struct WIND *next;          // 0x28
} WIND;

#define DOC_WINDS(d) (*(WIND **)((d) + 0x194f914))
#define DOC_NWINDS(d) (*(int *)((d) + 0x194f918))

// The controls of the dialog of the winds.
#define IDC_WIND_START 0x3e8
#define IDC_WIND_NAME 0x3e9
#define IDC_WIND_DIR 0x3ea
#define IDC_WIND_END 0x3eb
#define IDC_WIND_SPEED 0x3ec
#define IDC_WIND_ADD 0x3f5
#define IDC_WIND_LIST 0x400
#define IDC_WIND_DELETE 0x404
#define IDC_WIND_CLEAR 0x407

// near: the error tails of the case IDC_WIND_ADD: retail keeps the first
// copy (DLG_MSG_10) and the other ones jump into it; VC6 keeps the last
// copy (DLG_MSG_14) here. In the loop that appends the wind, retail has p
// in edx and p->next in ecx (here swapped). A `for (q = p->next; q; ...)`
// loop is worse.
// 0x451ca0: the dialog of the winds of the mission.
extern "C" BOOL CALLBACK WindDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char buf[10];
    char line[100];
    char *doc;
    WIND *w, *p;
    int n;

    switch (msg) {
    case WM_INITDIALOG:
        SetFocus(GetDlgItem(hDlg, IDC_WIND_NAME));
        w = DOC_WINDS(g_38a25a0[g_849833c]);
        if (w) {
            for (; w; w = w->next) {
                n = (int)(w->dir * (1.0 / 0.711111) + 0.5);
                sprintf(line, "%s: %s  %s: %lu  %s: %lu  %s: %d  %s: %d",
                    textbin_Find("Wind", "DLG_MSG_4"), w->name,
                    textbin_Find("Wind", "DLG_MSG_5"), w->start,
                    textbin_Find("Wind", "DLG_MSG_6"), w->end,
                    textbin_Find("Wind", "DLG_MSG_7"), n,
                    textbin_Find("Wind", "DLG_MSG_8"), w->speed);
                SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_ADDSTRING, 0, (LPARAM)line);
            }
        }
        SetDlgItemTextA(hDlg, IDC_WIND_NAME, textbin_Find("Wind", "DLG_MSG_9"));
        SetDlgItemInt(hDlg, IDC_WIND_START, 0, FALSE);
        SetDlgItemInt(hDlg, IDC_WIND_DIR, 0, FALSE);
        SetDlgItemInt(hDlg, IDC_WIND_END, 0, FALSE);
        SetDlgItemInt(hDlg, IDC_WIND_SPEED, 0, FALSE);
        SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_SETCURSEL, 0, 0);
        if (!SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_GETCOUNT, 0, 0))
            EnableWindow(GetDlgItem(hDlg, IDC_WIND_DELETE), FALSE);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_WIND_ADD:
            if (DOC_NWINDS(g_38a25a0[g_849833c]) >= 0x18) {
                MessageBeep(0);
                MessageBoxA(NULL, textbin_Find("Wind", "DLG_MSG_10"),
                    textbin_Find("Wind", "ERROR_MSG"), MB_TASKMODAL | MB_ICONEXCLAMATION);
                return TRUE;
            }
            w = (WIND *)malloc(sizeof(WIND));
            if (!w) {
                MessageBeep(0);
                MessageBoxA(NULL, textbin_Find("Wind", "DLG_MSG_11"),
                    textbin_Find("Wind", "ERROR_MSG"), MB_TASKMODAL | MB_ICONEXCLAMATION);
                return TRUE;
            }
            GetDlgItemTextA(hDlg, IDC_WIND_NAME, w->name, 0x16);
            GetDlgItemTextA(hDlg, IDC_WIND_START, buf, 10);
            w->start = atol(buf);
            GetDlgItemTextA(hDlg, IDC_WIND_END, buf, 10);
            w->end = atol(buf);
            if (w->start > w->end) {
                free(w);
                MessageBeep(0);
                MessageBoxA(NULL, textbin_Find("Wind", "DLG_MSG_12"),
                    textbin_Find("Wind", "ERROR_MSG"), MB_TASKMODAL | MB_ICONEXCLAMATION);
                return TRUE;
            }
            w->dir = GetDlgItemInt(hDlg, IDC_WIND_DIR, NULL, TRUE);
            w->speed = GetDlgItemInt(hDlg, IDC_WIND_SPEED, NULL, TRUE);
            if (w->speed > 0x80) {
                free(w);
                MessageBeep(0);
                MessageBoxA(NULL, textbin_Find("Wind", "DLG_MSG_13"),
                    textbin_Find("Wind", "ERROR_MSG"), MB_TASKMODAL | MB_ICONEXCLAMATION);
                return TRUE;
            }
            if (w->start > -1 && w->end > -1 && w->dir > -1 && w->speed > -1) {
                w->next = NULL;
                sprintf(line, "%s: %s  %s: %lu  %s: %lu  %s: %d  %s: %d",
                    textbin_Find("Wind", "DLG_MSG_4"), w->name,
                    textbin_Find("Wind", "DLG_MSG_5"), w->start,
                    textbin_Find("Wind", "DLG_MSG_6"), w->end,
                    textbin_Find("Wind", "DLG_MSG_7"), w->dir,
                    textbin_Find("Wind", "DLG_MSG_8"), w->speed);
                SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_SETCURSEL,
                    SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_ADDSTRING, 0, (LPARAM)line), 0);
                w->dir = (short)(int)(w->dir * 0.711111 + 0.5);
                doc = g_38a25a0[g_849833c];
                p = DOC_WINDS(doc);
                if (!p)
                    DOC_WINDS(doc) = w;
                else {
                    while (p->next)
                        p = p->next;
                    p->next = w;
                }
                DOC_NWINDS(doc)++;
                sprintf(buf, "%lu", w->end);
                SetDlgItemTextA(hDlg, IDC_WIND_START, buf);
                SetDlgItemInt(hDlg, IDC_WIND_END, 0, TRUE);
                SetDlgItemTextA(hDlg, IDC_WIND_NAME, textbin_Find("Wind", "DLG_MSG_9"));
                EnableWindow(GetDlgItem(hDlg, IDC_WIND_DELETE), TRUE);
                return TRUE;
            }
            free(w);
            MessageBeep(0);
            MessageBoxA(NULL, textbin_Find("Wind", "DLG_MSG_14"),
                textbin_Find("Wind", "DLG_MSG_14"), MB_TASKMODAL | MB_ICONEXCLAMATION);
            return TRUE;

        case IDOK:
            EndDialog(hDlg, 1);
            return TRUE;

        case IDC_WIND_DELETE:
            n = SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_GETCURSEL, 0, 0);
            if (n == -1)
                return TRUE;
            doc = g_38a25a0[g_849833c];
            w = DOC_WINDS(doc);
            if (w) {
                if (n) {
                    int i = n;
                    do {
                        p = w;
                        w = w->next;
                    } while (--i);
                    if (p) {
                        p->next = w->next;
                        goto unlinked;
                    }
                }
                DOC_WINDS(doc) = w->next;
            unlinked:
                free(w);
                DOC_NWINDS(doc)--;
            }
            SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_DELETESTRING, n, 0);
            if (!SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_GETCOUNT, 0, 0))
                EnableWindow(GetDlgItem(hDlg, IDC_WIND_DELETE), FALSE);
            if (n)
                SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_SETCURSEL, n - 1, 0);
            else
                SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_SETCURSEL, 0, 0);
            return TRUE;

        case IDC_WIND_CLEAR:
            n = SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_GETCOUNT, 0, 0);
            if (!n) {
                EnableWindow(GetDlgItem(hDlg, IDC_WIND_DELETE), n);
                return TRUE;
            }
            do {
                doc = g_38a25a0[g_849833c];
                w = DOC_WINDS(doc);
                if (w) {
                    int i = n - 1;
                    if (i) {
                        do {
                            p = w;
                            w = w->next;
                        } while (--i);
                        if (p) {
                            p->next = w->next;
                            goto freed;
                        }
                    }
                    DOC_WINDS(doc) = w->next;
                freed:
                    free(w);
                    DOC_NWINDS(doc)--;
                }
                SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_DELETESTRING, n - 1, 0);
                n = SendDlgItemMessageA(hDlg, IDC_WIND_LIST, LB_GETCOUNT, 0, 0);
            } while (n);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

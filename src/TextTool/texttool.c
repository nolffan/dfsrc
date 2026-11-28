/*
 * TextTool.exe -- reconstructed for dfsrc (see texttool.h).
 *
 * Visual C++ 6.0 SP5 (cl 12.00.8966), /O2, the single-thread static C
 * runtime (libc.lib).
 */
#include "texttool.h"

TEXTTOOL g_tt;

int g_dirty;
TEXTREC *g_rec;
int g_item;
int g_adding;
int g_viewGroup;
int g_group;
int g_cancelled;
char g_empty[4];
char g_path[260];
char g_fileName[128];
int g_descending;
char g_none[4];
int g_binaryText;
HWND g_hCombo;
HWND g_hList;
HWND g_hCount;
WINDOWPLACEMENT g_placement;
char g_mru[4][512];
char g_iniPath[512];
char g_mruDefault[4][512];
int g_groupIndex;
int g_sortColumn = 255;

/* ---------------------------------------------------------------------- */

/* Splits `line` into words at white space ("..." keeps one together):
 * each word is copied into `buffer` and argv[] points at it. Returns the
 * number of words. */
int ParseArgs(char *line, char *buffer, char **argv)
{
    int count;
    int quoted;
    int spaces;
    int len;
    int total;

    if (line == NULL)
        return 0;
    if (buffer == NULL)
        return 0;
    if (argv == NULL)
        return 0;
    total = 0;
    *buffer = 0;
    len = 0;
    spaces = 0;
    quoted = 0;
    count = 0;
    while (*line) {
        if (isspace(*line) && !quoted) {
            if (len) {
                total++;
                *buffer++ = 0;
                argv++;
                len = 0;
            }
            spaces++;
        } else if (*line == '"') {
            quoted = !quoted;
        } else {
            if (len == 0) {
                spaces = 0;
                count++;
                *argv = buffer;
            }
            total++;
            *buffer++ = *line;
            len++;
        }
        line++;
    }
    if (total > 0 && buffer[-1] != 0)
        *buffer = 0;
    return count;
}

/* 1 if the two strings are the same, case aside */
int StrEqual(char *a, char *b)
{
    if (a != NULL && b != NULL) {
        while (toupper(*a) == toupper(*b)) {
            if (*a == 0 || *b == 0)
                break;
            a++;
            b++;
        }
        if (*a == 0 && *b == 0)
            return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------------- */
/* Groups */

void AddGroup(void)
{
    g_tt.doc.ngroups++;
    if (g_tt.doc.groups)
        g_tt.doc.groups = realloc(g_tt.doc.groups, g_tt.doc.ngroups * sizeof(GROUPNAME));
    else
        g_tt.doc.groups = malloc(g_tt.doc.ngroups * sizeof(GROUPNAME));
    memset(g_tt.doc.groups[g_tt.doc.ngroups - 1], 0, sizeof(GROUPNAME));
}

void StoreGroupName(HWND hDlg)
{
    char name[32];
    char *dest;
    int len;

    if (g_adding)
        AddGroup();
    dest = g_tt.doc.groups[g_groupIndex];
    len = GetWindowText(GetDlgItem(hDlg, 0x401), name, 31);
    name[len] = 0;
    TrimRight(name);
    strcpy(dest, name);
}

void InitGroupNameDlg(HWND hDlg)
{
    unsigned int i;
    char *name;

    if (!g_adding) {
        SendMessage(GetDlgItem(hDlg, 0x401), WM_SETTEXT, 0, (LPARAM)g_tt.doc.groups[g_groupIndex]);
        name = g_tt.doc.groups[0];
        for (i = 0; i < (unsigned int)g_tt.doc.ngroups; i++, name += sizeof(GROUPNAME))
            SendMessage(GetDlgItem(hDlg, 0x401), CB_ADDSTRING, 0, (LPARAM)name);
    }
}

BOOL CALLBACK GroupNameDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        InitGroupNameDlg(hDlg);
        break;
    case WM_COMMAND:
        switch (wParam) {
        case IDOK:
            StoreGroupName(hDlg);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void FillGroupList(HWND hDlg)
{
    unsigned int i;
    char *name;

    SendMessage(GetDlgItem(hDlg, 0x400), LB_RESETCONTENT, 0, 0);
    name = g_tt.doc.groups[0];
    for (i = 0; i < (unsigned int)g_tt.doc.ngroups; i++, name += sizeof(GROUPNAME))
        SendMessage(GetDlgItem(hDlg, 0x400), LB_ADDSTRING, (WPARAM)-1, (LPARAM)name);
    SendMessage(GetDlgItem(hDlg, 0x400), LB_ADDSTRING, (WPARAM)-1, (LPARAM)"<<<NEW GROUP>>>");
    SendMessage(GetDlgItem(hDlg, 0x400), LB_SETCURSEL, i, 0);
    SetFocus(GetDlgItem(hDlg, 0x400));
}

int EditGroup(HWND hDlg)
{
    int result;
    int sel;

    sel = SendMessage(GetDlgItem(hDlg, 0x400), LB_GETCURSEL, 0, 0);
    g_adding = sel == g_tt.doc.ngroups;
    g_groupIndex = sel;
    result = DialogBoxParam(g_tt.hInstance, MAKEINTRESOURCE(109), hDlg, GroupNameDlgProc, 0);
    FillGroupList(hDlg);
    return result;
}

int DeleteGroup(HWND hDlg)
{
    unsigned int sel;
    TEXTREC *rec;
    unsigned int count;
    unsigned int i;
    GROUPNAME *group;

    sel = SendMessage(GetDlgItem(hDlg, 0x400), LB_GETCURSEL, 0, 0);
    if (sel == (unsigned int)g_tt.doc.ngroups)
        return -1;
    if (MessageBox(hDlg, "Delete current group?", "Texttool", MB_YESNO) != IDYES)
        return 0;
    rec = g_tt.doc.recs;
    count = g_tt.doc.nrecs;
    for (i = 0; i < count; i++) {
        if (rec->group == sel) {
            free(rec->text);
            memcpy(rec, rec + 1, (g_tt.doc.recs + g_tt.doc.nrecs - (rec + 1)) * sizeof(TEXTREC));
            g_tt.doc.nrecs--;
        } else {
            if (rec->group > sel)
                rec->group--;
            rec++;
        }
    }
    g_tt.doc.recs = realloc(g_tt.doc.recs, g_tt.doc.nrecs * sizeof(TEXTREC));
    group = &g_tt.doc.groups[sel];
    memcpy(group, group + 1, (g_tt.doc.groups + g_tt.doc.ngroups - (group + 1)) * sizeof(GROUPNAME));
    g_tt.doc.ngroups--;
    g_tt.doc.groups = realloc(g_tt.doc.groups, g_tt.doc.ngroups * sizeof(GROUPNAME));
    g_dirty = 1;
    FillGroupList(hDlg);
    return 1;
}

/* near: ours loads wParam into esi before the jump table; retail loads it in WM_VKEYTOITEM and again in WM_COMMAND (register choice). */
BOOL CALLBACK GroupsDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        FillGroupList(hDlg);
        break;
    case WM_CHARTOITEM:
    case WM_CHAR:
        printf("Never comes here");
        return FALSE;
    case WM_VKEYTOITEM:
        if ((wParam & 0xffff) == VK_RETURN) {
            printf("Never comes here");
            return -1;
        }
        if ((wParam & 0xffff) == VK_DELETE) {
            DeleteGroup(hDlg);
            return -1;
        }
        /* (no break: the other keys go on as a WM_COMMAND) */
    case WM_COMMAND:
        switch (wParam & 0xffff) {
        case IDCANCEL:
            EndDialog(hDlg, 0);
            return TRUE;
        case 0x400:
            if (wParam >> 16 == LBN_DBLCLK)
                EditGroup(hDlg);
            break;
        case 0x402:
            EndDialog(hDlg, 1);
            return TRUE;
        }
        if (wParam == IDOK) {
            EditGroup(hDlg);
            return FALSE;
        }
        break;
    }
    return FALSE;
}

void EditGroups(void)
{
    DialogBoxParam(g_tt.hInstance, MAKEINTRESOURCE(108), g_tt.hWnd, GroupsDlgProc, 0);
}

unsigned int FindGroup(char *name)
{
    unsigned int i;
    char *group;

    for (i = 0, group = g_tt.doc.groups[0]; i < (unsigned int)g_tt.doc.ngroups; i++, group += sizeof(GROUPNAME))
        if (strcmp(group, name) == 0)
            return i;
    return (unsigned int)-1;
}

/* ---------------------------------------------------------------------- */
/* The list view */

HWND CreateListView(HWND hParent, unsigned int style, int x, int y, int width, int height)
{
    DWORD dwStyle = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_HSCROLL | WS_VSCROLL | LVS_ICON;

    if (style & 1)
        ;
    else if (style & 2)
        dwStyle = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_HSCROLL | WS_VSCROLL | LVS_SMALLICON;
    else if (style & 4)
        dwStyle = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_HSCROLL | WS_VSCROLL | LVS_LIST;
    else if (style & 8)
        dwStyle = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_HSCROLL | WS_VSCROLL | LVS_REPORT;
    if (!(style & 0x10) && (style & 0x20))
        dwStyle |= LVS_ALIGNLEFT;
    if (style & 0x40)
        dwStyle |= LVS_EDITLABELS;
    if (style & 0x80)
        dwStyle |= LVS_NOCOLUMNHEADER;
    if (style & 0x100)
        dwStyle |= LVS_SHOWSELALWAYS;
    if (style & 0x200)
        dwStyle |= LVS_SINGLESEL;
    if (style & 0x400)
        dwStyle |= LVS_SORTASCENDING;
    return CreateWindowEx(WS_EX_CLIENTEDGE, "SysListView32", NULL, dwStyle, x, y, width, height,
                          hParent, NULL, (HINSTANCE)GetWindowLong(hParent, GWL_HINSTANCE), NULL);
}

int ListView_Count(HWND hList)
{
    int n = SendMessage(hList, LVM_GETITEMCOUNT, 0, 0);

    if (n < 0)
        n = -1;
    return n;
}

int ListView_SelCount(HWND hList)
{
    int n = SendMessage(hList, LVM_GETSELECTEDCOUNT, 0, 0);

    return n < 0 ? 0 : n;
}

void ListView_Clear(HWND hList)
{
    SendMessage(hList, LVM_DELETEALLITEMS, 0, 0);
}

int ListView_Notify(HWND hList, WPARAM wParam, NMHDR *nm, int *item, LPARAM *param, char *text, int *key)
{
    if (hList == NULL || nm->hwndFrom != hList)
        return 0;
    if (nm->code == LVN_ENDLABELEDIT) {
        NMLVDISPINFO *di = (NMLVDISPINFO *)nm;
        LVITEM lvi;

        if (di->item.iItem == -1 || di->item.pszText == NULL)
            return 0;
        lvi.mask = LVIF_PARAM;
        lvi.iItem = di->item.iItem;
        lvi.iSubItem = 0;
        SendMessage(hList, LVM_GETITEM, 0, (LPARAM)&lvi);
        if (item)
            *item = di->item.iItem;
        if (param)
            *param = lvi.lParam;
        if (text)
            strcpy(text, di->item.pszText);
        if (key)
            *key = 0;
        return 4;
    } else if (nm->code == LVN_COLUMNCLICK) {
        NMLISTVIEW *lv = (NMLISTVIEW *)nm;

        if (lv->iItem != -1)
            return 0;
        if (item)
            *item = lv->iSubItem;
        if (param)
            *param = 0;
        if (text)
            *text = 0;
        if (key)
            *key = 0;
        return 1;
    } else if (nm->code == LVN_KEYDOWN) {
        NMLVKEYDOWN *kd = (NMLVKEYDOWN *)nm;
        LVITEM lvi;

        lvi.mask = LVIF_PARAM;
        lvi.iItem = ListView_FirstSelected(hList);
        lvi.iSubItem = 0;
        SendMessage(hList, LVM_GETITEM, 0, (LPARAM)&lvi);
        if (item)
            *item = ListView_FirstSelected(hList);
        if (param)
            *param = lvi.lParam;
        if (text)
            *text = 0;
        if (key)
            *key = kd->wVKey;
        return 5;
    } else if (nm->code != LVN_BEGINDRAG) {
        LVHITTESTINFO hit;
        LVITEM lvi;

        GetCursorPos(&hit.pt);
        ScreenToClient(hList, &hit.pt);
        SendMessage(hList, LVM_HITTEST, 0, (LPARAM)&hit);
        if (hit.flags & (LVHT_ONITEMICON | LVHT_ONITEMLABEL)) {
            lvi.mask = LVIF_PARAM;
            lvi.iItem = hit.iItem;
            lvi.iSubItem = 0;
            SendMessage(hList, LVM_GETITEM, 0, (LPARAM)&lvi);
            if (item)
                *item = hit.iItem;
            if (param)
                *param = lvi.lParam;
            if (text)
                *text = 0;
            if (key)
                *key = 0;
            if (nm->code == NM_CLICK)
                return 2;
            if (nm->code == NM_DBLCLK)
                return 3;
        }
    }
    return 0;
}

int ListView_AddColumn(HWND hList, int column, char *title, int format, int width)
{
    LVCOLUMN col;
    int fmt;

    if (title == NULL)
        return -1;
    if (format < 0)
        format = 0;
    else if (format > 2)
        format = 2;
    fmt = LVCFMT_LEFT;
    if (format == 1)
        fmt = LVCFMT_RIGHT;
    else if (format == 2)
        fmt = LVCFMT_CENTER;
    col.fmt = fmt;
    col.cx = width;
    col.pszText = title;
    col.cchTextMax = strlen(title) + 1;
    col.iSubItem = 0;
    col.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT;
    return SendMessage(hList, LVM_INSERTCOLUMN, column, (LPARAM)&col) == -1 ? -1 : 0;
}

int ListView_AddItem(HWND hList, LPARAM param, int image)
{
    LVITEM lvi;
    int count;
    int result;

    count = SendMessage(hList, LVM_GETITEMCOUNT, 0, 0);
    if (count >= 0) {
        lvi.iItem = count;
        lvi.mask = LVIF_PARAM | LVIF_STATE;
        lvi.iSubItem = 0;
        lvi.state = 0;
        lvi.stateMask = 0;
        lvi.pszText = NULL;
        lvi.cchTextMax = 0;
        if (image >= 0) {
            lvi.iImage = image;
            lvi.mask = LVIF_PARAM | LVIF_STATE | LVIF_IMAGE;
        }
        lvi.lParam = param;
        result = SendMessage(hList, LVM_INSERTITEM, 0, (LPARAM)&lvi);
        if (result != -1)
            return result;
    }
    return -1;
}

void ListView_SetText(HWND hList, int item, int subitem, char *text)
{
    LVITEM lvi;

    if (text != NULL) {
        lvi.iItem = item;
        lvi.iSubItem = subitem;
        lvi.pszText = text;
        lvi.mask = LVIF_TEXT;
        lvi.cchTextMax = strlen(text) + 1;
        lvi.state = 0;
        lvi.stateMask = 0;
        lvi.lParam = 0;
        SendMessage(hList, LVM_SETITEM, 0, (LPARAM)&lvi);
    }
}

BOOL ListView_IsSelected(HWND hList, int item)
{
    return SendMessage(hList, LVM_GETITEMSTATE, item, LVIS_SELECTED) == LVIS_SELECTED;
}

int ListView_Select(HWND hList, int item)
{
    LVITEM lvi;

    lvi.mask = LVIF_STATE;
    lvi.iItem = item;
    lvi.iSubItem = 0;
    lvi.state = LVIS_FOCUSED | LVIS_SELECTED;
    lvi.stateMask = LVIS_FOCUSED | LVIS_SELECTED;
    lvi.pszText = NULL;
    lvi.cchTextMax = 0;
    lvi.lParam = 0;
    SendMessage(hList, LVM_ENSUREVISIBLE, item, 0);
    SendMessage(hList, LVM_SETITEM, 0, (LPARAM)&lvi);
    SendMessage(hList, LVM_UPDATE, item, 0);
    return 0;
}

int ListView_FirstSelected(HWND hList)
{
    int n;
    int i;

    if (ListView_SelCount(hList) > 0) {
        n = ListView_Count(hList);
        if (n > 0)
            for (i = 0; i < n; i++)
                if (ListView_IsSelected(hList, i))
                    return i;
    }
    return -1;
}

/* ---------------------------------------------------------------------- */
/* The recent files (the first four File menu items) and texttool.ini */

/* near: same size; esi and edi swapped (the zero and sizeof(mii)). */
int UpdateFileMenu(HWND hWnd)
{
    HMENU hMenu;
    int pos;
    MENUITEMINFO mii;
    char text[128];

    hMenu = GetSubMenu(GetMenu(hWnd), 0);
    if (hMenu == NULL)
        return -1;
    pos = GetMenuItemCount(hMenu);
    if (pos == -1)
        return -1;
    pos--;
    if (GetMenuItemID(hMenu, pos) != IDM_EXIT)
        return -1;
    mii.cbSize = sizeof(mii);
    if (GetMenuItemInfo(hMenu, MRU_FIRST, FALSE, &mii)) {
        mii.cbSize = sizeof(mii);
        mii.fMask = MIIM_TYPE;
        mii.fType = MFT_STRING;
        strcpy(text, "&1 ");
        strcat(text, g_mru[0]);
        mii.dwTypeData = text;
        mii.wID = MRU_FIRST;
        mii.cch = strlen(text);
        SetMenuItemInfo(hMenu, MRU_FIRST, FALSE, &mii);
        pos--;
    } else {
        if (g_mru[0][0]) {
            mii.cbSize = sizeof(mii);
            mii.fMask = MIIM_TYPE | MIIM_ID;
            mii.fType = MFT_STRING;
            strcpy(text, "&1 ");
            strcat(text, g_mru[0]);
            mii.dwTypeData = text;
            mii.cch = strlen(text);
            mii.wID = MRU_FIRST;
            InsertMenuItem(hMenu, pos, TRUE, &mii);
            mii.cbSize = sizeof(mii);
            mii.fType = MFT_SEPARATOR;
            InsertMenuItem(hMenu, ++pos, TRUE, &mii);
        }
    }
    if (GetMenuItemInfo(hMenu, MRU_FIRST + 1, FALSE, &mii)) {
        mii.cbSize = sizeof(mii);
        mii.fMask = MIIM_TYPE;
        mii.fType = MFT_STRING;
        strcpy(text, "&2 ");
        strcat(text, g_mru[1]);
        mii.dwTypeData = text;
        mii.wID = MRU_FIRST + 1;
        mii.cch = strlen(text);
        SetMenuItemInfo(hMenu, MRU_FIRST + 1, FALSE, &mii);
    } else {
        if (g_mru[1][0]) {
            mii.cbSize = sizeof(mii);
            mii.fMask = MIIM_TYPE | MIIM_ID;
            mii.fType = MFT_STRING;
            strcpy(text, "&2 ");
            strcat(text, g_mru[1]);
            mii.dwTypeData = text;
            mii.wID = MRU_FIRST + 1;
            mii.cch = strlen(text);
            InsertMenuItem(hMenu, pos, TRUE, &mii);
            pos++;
        }
    }
    if (GetMenuItemInfo(hMenu, MRU_FIRST + 2, FALSE, &mii)) {
        mii.cbSize = sizeof(mii);
        mii.fMask = MIIM_TYPE;
        mii.fType = MFT_STRING;
        strcpy(text, "&3 ");
        strcat(text, g_mru[2]);
        mii.dwTypeData = text;
        mii.wID = MRU_FIRST + 2;
        mii.cch = strlen(text);
        SetMenuItemInfo(hMenu, MRU_FIRST + 2, FALSE, &mii);
    } else {
        if (g_mru[2][0]) {
            mii.cbSize = sizeof(mii);
            mii.fMask = MIIM_TYPE | MIIM_ID;
            mii.fType = MFT_STRING;
            strcpy(text, "&3 ");
            strcat(text, g_mru[2]);
            mii.dwTypeData = text;
            mii.wID = MRU_FIRST + 2;
            mii.cch = strlen(text);
            InsertMenuItem(hMenu, pos, TRUE, &mii);
            pos++;
        }
    }
    if (GetMenuItemInfo(hMenu, MRU_FIRST + 3, FALSE, &mii)) {
        mii.cbSize = sizeof(mii);
        mii.fMask = MIIM_TYPE;
        mii.fType = MFT_STRING;
        strcpy(text, "&4 ");
        strcat(text, g_mru[3]);
        mii.dwTypeData = text;
        mii.wID = MRU_FIRST + 3;
        mii.cch = strlen(text);
        SetMenuItemInfo(hMenu, MRU_FIRST + 3, FALSE, &mii);
    } else {
        if (g_mru[3][0]) {
            mii.cbSize = sizeof(mii);
            mii.fMask = MIIM_TYPE | MIIM_ID;
            mii.fType = MFT_STRING;
            strcpy(text, "&4 ");
            strcat(text, g_mru[3]);
            mii.dwTypeData = text;
            mii.wID = MRU_FIRST + 3;
            mii.cch = strlen(text);
            InsertMenuItem(hMenu, pos, TRUE, &mii);
        }
    }
    DrawMenuBar(hWnd);
    return 0;
}

void AddRecentFile(char *name)
{
    strcpy(g_mru[3], g_mru[2]);
    strcpy(g_mru[2], g_mru[1]);
    strcpy(g_mru[1], g_mru[0]);
    strcpy(g_mru[0], name);
    SaveIni(g_iniPath);
}

void ClearRecentDefaults(void)
{
    memset(g_mruDefault, 0, sizeof(g_mruDefault));
}

void InitIniPath(void)
{
    char dir[512];

    GetWindowsDirectory(dir, 511);
    sprintf(g_iniPath, "%s\\%s", dir, "texttool.ini");
    ClearRecentDefaults();
}

void ResetRecentFiles(void)
{
    memcpy(g_mru, g_mruDefault, sizeof(g_mru));
}

int LoadIni(char *path)
{
    FILE *f;
    int version;
    int argc;
    char *argv[100];
    char line[1024];
    char words[1024];

    if (path == NULL)
        return -1;
    f = fopen(path, "r");
    if (f == NULL)
        return -1;
    ResetRecentFiles();
    version = 0;
    while (fgets(line, 1024, f)) {
        if (line[0] && (line[0] != '/' || line[1] != '/')) {
            argc = ParseArgs(line, words, argv);
            if (argc > 0 && argc > 1 && StrEqual(argv[0], "VERSION"))
                version = atol(argv[1]);
        }
    }
    if (version != 1) {
        fclose(f);
        return -1;
    }
    fseek(f, 0, SEEK_SET);
    while (fgets(line, 1024, f)) {
        if (line[0] && (line[0] != '/' || line[1] != '/')) {
            argc = ParseArgs(line, words, argv);
            if (argc > 0 && argc > 1) {
                if (StrEqual(argv[0], "FILE1"))
                    strcpy(g_mru[0], argv[1]);
                else if (StrEqual(argv[0], "FILE2"))
                    strcpy(g_mru[1], argv[1]);
                else if (StrEqual(argv[0], "FILE3"))
                    strcpy(g_mru[2], argv[1]);
                else if (StrEqual(argv[0], "FILE4"))
                    strcpy(g_mru[3], argv[1]);
            }
        }
    }
    fclose(f);
    return 0;
}

int SaveIni(char *path)
{
    FILE *f;
    char line[256];

    if (path == NULL)
        return -1;
    f = fopen(path, "w");
    if (f == NULL)
        return -1;
    fprintf(f, "//############################################\n");
    fprintf(f, "// NovaLogic Texttool Settings File\n");
    fprintf(f, "//############################################\n\n");
    sprintf(line, "VERSION %ld\n\n", 1L);
    fprintf(f, line);
    fprintf(f, "FILE1 %s\n", g_mru[0]);
    fprintf(f, "FILE2 %s\n", g_mru[1]);
    fprintf(f, "FILE3 %s\n", g_mru[2]);
    fprintf(f, "FILE4 %s\n", g_mru[3]);
    fclose(f);
    return 0;
}

/* Never called (the linker leaves it out), but its text is in the image:
 * the headers of the assembler equates and the C definitions of the text
 * IDs that an earlier version wrote. */
void WriteHeaders(FILE *equates, FILE *definitions)
{
    fprintf(equates, ";//////////////////////////////////////////\n"
                     ";// EQUATES FOR TEXT DATA\n"
                     ";//////////////////////////////////////////\n\n");
    fprintf(definitions, "//////////////////////////////////////////\n"
                         "// DEFINITIONS FOR TEXT DATA\n"
                         "//////////////////////////////////////////\n\n");
}

/* ---------------------------------------------------------------------- */
/* Files */

void SetExtension(char *path, char *ext)
{
    char drive[4];
    char dir[256];
    char fname[256];
    char newext[256];

    _splitpath(path, drive, dir, fname, newext);
    strcpy(newext, ext);
    _makepath(path, drive, dir, fname, newext);
}

/* Writes one record of the text listing: its ID and its text, in lines of
 * at most 48 characters, broken at a space. */
/* near: edx/ecx for p += n; statement orders, loop forms and declaration orders tried. */
void WriteWrapped(FILE *f, char *id, char *text)
{
    char *p;
    int len;
    int n;
    char indent[34];
    char line[128];

    p = text;
    len = strlen(text);
    memset(indent, ' ', 33);
    indent[33] = 0;
    while (len > 0) {
        memset(line, 0, sizeof(line));
        n = 48;
        strncpy(line, p, 48);
        if (len > 48) {
            for (n = 47; line[n] != ' ' && line[n] != 0 && n > 0; n--)
                ;
            n++;
            line[n] = 0;
        }
        if (id)
            fprintf(f, "%-32s '%s'\n", id, line);
        else
            fprintf(f, "%s'%s'\n", indent, line);
        len -= n;
        id = NULL;
        p += n;
    }
}

void SaveTextFile(HWND hWnd)
{
    char path[256];
    char message[256];
    FILE *f;
    unsigned int group;
    int i;
    TEXTREC *rec;

    group = (unsigned int)-1;
    if (g_fileName[0])
        strcpy(path, g_fileName);
    else
        strcpy(path, "texttool");
    SetExtension(path, ".txt");
    f = fopen(path, "wt+");
    if (f == NULL)
        return;
    SortRecords(hWnd);
    for (i = 0, rec = g_tt.doc.recs; i < g_tt.doc.nrecs; i++, rec++) {
        if (group != rec->group) {
            fprintf(f, "\n//////////////////////////////////\n");
            fprintf(f, "// Group: '%s'\n", g_tt.doc.groups[rec->group]);
            fprintf(f, "//////////////////////////////////\n\n");
            group = rec->group;
        }
        WriteWrapped(f, rec->id, rec->text);
    }
    fclose(f);
    sprintf(message, "Saved out %s", path);
    MessageBox(hWnd, message, "Save To Text File", MB_OK);
}

/* The offset of the chunk `id` of an .rc file, at its data, and its size */
long FindChunk(HFILE hFile, long id)
{
    long chunk;
    long size;

    _llseek(hFile, 0, 0);
    while (_hread(hFile, &chunk, 4)) {
        _hread(hFile, &size, 4);
        if (chunk == id)
            return size;
        _llseek(hFile, size, 1);
    }
    return 0;
}

/* near: one byte longer; which local takes the dead `path` slot (buf or src) differs. */
void LoadRcFile(char *path, TEXTDOC *doc)
{
    HFILE hFile;
    char **old;
    char **o;
    char *src;
    char *buf;
    TEXTREC *rec;
    unsigned int i;
    unsigned int nold;
    long size;

    old = NULL;
    hFile = _lopen(path, OF_READ);
    if (hFile == HFILE_ERROR)
        return;
    strcpy(g_fileName, path);
    FindChunk(hFile, CHUNK_ID('G', 'R', 'U', 'P'));
    _hread(hFile, &doc->ngroups, 4);
    if (doc->ngroups) {
        if (doc->groups)
            doc->groups = realloc(doc->groups, doc->ngroups * sizeof(GROUPNAME));
        else
            doc->groups = malloc(doc->ngroups * sizeof(GROUPNAME));
    }
    _hread(hFile, doc->groups, doc->ngroups * sizeof(GROUPNAME));
    FindChunk(hFile, CHUNK_ID('T', 'D', 'T', 'A'));
    /* (the texts kept for reuse are the loaded document's, whatever doc is) */
    nold = doc->nrecs;
    if (nold) {
        old = malloc(nold * sizeof(char *));
        for (i = 0, o = old, rec = g_tt.doc.recs; i < nold; i++, rec++)
            *o++ = rec->text;
    }
    _hread(hFile, &doc->nrecs, 4);
    if (doc->nrecs) {
        if (doc->recs)
            doc->recs = realloc(doc->recs, doc->nrecs * sizeof(TEXTREC));
        else
            doc->recs = malloc(doc->nrecs * sizeof(TEXTREC));
    }
    buf = malloc(doc->nrecs * 56);
    _hread(hFile, buf, doc->nrecs * 56);
    rec = doc->recs;
    src = buf;
    for (i = 0; i < (unsigned int)doc->nrecs; i++, rec++, src += 56)
        memcpy(rec, src, 56);
    size = FindChunk(hFile, CHUNK_ID('T', 'E', 'X', 'T'));
    buf = realloc(buf, size);
    _hread(hFile, buf, size);
    o = old;
    src = buf;
    for (i = 0, rec = doc->recs; i < (unsigned int)doc->nrecs; i++, rec++) {
        if (i < nold && o != NULL)
            rec->text = realloc(*o++, strlen(src) + 1);
        else
            rec->text = malloc(strlen(src) + 1);
        strcpy(rec->text, src);
        src += strlen(src) + 1;
    }
    if ((unsigned int)doc->nrecs < nold)
        for (i = nold - doc->nrecs; i; i--)
            free(*o++);
    _lclose(hFile);
    free(old);
    free(buf);
}

/* near: register allocation in the two text loops. */
void SaveRcFile(char *path)
{
    HFILE hFile;
    long chunk;
    char *dst;
    TEXTREC *src;
    char *buf;
    unsigned int maxlen;
    unsigned int i;
    long header[3];
    unsigned int len;

    maxlen = 0;
    hFile = _lcreat(path, 0);
    if (hFile == HFILE_ERROR) {
        MessageBox(g_tt.hWnd, "Unable to create RC file", "FILE ERROR", MB_OK);
        return;
    }
    chunk = CHUNK_ID('D', 'S', 'Z', 'E');
    *(long *)&path = 12;
    _hwrite(hFile, (LPCSTR)&chunk, 4);
    _hwrite(hFile, (LPCSTR)&path, 4);
    header[0] = 0;
    header[1] = 32;
    header[2] = 32;
    _hwrite(hFile, (LPCSTR)header, 12);
    chunk = CHUNK_ID('G', 'R', 'U', 'P');
    *(long *)&path = g_tt.doc.ngroups * sizeof(GROUPNAME) + 4;
    _hwrite(hFile, (LPCSTR)&chunk, 4);
    _hwrite(hFile, (LPCSTR)&path, 4);
    _hwrite(hFile, (LPCSTR)&g_tt.doc.ngroups, 4);
    _hwrite(hFile, (LPCSTR)g_tt.doc.groups, g_tt.doc.ngroups * sizeof(GROUPNAME));
    chunk = CHUNK_ID('T', 'D', 'T', 'A');
    *(long *)&path = g_tt.doc.nrecs * 56 + 4;
    _hwrite(hFile, (LPCSTR)&chunk, 4);
    _hwrite(hFile, (LPCSTR)&path, 4);
    _hwrite(hFile, (LPCSTR)&g_tt.doc.nrecs, 4);
    buf = malloc(g_tt.doc.nrecs * 56);
    dst = buf;
    src = g_tt.doc.recs;
    for (i = 0; i < (unsigned int)g_tt.doc.nrecs; i++) {
        memcpy(dst, src, 56);
        dst += 56;
        src++;
    }
    _hwrite(hFile, buf, g_tt.doc.nrecs * 56);
    *(long *)&path = 0;
    for (i = 0; i < (unsigned int)g_tt.doc.nrecs; i++)
        *(long *)&path += strlen(g_tt.doc.recs[i].text) + 1;
    buf = realloc(buf, *(long *)&path);
    dst = buf;
    for (i = 0; i < (unsigned int)g_tt.doc.nrecs; i++) {
        len = strlen(g_tt.doc.recs[i].text) + 1;
        if (len > maxlen)
            maxlen = len;
        memcpy(dst, g_tt.doc.recs[i].text, len);
        dst += len;
    }
    chunk = CHUNK_ID('T', 'E', 'X', 'T');
    _hwrite(hFile, (LPCSTR)&chunk, 4);
    _hwrite(hFile, (LPCSTR)&path, 4);
    _hwrite(hFile, buf, *(long *)&path);
    header[0] = maxlen;
    _llseek(hFile, 8, 0);
    _hwrite(hFile, (LPCSTR)header, 12);
    _lclose(hFile);
    free(buf);
}

int CountGroup(unsigned int group)
{
    TEXTREC *rec = g_tt.doc.recs;
    int count = 0;
    int i;

    for (i = 0; i < g_tt.doc.nrecs; i++, rec++)
        if (rec->group == group)
            count++;
    return count;
}

TEXTREC *FirstInGroup(unsigned int group)
{
    TEXTREC *rec = g_tt.doc.recs;
    int i;

    for (i = 0; i < g_tt.doc.nrecs; i++, rec++)
        if (rec->group == group)
            return rec;
    return NULL;
}

/* The .bin file's group table: for each group the offset of its IDs and
 * its count, the group names, then each group's IDs */
/* near: retail keeps the table pointer in a register and the counter in memory; ours the other way round. */
void WriteGroupTable(HFILE hFile)
{
    long *table;
    long *entry;
    char *p;
    char *name;
    int i;
    int count;
    TEXTREC *rec;
    unsigned int size;

    g_tt.header.groups = _llseek(hFile, 0, 1);
    size = (g_tt.doc.ngroups + g_tt.doc.nrecs) * 32 + g_tt.doc.ngroups * 8;
    table = malloc(size);
    memset(table, 0, size);
    p = (char *)(table + g_tt.doc.ngroups * 2);
    name = g_tt.doc.groups[0];
    for (i = 0; i < g_tt.doc.ngroups; i++) {
        strcpy(p, name);
        p += strlen(name) + 1;
        name += sizeof(GROUPNAME);
    }
    entry = table;
    for (i = 0; i < g_tt.doc.ngroups; i++) {
        count = CountGroup(i);
        rec = FirstInGroup(i);
        entry[0] = p - (char *)table;
        entry[1] = count;
        if (count > 0) {
            name = rec->id;
            for (; count; count--) {
                strcpy(p, name);
                p += strlen(name) + 1;
                name += sizeof(TEXTREC);
            }
        }
        entry += 2;
    }
    g_tt.header.groupsize = p - (char *)table;
    _hwrite(hFile, (LPCSTR)&g_tt.doc.ngroups, 4);
    _hwrite(hFile, (LPCSTR)table, g_tt.header.groupsize);
    free(table);
}

/* near: register allocation (file handle and index pointer). */
void SaveBinFile(char *path)
{
    HFILE hFile;
    long *index;
    long *entry;
    char *texts;
    char *p;
    TEXTREC *rec;
    long pos;
    int pad;
    unsigned int i;
    unsigned int size;
    long zero;
    TEXTREC *r;

    g_tt.header.id[1] = 'T';
    g_tt.header.id[3] = 'T';
    size = 0;
    zero = 0;
    g_tt.header.id[0] = 'R';
    g_tt.header.id[2] = 'X';
    g_tt.header.count = g_tt.doc.nrecs;
    SetExtension(path, ".bin");
    hFile = _lcreat(path, 0);
    if (hFile == HFILE_ERROR) {
        MessageBox(g_tt.hWnd, "Unable to write binary (.bin) file", "FILE ERROR", MB_OK);
        return;
    }
    _hwrite(hFile, (LPCSTR)&g_tt.header, sizeof(RTXTHEADER));
    index = malloc(g_tt.doc.nrecs * 16);
    memset(index, 0, g_tt.doc.nrecs * 16);
    rec = g_tt.doc.recs;
    entry = index;
    for (i = 0; i < (unsigned int)g_tt.doc.nrecs; i++) {
        entry[1] = ((long *)rec)[0];
        entry[2] = ((long *)rec)[1];
        entry[0] = size;
        entry[3] = ((long *)rec)[2];
        size += strlen(rec->text) + 1;
        rec++;
        entry += 4;
    }
    texts = malloc(size);
    p = texts;
    for (i = 0, r = g_tt.doc.recs; i < (unsigned int)g_tt.doc.nrecs; i++, r++) {
        strcpy(p, r->text);
        p += strlen(r->text) + 1;
    }
    _hwrite(hFile, (LPCSTR)index, g_tt.doc.nrecs * 16);
    _hwrite(hFile, texts, size);
    pos = _llseek(hFile, 0, 1);
    pad = ((pos + 3) & ~3) - pos;
    if (pad)
        _hwrite(hFile, (LPCSTR)&zero, pad);
    WriteGroupTable(hFile);
    _llseek(hFile, 0, 0);
    _hwrite(hFile, (LPCSTR)&g_tt.header, sizeof(RTXTHEADER));
    _llseek(hFile, 0, 2);
    _lclose(hFile);
    free(index);
    free(texts);
}

/* SaveBinFile, but each text is question marks of its length (/TB: a
 * test file of the text layout) */
/* near: register allocation (file handle and index pointer). */
void SaveBinFileBlank(char *path)
{
    HFILE hFile;
    long *index;
    long *entry;
    char *texts;
    char *p;
    TEXTREC *rec;
    long pos;
    int pad;
    unsigned int i;
    unsigned int size;
    unsigned int total;
    long zero;
    TEXTREC *r;

    g_tt.header.id[1] = 'T';
    g_tt.header.id[3] = 'T';
    size = 0;
    total = 0;
    zero = 0;
    g_tt.header.id[0] = 'R';
    g_tt.header.id[2] = 'X';
    g_tt.header.count = g_tt.doc.nrecs;
    SetExtension(path, ".bin");
    hFile = _lcreat(path, 0);
    if (hFile == HFILE_ERROR)
        return;
    SortRecords(g_tt.hWnd);
    _hwrite(hFile, (LPCSTR)&g_tt.header, sizeof(RTXTHEADER));
    index = malloc(g_tt.doc.nrecs * 16);
    memset(index, 0, g_tt.doc.nrecs * 16);
    rec = g_tt.doc.recs;
    entry = index;
    if (g_tt.doc.nrecs) {
        for (i = 0; i < (unsigned int)g_tt.doc.nrecs; i++) {
            entry[1] = ((long *)rec)[0];
            entry[2] = ((long *)rec)[1];
            entry[0] = size;
            entry[3] = ((long *)rec)[2];
            size += strlen(rec->text) + 1;
            rec++;
            entry += 4;
        }
        total = size;
    }
    texts = malloc(total);
    p = texts;
    for (i = 0, r = g_tt.doc.recs; i < (unsigned int)g_tt.doc.nrecs; i++, r++) {
        memset(p, '?', strlen(r->text));
        p[strlen(r->text)] = 0;
        p += strlen(r->text) + 1;
    }
    _hwrite(hFile, (LPCSTR)index, g_tt.doc.nrecs * 16);
    _hwrite(hFile, texts, total);
    pos = _llseek(hFile, 0, 1);
    pad = ((pos + 3) & ~3) - pos;
    if (pad)
        _hwrite(hFile, (LPCSTR)&zero, pad);
    WriteGroupTable(hFile);
    _llseek(hFile, 0, 0);
    _hwrite(hFile, (LPCSTR)&g_tt.header, sizeof(RTXTHEADER));
    _llseek(hFile, 0, 2);
    _lclose(hFile);
    free(index);
    free(texts);
    RenumberGroup(g_group);
    RefreshList();
}

void SaveFile(HWND hWnd, int ask)
{
    OPENFILENAME ofn;
    char file[256];
    char filter[256] = "Text Resource File (*.rc)\0*.rc\0\0";
    char title[256];

    file[0] = g_empty[0];
    memset(file + 1, 0, sizeof(file) - 1);
    title[0] = g_empty[0];
    memset(title + 1, 0, sizeof(title) - 1);
    SortByName(g_tt.hWnd, &g_tt.doc);
    SortRecords(g_tt.hWnd);
    if (g_fileName[0] && !ask) {
        strcpy(file, g_fileName);
        SaveRcFile(file);
        SaveBinFile(file);
    } else {
        memset(&ofn, 0, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hWnd;
        ofn.lpstrFilter = filter;
        ofn.nFilterIndex = 1;
        ofn.lpstrFile = file;
        ofn.nMaxFile = 255;
        ofn.lpstrFileTitle = title;
        ofn.nMaxFileTitle = 16;
        ofn.lpstrInitialDir = NULL;
        ofn.lpstrTitle = "Save Text Resource File";
        ofn.lpstrDefExt = "rc";
        ofn.Flags = OFN_HIDEREADONLY;
        if (!GetSaveFileName(&ofn))
            goto done;
        strcpy(g_fileName, file);
        SaveRcFile(file);
        SaveBinFile(file);
    }
    g_dirty = 0;
done:
    RenumberGroup(g_group);
    RefreshList();
}

void OpenTextFile(HWND hWnd, TEXTDOC *doc)
{
    OPENFILENAME ofn;
    char file[256];
    char filter[256] = "Text Resource File (*.rc)\0*.rc\0\0";
    char title[256];

    file[0] = g_empty[0];
    memset(file + 1, 0, sizeof(file) - 1);
    title[0] = g_empty[0];
    memset(title + 1, 0, sizeof(title) - 1);
    memset(&ofn, 0, sizeof(ofn));
    ofn.hwndOwner = hWnd;
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = filter;
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = file;
    ofn.nMaxFile = 255;
    ofn.lpstrFileTitle = title;
    ofn.nMaxFileTitle = 16;
    ofn.lpstrInitialDir = NULL;
    ofn.lpstrTitle = "Load Text Resource File";
    ofn.lpstrDefExt = "rc";
    if (GetOpenFileName(&ofn)) {
        strcpy(g_fileName, file);
        LoadRcFile(file, doc);
        AddRecentFile(file);
        UpdateFileMenu(hWnd);
    }
}

/* ---------------------------------------------------------------------- */
/* Records */

void AddRecord(void)
{
    g_tt.doc.nrecs++;
    if (g_tt.doc.recs)
        g_tt.doc.recs = realloc(g_tt.doc.recs, g_tt.doc.nrecs * sizeof(TEXTREC));
    else
        g_tt.doc.recs = malloc(g_tt.doc.nrecs * sizeof(TEXTREC));
    g_rec = &g_tt.doc.recs[g_tt.doc.nrecs - 1];
    memset(g_rec, 0, sizeof(TEXTREC));
    g_dirty = 1;
}

void DeleteRecord(HWND hWnd, TEXTREC *rec)
{
    if (g_tt.doc.nrecs && rec) {
        if (MessageBox(hWnd, "Delete current line?", "Texttool", MB_YESNO) == IDYES) {
            free(rec->text);
            memcpy(rec, rec + 1, (g_tt.doc.recs + g_tt.doc.nrecs - (rec + 1)) * sizeof(TEXTREC));
            g_tt.doc.nrecs--;
            g_tt.doc.recs = realloc(g_tt.doc.recs, g_tt.doc.nrecs * sizeof(TEXTREC));
            g_dirty = 1;
            RefreshList();
        }
    }
}

void TrimRight(char *s)
{
    char *p;

    for (p = s + strlen(s); p > s; p--) {
        if (*p == ' ')
            *p = 0;
        else if (*p != 0)
            return;
    }
}

void StoreRecord(HWND hDlg)
{
    char text[65536];
    unsigned int group;
    TEXTREC *rec;
    int len;

    len = GetWindowText(GetDlgItem(hDlg, 0x404), text, 31);
    text[len] = 0;
    TrimRight(text);
    group = SendMessage(GetDlgItem(hDlg, 0x3f8), CB_GETCURSEL, 0, 0);
    if (g_adding) {
        if (FindRecord(group, text)) {
            MessageBox(hDlg, "An entry already exists with that ID", "Add Entry", MB_ICONHAND);
            return;
        }
        AddRecord();
    }
    rec = g_rec;
    len = GetWindowText(GetDlgItem(hDlg, 0x404), text, 31);
    text[len] = 0;
    TrimRight(text);
    strcpy(rec->id, text);
    len = GetWindowText(GetDlgItem(hDlg, 0x3f6), text, 0xffff);
    text[len] = 0;
    if (rec->text)
        rec->text = realloc(rec->text, strlen(text) + 1);
    else
        rec->text = malloc(strlen(text) + 1);
    strcpy(rec->text, text);
    len = GetWindowText(GetDlgItem(hDlg, 0x3f4), text, 32);
    text[len] = 0;
    rec->x = atoi(text);
    len = GetWindowText(GetDlgItem(hDlg, 0x3f5), text, 32);
    text[len] = 0;
    rec->y = atoi(text);
    group = SendMessage(GetDlgItem(hDlg, 0x3f8), CB_GETCURSEL, 0, 0);
    rec->group = group;
    g_group = group;
}

/* near: register allocation for the group name pointer and g_tt.doc.groups. */
void InitRecordDlg(HWND hDlg)
{
    char *name;
    unsigned int i;
    TEXTREC *rec;
    char number[128];

    name = g_tt.doc.groups[0];
    for (i = 0; i < (unsigned int)g_tt.doc.ngroups; i++, name += sizeof(GROUPNAME))
        SendMessage(GetDlgItem(hDlg, 0x3f8), CB_ADDSTRING, 0, (LPARAM)name);
    SendMessage(GetDlgItem(hDlg, 0x3f6), EM_LIMITTEXT, 0x10000, 0);
    if (g_tt.doc.groups) {
        SendMessage(GetDlgItem(hDlg, 0x3f8), WM_SETTEXT, 0, (LPARAM)g_tt.doc.groups[g_group]);
        SendMessage(GetDlgItem(hDlg, 0x3f8), CB_SETCURSEL, g_group, 0);
    }
    rec = g_rec;
    if (!g_adding) {
        SendMessage(GetDlgItem(hDlg, 0x404), WM_SETTEXT, 0, (LPARAM)rec->id);
        SendMessage(GetDlgItem(hDlg, 0x3f6), WM_SETTEXT, 0, (LPARAM)rec->text);
        SendMessage(GetDlgItem(hDlg, 0x3fc), WM_SETTEXT, 0, (LPARAM)rec->text);
        _itoa(rec->x, number, 10);
        SendMessage(GetDlgItem(hDlg, 0x3f4), WM_SETTEXT, 0, (LPARAM)number);
        _itoa(rec->y, number, 10);
        SendMessage(GetDlgItem(hDlg, 0x3f5), WM_SETTEXT, 0, (LPARAM)number);
        SendMessage(GetDlgItem(hDlg, 0x3f8), WM_SETTEXT, 0, (LPARAM)g_tt.doc.groups[rec->group]);
        SendMessage(GetDlgItem(hDlg, 0x3f8), CB_SETCURSEL, rec->group, 0);
    }
}

void SavePlacement(HWND hWnd)
{
    GetWindowPlacement(hWnd, &g_placement);
}

void RestorePlacement(HWND hWnd)
{
    if (g_placement.length == 0)
        g_placement.length = sizeof(WINDOWPLACEMENT);
    else
        SetWindowPlacement(hWnd, &g_placement);
}

BOOL CALLBACK RecordDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        RestorePlacement(hDlg);
        InitRecordDlg(hDlg);
        break;
    case WM_COMMAND:
        switch (wParam) {
        case IDOK:
            StoreRecord(hDlg);
            SavePlacement(hDlg);
            EndDialog(hDlg, 1);
            g_cancelled = 0;
            return TRUE;
        case IDCANCEL:
            SavePlacement(hDlg);
            EndDialog(hDlg, 0);
            g_cancelled = 1;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/* ---------------------------------------------------------------------- */
/* Sorting (qsort), by the column clicked */

int __cdecl CompareGroupIndex(const void *pa, const void *pb)
{
    const TEXTREC *a = pa;
    const TEXTREC *b = pb;

    return (a->group - b->group) * 0x10000 + a->index - b->index;
}

int __cdecl CompareId(const void *pa, const void *pb)
{
    const TEXTREC *a = pa;
    const TEXTREC *b = pb;

    if (!g_descending)
        return strcmp(a->id, b->id);
    return strcmp(b->id, a->id);
}

int __cdecl CompareText(const void *pa, const void *pb)
{
    const TEXTREC *a = pa;
    const TEXTREC *b = pb;
    int r;

    if (!g_descending) {
        r = strcmp(a->text, b->text);
        if (r)
            return r;
        return strcmp(a->id, b->id);
    }
    r = strcmp(b->text, a->text);
    if (r)
        return r;
    return strcmp(b->id, a->id);
}

/* near: the descending branch loads a->x through eax (2 bytes). */
int __cdecl ComparePosition(const void *pa, const void *pb)
{
    const TEXTREC *a = pa;
    const TEXTREC *b = pb;

    if (!g_descending) {
        if (a->x - b->x)
            return a->x - b->x;
        return strcmp(a->id, b->id);
    }
    if (b->x - a->x)
        return b->x - a->x;
    return strcmp(b->id, a->id);
}

int __cdecl CompareGroup(const void *pa, const void *pb)
{
    const TEXTREC *a = pa;
    const TEXTREC *b = pb;
    int r;

    if (!g_descending) {
        r = strcmp(g_tt.doc.groups[a->group], g_tt.doc.groups[b->group]);
        if (r)
            return r;
        return strcmp(a->id, b->id);
    }
    r = strcmp(g_tt.doc.groups[b->group], g_tt.doc.groups[a->group]);
    if (r)
        return r;
    return strcmp(b->id, a->id);
}

/* (hWnd is not used: the callers pass one) */
void SortRecords(HWND hWnd)
{
    qsort(g_tt.doc.recs, g_tt.doc.nrecs, sizeof(TEXTREC), CompareGroupIndex);
}

void SortByName(HWND hWnd, TEXTDOC *doc)
{
    qsort(doc->recs, doc->nrecs, sizeof(TEXTREC), CompareId);
}

/* (the argument is not used: the caller passes g_group) */
TEXTREC *FirstInCurrentGroup(unsigned int group)
{
    TEXTREC *rec = g_tt.doc.recs;
    unsigned int i;

    for (i = 0; i < (unsigned int)g_tt.doc.nrecs; i++, rec++)
        if (rec->group == g_group)
            return rec;
    return NULL;
}

int CountCurrentGroup(unsigned int group)
{
    TEXTREC *rec = g_tt.doc.recs;
    int count = 0;
    unsigned int i;

    for (i = 0; i < (unsigned int)g_tt.doc.nrecs; i++, rec++)
        if (rec->group == g_group)
            count++;
    return count;
}

void RenumberGroup(unsigned int group)
{
    unsigned short index = 0;
    unsigned int i;
    TEXTREC *rec;

    for (i = 0, rec = g_tt.doc.recs; i < (unsigned int)g_tt.doc.nrecs; i++, rec++)
        if (rec->group == group)
            rec->index = index++;
}

void SortCurrentGroup(HWND hWnd)
{
    int count;
    TEXTREC *first;

    SortRecords(hWnd);
    count = CountCurrentGroup(g_group);
    first = FirstInCurrentGroup(g_group);
    g_descending = 0;
    if (count)
        qsort(first, count, sizeof(TEXTREC), CompareId);
    RenumberGroup(g_group);
    RefreshList();
}

int EditRecord(HWND hWnd, int item, TEXTREC *rec)
{
    int result;

    if (rec == NULL) {
        g_adding = 1;
        if (g_tt.doc.ngroups == 0)
            return item;
    } else
        g_adding = 0;
    g_rec = rec;
    result = DialogBoxParam(g_tt.hInstance, MAKEINTRESOURCE(107), hWnd, RecordDlgProc, 0);
    RenumberGroup(g_group);
    RefreshList();
    SetFocus(g_hList);
    ListView_Select(g_hList, item);
    return result;
}

void OnGroupChange(HWND hWnd)
{
    int sel;

    sel = SendMessage(g_hCombo, CB_GETCURSEL, 0, 0);
    g_viewGroup = SendMessage(g_hCombo, CB_GETITEMDATA, sel, 0);
    if (g_viewGroup)
        EnableMenuItem(GetMenu(hWnd), 40020, MF_ENABLED);
    else
        EnableMenuItem(GetMenu(hWnd), 40020, MF_GRAYED | MF_DISABLED);
    g_group = g_viewGroup - 1;
    if (g_group < 0)
        g_group = 0;
    RefreshList();
}

void AskToSave(HWND hWnd)
{
    char message[128];

    sprintf(message, "%s has not been saved, do you wish to save changes?", g_fileName);
    if (MessageBox(hWnd, message, "Changes not saved!", MB_YESNO) == IDYES)
        SaveFile(hWnd, 0);
}

/* Compares a record of the document with one of `other` by group name */
int CompareGroupName(TEXTREC *a, TEXTREC *b, TEXTDOC *other)
{
    int r;

    if (!g_descending) {
        r = strcmp(g_tt.doc.groups[a->group], other->groups[b->group]);
        if (r)
            return r;
        return strcmp(a->id, b->id);
    }
    r = strcmp(other->groups[b->group], g_tt.doc.groups[a->group]);
    if (r)
        return r;
    return strcmp(b->id, a->id);
}

/* Merge: the texts and positions of a newer file put in the records of
 * this one that have the same group and ID; a report in stats.txt */
/* near: retail zeroes the counters through eax and keeps the FILE in ebx; ours keeps a zero register. */
void MergeFile(HWND hWnd)
{
    FILE *f;
    char *matched;
    unsigned int i;
    unsigned int j;
    TEXTREC *rec;
    TEXTREC *other;
    int merged;
    int unmatchedNew;
    int unmatchedOld;
    TEXTDOC doc;
    char newName[256];
    char oldName[256];

    unmatchedOld = 0;
    unmatchedNew = 0;
    merged = 0;
    matched = malloc(g_tt.doc.nrecs);
    memset(matched, 0, g_tt.doc.nrecs);
    strcpy(newName, g_fileName);
    doc.groups = NULL;
    doc.ngroups = 0;
    doc.recs = NULL;
    doc.nrecs = 0;
    OpenTextFile(hWnd, &doc);
    other = doc.recs;
    strcpy(oldName, g_fileName);
    f = fopen("stats.txt", "w+");
    fprintf(f, "     ERR01 is an unmatched record from the OLD file   \n");
    fprintf(f, "     ERR02 is an unmatched record from the NEW file   \n");
    fprintf(f, "######################################################\n\n");
    fprintf(f, "%s merged into %s\n\n", oldName, newName);
    fprintf(f, "Old file, %s, has %d records\n", oldName, doc.nrecs);
    fprintf(f, "New file, %s, has %d records\n", newName, g_tt.doc.nrecs);
    fprintf(f, "------------------------------------------------------\n");
    fprintf(f, "CODE    GROUP NAME                       ID NAME      \n");
    fprintf(f, "------------------------------------------------------\n");
    for (j = 0; j < (unsigned int)doc.nrecs; j++, other++) {
        for (i = 0, rec = g_tt.doc.recs; i < (unsigned int)g_tt.doc.nrecs; i++, rec++) {
            if (CompareId(rec, other) == 0 && CompareGroupName(rec, other, &doc) == 0) {
                if (rec->text == NULL)
                    rec->text = malloc(strlen(other->text) + 1);
                else
                    rec->text = realloc(rec->text, strlen(other->text) + 1);
                strcpy(rec->text, other->text);
                rec->x = other->x;
                rec->y = other->y;
                merged++;
                matched[i] = 1;
                break;
            }
        }
        if (i >= (unsigned int)g_tt.doc.nrecs) {
            unmatchedOld++;
            fprintf(f, "[ERR01] %-32s %-32s\n", doc.groups[other->group], other->id);
        }
    }
    for (i = 0, rec = g_tt.doc.recs; i < (unsigned int)g_tt.doc.nrecs; i++, rec++) {
        if (!matched[i]) {
            unmatchedNew++;
            fprintf(f, "[ERR02] %-32s %-32s\n", g_tt.doc.groups[rec->group], rec->id);
        }
    }
    fprintf(f, "------------------------------------------------------\n");
    fprintf(f, "Number of OLD records umatched = %u\n", unmatchedOld);
    fprintf(f, "Number of NEW records umatched = %u\n", unmatchedNew);
    fprintf(f, "Total number of records merged = %u\n\n\n", merged);
    free(doc.groups);
    free(doc.recs->text);
    free(doc.recs);
    RefreshList();
    g_dirty = 1;
    fclose(f);
    strcpy(g_fileName, newName);
}

/* MergeFile for the command line: `path` into the loaded file, the report
 * to `log` */
/* near: as MergeFile. */
void MergeFiles(char *path, FILE *log)
{
    char *matched;
    unsigned int i;
    unsigned int j;
    TEXTREC *rec;
    TEXTREC *other;
    int merged;
    int unmatchedNew;
    int unmatchedOld;
    TEXTDOC doc;
    char newName[256];
    char oldName[256];

    unmatchedOld = 0;
    unmatchedNew = 0;
    merged = 0;
    matched = malloc(g_tt.doc.nrecs);
    memset(matched, 0, g_tt.doc.nrecs);
    strcpy(newName, g_fileName);
    doc.groups = NULL;
    doc.ngroups = 0;
    doc.recs = NULL;
    doc.nrecs = 0;
    LoadRcFile(path, &doc);
    other = doc.recs;
    strcpy(oldName, g_fileName);
    fprintf(log, "######################################################\n\n");
    fprintf(log, "%s merged into %s\n\n", oldName, newName);
    fprintf(log, "Old file, %s, has %d records\n", oldName, doc.nrecs);
    fprintf(log, "New file, %s, has %d records\n", newName, g_tt.doc.nrecs);
    fprintf(log, "------------------------------------------------------\n");
    fprintf(log, "CODE    GROUP NAME                       ID NAME      \n");
    fprintf(log, "------------------------------------------------------\n");
    for (j = 0; j < (unsigned int)doc.nrecs; j++, other++) {
        for (i = 0, rec = g_tt.doc.recs; i < (unsigned int)g_tt.doc.nrecs; i++, rec++) {
            if (CompareId(rec, other) == 0 && CompareGroupName(rec, other, &doc) == 0) {
                if (rec->text == NULL)
                    rec->text = malloc(strlen(other->text) + 1);
                else
                    rec->text = realloc(rec->text, strlen(other->text) + 1);
                strcpy(rec->text, other->text);
                merged++;
                rec->x = other->x;
                rec->y = other->y;
                matched[i] = 1;
                break;
            }
        }
        if (i >= (unsigned int)g_tt.doc.nrecs) {
            unmatchedOld++;
            fprintf(log, "[ERR01] %-32s %s\n", doc.groups[other->group], other->id);
        }
    }
    for (i = 0, rec = g_tt.doc.recs; i < (unsigned int)g_tt.doc.nrecs; i++, rec++) {
        if (!matched[i]) {
            unmatchedNew++;
            fprintf(log, "[ERR02] %-32s %s\n", g_tt.doc.groups[rec->group], rec->id);
        }
    }
    fprintf(log, "------------------------------------------------------\n");
    fprintf(log, "Number of OLD records umatched = %u\n", unmatchedOld);
    fprintf(log, "Number of NEW records umatched = %u\n", unmatchedNew);
    fprintf(log, "Total number of records merged = %u\n\n\n", merged);
    free(doc.groups);
    free(doc.recs->text);
    free(doc.recs);
    g_dirty = 1;
    strcpy(g_fileName, newName);
}

int FindRecord(unsigned int group, char *id)
{
    unsigned int i;
    TEXTREC *rec;

    for (i = 0, rec = g_tt.doc.recs; i < (unsigned int)g_tt.doc.nrecs; i++, rec++)
        if (rec->group == group && strcmp(rec->id, id) == 0)
            return 1;
    return 0;
}

/* near: the zero register (edi in retail, ebx in ours) and store order. */
void ExportFile(HWND hWnd)
{
    OPENFILENAME ofn;
    char file[256];
    char filter[256] = "Tab-delimited Text File (*.txt)\0*.txt\0\0";
    char message[300];
    FILE *log;
    FILE *f;
    int i;
    TEXTREC *rec;

    file[0] = g_empty[0];
    memset(file + 1, 0, sizeof(file) - 1);
    memset(&ofn, 0, sizeof(ofn));
    ofn.lpstrFilter = filter;
    i = 0;
    ofn.hwndOwner = hWnd;
    ofn.lStructSize = sizeof(ofn);
    ofn.nFilterIndex = 1;
    ofn.nMaxFile = 255;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.lpstrTitle = "Load Import Text File";
    ofn.lpstrDefExt = "txt";
    ofn.lpstrFile = file;
    if (!GetSaveFileName(&ofn)) {
        MessageBox(hWnd, "Export Not Completed", NULL, MB_OK);
        return;
    }
    log = fopen("stats.txt", "w+");
    fprintf(log, "Import Results:\n\n");
    f = fopen(file, "w+");
    if (f == NULL) {
        MessageBox(hWnd, "Can't open export file", NULL, MB_OK);
        return;
    }
    SortRecords(hWnd);
    for (rec = g_tt.doc.recs; i < g_tt.doc.nrecs; i++, rec++)
        fprintf(f, "%s\t%s\t%s\t%i\t%i\n", rec->id, rec->text, g_tt.doc.groups[rec->group], rec->x, rec->y);
    fclose(f);
    fclose(log);
    sprintf(message, "Saved out %s", file);
    MessageBox(hWnd, message, "Save To Text File", MB_OK);
    RenumberGroup(g_group);
    RefreshList();
}

/* near: the stack slot of `log` (0x28 in retail, 0x24 in ours) and the code after it. */
void ImportFile(HWND hWnd)
{
    OPENFILENAME ofn;
    char file[256];
    char filter[256] = "Tab-delimited Text File (*.txt)\0*.txt\0\0";
    unsigned short x;
    unsigned short y;
    FILE *log;
    FILE *f;
    int n;
    int line;
    unsigned int group;
    TEXTREC *rec;
    char groupName[32];
    char id[32];
    char text[65536];
    int i;

    file[0] = g_empty[0];
    memset(file + 1, 0, sizeof(file) - 1);
    memset(&ofn, 0, sizeof(ofn));
    x = 0;
    y = 0;
    ofn.hwndOwner = hWnd;
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = filter;
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = file;
    ofn.nMaxFile = 255;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.lpstrTitle = "Load Import Text File";
    ofn.lpstrDefExt = "txt";
    if (!GetOpenFileName(&ofn)) {
        MessageBox(hWnd, "Import Not Completed", NULL, MB_OK);
        return;
    }
    log = fopen("stats.txt", "w+");
    f = fopen(file, "r");
    if (f == NULL) {
        MessageBox(hWnd, "Can't open import file", NULL, MB_OK);
        return;
    }
    line = 0;
    do {
        line++;
        n = fscanf(f, "%[^\t] %[^\t] %[^\t] %hu %hu ", id, text, groupName, &x, &y);
        if (n < 3 && n != -1) {
            fprintf(log, "Error line %i: ID:%s\tName:%s\tGroup:%s\tX,Y:%i,%i\n", line, id, text, groupName, x, y);
            continue;
        }
        TrimRight(groupName);
        group = FindGroup(groupName);
        if (group == (unsigned int)-1) {
            AddGroup();
            strcpy(g_tt.doc.groups[g_tt.doc.ngroups - 1], groupName);
            group = g_tt.doc.ngroups - 1;
        }
        TrimRight(id);
        if (FindRecord(group, id)) {
            fprintf(log, "Line %i: An entry already exists with the ID: %s in GROUP: %s\n", line, id, groupName);
            continue;
        }
        AddRecord();
        rec = &g_tt.doc.recs[g_tt.doc.nrecs - 1];
        strcpy(rec->id, id);
        rec->text = malloc(strlen(text) + 1);
        strcpy(rec->text, text);
        rec->x = x;
        rec->group = group;
        rec->y = y;
    } while (n != -1);
    fclose(f);
    fclose(log);
    for (i = 0; i < g_tt.doc.ngroups; i++)
        RenumberGroup(i);
    RefreshList();
}

void OnDestroy(void)
{
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    int item;
    TEXTREC *rec;
    int key;
    int result;
    char text[128];
    char path[260];

    switch (message) {
    case WM_PAINT:
        BeginPaint(hWnd, &ps);
        EndPaint(hWnd, &ps);
        return 0;
    case WM_CREATE:
        InitIniPath();
        LoadIni(g_iniPath);
        UpdateFileMenu(hWnd);
        return 0;
    case WM_DESTROY:
        OnDestroy();
        PostQuitMessage(0);
        return 0;
    case WM_SIZE:
        OnSize(wParam, lParam);
        return 0;
    case WM_CLOSE:
        if (g_dirty)
            AskToSave(hWnd);
        DestroyWindow(hWnd);
        break;
    case WM_NOTIFY:
        if (((NMHDR *)lParam)->hwndFrom == g_hList &&
            (result = ListView_Notify(g_hList, wParam, (NMHDR *)lParam, &item, (LPARAM *)&rec, text, &key)) != 0) {
            if (result == 3) {
                g_item = item;
                EditRecord(hWnd, item, rec);
                return 0;
            }
            if (result == 1) {
                if (item == g_sortColumn) {
                    g_descending = !g_descending;
                    SortList();
                    RefreshList();
                    return 0;
                }
                g_sortColumn = item;
                g_descending = 0;
                SortList();
                RefreshList();
                return 0;
            }
            if (result == 5) {
                if (key == VK_RETURN) {
                    g_item = item;
                    EditRecord(hWnd, item, rec);
                    return 0;
                }
                if (key == VK_DELETE) {
                    g_item = item;
                    DeleteRecord(hWnd, rec);
                    return 0;
                }
            }
        }
        break;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case MRU_FIRST:
            LoadRcFile(g_mru[0], &g_tt.doc);
            RefreshList();
            return 0;
        case MRU_FIRST + 1:
            LoadRcFile(g_mru[1], &g_tt.doc);
            RefreshList();
            return 0;
        case MRU_FIRST + 2:
            LoadRcFile(g_mru[2], &g_tt.doc);
            RefreshList();
            return 0;
        case MRU_FIRST + 3:
            LoadRcFile(g_mru[3], &g_tt.doc);
            RefreshList();
            return 0;
        case IDC_GROUPCOMBO:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                OnGroupChange(hWnd);
                return 0;
            }
            break;
        case 40008:
            OpenTextFile(hWnd, &g_tt.doc);
            RefreshList();
            return 0;
        case IDM_EXIT:
            PostMessage(hWnd, WM_CLOSE, wParam, lParam);
            return 0;
        case 40004:
            SaveFile(hWnd, 1);
            return 0;
        case 40009:
            SaveFile(hWnd, 0);
            return 0;
        case 40023:
            ExportFile(hWnd);
            return 0;
        case 40021:
            ImportFile(hWnd);
            return 0;
        case 40017:
            MergeFile(hWnd);
            return 0;
        case 40015:
            SaveFile(hWnd, 0);
            return 0;
        case 40016:
            SaveTextFile(hWnd);
            return 0;
        case 40018:
            strcpy(path, g_fileName);
            SaveBinFileBlank(path);
            return 0;
        case 40012:
            EditGroups();
            RefreshList();
            return 0;
        case 40020:
            SortCurrentGroup(hWnd);
            return 0;
        }
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

BOOL RegisterTextToolClass(HINSTANCE hInstance)
{
    WNDCLASS wc;

    wc.hInstance = hInstance;
    wc.style = 0;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(110));
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = GetStockObject(LTGRAY_BRUSH);
    wc.lpszMenuName = MAKEINTRESOURCE(101);
    wc.lpszClassName = "TextToolClass";
    RegisterClass(&wc);
    return TRUE;
}

BOOL CreateMainWindow(HINSTANCE hInstance, int nCmdShow)
{
    char title[128];

    InitCommonControls();
    sprintf(title, "%s %s", "Text Tool", "1.10.22");
    g_tt.hInstance = hInstance;
    g_tt.hWnd = CreateWindowEx(0, "TextToolClass", title,
                               WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                               CW_USEDEFAULT, CW_USEDEFAULT, 825, 675, NULL, NULL, hInstance, NULL);
    if (g_tt.hWnd == NULL)
        return FALSE;
    CreateControls(g_tt.hWnd);
    ShowWindow(g_tt.hWnd, nCmdShow);
    UpdateWindow(g_tt.hWnd);
    return TRUE;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    MSG msg;

    memset(&g_tt, 0, sizeof(g_tt));
    if (ParseCommandLine(lpCmdLine))
        return 0;
    if (!RegisterTextToolClass(hInstance))
        return 0;
    if (!CreateMainWindow(hInstance, nCmdShow))
        return 0;
    RefreshList();
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        TranslateAccelerator(g_tt.hWnd, g_tt.hAccel, &msg);
        DispatchMessage(&msg);
    }
    return msg.wParam;
}

/* ---------------------------------------------------------------------- */
/* The command line:
 *   texttool /M <old.rc> <new dir or file> [<output dir>]  merge
 *   texttool <file.rc>                                     open
 * with /TB, the .bin files are SaveBinFileBlank's */

/* near: retail keeps the /M pointer in a stack slot; ours in edi. Not worked further. */
int ParseCommandLine(char *cmdline)
{
    char *line = cmdline;
    char *merge;
    char *rc;
    char *a;
    char *b;
    char *c;

    _strupr(line);
    g_binaryText = strstr(line, "/TB") != NULL;
    merge = strstr(line, "/M");
    rc = strstr(line, ".RC");
    cmdline = merge;
    if (merge != NULL) {
        while (!isspace(*cmdline))
            cmdline++;
        cmdline++;
        a = NextArg(&cmdline);
        b = NextArg(&cmdline);
        c = NextArg(&cmdline);
        return CommandLineMerge(a, b, c);
    }
    if (rc == NULL)
        return 0;
    for (;;) {
        if (isspace(*rc) || *rc == 0) {
            while (!isspace(*rc))
                rc--;
            break;
        }
        if (*rc == '"') {
            *rc = 0;
            while (*--rc != '"')
                ;
            break;
        }
        rc++;
    }
    LoadRcFile(rc + 1, &g_tt.doc);
    return 0;
}

/* near: the quoted loop: retail tests at the top and jumps back; ours rotates it (for(;;)/break tried). */
char *NextArg(char **p)
{
    char *start;
    int quoted = 0;

    while (isspace(**p))
        (*p)++;
    if (**p == '"') {
        quoted = 1;
        (*p)++;
    }
    start = *p;
    if (quoted != 1) {
        while (!isspace(**p) && **p != 0)
            (*p)++;
    } else {
        for (;;) {
            if (**p == '"')
                break;
            (*p)++;
        }
    }
    if (**p != 0) {
        **p = 0;
        (*p)++;
    }
    return start;
}

/* near: ebp/ebx swapped (merge kind and FindFirstFile). Not worked further. */
int CommandLineMerge(char *input, char *mergeWith, char *output)
{
    HANDLE hFind;
    HANDLE hMergeFind;
    WIN32_FIND_DATA found;
    WIN32_FIND_DATA mergeFound;
    char inputPath[260];
    char mergePath[260];
    char logPath[260];
    char outPath[260];
    int mergeKind;
    int outKind;
    FILE *log;

    inputPath[0] = g_empty[0];
    logPath[0] = g_empty[0];
    memset(inputPath + 1, 0, sizeof(inputPath) - 1);
    mergePath[0] = g_empty[0];
    memset(logPath + 1, 0, sizeof(logPath) - 1);
    outPath[0] = g_empty[0];
    memset(mergePath + 1, 0, sizeof(mergePath) - 1);
    memset(outPath + 1, 0, sizeof(outPath) - 1);
    hFind = FindFirstFile(input, &found);
    if (hFind == INVALID_HANDLE_VALUE) {
        MessageBox(NULL, "Unable to find input file", "Command Line Merge", MB_ICONHAND);
        return 0;
    }
    strcpy(inputPath, input);
    ReplaceName(inputPath, found.cFileName);
    mergeKind = PathKind(mergeWith);
    if (mergeKind == -1) {
        MessageBox(NULL, "Merge Directory: Improper Arguemnt", "Command Line Merge", MB_ICONHAND);
        return 0;
    }
    strcpy(mergePath, BuildPath(mergeWith, found.cFileName, mergeKind));
    hMergeFind = FindFirstFile(mergePath, &mergeFound);
    if (hMergeFind == INVALID_HANDLE_VALUE) {
        MessageBox(NULL, "Unable to find merge file", "Command Line Merge", MB_ICONHAND);
        return 0;
    }
    strcpy(logPath, BuildPath(*output ? output : input, "stats.txt", 2));
    log = fopen(logPath, "w+");
    fprintf(log, "     ERR01 is an unmatched record from the OLD file   \n");
    fprintf(log, "     ERR02 is an unmatched record from the NEW file   \n");
    LoadRcFile(inputPath, &g_tt.doc);
    MergeFiles(mergePath, log);
    outKind = PathKind(output);
    strcpy(outPath, *output ? BuildPath(output, found.cFileName, outKind) : BuildPath(input, found.cFileName, 2));
    SaveRcFile(outPath);
    SetExtension(outPath, ".bin");
    if (!g_binaryText)
        SaveBinFile(outPath);
    else
        SaveBinFileBlank(outPath);
    while (FindNextFile(hFind, &found)) {
        strcpy(inputPath, input);
        ReplaceName(inputPath, found.cFileName);
        strcpy(mergePath, BuildPath(mergeWith, found.cFileName, mergeKind));
        FindNextFile(hMergeFind, &mergeFound);
        LoadRcFile(inputPath, &g_tt.doc);
        MergeFiles(mergePath, log);
        strcpy(outPath, *output ? BuildPath(output, found.cFileName, outKind) : BuildPath(input, found.cFileName, 2));
        SaveRcFile(outPath);
        SetExtension(outPath, ".bin");
        if (!g_binaryText)
            SaveBinFile(outPath);
        else
            SaveBinFileBlank(outPath);
    }
    fclose(log);
    return 1;
}

/* -1: no path; 0: a directory (drive and directory, no name); 1: a file */
/* near: retail loads fname[0] once before both tests. */
int PathKind(char *path)
{
    char drive[4];
    char ext[256];
    char fname[256];
    char dir[256];
    char copy[260];

    if (*path) {
        strcpy(copy, path);
        _splitpath(copy, drive, dir, fname, ext);
        if (drive[0]) {
            if (dir[0] && fname[0] == 0 && ext[0] == 0)
                return 0;
            if (dir[0] && fname[0])
                return 1;
        }
    }
    return -1;
}

char *BuildPath(char *path, char *name, int kind)
{
    if (kind == -1)
        return g_none;
    if (kind == 1)
        return path;
    if (kind == 0) {
        strcpy(g_path, path);
        strcat(g_path, name);
        return g_path;
    }
    if (kind == 2) {
        strcpy(g_path, path);
        ReplaceName(g_path, name);
        return g_path;
    }
    return g_empty;
}

/* `path` with its name and extension those of `name` */
void ReplaceName(char *path, char *name)
{
    char drive[4];
    char drive2[4];
    char dir[256];
    char newext[256];
    char copy[260];
    char newname[256];
    char ext[256];
    char dir2[256];
    char fname[256];

    _splitpath(path, drive, dir, fname, ext);
    strcpy(copy, name);
    _splitpath(copy, drive2, dir2, newname, newext);
    _makepath(path, drive, dir, newname, newext);
}

/* ---------------------------------------------------------------------- */
/* The main window: the group combo box, the list, the line count */

void CreateControls(HWND hWnd)
{
    HWND hLabel;

    hLabel = CreateWindowEx(0, "STATIC", "View Group:", WS_CHILD | WS_VISIBLE, 5, 20, 100, 20,
                            hWnd, NULL, g_tt.hInstance, NULL);
    SendMessage(hLabel, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    g_hCombo = CreateWindowEx(WS_EX_CLIENTEDGE, "COMBOBOX", NULL,
                              WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST, 5, 40, 300, 200,
                              hWnd, NULL, g_tt.hInstance, NULL);
    SetWindowLong(g_hCombo, GWL_ID, IDC_GROUPCOMBO);
    SendMessage(g_hCombo, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    g_hList = CreateListView(hWnd, 0x208, 5, 90, 800, 500);
    ListView_AddColumn(g_hList, 0, "ID", 0, 150);
    ListView_AddColumn(g_hList, 1, "Text", 0, 350);
    ListView_AddColumn(g_hList, 2, "Position", 0, 60);
    ListView_AddColumn(g_hList, 3, "Justify Type", 0, 75);
    ListView_AddColumn(g_hList, 4, "Group Name", 0, 150);
    g_hCount = CreateWindowEx(WS_EX_RIGHT, "STATIC", "Line Count: 0000", WS_CHILD | WS_VISIBLE,
                              600, 600, 200, 20, hWnd, NULL, g_tt.hInstance, NULL);
    SendMessage(g_hCount, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    EnableMenuItem(GetMenu(hWnd), 40020, MF_GRAYED | MF_DISABLED);
}

int AddListItem(TEXTREC *rec)
{
    int item;
    char position[32];

    item = ListView_AddItem(g_hList, (LPARAM)rec, 0);
    ListView_SetText(g_hList, item, 0, rec->id);
    ListView_SetText(g_hList, item, 1, rec->text);
    sprintf(position, "%d,%d", rec->x, rec->y);
    ListView_SetText(g_hList, item, 2, position);
    ListView_SetText(g_hList, item, 3, "LEFT");
    ListView_SetText(g_hList, item, 4, g_tt.doc.groups[rec->group]);
    return item;
}

int AddNewItem(void)
{
    int item;

    item = ListView_AddItem(g_hList, 0, 0);
    ListView_SetText(g_hList, item, 0, "<<<NEW STRING>>>");
    ListView_SetText(g_hList, item, 1, "???");
    ListView_SetText(g_hList, item, 2, "???,???");
    ListView_SetText(g_hList, item, 3, "???");
    ListView_SetText(g_hList, item, 4, "???");
    return item;
}

/* near: retail decrements g_viewGroup in eax itself; ours keeps a copy. */
void RefreshList(void)
{
    unsigned int i;
    TEXTREC *rec;
    char *name;
    char count[32];

    ListView_Clear(g_hList);
    SendMessage(g_hCombo, CB_RESETCONTENT, 0, 0);
    for (i = 0, rec = g_tt.doc.recs; i < (unsigned int)g_tt.doc.nrecs; i++, rec++)
        if (g_viewGroup == 0 || rec->group == g_viewGroup - 1)
            AddListItem(rec);
    AddNewItem();
    SendMessage(g_hCombo, CB_ADDSTRING, 0, (LPARAM)"ALL GROUPS");
    SendMessage(g_hCombo, CB_SETITEMDATA, 0, 0);
    if (g_tt.doc.ngroups) {
        name = g_tt.doc.groups[0];
        for (i = 1; i <= (unsigned int)g_tt.doc.ngroups; i++) {
            SendMessage(g_hCombo, CB_ADDSTRING, 0, (LPARAM)name);
            SendMessage(g_hCombo, CB_SETITEMDATA, i, i);
            name += sizeof(GROUPNAME);
        }
    }
    if (SendMessage(g_hCombo, CB_SETCURSEL, g_viewGroup, 0) == CB_ERR)
        SendMessage(g_hCombo, CB_SETCURSEL, 0, 0);
    sprintf(count, "Line Count: %4d", ListView_Count(g_hList) - 1);
    SendMessage(g_hCount, WM_SETTEXT, 0, (LPARAM)count);
    SetFocus(g_hList);
    ListView_Select(g_hList, g_item);
}

void SortList(void)
{
    int (__cdecl *compare)(const void *, const void *);

    if (g_sortColumn == 0)
        compare = CompareId;
    else if (g_sortColumn == 1)
        compare = CompareText;
    else if (g_sortColumn == 2)
        compare = ComparePosition;
    else if (g_sortColumn == 4)
        compare = CompareGroup;
    else
        compare = CompareGroupIndex;
    qsort(g_tt.doc.recs, g_tt.doc.nrecs, sizeof(TEXTREC), compare);
}

void OnSize(int type, unsigned int size)
{
    int comboWidth = 300;
    int cx;
    int cy;
    int width;

    if (type != SIZE_MINIMIZED) {
        cx = size & 0xffff;
        cy = size >> 16;
        width = cx - 25;
        if (width < comboWidth)
            comboWidth = width;
        MoveWindow(g_hCombo, 5, 40, comboWidth, 200, TRUE);
        MoveWindow(g_hList, 5, 90, width, cy - 125, TRUE);
        MoveWindow(g_hCount, cx - 225, cy - 25, 200, 20, TRUE);
    }
}

/* ibgl.cpp -- IBGL.dll: the entry points */
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include "ibgl.h"

const char *ibgl_szIniRule =
    "//##############################################################";
const char *ibgl_szEmpty = "";

static IBGlDll *s_dll;          /* 0x10020d84 */
static void *s_mutex;           /* 0x10020d88 */

/* 0x10002050 */
extern "C" __declspec(dllexport) int ibdll_MsgHandler(IBDLLMSG *msg)
{
    int a, b;

    if (s_dll == NULL)
        return -1;
    xnmutex_Lock(s_mutex);
    if (msg != NULL) {
        switch (msg->type) {
        case IBDLL_GETVERSION:
            if (msg->a == 0)
                break;
            if (s_dll->GetVersion(&a) < 0)
                break;
            *(int *)msg->a = a;
            xnmutex_Unlock(s_mutex);
            return 0;
        case IBDLL_SETPAGE:
            if (msg->a == 0)
                break;
            if ((unsigned int)msg->b < 1)
                break;
            if (s_dll->SetPage((const char *)msg->a, msg->b) < 0)
                break;
            xnmutex_Unlock(s_mutex);
            return 0;
        case IBDLL_COMMAND:
            if (msg->a == 0)
                break;
            if ((unsigned int)msg->b < 1)
                break;
            if (s_dll->Command((const char *)msg->a, msg->b,
                               (const char *)msg->c, msg->d) < 0)
                break;
            xnmutex_Unlock(s_mutex);
            return 0;
        case IBDLL_GETPAGE:
            if (s_dll->GetPage((char **)&a, &b) < 0)
                break;
            msg->a = a;
            msg->b = b;
            xnmutex_Unlock(s_mutex);
            return 0;
        }
    }
    xnmutex_Unlock(s_mutex);
    return -1;
}

/* 0x100021d0 */
BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        xnet_Init();
        s_mutex = xnmutex_Create();
        s_dll = IBGlDll_Create();
        return TRUE;
    case DLL_PROCESS_DETACH:
        IBGlDll_Destroy(&s_dll);
        xnmutex_Destroy(s_mutex);
        s_mutex = NULL;
        xnet_Shutdown();
        break;
    }
    return TRUE;
}

/* 0x10002230 */
void IBGlLink::SetUrl(const char *s)
{
    if (s == NULL) {
        url[0] = 0;
        return;
    }
    xnstr_Copy(url, s, sizeof(url));
}

/* 0x10002260: the entry of the flag table with this name (any case) */
GLFLAG *ibgl_FindFlag(GLFLAG *t, const char *name)
{
    if (t == NULL)
        return NULL;
    if (name == NULL || t->name == NULL)
        return NULL;
    do {
        if (xnstr_SameNoCase(t->name, name))
            return t;
        t++;
    } while (t->name != NULL);
    return NULL;
}

/* 0x100022b0 */
int IBGlField::SetWidth(int w)
{
    if (w < 0)
        w = 0;
    else if (w > 0x400)
        w = 0x400;
    width = w;
    return 0;
}

/* 0x100022e0: compares column col of two games: as numbers if both are */
int ibgl_CompareGames(IBGlGameEntry *a, IBGlGameEntry *b, int col)
{
    char *s1, *s2;
    int d;

    s1 = a->values[col];
    s2 = b->values[col];
    if (*s1 >= '0' && *s1 <= '9' && *s2 >= '0' && *s2 <= '9') {
        int n1 = atol(s1);
        int n2 = atol(s2);
        d = n1 - n2;
    }
    else
        d = _stricmp(s1, s2);
    if (d < 0)
        return -1;
    return d > 0;
}

/* 0x10002350: swaps two games in the list, and the two pointers */
void ibgl_SwapGames(IBGl *gl, IBGlGameEntry **pa, IBGlGameEntry **pb)
{
    IBGlGameEntry *a, *prev, *next;

    prev = (*pa)->prev;
    next = (*pa)->next;
    a = *pa;
    if ((*pb)->prev == *pa)
        (*pa)->prev = *pb;
    else
        (*pa)->prev = (*pb)->prev;
    if ((*pb)->next == *pa)
        (*pa)->next = *pb;
    else
        (*pa)->next = (*pb)->next;
    if (prev == *pb)
        (*pb)->prev = *pa;
    else
        (*pb)->prev = prev;
    if (next == *pb)
        (*pb)->next = *pa;
    else
        (*pb)->next = next;
    if ((*pa)->prev != NULL)
        (*pa)->prev->next = *pa;
    else
        gl->gameHead = *pa;
    if ((*pa)->next != NULL)
        (*pa)->next->prev = *pa;
    else
        gl->gameTail = *pa;
    if ((*pb)->prev != NULL)
        (*pb)->prev->next = *pb;
    else
        gl->gameHead = *pb;
    if ((*pb)->next != NULL)
        (*pb)->next->prev = *pb;
    else
        gl->gameTail = *pb;
    *pa = *pb;
    *pb = a;
}

/* 0x10002420 */
void ibgl_NumberGames(IBGl *gl)
{
    IBGlGameEntry *e;
    int i;

    if (gl == NULL)
        return;
    for (e = gl->gameHead, i = 0; e != NULL; e = e->next, i++)
        e->index = i;
}

/* 0x10002440 */
void ibgl_RemoveGame(IBGlGameEntry *e)
{
    IBGl *gl;

    if (e == NULL)
        return;
    gl = e->gl;
    if (e->prev != NULL)
        e->prev->next = e->next;
    else
        gl->gameHead = e->next;
    if (e->next != NULL)
        e->next->prev = e->prev;
    else
        gl->gameTail = e->prev;
    gl->gameCount--;
    ibgl_NumberGames(gl);
    xnmem_Free(e);
}

/* 0x100024b0 */
void ibgl_RemoveGames(IBGl *gl)
{
    if (gl == NULL)
        return;
    while (gl->gameTail != NULL)
        ibgl_RemoveGame(gl->gameTail);
}

/* 0x100024e0 */
IBGlGameEntry *ibgl_GetGame(IBGl *gl, int n)
{
    IBGlGameEntry *e;
    int i;

    if (gl == NULL)
        return NULL;
    if (n < 0 || n >= gl->gameCount)
        return NULL;
    for (e = gl->gameHead, i = 0; e != NULL; e = e->next, i++)
        if (i == n)
            return e;
    return NULL;
}

/* 0x10002520 */
IBGlGameEntry *ibgl_FindGame(IBGl *gl, int id)
{
    IBGlGameEntry *e;

    if (gl == NULL)
        return NULL;
    for (e = gl->gameHead; e != NULL; e = e->next)
        if (e->row != NULL && e->row->id == id)
            return e;
    return NULL;
}

/* 0x10002550 */
int IBGlField::SetLabel(const char *s)
{
    if (s == NULL) {
        label[0] = 0;
        return 0;
    }
    xnstr_Copy(label, s, sizeof(label));
    return 0;
}

/* 0x10002580 */
int IBGlField::SetData(const char *s)
{
    if (s == NULL) {
        data[0] = 0;
        return 0;
    }
    xnstr_Copy(data, s, sizeof(data));
    return 0;
}

/* 0x100025b0 */
int ibgl_ComparePlayers(IBGlPlayerEntry *a, IBGlPlayerEntry *b, int col)
{
    char *s1, *s2;
    int d;

    s1 = a->values[col];
    s2 = b->values[col];
    if (*s1 >= '0' && *s1 <= '9' && *s2 >= '0' && *s2 <= '9') {
        int n1 = atol(s1);
        int n2 = atol(s2);
        d = n1 - n2;
    }
    else
        d = _stricmp(s1, s2);
    if (d < 0)
        return -1;
    return d > 0;
}

/* 0x10002620 */
void ibgl_SwapPlayers(IBGl *gl, IBGlPlayerEntry **pa, IBGlPlayerEntry **pb)
{
    IBGlPlayerEntry *a, *prev, *next;

    prev = (*pa)->prev;
    next = (*pa)->next;
    a = *pa;
    if ((*pb)->prev == *pa)
        (*pa)->prev = *pb;
    else
        (*pa)->prev = (*pb)->prev;
    if ((*pb)->next == *pa)
        (*pa)->next = *pb;
    else
        (*pa)->next = (*pb)->next;
    if (prev == *pb)
        (*pb)->prev = *pa;
    else
        (*pb)->prev = prev;
    if (next == *pb)
        (*pb)->next = *pa;
    else
        (*pb)->next = next;
    if ((*pa)->prev != NULL)
        (*pa)->prev->next = *pa;
    else
        gl->playerHead = *pa;
    if ((*pa)->next != NULL)
        (*pa)->next->prev = *pa;
    else
        gl->playerTail = *pa;
    if ((*pb)->prev != NULL)
        (*pb)->prev->next = *pb;
    else
        gl->playerHead = *pb;
    if ((*pb)->next != NULL)
        (*pb)->next->prev = *pb;
    else
        gl->playerTail = *pb;
    *pa = *pb;
    *pb = a;
}

/* 0x100026f0 */
void ibgl_NumberPlayers(IBGl *gl)
{
    IBGlPlayerEntry *e;
    int i;

    if (gl == NULL)
        return;
    for (e = gl->playerHead, i = 0; e != NULL; e = e->next, i++)
        e->index = i;
}

/* 0x10002710 */
void ibgl_RemovePlayer(IBGlPlayerEntry *e)
{
    IBGl *gl;

    if (e == NULL)
        return;
    gl = e->gl;
    if (e->prev != NULL)
        e->prev->next = e->next;
    else
        gl->playerHead = e->next;
    if (e->next != NULL)
        e->next->prev = e->prev;
    else
        gl->playerTail = e->prev;
    gl->playerCount--;
    ibgl_NumberPlayers(gl);
    xnmem_Free(e);
}

/* 0x10002780 */
void ibgl_RemovePlayers(IBGl *gl)
{
    if (gl == NULL)
        return;
    while (gl->playerTail != NULL)
        ibgl_RemovePlayer(gl->playerTail);
}

/* 0x100027b0: the default labels */
void IBGlLabels::Init()
{
    strcpy(text[0], "Loading server list...");
    strcpy(text[1], "Getting ping times...");
    strcpy(text[2], "complete");
    strcpy(text[3], "Cancel");
    strcpy(text[4], "");
    strcpy(text[5], "");
    strcpy(text[6], "Total servers");
    strcpy(text[7], "Total players");
    strcpy(text[8], "--");
    strcpy(text[9], "<b>");
    strcpy(text[10], "</b>");
    strcpy(text[11], "");
    strcpy(text[12], "+");
    strcpy(text[13], "");
    strcpy(text[14], "-");
    strcpy(text[15], "");
    strcpy(text[16], "");
    strcpy(text[17], "Found @NumGameServersFound@ out of @TotalGameServers@ game servers using pattern \"@GameNamePattern@\"");
    strcpy(text[18], "Found @NumPlayersFound@ out of @TotalPlayers@ players using pattern \"@PlayerNamePattern@\"");
    strcpy(text[19], "");
    strcpy(text[20], "");
    strcpy(text[21], "");
    strcpy(text[22], "<u>");
    strcpy(text[23], "</u>");
    strcpy(text[24], "<u><font color=#404040>");
    strcpy(text[25], "</font></u>");
    strcpy(text[26], "");
    strcpy(text[27], "");
    strcpy(text[28], "Reload");
    strcpy(text[29], "Ping");
    strcpy(text[30], "Refresh");
    strcpy(text[31], "Top");
    strcpy(text[32], "Previous");
    strcpy(text[33], "Next");
    strcpy(text[34], "Bottom");
    strcpy(text[35], "Page");
    strcpy(text[36], "...");
    strcpy(text[37], "...");
    strcpy(text[38], "Game list last updated");
    strcpy(text[39], "PST");
    strcpy(text[40], "N/A");
    strcpy(text[41], "-");
    strcpy(text[42], "ms");
    strcpy(text[43], "Timeout");
    strcpy(text[44], "");
    strcpy(text[45], "");
    strcpy(text[46], "An error occurred trying to load game list.");
    strcpy(text[47], "Error code");
}

/* 0x10002bb0: writes ibgl.ini */
void IBGlIni::Save()
{
    char line[0x200];
    XNFILE *f;

    if (g_xnet == NULL)
        return;
    f = xnfile_Open(g_xnet->pool, "ibgl.ini", 0x2a, 0);
    if (f == NULL)
        return;
    xnfile_WriteLine(f, ibgl_szIniRule);
    xnfile_WriteLine(f, "// NovaLogic IBGL.DLL INI File");
    xnfile_WriteLine(f, ibgl_szIniRule);
    xnfile_WriteLine(f, "");
    sprintf(line, "VERSION %ld", 2);
    xnfile_WriteLine(f, line);
    xnfile_WriteLine(f, "");
    sprintf(line, "PINGMODE %ld", pingMode);
    xnfile_WriteLine(f, line);
    sprintf(line, "PINGMODEVERSION %ld", pingModeVersion);
    xnfile_WriteLine(f, line);
    xnfile_WriteLine(f, "");
    sprintf(line, "GAMELISTMAX %ld", gameListMax);
    xnfile_WriteLine(f, line);
    sprintf(line, "GAMELISTMAXVERSION %ld", gameListMaxVersion);
    xnfile_WriteLine(f, line);
    xnfile_WriteLine(f, "");
    sprintf(line, "PLAYERLISTMAX %ld", playerListMax);
    xnfile_WriteLine(f, line);
    sprintf(line, "PLAYERLISTMAXVERSION %ld", playerListMaxVersion);
    xnfile_WriteLine(f, line);
    xnfile_WriteLine(f, "");
    sprintf(line, "PINGRESENDTIME %ld", pingResendTime);
    xnfile_WriteLine(f, line);
    sprintf(line, "PINGNUMRESENDSMAX %ld", pingNumResendsMax);
    xnfile_WriteLine(f, line);
    sprintf(line, "PINGNUMMSBETWEENSENDS %ld", pingNumMsBetweenSends);
    xnfile_WriteLine(f, line);
    sprintf(line, "PINGSLEEPQUANTUM %ld", pingSleepQuantum);
    xnfile_WriteLine(f, line);
    xnfile_WriteLine(f, "");
    xnfile_Close(f);
}

/* one color code: the text up to the next '~' gets the color */
#define IBGL_COLOR(p, color) \
    n = p - s; \
    memcpy(tmp, s, n); \
    tmp[n] = 0; \
    strcat(tmp, "<FONT COLOR=\"#" color "\">"); \
    i = strlen(tmp); \
    for (p += 2; *p != 0 && *p != '~'; p++) \
        tmp[i++] = *p; \
    tmp[i] = 0; \
    strcat(tmp, "</FONT>"); \
    if (*p != 0) \
        strcat(tmp, p); \
    changed = 1; \
    strcpy(s, tmp)

/* 0x10002dc0: changes the color codes ~0..~9 of the game names to FONT
 * tags, and each CR LF to <BR>. Returns 1 if the text changed */
int ibgl_ColorCodes(char *s)
{
    char *p;
    int n, i;
    char tmp[0x400];
    int changed;

    changed = 0;
    for (;;) {
        if ((p = strstr(s, "~0")) != NULL) {
            IBGL_COLOR(p, "FFFFFF");
            continue;
        }
        if ((p = strstr(s, "~1")) != NULL) {
            IBGL_COLOR(p, "3CFF3C");
            continue;
        }
        if ((p = strstr(s, "~2")) != NULL) {
            IBGL_COLOR(p, "FF0000");
            continue;
        }
        if ((p = strstr(s, "~3")) != NULL) {
            IBGL_COLOR(p, "008000");
            continue;
        }
        if ((p = strstr(s, "~4")) != NULL) {
            IBGL_COLOR(p, "FFFF00");
            continue;
        }
        if ((p = strstr(s, "~5")) != NULL) {
            IBGL_COLOR(p, "00FFFF");
            continue;
        }
        if ((p = strstr(s, "~6")) != NULL) {
            IBGL_COLOR(p, "808080");
            continue;
        }
        if ((p = strstr(s, "~7")) != NULL) {
            IBGL_COLOR(p, "008080");
            continue;
        }
        if ((p = strstr(s, "~8")) != NULL) {
            IBGL_COLOR(p, "800000");
            continue;
        }
        if ((p = strstr(s, "~9")) != NULL) {
            IBGL_COLOR(p, "80FFFF");
            continue;
        }
        if ((p = strstr(s, "\r\n")) != NULL) {
            n = p - s;
            memcpy(tmp, s, n);
            tmp[n] = 0;
            strcat(tmp, "<BR>");
            strcat(tmp, p + 2);
            changed = 1;
            strcpy(s, tmp);
            continue;
        }
        break;
    }
    return changed;
}

/* 0x10003850: the value of the argument name in a query (a=b&c=d) */
int ibgl_GetArg(const char *s, int len, const char *name, char *out, int size)
{
    char value[0x200];
    char key[0x200];
    const char *end;
    int i;

    if (size < 1)
        return -1;
    if (out == NULL)
        return -1;
    *out = 0;
    if (size > 0x200)
        size = 0x200;
    if (s == NULL)
        return -1;
    if (name == NULL)
        return -1;
    end = s + strlen(s);
    while (s < end) {
        if (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n')
            return -1;
        for (i = 0; *s != '&' && *s != '=' && s < end; s++)
            if (i < 0x1ff)
                key[i++] = *s;
        key[i] = 0;
        if (*s == '=') {
            s++;
            if (s >= end)
                return -1;
            i = 0;
            do {
                if (*s == '&') {
                    s++;
                    break;
                }
                if (i < 0x1ff)
                    value[i++] = *s;
                s++;
            } while (s < end);
            value[i] = 0;
        } else
            value[0] = 0;
        if (xnstr_SameNoCase(name, key)) {
            xnstr_Copy(out, value, size);
            return 0;
        }
    }
    return -1;
}

/* 0x100039c0: 1 if s matches the pattern: * any text, ? any character,
 * # a digit, @ a letter, + one or more characters */
int ibgl_Match(const char *s, const char *pat)
{
    for (;;) {
        if (s == NULL && pat == NULL)
            return 1;
        if (*pat == 0) {
            if (*s != 0)
                return 0;
            return 1;
        }
        if (*pat == '*') {
            pat++;
            if (*pat == 0)
                return 1;
            while (*s != 0) {
                if (ibgl_Match(s, pat))
                    return 1;
                s++;
            }
            continue;
        }
        if (*s == 0)
            return 0;
        if (*pat == '?') {
            pat++;
            s++;
        } else if (*pat == '#') {
            if (*s < '0' || *s > '9')
                return 0;
            pat++;
            s++;
        } else if (*pat == '@') {
            if (*s < 'A')
                return 0;
            if (*s <= 'Z') {
                pat++;
                s++;
            } else {
                if (*s < 'a' || *s > 'z')
                    return 0;
                pat++;
                s++;
            }
        } else if (*pat == '+') {
            pat++;
            s++;
            while (*s != 0) {
                if (ibgl_Match(s, pat))
                    return 1;
                s++;
            }
        } else {
            if (tolower(*pat) != tolower(*s))
                return 0;
            pat++;
            s++;
        }
    }
}

/* 0x10003ae0: replaces each find (any case) in str with repl; the same
 * code as xnstr_ReplaceNoCase. Returns the number of replacements */
int ibgl_ReplaceNoCase(char *str, const char *find, const char *repl)
{
    int count = 0;
    int diff = strlen(repl) - strlen(find);
    const char *f, *s;
    char *src, *dst;
    int n, i;

    while (*str) {
        for (f = find, s = str; *s && toupper(*s) == toupper(*f); s++, f++)
            ;
        if (*f == 0) {
            count++;
            n = strlen(str) - strlen(find) + 1;
            if (diff != 0 && n != 0) {
                if (diff > 0) {
                    src = str + strlen(str) + 1;
                    dst = src + diff;
                    for (i = n; i >= 0; i--)
                        *dst-- = *src--;
                } else {
                    dst = str + strlen(repl);
                    src = str + strlen(find);
                    for (i = 0; i <= n; i++)
                        *dst++ = *src++;
                }
            }
            for (f = repl, dst = str; *f; )
                *dst++ = *f++;
            str += strlen(repl);
        } else
            str++;
    }
    return count;
}

/* 0x10003c60: the smallest and the largest *_ORDER */
void IBGl::CalcOrderRange()
{
    int lo, hi, i, v;

    lo = partOrder[0];
    hi = lo;
    for (i = 1; i < 5; i++) {
        v = partOrder[i];
        if (lo > v)
            lo = v;
        if (hi < v)
            hi = v;
    }
    orderMin = lo;
    orderMax = hi;
}

/* 0x10003cd0: tmpl2 is the page from IBrowse with the IBDLL comment
 * replaced by the body marker, and a head marker */
int IBGl::MakeTemplate()
{
    char *p;
    int n;

    BUF_Truncate(&tmpl2, 0);
    if (tmpl.data != NULL && tmpl.len > 0) {
        BUF_Write(&tmpl2, tmpl.data, tmpl.len);
        p = BUF_FindNoCase(tmpl2.data, "<!--IBDLL:");
        if (p != NULL) {
            BUF_Truncate(&tmpl2, p - tmpl2.data);
            BUF_WriteString(&tmpl2, "<!-- INSERTBODYHERE -->");
            p = BUF_FindNoCase(tmpl.data, "<!--IBDLL:");
            if (p != NULL) {
                p = BUF_FindNoCase(p, "-->");
                if (p != NULL) {
                    p += 3;
                    n = tmpl.len - (p - tmpl.data);
                    if (n > 0)
                        BUF_Write(&tmpl2, p, n);
                }
            }
        }
    }
    BUF_ReplaceNoCase(&tmpl2, "</HEAD>", "<!-- INSERTHEADHERE --></HEAD>");
    return 0;
}

/* 0x10003d80: the line with the number of servers and of players */
void IBGl::AddTotals(char *s)
{
    if (gl == NULL)
        return;
    sprintf(s + strlen(s), "%s : %ld", labels.text[6], gl->nrows);
    sprintf(s + strlen(s), labels.text[8]);
    sprintf(s + strlen(s), labels.text[8]);
    sprintf(s + strlen(s), labels.text[8]);
    sprintf(s + strlen(s), "%s : %ld", labels.text[7], gl->totalPlayers);
    sprintf(s + strlen(s), "<br>\r\n");
}

#define IBGL_CMD "ibcmd://curibdll"

/* 0x10003e80: the navigation bar of a list (NAVBAR_*) */
void IBGl::NavBar(char *s, IBGlView *v, int total)
{
    int any;
    int last;
    int lastStart;
    int npages;
    int cur;
    char url[0x800];
    int n, first, i, pos;

    any = 0;
    if (labels.text[26][0] != 0) {
        sprintf(s + strlen(s), labels.text[26]);
        any = 1;
    }
    if (total != 0)
        lastStart = (total - 1) / v->perPage * v->perPage;
    else
        lastStart = 0;
    if (v->refresh) {
        sprintf(url, "%s", IBGL_CMD);
        sprintf(s + strlen(s), "<A HREF=\"%s\">%s</A>", url, labels.text[30]);
        sprintf(s + strlen(s), labels.text[8]);
        any = 1;
    }
    if (v->reload) {
        sprintf(url, "%s?cmd=reload", IBGL_CMD);
        sprintf(s + strlen(s), "<A HREF=\"%s\">%s</A>", url, labels.text[28]);
        sprintf(s + strlen(s), labels.text[8]);
        any = 1;
    }
    if (v->ping) {
        sprintf(url, "%s?cmd=ping", IBGL_CMD);
        sprintf(s + strlen(s), "<A HREF=\"%s\">%s</A>", url, labels.text[29]);
        sprintf(s + strlen(s), labels.text[8]);
        any = 1;
    }
    if (v->top) {
        if (v->start != 0) {
            sprintf(url, "%s?cmd=top", IBGL_CMD);
            sprintf(s + strlen(s), "<A HREF=\"%s\">%s</A>", url, labels.text[31]);
        } else
            sprintf(s + strlen(s), "%s%s%s", labels.text[24], labels.text[31],
                    labels.text[25]);
        sprintf(s + strlen(s), labels.text[8]);
        any = 1;
    }
    if (v->prev) {
        if (v->start > 0) {
            sprintf(url, "%s?cmd=prev", IBGL_CMD);
            sprintf(s + strlen(s), "<A HREF=\"%s\">%s</A>", url, labels.text[32]);
        } else
            sprintf(s + strlen(s), "%s%s%s", labels.text[24], labels.text[32],
                    labels.text[25]);
        sprintf(s + strlen(s), labels.text[8]);
        any = 1;
    }
    if (v->pageWindow && (n = v->pageWindowSize) > 0 && total > v->perPage) {
        npages = (total - 1) / v->perPage + 1;
        cur = v->start / v->perPage + 1;
        first = cur - n / 2;
        if (first < 1)
            first = 1;
        last = first + n - 1;
        if (last > npages) {
            first = npages - n + 1;
            last = npages;
            if (first < 1)
                first = 1;
        }
        if (first != 1 && labels.text[36][0] != 0) {
            sprintf(s + strlen(s), "%s", labels.text[36]);
            sprintf(s + strlen(s), labels.text[8]);
            any = 1;
        }
        pos = (first - 1) * v->perPage;
        for (i = first; i <= last; i++) {
            any = 1;
            if (i == cur)
                sprintf(s + strlen(s), "%s %ld %s", labels.text[22], i,
                        labels.text[23]);
            else {
                sprintf(url, "%s?top=%ld", IBGL_CMD, pos);
                sprintf(s + strlen(s), "<A HREF=\"%s\"> %ld </A>", url, i);
            }
            sprintf(s + strlen(s), labels.text[8]);
            pos += v->perPage;
        }
        if (last != npages && labels.text[37][0] != 0) {
            sprintf(s + strlen(s), "%s", labels.text[37]);
            sprintf(s + strlen(s), labels.text[8]);
            any = 1;
        }
    }
    if (v->next) {
        if (v->start < lastStart) {
            sprintf(url, "%s?cmd=next", IBGL_CMD);
            sprintf(s + strlen(s), "<A HREF=\"%s\">%s</A>", url, labels.text[33]);
        } else
            sprintf(s + strlen(s), "%s%s%s", labels.text[24], labels.text[33],
                    labels.text[25]);
        sprintf(s + strlen(s), labels.text[8]);
        any = 1;
    }
    if (v->bottom) {
        if (v->start < lastStart) {
            sprintf(url, "%s?cmd=bottom", IBGL_CMD);
            sprintf(s + strlen(s), "<A HREF=\"%s\">%s</A>", url, labels.text[34]);
        } else
            sprintf(s + strlen(s), "%s%s%s", labels.text[24], labels.text[34],
                    labels.text[25]);
        any = 1;
    }
    if (labels.text[27][0] != 0)
        sprintf(s + strlen(s), labels.text[27]);
    else if (!any)
        return;
    sprintf(s + strlen(s), "<br>\r\n");
}

/* 0x10004590: the list of the pages (PAGEBAR_*) */
void IBGl::PageBar(char *s, IBGlView *v, int total)
{
    int cur;
    char url[0x800];
    int page, pos;

    if (total <= v->perPage)
        return;
    if (labels.text[35][0] != 0)
        sprintf(s + strlen(s), "%s: ", labels.text[35]);
    cur = v->start / v->perPage + 1;
    page = 1;
    for (pos = 0; pos < total; page++) {
        if (page == cur)
            sprintf(s + strlen(s), "%s %ld %s", labels.text[22], page,
                    labels.text[23]);
        else {
            sprintf(url, "%s?top=%ld", IBGL_CMD, pos);
            sprintf(s + strlen(s), "<A HREF=\"%s\"> %ld </A>", url, page);
        }
        pos += v->perPage;
        if (pos < total)
            sprintf(s + strlen(s), labels.text[8]);
    }
    sprintf(s + strlen(s), "<br>\r\n");
}

/* 0x10004710: "Game list last updated <date> PST" */
void IBGl::LastUpdated(char *s)
{
    char date[0x200];

    if (gl == NULL)
        return;
    xndate_Format(date, &gl->date);
    sprintf(s + strlen(s), "%s %s %s", labels.text[38], date, labels.text[39]);
}

/* 0x10004780: removes the head and body markers */
void IBGl::ClearMarkers(BUF *b)
{
    char none[0x200];

    none[0] = 0;
    BUF_ReplaceNoCase(b, "<!-- INSERTHEADHERE -->", none);
    none[0] = 0;
    BUF_ReplaceNoCase(b, "<!-- INSERTBODYHERE -->", none);
}

/* 0x100047d0: the error page */
void IBGl::ErrorPage(BUF *b)
{
    char text[0x800];

    text[0] = 0;
    BUF_ReplaceNoCase(b, "<!-- INSERTHEADHERE -->", text);
    sprintf(text, "%s", labels.text[46]);
    sprintf(text + strlen(text), "<br>\r\n");
    sprintf(text + strlen(text), "%s %ld", labels.text[47], errorCode);
    sprintf(text + strlen(text), "<br>\r\n");
    BUF_ReplaceNoCase(b, "<!-- INSERTBODYHERE -->", text);
}

/* 0x100048a0: the page while the list loads: it refreshes itself */
void IBGl::LoadingPage(BUF *b)
{
    char text[0x800];
    char url[0x800];

    sprintf(url, "%s", IBGL_CMD);
    sprintf(text, "<META http-equiv=\"refresh\" CONTENT=1;URL=\"%s\">", url);
    BUF_ReplaceNoCase(b, "<!-- INSERTHEADHERE -->", text);
    sprintf(text, "%s", labels.text[0]);
    BUF_ReplaceNoCase(b, "<!-- INSERTBODYHERE -->", text);
}

/* 0x10004930: the page while the ping runs */
void IBGl::PingPage(BUF *b)
{
    char text[0xa00];
    char url[0x800];

    sprintf(url, "%s", IBGL_CMD);
    sprintf(text, "<META http-equiv=\"refresh\" CONTENT=1;URL=\"%s\">", url);
    BUF_ReplaceNoCase(b, "<!-- INSERTHEADHERE -->", text);
    sprintf(text, "%s", labels.text[1]);
    if (showPingPercent && ping != NULL) {
        int pct;

        sprintf(text + strlen(text), "<br>\r\n");
        pct = ping->PercentDone();
        sprintf(text + strlen(text), "%ld%%", pct);
        if (labels.text[2][0] != 0)
            sprintf(text + strlen(text), " %s", labels.text[2]);
    }
    if (!pingDone && showCancelPing) {
        sprintf(url, "%s?cmd=cancelping", IBGL_CMD);
        sprintf(text + strlen(text), "<br>\r\n");
        sprintf(text + strlen(text), "<br>\r\n");
        sprintf(text + strlen(text), "<A HREF=\"%s\">%s</a>", url, labels.text[3]);
        sprintf(text + strlen(text), "<br>\r\n");
    }
    BUF_ReplaceNoCase(b, "<!-- INSERTBODYHERE -->", text);
}

/* 0x10004b30: starts a new ping of all the servers in the list */
int IBGl::StartPing()
{
    GLROW *row;
    int i;

    IBGlPing_Destroy(&ping);
    ping = IBGlPing_Create(ini.pingResendTime, ini.pingNumResendsMax,
                           ini.pingNumMsBetweenSends, ini.pingSleepQuantum);
    if (ping == NULL)
        return -1;
    row = gl->rows;
    for (i = gl->nrows; i > 0; i--) {
        if (row->addr != 0) {
            IBGlPing_Add(ping, row->addr);
            row->ping = 1;
        } else
            row->ping = -2;
        row++;
    }
    return 0;
}

/* 0x10004bc0 */
int IBGlDll::GetVersion(int *version)
{
    if (version == NULL)
        return -1;
    *version = 0x10000;
    return 0;
}

/* 0x10004c30 */
void IBGlLink::FreeArgs()
{
    IBGlArg *a;

    while ((a = (IBGlArg *)args.First()) != NULL) {
        a->link.Remove();
        free(a);
    }
}

/* 0x10004c90 */
void ibgl_FreeSubsts(IBList *l)
{
    IBGlSubst *t;

    if (l == NULL)
        return;
    while ((t = (IBGlSubst *)l->First()) != NULL) {
        t->link.Remove();
        xnmem_Free(t);
    }
}

/* 0x10004d00 */
IBGlSubst *ibgl_FindSubst(IBList *l, const char *name, const char *value1)
{
    IBGlSubst *t;

    if (l == NULL)
        return NULL;
    if (name == NULL)
        return NULL;
    if (value1 == NULL)
        return NULL;
    for (t = (IBGlSubst *)l->First(); t != NULL; t = (IBGlSubst *)t->link.Next()) {
        if (xnstr_SameNoCase(t->name, name) &&
            xnstr_SameNoCase(t->value1, value1))
            return t;
    }
    return NULL;
}

/* 0x10004d70 */
void ibgl_NumberGameFields(IBGl *gl)
{
    IBGlField *f;
    int i;

    if (gl == NULL)
        return;
    i = 0;
    for (f = (IBGlField *)gl->gameFields.First(); f != NULL;
         f = (IBGlField *)f->link.Next())
        f->index = i++;
}

/* 0x10004db0 */
void ibgl_FreeGameFields(IBGl *gl)
{
    IBGlField *f;
    IBGl *g;

    if (gl == NULL)
        return;
    while ((f = (IBGlField *)gl->gameFields.First()) != NULL) {
        g = f->gl;
        f->link2.FreeArgs();
        f->link.Remove();
        if (g != NULL)
            ibgl_NumberGameFields(g);
    }
}

/* 0x10004e50 */
void ibgl_NumberPlayerFields(IBGl *gl)
{
    IBGlField *f;
    int i;

    if (gl == NULL)
        return;
    i = 0;
    for (f = (IBGlField *)gl->playerFields.First(); f != NULL;
         f = (IBGlField *)f->link.Next())
        f->index = i++;
}

/* 0x10004e90 */
void ibgl_FreePlayerFields(IBGl *gl)
{
    IBGlField *f;
    IBGl *g;

    if (gl == NULL)
        return;
    while ((f = (IBGlField *)gl->playerFields.First()) != NULL) {
        g = f->gl;
        f->link2.FreeArgs();
        f->link.Remove();
        if (g != NULL)
            ibgl_NumberPlayerFields(g);
    }
}

/* 0x10004f30 */
void ibgl_FreeMsgBlocks(IBGl *gl)
{
    IBLink *b;

    if (gl == NULL)
        return;
    while ((b = (IBLink *)gl->msgBlocks.First()) != NULL) {
        b->Remove();
        xnmem_Free(b);
    }
}


/* 0x10004fa0: reads ibgl.ini; writes it again if its version is old */
void IBGlIni::Load()
{
    int size;
    const char *p;
    char *argv[100];
    char line[0x400];
    char buf[0x400];
    long version;
    int n;
    char *data;

    if (g_xnet == NULL)
        return;
    data = xnfile_Load(g_xnet->pool, "ibgl.ini", &size);
    if (data == NULL)
        return;
    version = 0;
    p = data;
    while (xnstr_GetLine(p, &p, line, sizeof(line)) >= 0) {
        if (line[0] == 0)
            continue;
        if (line[0] == '/' && line[1] == '/')
            continue;
        n = xnstr_SplitArgs(line, buf, argv);
        if (n <= 0 || n <= 1)
            continue;
        if (xnstr_SameNoCase(argv[0], "VERSION"))
            version = atol(argv[1]);
    }
    if (version != 2) {
        xnmem_Free(data);
        Save();
        return;
    }
    p = data;
    while (xnstr_GetLine(p, &p, line, sizeof(line)) >= 0) {
        if (line[0] == 0)
            continue;
        if (line[0] == '/' && line[1] == '/')
            continue;
        n = xnstr_SplitArgs(line, buf, argv);
        if (n <= 0 || n <= 1)
            continue;
        if (xnstr_SameNoCase(argv[0], "PINGMODE")) {
            version = atol(argv[1]);
            if (version < 0 || version > 2)
                version = 1;
            pingMode = version;
        } else if (xnstr_SameNoCase(argv[0], "PINGMODEVERSION"))
            pingModeVersion = atol(argv[1]);
        else if (xnstr_SameNoCase(argv[0], "GAMELISTMAX")) {
            gameListMax = atol(argv[1]);
            if (gameListMax < 1)
                gameListMax = 1;
            else if (gameListMax > 100)
                gameListMax = 100;
        } else if (xnstr_SameNoCase(argv[0], "GAMELISTMAXVERSION"))
            gameListMaxVersion = atol(argv[1]);
        else if (xnstr_SameNoCase(argv[0], "PLAYERLISTMAX")) {
            playerListMax = atol(argv[1]);
            if (playerListMax < 1)
                playerListMax = 1;
            else if (playerListMax > 100)
                playerListMax = 100;
        } else if (xnstr_SameNoCase(argv[0], "PLAYERLISTMAXVERSION"))
            playerListMaxVersion = atol(argv[1]);
        else if (xnstr_SameNoCase(argv[0], "PINGRESENDTIME"))
            pingResendTime = atol(argv[1]);
        else if (xnstr_SameNoCase(argv[0], "PINGNUMRESENDSMAX"))
            pingNumResendsMax = atol(argv[1]);
        else if (xnstr_SameNoCase(argv[0], "PINGNUMMSBETWEENSENDS"))
            pingNumMsBetweenSends = atol(argv[1]);
        else if (xnstr_SameNoCase(argv[0], "PINGSLEEPQUANTUM")) {
            pingSleepQuantum = atol(argv[1]);
            if (pingSleepQuantum > 100)
                pingSleepQuantum = 100;
        }
    }
    xnmem_Free(data);
}

/* 0x10005360: sorts the games by column col, then col2 */
void IBGl::SortGames(int col, int col2, int desc)
{
    IBGlGameEntry *a, *b;
    int c;

    if (gameFields.count == 0)
        return;
    if (col < 0 || col >= gameFields.count)
        col = 0;
    if (col2 < 0 || col2 >= gameFields.count)
        col2 = 0;
    for (a = gameHead; a != NULL; a = a->next) {
        for (b = a->next; b != NULL; b = b->next) {
            c = ibgl_CompareGames(a, b, col);
            if (c == 0)
                c = ibgl_CompareGames(a, b, col2);
            if (desc) {
                if (c < 0)
                    ibgl_SwapGames(this, &a, &b);
            } else if (c >= 0)
                ibgl_SwapGames(this, &a, &b);
        }
    }
    ibgl_NumberGames(this);
}

/* 0x10005440: sorts the players by column col, then col2 */
void IBGl::SortPlayers(int col, int col2, int desc)
{
    IBGlPlayerEntry *a, *b;
    int c;

    if (playerFields.count == 0)
        return;
    if (col < 0 || col >= playerFields.count)
        col = 0;
    if (col2 < 0 || col2 >= playerFields.count)
        col2 = 0;
    for (a = playerHead; a != NULL; a = a->next) {
        for (b = a->next; b != NULL; b = b->next) {
            c = ibgl_ComparePlayers(a, b, col);
            if (c == 0)
                c = ibgl_ComparePlayers(a, b, col2);
            if (desc) {
                if (c < 0)
                    ibgl_SwapPlayers(this, &a, &b);
            } else if (c >= 0)
                ibgl_SwapPlayers(this, &a, &b);
        }
    }
    ibgl_NumberPlayers(this);
}

/* 0x10005520: replaces each @name@ in buf with its value for the game g
 * and the player p. Returns the number of the values of the game or the
 * player. A lone '@' ends the text */
int IBGl::Expand(IBGlPlayerEntry *p, IBGlGameEntry *g, int subst, char *buf)
{
    int count;
    int idx;
    GL *list;
    GLPLAYER *player;
    char value[0x200];
    char name[0x200];
    char token[0x200];
    char out[0x200];
    GLROW *row;
    GLFLAG *flag;
    IBGlSubst *t;
    char *s, *e;
    int n;

    list = gl;
    if (g != NULL)
        row = g->row;
    else
        row = NULL;
    if (p != NULL)
        player = p->player;
    else
        player = NULL;
    count = 0;
    s = strstr(buf, "@");
    if (s == NULL)
        return count;
    while ((e = strstr(s + 1, "@")) != NULL) {
        n = e - s + 1;
        if (n != 0) {
            if (n >= 0x200)
                n = 0x1ff;
            memcpy(token, s, n);
            token[n] = 0;
        }
        strcpy(name, token);
        xnstr_Replace(name, "@", "");
        value[0] = 0;
        if (xnstr_SameNoCase(name, "rid")) {
            if (row != NULL) {
                count++;
                sprintf(value, "%ld", row->id);
            }
        } else if (xnstr_SameNoCase(name, "ms")) {
            if (row != NULL) {
                count++;
                sprintf(value, "%ld", row->id2);
            }
        } else if (xnstr_SameNoCase(name, "ping")) {
            if (row != NULL) {
                count++;
                if (row->ping == 0) {
                    n = row->pingMs;
                    if (n < 1)
                        n = 1;
                    sprintf(value, "%ld %s", n, labels.text[42]);
                } else if (row->ping == 1)
                    sprintf(value, "%s", labels.text[41]);
                else if (row->ping == -1)
                    sprintf(value, "%s", labels.text[43]);
                else
                    sprintf(value, "%s", labels.text[40]);
            }
        } else if (xnstr_SameNoCase(name, "pixping")) {
            if (GL_FindField(list, "PIX", &idx) != NULL && row != NULL) {
                n = atol(row->values[idx]);
                if (n < 0)
                    n = 0;
                else if (n > 4)
                    n = 4;
                count++;
                if (calcPixPing) {
                    if (row->ping == 0) {
                        if (row->pingMs > pixPingValue2) {
                            if (n == 1)
                                n = 3;
                            else if (n == 2)
                                n = 3;
                        } else if (row->pingMs > pixPingValue1 && n == 1)
                            n = 2;
                    } else if (row->ping != 1 && row->ping == -1 && pixPingMakeGrey)
                        n = 4;
                }
                sprintf(value, "%ld", n);
            }
        } else if (xnstr_SameNoCase(name, "pingmode"))
            sprintf(value, "%ld", ini.pingMode);
        else if (xnstr_SameNoCase(name, "gamelistmax"))
            sprintf(value, "%ld", ini.gameListMax);
        else if (xnstr_SameNoCase(name, "playerlistmax"))
            sprintf(value, "%ld", ini.playerListMax);
        else if (xnstr_SameNoCase(name, "numgameserversfound"))
            sprintf(value, "%ld", gameCount);
        else if (xnstr_SameNoCase(name, "totalgameservers")) {
            if (gl != NULL)
                sprintf(value, "%ld", gl->nrows);
            else
                sprintf(value, "%ld", 0);
        } else if (xnstr_SameNoCase(name, "gamenamepattern"))
            strcpy(value, games.pattern);
        else if (xnstr_SameNoCase(name, "numplayersfound"))
            sprintf(value, "%ld", playerCount);
        else if (xnstr_SameNoCase(name, "totalplayers")) {
            if (gl != NULL)
                sprintf(value, "%ld", gl->totalPlayers);
            else
                sprintf(value, "%ld", 0);
        } else if (xnstr_SameNoCase(name, "playernamepattern"))
            strcpy(value, players.pattern);
        else if (xnstr_SameNoCase(name, "flags")) {
            if (row != NULL) {
                count++;
                sprintf(value, "%ld", row->flags);
            }
        } else if (xnstr_SameNoCase(name, "flagsorcountry")) {
            if (row != NULL) {
                count++;
                if (row->flags != 0)
                    sprintf(value, "%ld", row->flags);
                else if (GL_FindField(list, "country", &idx) != NULL) {
                    xnstr_Copy(value, row->values[idx], sizeof(value));
                    if (atol(value) > 0)
                        value[0] = 0;
                }
            }
        } else if (xnstr_SameNoCase(name, "isnovaworld")) {
            if (row != NULL) {
                count++;
                if (row->flags & 2)
                    sprintf(value, "1");
                else
                    sprintf(value, "0");
            }
        } else if (xnstr_SameNoCase(name, "ispassword")) {
            if (row != NULL) {
                count++;
                if (row->flags & 1)
                    sprintf(value, "1");
                else
                    sprintf(value, "0");
            }
        } else if (xnstr_SameNoCase(name, "isstat")) {
            if (row != NULL) {
                count++;
                if (row->flags & 4)
                    sprintf(value, "1");
                else
                    sprintf(value, "0");
            }
        } else if (xnstr_SameNoCase(name, "findgamemode")) {
            if (filter == 0)
                strcpy(value, "All");
            else if (filter == 1)
                strcpy(value, "NovaWorld");
            else if (filter == 2)
                strcpy(value, "Public");
            else if (filter == 3)
                strcpy(value, "Private");
            else
                strcpy(value, "");
        } else if (xnstr_SameNoCase(name, "playername")) {
            if (player != NULL) {
                count++;
                strcpy(value, player->name);
            }
        } else if ((flag = ibgl_FindFlag(GL_flags, name)) != NULL) {
            if (row != NULL)
                *(short *)value = '0' + ((row->flags & flag->value) != 0);
        } else if (GL_FindField(list, name, &idx) != NULL && row != NULL) {
            count++;
            xnstr_Copy(value, row->values[idx], sizeof(value));
        }
        if (subst && (t = ibgl_FindSubst(&substs, name, value)) != NULL)
            xnstr_Copy(out, t->value2, sizeof(out));
        else
            xnstr_Copy(out, value, sizeof(out));
        xnstr_Replace(buf, token, out);
        s = strstr(buf, "@");
        if (s == NULL)
            return count;
    }
    *s = 0;
    return count;
}

/* 0x100068c0: adds the HTML table of the games to s */
void IBGl::GamesTable(char *s)
{
    char text[0x2000];
    char url[0x800];
    char selUrl[0x800];
    char value[0x800];
    char num[0x20];
    IBGlField *f;
    IBGlGameEntry *e;
    int i, n;

    if ((games.pattern[0] != 0 || filter != 0) && labels.text[17][0] != 0) {
        sprintf(s + strlen(s), "<br>\r\n");
        strcpy(text, labels.text[17]);
        Expand(NULL, NULL, 1, text);
        sprintf(s + strlen(s), "%s", text);
    }
    if (labels.text[19][0] != 0)
        sprintf(s + strlen(s), "%s", labels.text[19]);
    sprintf(s + strlen(s), "\r\n<TABLE");
    if (labels.text[20][0] != 0)
        sprintf(s + strlen(s), " %s", labels.text[20]);
    sprintf(s + strlen(s), ">\r\n");
    sprintf(s + strlen(s), "<TR>\r\n");
    if (games.showNumber) {
        sprintf(num, "%ld", gameCount);
        sprintf(s + strlen(s), "<TH ALIGN=\"LEFT\" WIDTH=%ld>\r\n#\r\n</TH>\r\n",
                strlen(num) * 8);
    }
    for (f = (IBGlField *)gameFields.First(); f != NULL; f = (IBGlField *)f->link.Next()) {
        sprintf(s + strlen(s), "<TD");
        sprintf(s + strlen(s), " ALIGN=\"");
        if (f->align == 0)
            sprintf(s + strlen(s), "LEFT");
        else if (f->align == 1)
            sprintf(s + strlen(s), "RIGHT");
        else if (f->align == 2)
            sprintf(s + strlen(s), "CENTER");
        else
            sprintf(s + strlen(s), "LEFT");
        sprintf(s + strlen(s), "\"");
        sprintf(s + strlen(s), " WIDTH=\"%ld\"", f->width);
        sprintf(s + strlen(s), ">\r\n");
        sprintf(selUrl, "%s?SELCOL=%ld", IBGL_CMD, f->index);
        sprintf(s + strlen(s), "<A HREF=\"%s\">\r\n", selUrl);
        sprintf(s + strlen(s), "%s", labels.text[9]);
        if (f->index == games.sortCol) {
            if (games.sortDir == 0)
                sprintf(s + strlen(s), "%s", labels.text[11]);
            else
                sprintf(s + strlen(s), "%s", labels.text[13]);
        }
        sprintf(s + strlen(s), "%s", f->label);
        if (f->index == games.sortCol) {
            if (games.sortDir == 0)
                sprintf(s + strlen(s), "%s", labels.text[12]);
            else
                sprintf(s + strlen(s), "%s", labels.text[14]);
        }
        sprintf(s + strlen(s), "%s", labels.text[10]);
        sprintf(s + strlen(s), "\r\n</A>\r\n");
        sprintf(s + strlen(s), "</TD>\r\n");
    }
    sprintf(s + strlen(s), "</TR>\r\n");
    e = NULL;
    if (games.start >= 0 && games.start < gameCount) {
        for (e = gameHead, i = 0; e != NULL; e = e->next, i++)
            if (i == games.start)
                break;
    }
    n = 0;
    if (e != NULL) {
        while (++n <= games.perPage) {
            sprintf(s + strlen(s), "<TR>\r\n");
            if (games.showNumber) {
                sprintf(s + strlen(s), "<TD>\r\n");
                sprintf(s + strlen(s), "%ld", games.start + n);
                sprintf(s + strlen(s), "</TD>\r\n");
            }
            f = (IBGlField *)gameFields.First();
            for (i = 0; i < gameFields.count; i++) {
                sprintf(s + strlen(s), "<TD>\r\n");
                f->link2.GetUrl(url, sizeof(url), NULL, e);
                if (url[0] != 0) {
                    Expand(NULL, e, 1, url);
                    sprintf(s + strlen(s), "<A HREF=\"%s\">", url);
                }
                sprintf(s + strlen(s), "%s", labels.text[15]);
                strcpy(value, e->values[i]);
                ibgl_ColorCodes(value);
                sprintf(s + strlen(s), "%s", value);
                sprintf(s + strlen(s), "%s", labels.text[16]);
                if (url[0] != 0)
                    sprintf(s + strlen(s), "</A>");
                sprintf(s + strlen(s), "</TD>\r\n");
                f = (IBGlField *)f->link.Next();
            }
            sprintf(s + strlen(s), "</TR>\r\n");
            e = e->next;
            if (e == NULL)
                break;
        }
    }
    sprintf(s + strlen(s), "</TABLE>\r\n");
    if (labels.text[21][0] != 0)
        sprintf(s + strlen(s), "%s", labels.text[21]);
}

/* 0x100070a0: adds the HTML table of the players to s */
void IBGl::PlayersTable(char *s)
{
    char text[0x2000];
    char url[0x800];
    char selUrl[0x800];
    char value[0x800];
    char num[0x20];
    IBGlField *f;
    IBGlPlayerEntry *e;
    int i, n;

    if (players.pattern[0] != 0 && labels.text[18][0] != 0) {
        sprintf(s + strlen(s), "<br>\r\n");
        strcpy(text, labels.text[18]);
        Expand(NULL, NULL, 0, text);
        sprintf(s + strlen(s), "%s", text);
    }
    if (labels.text[19][0] != 0)
        sprintf(s + strlen(s), "%s", labels.text[19]);
    sprintf(s + strlen(s), "\r\n<TABLE");
    if (labels.text[20][0] != 0)
        sprintf(s + strlen(s), " %s", labels.text[20]);
    sprintf(s + strlen(s), ">\r\n");
    sprintf(s + strlen(s), "<TR>\r\n");
    if (players.showNumber) {
        sprintf(num, "%ld", playerCount);
        sprintf(s + strlen(s), "<TH ALIGN=\"LEFT\" WIDTH=%ld>\r\n#\r\n</TH>\r\n",
                strlen(num) * 8);
    }
    for (f = (IBGlField *)playerFields.First(); f != NULL; f = (IBGlField *)f->link.Next()) {
        sprintf(s + strlen(s), "<TD");
        sprintf(s + strlen(s), " ALIGN=\"");
        if (f->align == 0)
            sprintf(s + strlen(s), "LEFT");
        else if (f->align == 1)
            sprintf(s + strlen(s), "RIGHT");
        else if (f->align == 2)
            sprintf(s + strlen(s), "CENTER");
        else
            sprintf(s + strlen(s), "LEFT");
        sprintf(s + strlen(s), "\"");
        sprintf(s + strlen(s), " WIDTH=\"%ld\"", f->width);
        sprintf(s + strlen(s), ">\r\n");
        sprintf(selUrl, "%s?SELCOL=%ld", IBGL_CMD, f->index);
        sprintf(s + strlen(s), "<A HREF=\"%s\">\r\n", selUrl);
        sprintf(s + strlen(s), "%s", labels.text[9]);
        if (f->index == players.sortCol) {
            if (players.sortDir == 0)
                sprintf(s + strlen(s), "%s", labels.text[11]);
            else
                sprintf(s + strlen(s), "%s", labels.text[13]);
        }
        sprintf(s + strlen(s), "%s", f->label);
        if (f->index == players.sortCol) {
            if (players.sortDir == 0)
                sprintf(s + strlen(s), "%s", labels.text[12]);
            else
                sprintf(s + strlen(s), "%s", labels.text[14]);
        }
        sprintf(s + strlen(s), "%s", labels.text[10]);
        sprintf(s + strlen(s), "\r\n</A>\r\n");
        sprintf(s + strlen(s), "</TD>\r\n");
    }
    sprintf(s + strlen(s), "</TR>\r\n");
    e = NULL;
    if (players.start >= 0 && players.start < playerCount) {
        for (e = playerHead, i = 0; e != NULL; e = e->next, i++)
            if (i == players.start)
                break;
    }
    n = 0;
    if (e != NULL) {
        while (++n <= players.perPage) {
            sprintf(s + strlen(s), "<TR>\r\n");
            if (players.showNumber) {
                sprintf(s + strlen(s), "<TD>\r\n");
                sprintf(s + strlen(s), "%ld", players.start + n);
                sprintf(s + strlen(s), "</TD>\r\n");
            }
            f = (IBGlField *)playerFields.First();
            for (i = 0; i < playerFields.count; i++) {
                sprintf(s + strlen(s), "<TD>\r\n");
                f->link2.GetUrl(url, sizeof(url), e, e->game);
                if (url[0] != 0) {
                    Expand(e, e->game, 1, url);
                    sprintf(s + strlen(s), "<A HREF=\"%s\">", url);
                }
                sprintf(s + strlen(s), "%s", labels.text[15]);
                strcpy(value, e->values[i]);
                ibgl_ColorCodes(value);
                sprintf(s + strlen(s), "%s", value);
                sprintf(s + strlen(s), "%s", labels.text[16]);
                if (url[0] != 0)
                    sprintf(s + strlen(s), "</A>");
                sprintf(s + strlen(s), "</TD>\r\n");
                f = (IBGlField *)f->link.Next();
            }
            sprintf(s + strlen(s), "</TR>\r\n");
            e = e->next;
            if (e == NULL)
                break;
        }
    }
    sprintf(s + strlen(s), "</TABLE>\r\n");
    if (labels.text[21][0] != 0)
        sprintf(s + strlen(s), "%s", labels.text[21]);
}

/* 0x10007870: the page of a message from the server (msg) */
void IBGl::MessagePage(BUF *b)
{
    char text[0x4000];
    char line[0x2000];
    char url[0x200];
    const char *p;

    text[0] = 0;
    BUF_ReplaceNoCase(b, "<!-- INSERTHEADHERE -->", text);
    p = msg.data;
    text[0] = 0;
    while (xnstr_GetLine(p, &p, line, sizeof(line)) >= 0) {
        Expand(NULL, NULL, 1, line);
        sprintf(text + strlen(text), line);
        sprintf(text + strlen(text), "\r\n");
    }
    if (xnstr_FindNoCase(msg.data, "CMD=DONEWITHMESSAGE") == NULL) {
        sprintf(url, "%s?cmd=donewithmessage", IBGL_CMD);
        sprintf(text + strlen(text), "<br>\r\n");
        sprintf(text + strlen(text), "<br>\r\n");
        sprintf(text + strlen(text), "<A HREF=\"%s\">OK</a>", url);
        sprintf(text + strlen(text), "<br>\r\n");
    }
    BUF_ReplaceNoCase(b, "<!-- INSERTBODYHERE -->", text);
}

/* 0x10007a60: the page with the list of the games */
void IBGl::GamesPage(BUF *b)
{
    char text[0x20000];
    char line[0x800];
    IBGlMsgData *m;
    int found;
    int i;

    text[0] = 0;
    BUF_ReplaceNoCase(b, "<!-- INSERTHEADHERE -->", text);
    found = 0;
    text[0] = 0;
    for (m = (IBGlMsgData *)msgBlocks.First(); m != NULL; m = (IBGlMsgData *)m->link.Next()) {
        if (m->type != 0)
            continue;
        found = 1;
        if (xnstr_FindNoCase(m->text, "@INFOBAR@") != NULL)
            AddTotals(text);
        else if (xnstr_FindNoCase(m->text, "@NAVBAR@") != NULL)
            NavBar(text, &games, gameCount);
        else if (xnstr_FindNoCase(m->text, "@PAGEBAR@") != NULL)
            PageBar(text, &games, gameCount);
        else if (xnstr_FindNoCase(m->text, "@GAMELIST@") != NULL)
            GamesTable(text);
        else if (xnstr_FindNoCase(m->text, "@PAGEBUILT@") != NULL)
            LastUpdated(text);
        else {
            strcpy(line, m->text);
            ibgl_ColorCodes(line);
            sprintf(text + strlen(text), "%s", line);
            sprintf(text + strlen(text), "\r\n");
        }
    }
    if (!found) {
        sprintf(text + strlen(text), "%s", labels.text[4]);
        if (labels.text[44] != NULL)
            sprintf(text + strlen(text), "%s", labels.text[44]);
        for (i = orderMin; i <= orderMax; i++) {
            if (partEnabled[0] && partOrder[0] == i)
                AddTotals(text);
            if (partEnabled[1] && partOrder[1] == i)
                NavBar(text, &games, gameCount);
            if (partEnabled[2] && partOrder[2] == i)
                PageBar(text, &games, gameCount);
            if (partEnabled[3] && partOrder[3] == i)
                GamesTable(text);
            if (partEnabled[4] && partOrder[4] == i)
                LastUpdated(text);
        }
        if (labels.text[45] != NULL)
            sprintf(text + strlen(text), "%s", labels.text[45]);
        sprintf(text + strlen(text), "%s", labels.text[5]);
    }
    BUF_ReplaceNoCase(b, "<!-- INSERTBODYHERE -->", text);
}

/* 0x10007e20: the page of one game (selGame) and its players */
void IBGl::GamePage(BUF *b)
{
    char text[0x10000];
    char line[0x2000];
    GL *list;
    IBGlGameEntry *e;
    IBGlMsgData *m;
    GLPLAYER *pl;
    int i;

    list = gl;
    text[0] = 0;
    BUF_ReplaceNoCase(b, "<!-- INSERTHEADHERE -->", text);
    text[0] = 0;
    for (e = gameHead; e != NULL; e = e->next) {
        if (e->row != NULL && e->row->id == selGame)
            break;
    }
    if (e != NULL) {
        for (m = (IBGlMsgData *)msgBlocks.First(); m != NULL; m = (IBGlMsgData *)m->link.Next()) {
            if (m->type != 1)
                continue;
            if (xnstr_FindNoCase(m->text, "@PLAYERNAME@") != NULL) {
                if (list != NULL) {
                    pl = list->players;
                    for (i = 0; i < list->nplayers; i++, pl++) {
                        if (pl->game == selGame) {
                            strcpy(line, m->text);
                            xnstr_ReplaceNoCase(line, "@PLAYERNAME@", pl->name);
                            ibgl_ColorCodes(line);
                            sprintf(text + strlen(text), "%s", line);
                        }
                    }
                }
            } else {
                strcpy(line, m->text);
                Expand(NULL, e, 1, line);
                ibgl_ColorCodes(line);
                sprintf(text + strlen(text), "%s", line);
            }
        }
    }
    BUF_ReplaceNoCase(b, "<!-- INSERTBODYHERE -->", text);
}

/* 0x10008030: the page with the list of the players */
void IBGl::PlayersPage(BUF *b)
{
    char text[0x20000];
    char line[0x800];
    IBGlMsgData *m;

    text[0] = 0;
    BUF_ReplaceNoCase(b, "<!-- INSERTHEADHERE -->", text);
    text[0] = 0;
    for (m = (IBGlMsgData *)msgBlocks.First(); m != NULL; m = (IBGlMsgData *)m->link.Next()) {
        if (m->type != 2)
            continue;
        if (xnstr_FindNoCase(m->text, "@INFOBAR@") != NULL)
            AddTotals(text);
        else if (xnstr_FindNoCase(m->text, "@NAVBAR@") != NULL)
            NavBar(text, &players, playerCount);
        else if (xnstr_FindNoCase(m->text, "@PAGEBAR@") != NULL)
            PageBar(text, &players, playerCount);
        else if (xnstr_FindNoCase(m->text, "@PLAYERLIST@") != NULL)
            PlayersTable(text);
        else if (xnstr_FindNoCase(m->text, "@PAGEBUILT@") != NULL)
            LastUpdated(text);
        else {
            strcpy(line, m->text);
            ibgl_ColorCodes(line);
            sprintf(text + strlen(text), "%s", line);
            sprintf(text + strlen(text), "\r\n");
        }
    }
    BUF_ReplaceNoCase(b, "<!-- INSERTBODYHERE -->", text);
}

/* 0x10008230: a page of the type 3 message blocks */
void IBGl::TextPage(BUF *b)
{
    char text[0x10000];
    char line[0x800];
    IBGlMsgData *m;

    text[0] = 0;
    BUF_ReplaceNoCase(b, "<!-- INSERTHEADHERE -->", text);
    text[0] = 0;
    for (m = (IBGlMsgData *)msgBlocks.First(); m != NULL; m = (IBGlMsgData *)m->link.Next()) {
        if (m->type != 3)
            continue;
        strcpy(line, m->text);
        Expand(NULL, NULL, 1, line);
        ibgl_ColorCodes(line);
        sprintf(text + strlen(text), "%s", line);
    }
    BUF_ReplaceNoCase(b, "<!-- INSERTBODYHERE -->", text);
}

/* 0x10008320: makes the page for the current state */
int IBGl::BuildPage()
{
    BUF_Truncate(&page, 0);
    if (tmpl2.data != NULL && tmpl2.len > 0)
        BUF_Write(&page, tmpl2.data, tmpl2.len);
    if (msg.data != NULL && msg.len > 0) {
        MessagePage(&page);
        return 0;
    }
    if (state != 0) {
        if (state == 1) {
            LoadingPage(&page);
            return 0;
        }
        if (state == 2) {
            PingPage(&page);
            return 0;
        }
        if (state == 3) {
            if (view == 0) {
                GamesPage(&page);
                return 0;
            }
            if (view == 1) {
                GamePage(&page);
                return 0;
            }
            if (view == 2) {
                PlayersPage(&page);
                return 0;
            }
            if (view == 3) {
                TextPage(&page);
                return 0;
            }
        } else if (state == -1) {
            ErrorPage(&page);
            return 0;
        }
    }
    ClearMarkers(&page);
    return 0;
}

#define IBGL_SPACE(c) ((c) == ' ' || (c) == '\t' || (c) == '\r' || (c) == '\n')

/* the template keys that set a label, in the order of IBGlLabels */
#define IBGL_LABEL(key, n) \
    if (xnstr_SameNoCase(name, key)) { \
        xnstr_Copy(labels.text[n], value, 0x200); \
        continue; \
    }

/* the template keys that set an int */
#define IBGL_INT(key, var) \
    if (xnstr_SameNoCase(name, key)) { \
        var = atol(value); \
        continue; \
    }

/* the template keys that set an int of the view v */
#define IBGL_VIEW(key, var) \
    if (xnstr_SameNoCase(name, key)) { \
        if (v != NULL) \
            v->var = atol(value); \
        continue; \
    }

/* 0x10008400: reads the settings in the <!--IBDLL: ... --> comment of
 * the template (tmpl) */
void IBGl::ParseTemplate()
{
    char tag[0x200];
    char block[0x200];
    char value1[0x200];
    char value2[0x200];
    char s2[0x200];
    char var[0x200];
    char value[0x2000];
    char s1[0x200];
    char name[0x200];
    int named;
    int changed;
    long pingModeVersion;
    long gameListMaxVersion;
    long playerListMaxVersion;
    IBGlField *field;
    IBGlPlayerField *pfield;
    int inMsg, inGameList, inGameInfo, inPlayerList, inConfig;
    IBGlView *v;
    char *p, *end;
    int n, quoted, esc;

    named = 0;
    s1[0] = 0;
    s2[0] = 0;
    changed = 0;
    pingModeVersion = 0;
    gameListMaxVersion = 0;
    playerListMaxVersion = 0;
    p = strstr(tmpl.data, "<!--IBDLL:");
    if (p == NULL)
        return;
    p += 10;
    end = strstr(p, "-->");
    if (end == NULL)
        return;
    for (n = 0; p < end && !IBGL_SPACE(*p); p++)
        if (n < 0x1ff)
            tag[n++] = *p;
    tag[n] = 0;
    field = NULL;
    pfield = NULL;
    var[0] = 0;
    value1[0] = 0;
    value2[0] = 0;
    block[0] = 0;
    inMsg = 0;
    inGameList = 0;
    inGameInfo = 0;
    inPlayerList = 0;
    inConfig = 0;
    v = &games;
    for (;;) {
        while (IBGL_SPACE(*p))
            p++;
        if (p >= end)
            break;
        for (n = 0; !IBGL_SPACE(*p) && *p != '=' && p < end; p++)
            if (n < 0x1ff)
                name[n++] = *p;
        name[n] = 0;
        while (IBGL_SPACE(*p))
            p++;
        if (*p == '=') {
            p++;
            if (p >= end)
                break;
            while (IBGL_SPACE(*p))
                p++;
            n = 0;
            quoted = 0;
            esc = 0;
            for (; p < end; p++) {
                if (esc) {
                    esc = 0;
                    if (n < 0x1ff)
                        value[n++] = *p;
                } else if (*p == '\\')
                    esc = 1;
                else if (*p == '"')
                    quoted = !quoted;
                else {
                    if (!quoted && IBGL_SPACE(*p))
                        break;
                    if (n < 0x1ff)
                        value[n++] = *p;
                }
            }
            value[n] = 0;
        } else
            value[0] = 0;
        xnstr_SameNoCase(name, "DATA");
        if (xnstr_SameNoCase(name, "NAME")) {
            if (!named) {
                if (xnstr_SameNoCase(tmplName, value))
                    return;
                Reset();
                xnstr_Copy(tmplName, value, sizeof(tmplName));
                named = 1;
            }
            continue;
        }
        if (xnstr_SameNoCase(name, "PINGMODE")) {
            if (ini.pingModeVersion < pingModeVersion) {
                changed = 1;
                ini.pingModeVersion = pingModeVersion;
                ini.pingMode = atol(value);
                if (ini.pingMode < 0)
                    ini.pingMode = 1;
                else if (ini.pingMode > 2)
                    ini.pingMode = 1;
            }
            continue;
        }
        if (xnstr_SameNoCase(name, "PINGMODEVERSION")) {
            pingModeVersion = atol(value);
            continue;
        }
        if (xnstr_SameNoCase(name, "GAMELISTMAX")) {
            if (ini.gameListMaxVersion < gameListMaxVersion) {
                changed = 1;
                ini.gameListMaxVersion = gameListMaxVersion;
                ini.gameListMax = atol(value);
                if (ini.gameListMax < 1)
                    ini.gameListMax = 1;
                else if (ini.gameListMax > 99)
                    ini.gameListMax = 100;
                games.perPage = ini.gameListMax;
            }
            continue;
        }
        if (xnstr_SameNoCase(name, "GAMELISTMAXVERSION")) {
            gameListMaxVersion = atol(value);
            continue;
        }
        if (xnstr_SameNoCase(name, "PLAYERLISTMAX")) {
            if (ini.playerListMaxVersion < playerListMaxVersion) {
                changed = 1;
                ini.playerListMaxVersion = playerListMaxVersion;
                ini.playerListMax = atol(value);
                if (ini.playerListMax < 1)
                    ini.playerListMax = 1;
                else if (ini.playerListMax > 99)
                    ini.playerListMax = 100;
                players.perPage = ini.playerListMax;
            }
            continue;
        }
        if (xnstr_SameNoCase(name, "PLAYERLISTMAXVERSION")) {
            playerListMaxVersion = atol(value);
            continue;
        }
        if (xnstr_SameNoCase(name, "GAMELISTURL")) {
            xnstr_Copy(listUrl, value, sizeof(listUrl));
            continue;
        }
        if (xnstr_SameNoCase(name, "SETCOL")) {
            if (v != NULL) {
                v->sortCol = atol(value);
                v->setCol = atol(value);
            }
            continue;
        }
        IBGL_VIEW("SECONDSORTCOL", sortCol2)
        IBGL_VIEW("TOP", start)
        IBGL_VIEW("NUMBERING_ENABLED", showNumber)
        IBGL_VIEW("NAVBAR_REFRESH_ENABLED", refresh)
        IBGL_VIEW("NAVBAR_RELOAD_ENABLED", reload)
        IBGL_VIEW("NAVBAR_PING_ENABLED", ping)
        IBGL_VIEW("NAVBAR_TOP_ENABLED", top)
        IBGL_VIEW("NAVBAR_PREV_ENABLED", prev)
        IBGL_VIEW("NAVBAR_PAGEWINDOW_ENABLED", pageWindow)
        IBGL_VIEW("NAVBAR_PAGEWINDOW_SIZE", pageWindowSize)
        IBGL_VIEW("NAVBAR_NEXT_ENABLED", next)
        IBGL_VIEW("NAVBAR_BOTTOM_ENABLED", bottom)
        IBGL_INT("SHOWPINGPERCENTDONE", showPingPercent)
        IBGL_INT("CALCULATEPIXPING", calcPixPing)
        IBGL_INT("PIXPINGVALUE1", pixPingValue1)
        IBGL_INT("PIXPINGVALUE2", pixPingValue2)
        IBGL_INT("PIXPINGMAKEGREY", pixPingMakeGrey)
        IBGL_INT("GAMELIST_NUMBERING_ENABLED", games.showNumber)
        IBGL_INT("INFOBAR_ENABLED", partEnabled[0])
        IBGL_INT("NAVBAR_ENABLED", partEnabled[1])
        IBGL_INT("PAGEBAR_ENABLED", partEnabled[2])
        IBGL_INT("GAMELIST_ENABLED", partEnabled[3])
        IBGL_INT("PAGEBUILT_ENABLED", partEnabled[4])
        IBGL_INT("INFOBAR_ORDER", partOrder[0])
        IBGL_INT("NAVBAR_ORDER", partOrder[1])
        IBGL_INT("PAGEBAR_ORDER", partOrder[2])
        IBGL_INT("GAMELIST_ORDER", partOrder[3])
        IBGL_INT("PAGEBUILT_ORDER", partOrder[4])
        IBGL_LABEL("LABEL_LOADINGSERVERLIST", 0)
        IBGL_LABEL("LABEL_GETTINGPINGTIMES", 1)
        IBGL_LABEL("LABEL_PINGPERCENTPOST", 2)
        IBGL_LABEL("LABEL_CANCELPING", 3)
        IBGL_LABEL("LABEL_GAMELISTHEADER", 4)
        IBGL_LABEL("LABEL_GAMELISTFOOTER", 5)
        IBGL_LABEL("LABEL_TOTALSERVERSONLINE", 6)
        IBGL_LABEL("LABEL_TOTALPLAYERSONLINE", 7)
        IBGL_LABEL("LABEL_SPACER", 8)
        IBGL_LABEL("LABEL_HEADERPREFIX", 9)
        IBGL_LABEL("LABEL_HEADERPOSTFIX", 10)
        IBGL_LABEL("LABEL_SORTPREFIX", 11)
        IBGL_LABEL("LABEL_SORTPOSTFIX", 12)
        IBGL_LABEL("LABEL_SORTREVERSEPREFIX", 13)
        IBGL_LABEL("LABEL_SORTREVERSEPOSTFIX", 14)
        IBGL_LABEL("LABEL_DATAPREFIX", 15)
        IBGL_LABEL("LABEL_DATAPOSTFIX", 16)
        IBGL_LABEL("LABEL_GAMESERVERFOUNDMESSAGE", 17)
        IBGL_LABEL("LABEL_PLAYERFOUNDMESSAGE", 18)
        IBGL_LABEL("LABEL_TABLEPREFIX", 19)
        IBGL_LABEL("LABEL_TABLEATTRIBUTES", 20)
        IBGL_LABEL("LABEL_TABLEPOSTFIX", 21)
        IBGL_LABEL("LABEL_SELPREFIX", 22)
        IBGL_LABEL("LABEL_SELPOSTFIX", 23)
        IBGL_LABEL("LABEL_DISABLEPREFIX", 24)
        IBGL_LABEL("LABEL_DISABLEPOSTFIX", 25)
        IBGL_LABEL("LABEL_NAVBARPREFIX", 26)
        IBGL_LABEL("LABEL_NAVBARPOSTFIX", 27)
        IBGL_LABEL("LABEL_REFRESH", 30)
        IBGL_LABEL("LABEL_RELOAD", 28)
        IBGL_LABEL("LABEL_PING", 29)
        IBGL_LABEL("LABEL_TOP", 31)
        IBGL_LABEL("LABEL_PREVIOUS", 32)
        IBGL_LABEL("LABEL_NEXT", 33)
        IBGL_LABEL("LABEL_BOTTOM", 34)
        IBGL_LABEL("LABEL_PAGE", 35)
        IBGL_LABEL("LABEL_PAGEWINDOWPRE", 36)
        IBGL_LABEL("LABEL_PAGEWINDOWPOST", 37)
        IBGL_LABEL("LABEL_GAMELISTLASTUPDATED", 38)
        IBGL_LABEL("LABEL_PST", 39)
        IBGL_LABEL("LABEL_PINGNA", 40)
        IBGL_LABEL("LABEL_PINGWORKING", 41)
        IBGL_LABEL("LABEL_PINGMS", 42)
        IBGL_LABEL("LABEL_PINGTIMEOUT", 43)
        IBGL_LABEL("LABEL_PAGETOP", 44)
        IBGL_LABEL("LABEL_PAGEBOTTOM", 45)
        IBGL_LABEL("LABEL_CANTLOAD", 46)
        IBGL_LABEL("LABEL_ERRORCODE", 47)
        if (xnstr_SameNoCase(name, "subst"))
            continue;
        if (xnstr_SameNoCase(name, "var")) {
            xnstr_Copy(var, value, sizeof(var));
            continue;
        }
        if (xnstr_SameNoCase(name, "value1")) {
            xnstr_Copy(value1, value, sizeof(value1));
            continue;
        }
        if (xnstr_SameNoCase(name, "value2")) {
            xnstr_Copy(value2, value, sizeof(value2));
            continue;
        }
        if (xnstr_SameNoCase(name, "endsubst")) {
            if (var[0] != 0)
                ibgl_AddSubst(this, &substs, var, value1, value2);
            continue;
        }
        if (xnstr_SameNoCase(name, "gamelistfield") || xnstr_SameNoCase(name, "field")) {
            field = ibgl_NewGameField(this);
            continue;
        }
        if (xnstr_SameNoCase(name, "endgamelistfield") || xnstr_SameNoCase(name, "endfield")) {
            field = NULL;
            continue;
        }
        if (xnstr_SameNoCase(name, "playerlistfield")) {
            pfield = ibgl_NewPlayerField(this);
            continue;
        }
        if (xnstr_SameNoCase(name, "endplayerlistfield")) {
            pfield = NULL;
            continue;
        }
        if (xnstr_SameNoCase(name, "align")) {
            if (field != NULL) {
                if (xnstr_SameNoCase(value, "LEFT"))
                    field->align = 0;
                else if (xnstr_SameNoCase(value, "RIGHT"))
                    field->align = 1;
                else if (xnstr_SameNoCase(value, "CENTER"))
                    field->align = 2;
            } else if (pfield != NULL) {
                if (xnstr_SameNoCase(value, "LEFT"))
                    pfield->align = 0;
                else if (xnstr_SameNoCase(value, "RIGHT"))
                    pfield->align = 1;
                else if (xnstr_SameNoCase(value, "CENTER"))
                    pfield->align = 2;
            }
            continue;
        }
        if (xnstr_SameNoCase(name, "width")) {
            n = atol(value);
            if (field != NULL)
                field->SetWidth(n);
            else if (pfield != NULL)
                pfield->SetWidth(n);
            continue;
        }
        if (xnstr_SameNoCase(name, "label")) {
            if (field != NULL)
                field->SetLabel(value);
            else if (pfield != NULL)
                pfield->SetLabel(value);
            continue;
        }
        if (xnstr_SameNoCase(name, "data")) {
            if (inMsg)
                ibgl_AddMsgData(this, -1, block, value);
            else if (inGameList)
                ibgl_AddMsgData(this, 0, "", value);
            else if (inGameInfo)
                ibgl_AddMsgData(this, 1, "", value);
            else if (inPlayerList)
                ibgl_AddMsgData(this, 2, "", value);
            else if (inConfig)
                ibgl_AddMsgData(this, 3, "", value);
            else if (field != NULL)
                field->SetData(value);
            else if (pfield != NULL)
                pfield->SetData(value);
            continue;
        }
        if (xnstr_SameNoCase(name, "s1")) {
            xnstr_Copy(s1, value, sizeof(s1));
            continue;
        }
        if (xnstr_SameNoCase(name, "s2")) {
            xnstr_Copy(s2, value, sizeof(s2));
            continue;
        }
        if (xnstr_SameNoCase(name, "url")) {
            if (field != NULL) {
                if (s1[0] == 0)
                    field->link2.SetUrl(value);
                else {
                    ibgl_AddArg(&field->link2, s1, s2, value);
                    s1[0] = 0;
                }
            } else if (pfield != NULL) {
                if (s1[0] == 0)
                    pfield->link2.SetUrl(value);
                else {
                    ibgl_AddArg(&pfield->link2, s1, s2, value);
                    s1[0] = 0;
                }
            }
            continue;
        }
        if (xnstr_SameNoCase(name, "MSGBLOCK")) {
            inMsg = 1;
            v = NULL;
            xnstr_Copy(block, value, sizeof(block));
            continue;
        }
        if (xnstr_SameNoCase(name, "endmsgblock")) {
            v = NULL;
            inMsg = 0;
            continue;
        }
        if (xnstr_SameNoCase(name, "gamelist")) {
            inGameList = 1;
            v = &games;
        } else if (xnstr_SameNoCase(name, "endgamelist")) {
            v = NULL;
            inGameList = 0;
        } else if (xnstr_SameNoCase(name, "gameinfo"))
            inGameInfo = 1;
        else if (xnstr_SameNoCase(name, "endgameinfo"))
            inGameInfo = 0;
        else if (xnstr_SameNoCase(name, "playerlist")) {
            inPlayerList = 1;
            v = &players;
        } else if (xnstr_SameNoCase(name, "endplayerlist")) {
            v = NULL;
            inPlayerList = 0;
        } else if (xnstr_SameNoCase(name, "config")) {
            inConfig = 1;
            v = NULL;
        } else if (xnstr_SameNoCase(name, "endconfig")) {
            v = NULL;
            inConfig = 0;
        }
    }
    if (pixPingValue2 < pixPingValue1) {
        n = pixPingValue2;
        pixPingValue2 = pixPingValue1;
        pixPingValue1 = n;
    }
    CalcOrderRange();
    if (changed)
        ini.Save();
}

#undef IBGL_LABEL
#undef IBGL_INT
#undef IBGL_VIEW

/* 0x10005e60 */
void IBLink::Attach(IBList *l)
{
    if (l == NULL)
        return;
    if (list != NULL)
        Detach();
    list = l;
    prev = l->tail;
    next = NULL;
    if (prev != NULL)
        prev->next = this;
    else
        l->head = this;
    if (next != NULL)
        next->prev = this;
    else
        l->tail = this;
    l->count++;
}

/* 0x10004be0 */
void IBLink::Detach()
{
    IBList *l = list;

    if (l == NULL)
        return;
    if (prev != NULL)
        prev->next = next;
    else
        l->head = next;
    if (next != NULL)
        next->prev = prev;
    else
        l->tail = prev;
    l->count--;
    prev = NULL;
    next = NULL;
    list = NULL;
}

/* 0x10005ec0 */
IBGlArg *ibgl_AddArg(IBGlLink *k, const char *name, const char *value,
                     const char *text)
{
    IBGlArg *a;

    if (k == NULL || name == NULL || value == NULL)
        return NULL;
    if (text == NULL)
        return NULL;
    a = (IBGlArg *)malloc(sizeof(IBGlArg));
    if (a == NULL)
        return NULL;
    memset(a, 0, sizeof(IBGlArg));
    a->link.Init(a);
    xnstr_Copy(a->name, name, sizeof(a->name));
    xnstr_Copy(a->value, value, sizeof(a->value));
    xnstr_Copy(a->text, text, sizeof(a->text));
    a->link.Attach(&k->args);
    return a;
}

/* 0x10005f70: the URL of the link: the text of the first argument whose
 * name, expanded, is its value; else the URL */
void IBGlLink::GetUrl(char *out, int size, IBGlPlayerEntry *p, IBGlGameEntry *g)
{
    char buf[0x800];
    IBGlArg *a;

    if (out == NULL)
        return;
    if (size < 1)
        return;
    *out = 0;
    for (a = (IBGlArg *)args.First(); a != NULL; a = (IBGlArg *)a->link.Next()) {
        strcpy(buf, a->name);
        gl->Expand(p, g, 0, buf);
        if (xnstr_SameNoCase(buf, a->value)) {
            xnstr_Copy(out, a->text, size);
            return;
        }
    }
    if (url[0] != 0)
        xnstr_Copy(out, url, size);
}

/* 0x10006050: adds a substitution, or changes its value2 */
IBGlSubst *ibgl_AddSubst(IBGl *gl, IBList *l, const char *name,
                         const char *value1, const char *value2)
{
    IBGlSubst *t;

    if (g_xnet == NULL || gl == NULL || name == NULL)
        return NULL;
    if (value1 == NULL)
        return NULL;
    if (value2 == NULL)
        return NULL;
    if (l != NULL) {
        t = ibgl_FindSubst(l, name, value1);
        if (t != NULL) {
            xnstr_Copy(t->value2, value2, sizeof(t->value2));
            return t;
        }
    }
    t = (IBGlSubst *)xnmem_Allocate(g_xnet->pool, sizeof(IBGlSubst), XNMEM_ZERO,
                                    "IBGlSubst");
    if (t == NULL)
        return NULL;
    xnstr_Copy(t->name, name, sizeof(t->name));
    xnstr_Copy(t->value1, value1, sizeof(t->value1));
    xnstr_Copy(t->value2, value2, sizeof(t->value2));
    t->gl = gl;
    t->link.Init(t);
    t->link.Attach(l);
    return t;
}

/* 0x10006150 */
IBGlField *ibgl_NewGameField(IBGl *gl)
{
    IBGlField *f;

    if (gl == NULL)
        return NULL;
    if (g_xnet == NULL)
        return NULL;
    f = (IBGlField *)xnmem_Allocate(g_xnet->pool, sizeof(IBGlField), XNMEM_ZERO,
                                    "IBGlGameListField");
    if (f == NULL)
        return NULL;
    f->align = 0;
    f->width = 50;
    f->label[0] = 0;
    f->data[0] = 0;
    f->link2.Init(gl);
    f->gl = gl;
    f->link.Init(f);
    f->link.Attach(&gl->gameFields);
    ibgl_NumberGameFields(gl);
    return f;
}

/* 0x100061f0: the text of each column of the game */
void IBGlGameEntry::Update()
{
    char buf[0x4000];
    IBGl *g = gl;
    IBGlField *f;

    if (g->gl == NULL || row == NULL)
        return;
    for (f = (IBGlField *)g->gameFields.First(); f != NULL;
         f = (IBGlField *)f->link.Next()) {
        strcpy(buf, f->data);
        g->Expand(NULL, this, 1, buf);
        if (f->index >= 0 && f->index < gl->gameFields.count)
            xnstr_Copy(values[f->index], buf, 0x200);
    }
}

/* 0x10006290 */
IBGlPlayerField *ibgl_NewPlayerField(IBGl *gl)
{
    IBGlPlayerField *f;

    if (gl == NULL)
        return NULL;
    if (g_xnet == NULL)
        return NULL;
    f = (IBGlPlayerField *)xnmem_Allocate(g_xnet->pool, sizeof(IBGlPlayerField),
                                          XNMEM_ZERO, "IBGlPlayerListField");
    if (f == NULL)
        return NULL;
    f->align = 0;
    f->width = 50;
    f->label[0] = 0;
    f->data[0] = 0;
    f->link2.Init(gl);
    f->text[0] = 0;
    f->gl = gl;
    f->link.Init(f);
    f->link.Attach(&gl->playerFields);
    ibgl_NumberPlayerFields(gl);
    return f;
}

/* 0x10006330: the text of each column of the player */
void IBGlPlayerEntry::Update()
{
    char buf[0x4000];
    IBGl *g = gl;
    IBGlField *f;

    if (g->gl == NULL || player == NULL)
        return;
    for (f = (IBGlField *)g->playerFields.First(); f != NULL;
         f = (IBGlField *)f->link.Next()) {
        strcpy(buf, f->data);
        g->Expand(this, game, 1, buf);
        if (f->index >= 0 && f->index < gl->playerFields.count)
            xnstr_Copy(values[f->index], buf, 0x200);
    }
}

/* 0x100063d0 */
IBGlMsgData *ibgl_AddMsgData(IBGl *gl, int type, const char *name, const char *text)
{
    IBGlMsgData *m;

    if (gl == NULL || type < -1 || type > 3)
        return NULL;
    if (name == NULL)
        name = ibgl_szEmpty;
    if (text == NULL)
        return NULL;
    if (g_xnet == NULL)
        return NULL;
    m = (IBGlMsgData *)xnmem_Allocate(g_xnet->pool,
                                      sizeof(IBGlMsgData) + strlen(name) + strlen(text) + 2,
                                      XNMEM_ZERO, "IBGlMsgData");
    if (m == NULL)
        return NULL;
    m->name = (char *)(m + 1);
    m->type = type;
    m->text = m->name + strlen(name) + 1;
    strcpy(m->name, name);
    strcpy(m->text, text);
    m->link.Init(m);
    m->link.Attach(&gl->msgBlocks);
    return m;
}

/* 0x100064d0: the default settings, then ibgl.ini */
void IBGlIni::Init()
{
    pingMode = 1;
    pingModeVersion = 1;
    gameListMax = 10;
    gameListMaxVersion = 1;
    playerListMax = 10;
    playerListMaxVersion = 1;
    pingResendTime = 3000;
    pingNumResendsMax = 1;
    pingNumMsBetweenSends = 1;
    pingSleepQuantum = 5;
    if (xnfile_Exists("ibgl.ini"))
        Load();
    Save();
}

/* 0x10006530 */
void ibgl_Destroy(IBGl **pp)
{
    if (*pp == NULL)
        return;
    if ((*pp)->http != NULL) {
        xnhttp_Destroy((*pp)->http);
        (*pp)->http = NULL;
    }
    IBGlPing_Destroy(&(*pp)->ping);
    (*pp)->pingDone = 0;
    ibgl_FreeMsgBlocks(*pp);
    if (*pp != NULL)
        ibgl_FreeSubsts(&(*pp)->substs);
    ibgl_RemoveGames(*pp);
    ibgl_RemovePlayers(*pp);
    ibgl_FreeGameFields(*pp);
    ibgl_FreePlayerFields(*pp);
    BUF_Reset(&(*pp)->tmpl);
    BUF_Reset(&(*pp)->tmpl2);
    BUF_Reset(&(*pp)->msg);
    BUF_Reset(&(*pp)->page);
    if ((*pp)->listData != NULL) {
        xnmem_Free((*pp)->listData);
        (*pp)->listData = NULL;
    }
    (*pp)->listSize = 0;
    if ((*pp)->gl != NULL) {
        GL_Free((*pp)->gl);
        (*pp)->gl = NULL;
    }
    xnmem_Free(*pp);
    *pp = NULL;
}

/* 0x10006670: back to the state after IBGlDll_Create */
void IBGl::Reset()
{
    xnhttp_Cancel(http);
    IBGlPing_Destroy(&ping);
    pingDone = 0;
    ibgl_FreeMsgBlocks(this);
    ibgl_FreeSubsts(&substs);
    ibgl_RemoveGames(this);
    ibgl_RemovePlayers(this);
    ibgl_FreeGameFields(this);
    ibgl_FreePlayerFields(this);
    if (listData != NULL) {
        xnmem_Free(listData);
        listData = NULL;
    }
    listSize = 0;
    if (gl != NULL) {
        GL_Free(gl);
        gl = NULL;
    }
    stateTime = GetTickCount();
    state = 0;
    view = 0;
    prevView = 0;
    filter = 0;
    selGame = 0;
    error[0] = 0;
    errorCode = 0;
    tmplName[0] = 0;
    listUrl[0] = 0;
    games.start = 0;
    games.setCol = 0;
    games.sortCol = 0;
    games.sortCol2 = 0;
    games.sortDir = 0;
    games.refresh = 1;
    games.reload = 1;
    games.ping = 1;
    games.top = 1;
    games.prev = 1;
    games.pageWindow = 0;
    games.pageWindowSize = 9;
    games.next = 1;
    games.bottom = 1;
    games.showNumber = 0;
    games.pattern[0] = 0;
    players.start = 0;
    players.setCol = 0;
    players.sortCol = 0;
    players.sortCol2 = 0;
    players.sortDir = 0;
    players.refresh = 1;
    players.reload = 1;
    players.ping = 1;
    players.top = 1;
    players.prev = 1;
    players.pageWindow = 0;
    players.pageWindowSize = 9;
    players.next = 1;
    players.bottom = 1;
    players.showNumber = 0;
    players.pattern[0] = 0;
    labels.Init();
    partEnabled[0] = 1;
    partEnabled[1] = 1;
    partEnabled[2] = 1;
    partEnabled[3] = 1;
    partEnabled[4] = 1;
    partOrder[0] = 0;
    partOrder[1] = 1;
    partOrder[2] = 2;
    partOrder[3] = 3;
    partOrder[4] = 4;
    CalcOrderRange();
    games.perPage = ini.gameListMax;
    players.perPage = ini.playerListMax;
}

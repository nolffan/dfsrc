/* snddebug.c -- the debugger of the music scripts: the line of each
 * opcode in the list box of the debugger window or on a monochrome screen
 * (the text memory at 0xb0000), the listing and the breakpoints, the
 * values of the variables.
 * Reconstructed for dfsrc from dfbhd.exe (0x561eb0..0x562500). A C object,
 * compiled /O2 only (no /Oy-, /Ob2 or /G6).
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "nlib.h"
#include "sound.h"


/* The debug information of a script (g_DbgInfo). */
typedef struct DBGINFO {
    char name[256];                     /* +0x000 */
    int varSize;                        /* +0x100 */
    int unknown104[2];
    int vars;                           /* +0x10c, from the program */
    int numVars;                        /* +0x110 */
    int unknown114[4];
    int lines;                          /* +0x124, from the program */
    int numLines;                       /* +0x128 */
} DBGINFO;

/* A variable of the debug information. */
typedef struct DBGVAR {
    int offset;                         /* +0x00, in the locals */
    int type;                           /* +0x04: 0 int, 2 and 3 vector, 4 hex */
    int unknown08[2];
    char name[16];                      /* +0x10 */
} DBGVAR;

/* A line of the program: its first code offset. */
typedef struct DBGLINE {
    int offset;
    int line;
} DBGLINE;

/* The listing of the script. */
typedef struct DBGSOURCE {
    char unknown000[0x104];
    int numLines;                       /* +0x104 */
    char *lines[1];                     /* +0x108 */
} DBGSOURCE;

DBGINFO *g_DbgInfo;                                                /* 0xee0ea8 */
int g_NumBreaks;                                                   /* 0xee0eac */
DBGSOURCE *g_DbgSource;                                            /* 0xee0ec4 */
void (*g_DbgHook)(int line);                                       /* 0xee0ec8 */
int g_DbgMode;                                                     /* 0xee0ecc: 1 window, 2 mono */
HWND g_DbgList;                                                    /* 0xee0ed4 */
HWND g_DbgVarsWnd;                                                 /* 0xee0ed8 */
int g_Breaks[32];                                                  /* 0xee0ee0 */
char g_DbgText[256];                                               /* 0xee0f60 */
int g_DbgLine;                                                     /* 0xee1060 */
static char s_VarText[256];                                        /* 0xe93600 */

void DbgNoSource(int row);
void DbgPrintSource(DBGSOURCE *src, int row, int count, int first, int cur, int arrow);
char *DbgFormatVar(DBGVAR *v, int *data, int pad);
int DbgPrintVars(VM *vm, int row);
void DbgShowVars(VM *vm);
void MonoPrint(char *s, unsigned int x, int y, char attr);

/* 0x561eb0: before each opcode (if g_VmTrace): finds the line of the
 * program and shows it, in the list box of the debugger or on the
 * monochrome screen.
 * near: retail keeps vm, the code pointer, dbg and best in ebx, ebp, esi and
 * edi (four saved registers, 241 bytes); this gives three (237 bytes).
 * Retail also pushes the value of best->line (edi) for LB_SETCURSEL.
 * Tried: a local code = prog->code; best->line as the argument. */
void ScriptTrace(unsigned char *pc, VM *vm)
{
    PROGRAM *prog = vm->prog;
    DBGINFO *dbg = g_DbgInfo;
    int off = pc - prog->code;
    DBGLINE *line = (DBGLINE *)((char *)PROG_BASE(prog) + dbg->lines);
    DBGLINE *best = line;
    int n;
    int top;
    int rows;

    for (n = dbg->numLines; n > 0; n--, line++)
        if (off >= line->offset)
            best = line;
    g_DbgLine = best->line;
    if (g_DbgMode == 1) {
        SendMessage(g_DbgList, LB_SETCURSEL, g_DbgLine, 0);
        top = g_DbgLine - 10;
        if (top < 0)
            top = 0;
        SendMessage(g_DbgList, LB_SETTOPINDEX, top, 0);
        DbgShowVars(vm);
    }
    if (g_DbgMode == 2) {
        rows = DbgPrintVars(vm, 0);
        top = g_DbgLine - 5;
        if (top < 0)
            top = 0;
        if (g_DbgSource)
            DbgPrintSource(g_DbgSource, rows, 20 - rows, top, g_DbgLine, g_DbgLine);
        else
            DbgNoSource(rows);
    }
    if (g_DbgHook)
        g_DbgHook(g_DbgLine);
}

/* 0x561fb0
 * near: retail gives row + 1 with lea (row stays in esi); this gives inc.
 * Tried: a local r = row + 1 (in the block or at the top), a dead use of
 * row after the block, row++ after the call. Wave 6: a use of row that
 * only the optimizer removes (`{ int t = 0; if (t) use(row); }`) after the
 * call (no change). */
void DbgNoSource(int row)
{
    char buf[128];

    sprintf(buf, "Listing not available");
    sprintf(g_DbgText, "%-*s", 76, buf);
    MonoPrint(g_DbgText, 0, row, 7);
    if (g_DbgInfo) {
        sprintf(buf, "%s not found", g_DbgInfo->name);
        sprintf(g_DbgText, "%-*s", 76, buf);
        MonoPrint(g_DbgText, 0, row + 1, 7);
    }
}

/* 0x562050: count lines of the listing from the line first; the line cur
 * is in inverse video, an arrow marks the line arrow and "B>" the
 * breakpoints.
 * near: the same instructions; retail pushes esi and loads row before the
 * first test of count, and steps the line pointer before first. Tried (no
 * change): the steps in the other order ("first++, count--"). */
void DbgPrintSource(DBGSOURCE *src, int row, int count, int first, int cur, int arrow)
{
    char mark[8];
    char buf[128];
    int n;

    for (; count > 0; count--, first++) {
        if (first < src->numLines)
            sprintf(buf, "%s", src->lines[first]);
        else
            strcpy(buf, "");
        *(int *)mark = 0xb0b0b0b0;
        mark[4] = 0;
        if (first == arrow)
            mark[0] = 0x10;
        for (n = 0; n < g_NumBreaks; n++) {
            if (first == g_Breaks[n]) {
                mark[1] = 'B';
                mark[2] = '>';
            }
        }
        sprintf(g_DbgText, "%-*s", 76, buf);
        MonoPrint(mark, 0, row, 7);
        if (first == cur)
            MonoPrint(g_DbgText, 4, row++, 0x70);
        else
            MonoPrint(g_DbgText, 4, row++, 7);
    }
}

/* 0x562170: "name = value" of a variable, padded to pad characters if pad
 * is not 0. */
char *DbgFormatVar(DBGVAR *v, int *data, int pad)
{
    char value[256];
    char *name;

    strcpy(value, "-");
    name = v->name;
    if (v->type == 0)
        sprintf(value, "%ld", data[v->offset >> 2]);
    if (v->type == 2)
        sprintf(value, "{%3.1f,%3.1f,%3.1f}", data[v->offset >> 2] * (1.0f / 65536.0f),
                data[(v->offset >> 2) + 1] * (1.0f / 65536.0f),
                data[(v->offset >> 2) + 2] * (1.0f / 65536.0f));
    if (v->type == 3)
        sprintf(value, "{%3.1f,%3.1f,%3.1f}", data[v->offset >> 2] * (1.0f / 65536.0f),
                data[(v->offset >> 2) + 1] * (1.0f / 65536.0f),
                data[(v->offset >> 2) + 2] * (1.0f / 65536.0f));
    if (v->type == 4)
        sprintf(value, "%08x", data[v->offset >> 2]);
    if (pad) {
        sprintf(s_VarText, "%s = %s%s", name, value, "                                        ");
        s_VarText[pad] = 0;
        return s_VarText;
    }
    sprintf(s_VarText, "%s = %s", name, value);
    return s_VarText;
}

/* 0x5622d0: the variables in three columns on the monochrome screen. */
int DbgPrintVars(VM *vm, int row)
{
    PROGRAM *prog = vm->prog;
    DBGINFO *dbg;
    int *locals;
    char *v;
    int rows;
    int i;
    char *s;

    if (!prog)
        return 0;
    dbg = g_DbgInfo;
    if (!dbg)
        return 0;
    locals = vm->locals;
    rows = (dbg->numVars + 2) / 3;
    v = (char *)PROG_BASE(prog) + dbg->vars;
    for (i = 0; i < dbg->numVars; i++) {
        s = DbgFormatVar((DBGVAR *)v, locals, 25);
        MonoPrint(s, i / rows * 25, row + i % rows, 7);
        v += dbg->varSize;
    }
    return rows;
}

/* 0x562370: the variables in the window of the debugger, four on a line. */
void DbgShowVars(VM *vm)
{
    PROGRAM *prog = vm->prog;
    DBGINFO *dbg;
    int *locals;
    char *v;
    int i;
    char *s;
    char *p;
    char buf[4096];

    if (!prog)
        return;
    dbg = g_DbgInfo;
    if (!dbg)
        return;
    locals = vm->locals;
    v = (char *)PROG_BASE(prog) + dbg->vars;
    p = buf;
    for (i = 0; i < dbg->numVars; i++) {
        s = DbgFormatVar((DBGVAR *)v, locals, (i & 3) != 3 ? 20 : 0);
        strcpy(p, s);
        p += strlen(s);
        if ((i & 3) == 3) {
            *p++ = '\r';
            *p = '\n';
        } else {
            *p = '\t';
        }
        p++;
        v += dbg->varSize;
    }
    *p = 0;
    SetWindowText(g_DbgVarsWnd, buf);
}

/* 0x562490: writes a text to the text memory of a monochrome screen
 * (0xb0000, 80 columns); a tab goes to the next column of four. */
void MonoPrint(char *s, unsigned int x, int y, char attr)
{
    char *p = (char *)0xb0000 + (y * 80 + x) * 2;

    while (*s) {
        if (*s == '\t') {
            *p++ = ' ';
            *p++ = attr;
            x++;
            while (x < 80 && (x & 3)) {
                *p++ = ' ';
                *p++ = attr;
                x++;
            }
            s++;
        } else {
            *p++ = *s++;
            *p++ = attr;
            x++;
        }
        if (x >= 80)
            break;
    }
}

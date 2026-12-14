/* tests/loaders/test_loaders.c -- the loaders of files in retail's 32-bit
 * layout (offsets where the structures have pointers): textmgr.c's
 * text_Load and sndbank.c's LoadScript, which on 64 bits make their
 * structures again (docs/PORTING.md). The files are made here; the same
 * checks pass at 32 and 64 bits (tests/loaders/run.sh). */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nlib.h"
#include "sound.h"

static int g_Fail, g_Count;
#define CHECK(x) do { g_Count++; if (!(x)) { g_Fail++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

/* the stubs of the game's files and memory */
FILESTATE g_File;
static unsigned char s_Buf[65536];
static int s_Len;
void *file_LoadFileEx(char *name) { void *p = malloc(s_Len); (void)name; memcpy(p, s_Buf, s_Len); g_File.size = s_Len; return p; }
int file_ExistsEx(char *name) { (void)name; return 1; }
int file_FileSizeEx(char *name) { (void)name; return s_Len; }
void *fmem_AllocNamed(int size, int a, int b, char *name) { (void)a; (void)b; (void)name; return malloc(size); }
void *fmem_Free(void *p) { free(p); return 0; }
void fmem_SetId(void *p, DFINT id) { (void)p; (void)id; }
void fmem_SetName(void *p, char *name) { (void)p; (void)name; }

static void put32(int at, unsigned int v) { memcpy(s_Buf + at, &v, 4); }
static int putstr(int at, const char *s) { strcpy((char *)s_Buf + at, s); return at + (int)strlen(s) + 1; }

/* ---- text: 3 groups; group g has g + 2 names; entry k's string "text k" */
static void make_text(void)
{
    static const char *groups[3] = { "MENU", "GAME", "HELP" };
    int n = 2 + 3 + 4, k, g, at, names, loff, base;

    memset(s_Buf, 0, sizeof(s_Buf));
    put32(0, 0x11111111);
    put32(8, 0x22222222);
    put32(12, n);
    base = 16 + 16 * n;
    at = base;
    for (k = 0; k < n; k++) {
        char t[32];
        sprintf(t, "text %d", k);
        put32(16 + 16 * k, at - base);
        put32(16 + 16 * k + 4, 0x100 + k);
        at = putstr(at, t);
    }
    loff = (at + 3) & ~3;
    put32(4, loff);
    put32(loff, 3);
    /* the label names after the labels, then each group's names */
    at = loff + 4 + 8 * 3;
    for (g = 0; g < 3; g++)
        at = putstr(at, groups[g]);
    names = at;
    for (g = 0, k = 0; g < 3; g++) {
        int c;
        put32(loff + 4 + 8 * g, names - (loff + 4));
        put32(loff + 4 + 8 * g + 4, g + 2);
        for (c = 0; c < g + 2; c++, k++) {
            char nm[16];
            sprintf(nm, "N%d_%d", g, c);
            names = putstr(names, nm);
        }
    }
    s_Len = names + 8;
}

static void test_text(void)
{
    TEXTRES *r;
    static const char *groups[3] = { "MENU", "GAME", "HELP" };
    int g, c, k;

    make_text();
    r = text_Load("t.bin", 1);
    CHECK(r != NULL);
    if (!r)
        return;
    CHECK(text_Count(r) == 9);
    for (k = 0; k < 9; k++) {
        char t[32];
        sprintf(t, "text %d", k);
        CHECK(!strcmp(text_Entry(r, k)->text, t));
        CHECK(text_Entry(r, k)->unknown04[0] == 0x100 + k);
    }
    for (g = 0, k = 0; g < 3; g++)
        for (c = 0; c < g + 2; c++, k++) {
            char nm[16];
            TEXTENTRY *e;
            sprintf(nm, "N%d_%d", g, c);
            e = text_Find(r, (char *)groups[g], nm);
            CHECK(e == text_Entry(r, k));
        }
    CHECK(text_Find(r, "NONE", "N0_0") == NULL);
    CHECK(!strcmp(text_LabelName(r, 0), "N0_0"));
}

/* ---- a script: 2 programs (code, 3 entry points, a table, event code)
 * and 2 natives */
static int nat_a(int *sp) { (void)sp; return 1; }
static int nat_b(int *sp) { (void)sp; return 2; }
static int s_ProgOff[2];

static void make_script(void)
{
    int p, at, k;

    memset(s_Buf, 0, sizeof(s_Buf));
    memcpy(s_Buf, "SCR0", 4);
    put32(8, 2);
    put32(0xc, 0x20);           /* the offsets of the programs */
    put32(0x10, 2);
    put32(0x14, 0x30);          /* the names of the natives (a length byte first) */
    put32(0x18, 0x40);          /* the natives (filled) */
    /* (a name: its length byte, which counts itself, then the name and 0) */
    s_Buf[0x30] = 6; memcpy(s_Buf + 0x31, "nata", 5);
    s_Buf[0x36] = 6; memcpy(s_Buf + 0x37, "natb", 5);
    at = 0x100;
    for (p = 0; p < 2; p++) {
        int prog = at;
        char nm[16];
        s_ProgOff[p] = prog;
        put32(0x20 + 4 * p, prog);
        sprintf(nm, "prog%d", p);
        memcpy(s_Buf + prog + 8, nm, strlen(nm) + 1);
        put32(prog + 0x18, 16 + p);           /* locals */
        put32(prog + 0x1c, 32 + p);           /* globals */
        put32(prog + 0x20, 0x80);             /* code */
        put32(prog + 0x24, 0x60);             /* the entry points */
        put32(prog + 0x28, 3);
        put32(prog + 0x2c, 1);
        put32(prog + 0x30, 0x70);             /* the table */
        put32(prog + 0x34, 2);
        put32(prog + 0x3c, 8);
        put32(prog + 0x40, 0x90);             /* the event */
        for (k = 0; k < 3; k++)
            put32(prog + 0x60 + 4 * k, k == 1 ? 0 : 0xa0 + 4 * k);
        put32(prog + 0x70, 0xa0);
        put32(prog + 0x74, 0xa4);
        s_Buf[prog + 0x80] = (unsigned char)(0xc0 + p);       /* code's first byte */
        s_Buf[prog + 0x90] = (unsigned char)(0xe0 + p);       /* event's */
        for (k = 0; k < 3; k++)
            s_Buf[prog + 0xa0 + 4 * k] = (unsigned char)(0x10 * p + k + 1);
        at += 0x100;
    }
    s_Len = at;
}

/* the address of a table's entry */
static unsigned char *table_addr(PROGRAM *pr, int v)
{
#ifdef VM_PROG_TAG
    return PROG_BASE(pr) + (v - VM_PROG_TAG);
#else
    (void)pr;
    return (unsigned char *)(DFUINT)(unsigned int)v;
#endif
}

static void test_script(void)
{
    NATIVE nat[2];
    SCRIPT *sc;
    int p, k;

    strcpy(nat[0].name, "nata"); nat[0].func = nat_a;
    strcpy(nat[1].name, "natb"); nat[1].func = nat_b;
    SetNatives(nat, 2);
    make_script();
    sc = LoadScript("s.scr");
    CHECK(sc != NULL);
    if (!sc)
        return;
    CHECK(sc->numPrograms == 2 && sc->numNatives == 2);
    CHECK(sc->natives[0] == nat_a && sc->natives[1] == nat_b);
    for (p = 0; p < 2; p++) {
        PROGRAM *pr = sc->programs[p];
        char nm[16];
        sprintf(nm, "prog%d", p);
        CHECK(!strcmp(pr->name, nm));
        CHECK(pr->localSize == 16 + p && pr->globalSize == 32 + p && pr->unknown3c == 8);
        CHECK(pr->code[0] == 0xc0 + p);
        CHECK(pr->event[0] == 0xe0 + p);
        CHECK(pr->numEntries == 3 && pr->start == 1);
        CHECK(pr->entries[0][0] == 0x10 * p + 1);
        CHECK(pr->entries[1] == NULL);
        CHECK(pr->entries[2][0] == 0x10 * p + 3);
        CHECK(pr->tableSize == 2);
        CHECK(table_addr(pr, pr->table[0])[0] == 0x10 * p + 1);
        CHECK(table_addr(pr, pr->table[1])[0] == 0x10 * p + 2);
        /* op_Call's targets and the saved pc count from the program's start */
        CHECK(PROG_BASE(pr) + 0x80 == pr->code);
    }
    (void)k;
}

int main(void)
{
    test_text();
    test_script();
    printf("%d checks, %d failed (%d-bit)\n", g_Count, g_Fail, (int)sizeof(void *) * 8);
    return g_Fail != 0;
}

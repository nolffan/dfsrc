/* misedit.c -- the end of a file of the mission editor (it starts in the
 * range before 0x43de90): the lists of the records of the entries of a
 * mission, the items of the map, the reports of the groups, the area
 * triggers and the waypoints, the names of the colours, the blink groups
 * and the environment.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x43de90..0x4400c4). */

#include <windows.h>
#include <stdio.h>
#include <string.h>

/* The fields of the mission (MISSION: the parameter m) by offset. */
#define MI(m, off) (*(int *)((char *)(m) + (off)))

/* The entries of a mission (0x55c bytes each): two lists of up to 20
 * records of 0x20 bytes. */
#define MAX_RECS 20
typedef struct REC20 {
    int data[8];
} REC20;

typedef struct MENTRY {
    char unknown00[0x4c];
    int num1;                                   /* +0x4c */
    int num2;                                   /* +0x50 */
    REC20 rec1[MAX_RECS];                       /* +0x54 */
    REC20 rec2[MAX_RECS];                       /* +0x2d4 */
    char unknown554[0x55c - 0x554];
} MENTRY;

/* An item of the map (0x17c bytes). */
typedef struct MITEM {
    int f00;                                    /* +0x00 */
    int id;                                     /* +0x04 */
    int type;                                   /* +0x08, 0x65: ... */
    int x;                                      /* +0x0c */
    int z;                                      /* +0x10 */
    int y;                                      /* +0x14 */
    char unknown18[0xd8 - 0x18];
    int fd8;                                    /* +0xd8 */
    int fdc;                                    /* +0xdc */
    unsigned short fe0;                         /* +0xe0 */
    short unknowne2;
    int flags;                                  /* +0xe4, 2: selected */
    char unknowne8[0x108 - 0xe8];
    int f108;                                   /* +0x108 */
    char unknown10c[0x17c - 0x10c];
} MITEM;

#define MAX_ITEMS 0x1fa0

/* The mission (the parameter m). */
typedef struct MENTRIES {
    char unknown0000000[0x15c137c];
    int numitems;                               /* +0x15c137c */
    MITEM items[MAX_ITEMS];                     /* +0x15c1380 */
    int numsel;                                 /* +0x18b0500 */
    int sel[1];                                 /* +0x18b0504: the indices of the selected items */
    char unknown18b0508[0x18ecd84 - 0x18b0508];
    int count;                                  /* +0x18ecd84 */
    MENTRY e[1];                                /* +0x18ecd88 */
} MENTRIES;

/* A block of each mission (0x1951ec8 bytes each): the terrain. */
typedef struct MISTERRAIN {
    char data[0x1951ec8];
} MISTERRAIN;
extern MISTERRAIN g_38a25a0[];                              /* 0x38a25a0 */

/* An object definition (0x358 bytes; g_8c082c0 points to them). */
typedef struct OBJDEF {
    char unknown000[0x9c];
    void *model;                                /* +0x9c */
    char unknown0a0[0x358 - 0xa0];
} OBJDEF;
extern OBJDEF *g_8c082c0;                                   /* 0x8c082c0: the object definitions */

/* A user point of a model. */
typedef struct USERPOINT {
    int unknown00[2];
    int y;                                      /* +0x08 */
} USERPOINT;
USERPOINT *FindUserPoint(void *model, char *name);          /* 0x443b70 (gpm.cpp) */
int med_401d00(int x, int z, int *px, int *pz, int *py);    /* 0x401d00: the place on the map */

int med_424f90(MISTERRAIN *t, int x, int z);                /* 0x424f90: the height of the ground */
int med_4255f0(int a, int b, int c, int d, int e, int f);   /* 0x4255f0 */

char *med_425ae0(void);                                     /* 0x425ae0: the state of the editor */
extern int g_849833c;                                       /* 0x849833c: the index of the current mission */

/* The current mission is changed. */
#define SET_MODIFIED() (((int *)(med_425ae0() + 0x758670))[g_849833c] = 1)

#define E m->e[idx]

/* 0x43de90: puts the record at the place pos of the first list of the
 * entry idx. */
void InsertRec1(MENTRIES *m, int idx, int pos, REC20 *rec)
{
    int i;

    if (idx < 0 || idx >= m->count || pos < 0)
        return;
    if (pos > E.num1 || E.num1 >= MAX_RECS)
        return;
    SET_MODIFIED();
    for (i = E.num1; i > pos; i--)
        E.rec1[i] = E.rec1[i - 1];
    E.rec1[pos] = *rec;
    E.num1++;
}

/* 0x43df50: removes the record at the place pos of the second list of
 * the entry idx. Gives 1. */
int RemoveRec2(MENTRIES *m, int idx, int pos)
{
    int i;

    if (idx < 0)
        return 1;
    if (idx >= m->count)
        return 1;
    if (pos < 0)
        return 1;
    if (pos >= E.num2)
        return 1;
    SET_MODIFIED();
    for (i = pos; i < E.num2 - 1; i++)
        E.rec2[i] = E.rec2[i + 1];
    memset(&E.rec2[E.num2 - 1], 0, sizeof(REC20));
    E.num2--;
    return 1;
}

/* 0x43e030: puts the record at the place pos of the second list of the
 * entry idx. */
void InsertRec2(MENTRIES *m, int idx, int pos, REC20 *rec)
{
    int i;

    if (idx < 0 || idx >= m->count || pos < 0)
        return;
    if (pos > E.num2 || E.num2 >= MAX_RECS)
        return;
    SET_MODIFIED();
    for (i = E.num2; i > pos; i--)
        E.rec2[i] = E.rec2[i - 1];
    E.rec2[pos] = *rec;
    E.num2++;
}

#undef E

int AddItem(MENTRIES *m, MITEM *it, int place);

/* 0x43e0f0: adds copies of the selected items of src, moved by dx, dy,
 * dz, to m; the copies become the selected items of m. With ground, the
 * height of the ground is taken from their y. */
void PasteItems(MENTRIES *m, MENTRIES *src, int dx, int dz, int dy, int unused, int ground)
{
    MITEM it;
    int i, j, n;

    m->numsel = 0;
    for (i = 0; i < m->numitems; i++)
        m->items[i].flags &= ~2;
    for (i = 0; i < src->numsel; i++) {
        it = src->items[src->sel[i]];
        it.x += dx;
        it.z += dz;
        it.y += dy;
        it.fdc = 0;
        if (ground)
            it.y -= med_424f90(&g_38a25a0[g_849833c], it.x, it.z);
        n = AddItem(m, &it, 1);
        if (n >= 0) {
            for (j = 0; j < m->numsel; j++) {
                if (m->sel[j] == n)
                    goto next;
            }
            if (n < m->numitems) {
                m->sel[m->numsel] = n;
                m->numsel++;
            }
        }
next:;
    }
}

/* 0x43e260: adds a copy of the item (with a new id) to the mission;
 * gives its index, or -1 if there is no place.
 * near: retail saves edi only around the copy and clears the low word
 * of x through esi; it addresses the byte of the id as
 * (numitems + 0xea7f) * 0x17c (ours from the address of the item). */
int AddItem(MENTRIES *m, MITEM *it, int place)
{
    int i, max;

    if (m->numitems >= MAX_ITEMS)
        return -1;
    SET_MODIFIED();
    max = 0;
    for (i = 0; i < m->numitems; i++) {
        if (m->items[i].id > max)
            max = m->items[i].id;
    }
    it->id = max + 1;
    memcpy(&m->items[m->numitems], it, sizeof(MITEM));
    if (place && m->items[m->numitems].type == 0x65 && m->items[m->numitems].f00 >= 3) {
        m->items[m->numitems].z &= 0xffff0000;
        m->items[m->numitems].x &= 0xffff0000;
        m->items[m->numitems].f108 = med_4255f0(((int *)(med_425ae0() + 0x76cb78))[g_849833c],
                                                m->items[m->numitems].f00 - 3,
                                                m->items[m->numitems].x,
                                                m->items[m->numitems].z,
                                                *(unsigned char *)&m->items[m->numitems].id,
                                                m->items[m->numitems].fe0);
    }
    m->numitems++;
    return m->numitems - 1;
}

#define SEL m->items[m->sel[i]]

/* 0x43e3d0: puts the selected items on the ground (their "Ground" user
 * point on it). */
void GroundSelected(MENTRIES *m)
{
    int i;
    int y, z, x;
    void *model;
    USERPOINT *p;

    SET_MODIFIED();
    for (i = 0; i < m->numsel; i++) {
        if (med_401d00(SEL.x, SEL.z, &x, &z, &y)) {
            model = g_8c082c0[SEL.fd8].model;
            if (model && (p = FindUserPoint(model, "Ground")) != 0)
                SEL.y = y - p->y;
            else
                SEL.y = y;
        }
    }
}

#undef SEL

/* 0x43e4d0: the next free id of the items (the largest id + 1). */
int NextItemId(MENTRIES *m)
{
    int i, max;

    max = 0;
    for (i = 0; i < m->numitems; i++) {
        if (m->items[i].id > max)
            max = m->items[i].id;
    }
    return max + 1;
}

char *med_444c60(char *section, char *key);                 /* 0x444c60: a text of the text file */

#define MNAME(m) ((char *)(m) + 0xa0)

/* 0x43e6d0: writes the names of the groups of the mission to the file. */
void ReportGroups(MENTRIES *m, char *name)
{
    FILE *f;
    SYSTEMTIME st;
    int i;
    char *g;

    f = fopen(name, "w");
    if (!f)
        return;
    GetLocalTime(&st);
    fprintf(f, med_444c60("File I/O", "GROUP_LIST_HEADER"), MNAME(m), st.wMonth, st.wDay, st.wYear,
            st.wHour, st.wMinute);
    for (i = 1; i < 0x40; i++) {
        g = (char *)m + 0x18e8984 + i * 0x110;
        if (strlen(g))
            fprintf(f, "%2i - %s\n", i, g);
    }
    fclose(f);
}

/* 0x43e7a0: writes the names of the area triggers of the mission to the
 * file. */
void ReportAreaTriggers(MENTRIES *m, char *name)
{
    FILE *f;
    SYSTEMTIME st;
    int i;
    char *a;

    f = fopen(name, "w");
    if (!f)
        return;
    GetLocalTime(&st);
    fprintf(f, med_444c60("File I/O", "AREATRIGGER_LIST_HEADER"), MNAME(m), st.wMonth, st.wDay, st.wYear,
            st.wHour, st.wMinute);
    for (i = 1; i < 100; i++) {
        a = (char *)m + 0x1946f0c + i * 0x138;
        if (MI(a, 0x108) || strlen(a))
            fprintf(f, "%3i - %s\n", i, a);
    }
    fclose(f);
}

/* 0x43e880: writes the names of the waypoint paths of the mission to the
 * file. */
void ReportWaypoints(MENTRIES *m, char *name)
{
    FILE *f;
    SYSTEMTIME st;
    int i;
    char *w;

    f = fopen(name, "w");
    if (!f)
        return;
    GetLocalTime(&st);
    fprintf(f, med_444c60("File I/O", "WAYPOINT_LIST_HEADER"), MNAME(m), st.wMonth, st.wDay, st.wYear,
            st.wHour, st.wMinute);
    for (i = 1; i < 0x80; i++) {
        w = (char *)m + 0x18b8384 + i * 0x60c;
        if (MI(w, 0x508) || strlen(w))
            fprintf(f, "%3i - %s (%i)\n", i, w, MI(w, 0x508));
    }
    fclose(f);
}

int med_41a0d0(char *name);                                 /* 0x41a0d0: the colour of the name */

/* The colours of the mission (0x104 bytes each). */
#define MCOLOR(m, i) MI(m, 0x1944f8c + (i) * 0x104)

/* 0x43e960: sets the 23 colours of the mission from their names. */
void SetMissionColors(MENTRIES *m)
{
    MCOLOR(m, 0) = med_41a0d0("WHITE");
    MCOLOR(m, 1) = med_41a0d0("TEAL");
    MCOLOR(m, 2) = med_41a0d0("RED");
    MCOLOR(m, 3) = med_41a0d0("ORANGE");
    MCOLOR(m, 4) = med_41a0d0("TAN");
    MCOLOR(m, 5) = med_41a0d0("CYAN");
    MCOLOR(m, 6) = med_41a0d0("VIOLET");
    MCOLOR(m, 7) = med_41a0d0("PINK");
    MCOLOR(m, 8) = med_41a0d0("MAGENTA");
    MCOLOR(m, 9) = med_41a0d0("BLUE");
    MCOLOR(m, 10) = med_41a0d0("GRAY");
    MCOLOR(m, 11) = med_41a0d0("DARKRED");
    MCOLOR(m, 12) = med_41a0d0("PURPLE");
    MCOLOR(m, 13) = med_41a0d0("DARKBLUE");
    MCOLOR(m, 14) = med_41a0d0("DARKGREEN");
    MCOLOR(m, 15) = med_41a0d0("YELLOW");
    MCOLOR(m, 16) = med_41a0d0("GREEN");
    MCOLOR(m, 17) = med_41a0d0("LTGRAY");
    MCOLOR(m, 18) = med_41a0d0("BROWN");
    MCOLOR(m, 19) = med_41a0d0("AQUA");
    MCOLOR(m, 20) = med_41a0d0("INDIGO");
    MCOLOR(m, 21) = med_41a0d0("DARKYELLOW");
    MCOLOR(m, 22) = med_41a0d0("BLACK");
}

/* 0x43eae0: selects the string of the combo box whose data is data (the
 * first one if there is none). */
void SelectComboData(HWND hwnd, int data)
{
    int n, i;

    n = SendMessageA(hwnd, CB_GETCOUNT, 0, 0);
    for (i = 0; i < n; i++) {
        if (SendMessageA(hwnd, CB_GETITEMDATA, i, 0) == data) {
            SendMessageA(hwnd, CB_SETCURSEL, i, 0);
            return;
        }
    }
    SendMessageA(hwnd, CB_SETCURSEL, 0, 0);
}

/* The maps of the editor: the heights (1024 x 1024) at +0x400514. */
typedef struct MAPDATA {
    char unknown000000[0x400514];
    unsigned int heights[0x400 * 0x400];        /* +0x400514 */
} MAPDATA;

/* 0x43eb50: the height (16.16) of the map at the place x, z (16.16),
 * between the four heights around it.
 * near: the registers and the order of the loads (retail keeps x0 and x1
 * in the slots of the parameters x and z). */
int MapHeight(MAPDATA *map, int x, int z)
{
    int xi, row;
    unsigned int x0, x1, r0, r1;
    unsigned int h00, h10, h01, h11;
    unsigned int fx, fz;
    unsigned int w00, w10, w01, w11;

    xi = x >> 16;
    row = 0x400 - (z >> 16);
    x0 = xi & 0x3ff;
    r0 = (row & 0x3ff) << 10;
    h00 = map->heights[x0 + r0] << 7;
    x1 = (xi + 1) & 0x3ff;
    h10 = map->heights[x1 + r0] << 7;
    r1 = ((row << 10) - 1) & 0xffc00;
    h01 = map->heights[x0 + r1] << 7;
    h11 = map->heights[x1 + r1] << 7;
    fz = z & 0xffff;
    fx = x & 0xffff;
    w11 = fz * fx >> 16;
    w00 = w11 - fz - fx + 0x10000;
    w01 = fz - w11;
    w10 = fx - w11;
    return (((h00 & 0xffff) * w00 + (h10 & 0xffff) * w10 + (h01 & 0xffff) * w01 + (h11 & 0xffff) * w11) >> 16)
           + (h00 >> 16) * w00 + (h10 >> 16) * w10 + (h01 >> 16) * w01 + (h11 >> 16) * w11;
}

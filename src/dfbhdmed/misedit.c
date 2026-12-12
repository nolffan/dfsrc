/* misedit.c -- the end of a file of the mission editor (it starts in the
 * range before 0x43de90): the lists of the records of the entries of a
 * mission, the items of the map, the reports of the groups, the area
 * triggers and the waypoints, the names of the colours, the blink groups
 * and the environment.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x43de90..0x4400c4). */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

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
    int f18;                                    /* +0x18: an angle (degrees) */
    int f1c;                                    /* +0x1c: an angle (degrees) */
    int unknown20;
    int team;                                   /* +0x24 */
    char unknown28[0x50 - 0x28];
    int wpdistance;                             /* +0x50 */
    int fov;                                    /* +0x54 */
    int unknown58;
    int obliqueness;                            /* +0x5c */
    int movetimer;                              /* +0x60 */
    int crouchtimer;                            /* +0x64 */
    int shoottimer;                             /* +0x68 */
    int attention;                              /* +0x6c */
    int advancetimer;                           /* +0x70 */
    int waccuracy1;                             /* +0x74 */
    int waccuracy2;                             /* +0x78 */
    int perception2;                            /* +0x7c */
    int perfectionist2;                         /* +0x80 */
    int max_attack_distance;                    /* +0x84 */
    int edistance0;                             /* +0x88 */
    int edistance1;                             /* +0x8c */
    char unknown90[0xcb - 0x90];
    char blink1;                                /* +0xcb: a blink group */
    char blink2;                                /* +0xcc: a blink group */
    char unknowncd[0xd8 - 0xcd];
    int fd8;                                    /* +0xd8 */
    int fdc;                                    /* +0xdc */
    unsigned short fe0;                         /* +0xe0 */
    short unknowne2;
    int flags;                                  /* +0xe4, 2: selected */
    char unknowne8[0x104 - 0xe8];
    int extra_val[9];                           /* +0x104: [0] the rotation of a tile, [1] the tile */
    int f128;                                   /* +0x128: a height */
    char aitext[0x13c - 0x12c];                 /* +0x12c: the AI text file */
    int order;                                  /* +0x13c: the new id (RenumberItems) */
    char gen_string[0x164 - 0x140];             /* +0x140 */
    int unknown164;
    int onground;                               /* +0x168: the height follows the ground */
    int wp_adv_trigger;                         /* +0x16c */
    int link;                                   /* +0x170: the id of a linked item */
    char unknown174[0x17c - 0x174];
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
    char name[0x20];                            /* +0x00 */
    int id;                                     /* +0x20: the type id */
    unsigned char flags;                        /* +0x24: 1, 2: the team */
    char unknown025[0x28 - 0x25];
    int itemclass;                              /* +0x28 */
    char unknown02c[0x9c - 0x2c];
    void *model;                                /* +0x9c */
    char unknown0a0[0x358 - 0xa0];
} OBJDEF;
extern OBJDEF *g_8c082c0;                                   /* 0x8c082c0: the object definitions */
extern int g_8c082c4;                                       /* 0x8c082c4: the number of the object definitions */

/* The second array of the definitions (0x94 bytes; g_8c082b0). */
typedef struct OBJNAME {
    char name[0x60];                            /* +0x00 */
    char aitext[0x20];                          /* +0x60: the default AI text file */
    int variants;                               /* +0x80 */
    int max_attack_distance;                    /* +0x84 */
    int edistance1;                             /* +0x88 */
    int edistance0;                             /* +0x8c */
    int advancetimer;                           /* +0x90 */
} OBJNAME;
extern OBJNAME *g_8c082b0;                                  /* 0x8c082b0 */
int FindObjDef(int type);                                   /* 0x423a70: the definition of a type id */

/* A user point of a model. */
typedef struct USERPOINT {
    int unknown00[2];
    int y;                                      /* +0x08 */
} USERPOINT;
USERPOINT *FindUserPoint(void *model, char *name);          /* 0x443b70 (gpm.cpp) */
int ScreenToWorld(int x, int z, int *px, int *pz, int *py);    /* 0x401d00: the place on the map */

int GroundHeight(MISTERRAIN *t, int x, int z);                /* 0x424f90: the height of the ground */
int AddMapTile(int tm, int tile, int x, int y, unsigned char rot, unsigned short layer); /* 0x4255f0 (maptile.c) */

char *GetMed(void);                                     /* 0x425ae0: the state of the editor */
extern int g_849833c;                                       /* 0x849833c: the index of the current mission */

/* The current mission is changed. */
#define SET_MODIFIED() (((int *)(GetMed() + 0x758670))[g_849833c] = 1)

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
            it.y -= GroundHeight(&g_38a25a0[g_849833c], it.x, it.z);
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
 * gives its index, or -1 if there is no place. */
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
        m->items[m->numitems].extra_val[1] = AddMapTile(((int *)(GetMed() + 0x76cb78))[g_849833c],
                                                m->items[m->numitems].f00 - 3,
                                                m->items[m->numitems].x,
                                                m->items[m->numitems].z,
                                                m->items[m->numitems].extra_val[0],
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
        if (ScreenToWorld(SEL.x, SEL.z, &x, &z, &y)) {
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

void SetExtension(char *name, char *ext);                   /* 0x444f70 */
int file_ExistsEx(char *name);                                /* 0x48fd40 */

/* 0x43e510: sets the defaults of a new item from its definition. */
void InitItem(MITEM *it)
{
    char name[256];
    int d;

    d = FindObjDef(it->f00);
    it->fd8 = d;
    it->type = g_8c082c0[d].itemclass;
    it->waccuracy1 = 100;
    it->waccuracy2 = 100;
    it->perception2 = 100;
    it->perfectionist2 = 100;
    it->max_attack_distance = g_8c082b0[d].max_attack_distance;
    it->edistance0 = g_8c082b0[d].edistance0;
    it->edistance1 = g_8c082b0[d].edistance1;
    it->obliqueness = 15;
    it->movetimer = 0;
    it->crouchtimer = 3;
    it->shoottimer = 5;
    it->attention = 30;
    it->advancetimer = g_8c082b0[d].advancetimer;
    it->fov = 180;
    it->aitext[0] = 0;
    if (g_8c082b0[d].aitext[0]) {
        strcpy(name, g_8c082b0[d].aitext);
        SetExtension(name, "aip");
        if (file_ExistsEx(name))
            strcpy(it->aitext, g_8c082b0[d].aitext);
    }
    strcpy(it->gen_string, "null");
    it->wpdistance = 10;
    it->team = 0;
    if (g_8c082c0[d].flags & 1)
        it->team = 1;
    if (g_8c082c0[d].flags & 2)
        it->team = 2;
    it->wp_adv_trigger = -1;
}

char *textbin_Find(char *section, char *key);                 /* 0x444c60: a text of the text file */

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
    fprintf(f, textbin_Find("File I/O", "GROUP_LIST_HEADER"), MNAME(m), st.wMonth, st.wDay, st.wYear,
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
    fprintf(f, textbin_Find("File I/O", "AREATRIGGER_LIST_HEADER"), MNAME(m), st.wMonth, st.wDay, st.wYear,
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
    fprintf(f, textbin_Find("File I/O", "WAYPOINT_LIST_HEADER"), MNAME(m), st.wMonth, st.wDay, st.wYear,
            st.wHour, st.wMinute);
    for (i = 1; i < 0x80; i++) {
        w = (char *)m + 0x18b8384 + i * 0x60c;
        if (MI(w, 0x508) || strlen(w))
            fprintf(f, "%3i - %s (%i)\n", i, w, MI(w, 0x508));
    }
    fclose(f);
}

int FindColor(char *name);                                 /* 0x41a0d0: the colour of the name */

/* The colours of the mission (0x104 bytes each). */
#define MCOLOR(m, i) MI(m, 0x1944f8c + (i) * 0x104)

/* 0x43e960: sets the 23 colours of the mission from their names. */
void SetMissionColors(MENTRIES *m)
{
    MCOLOR(m, 0) = FindColor("WHITE");
    MCOLOR(m, 1) = FindColor("TEAL");
    MCOLOR(m, 2) = FindColor("RED");
    MCOLOR(m, 3) = FindColor("ORANGE");
    MCOLOR(m, 4) = FindColor("TAN");
    MCOLOR(m, 5) = FindColor("CYAN");
    MCOLOR(m, 6) = FindColor("VIOLET");
    MCOLOR(m, 7) = FindColor("PINK");
    MCOLOR(m, 8) = FindColor("MAGENTA");
    MCOLOR(m, 9) = FindColor("BLUE");
    MCOLOR(m, 10) = FindColor("GRAY");
    MCOLOR(m, 11) = FindColor("DARKRED");
    MCOLOR(m, 12) = FindColor("PURPLE");
    MCOLOR(m, 13) = FindColor("DARKBLUE");
    MCOLOR(m, 14) = FindColor("DARKGREEN");
    MCOLOR(m, 15) = FindColor("YELLOW");
    MCOLOR(m, 16) = FindColor("GREEN");
    MCOLOR(m, 17) = FindColor("LTGRAY");
    MCOLOR(m, 18) = FindColor("BROWN");
    MCOLOR(m, 19) = FindColor("AQUA");
    MCOLOR(m, 20) = FindColor("INDIGO");
    MCOLOR(m, 21) = FindColor("DARKYELLOW");
    MCOLOR(m, 22) = FindColor("BLACK");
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
 * near: the registers and the order of the loads. This form (no locals
 * for the indices) keeps x and z in ebx and ebp as retail; locals x0, x1,
 * r0, r1 load x and z again from the stack. Retail masks tx first and
 * stores h11 later; a z >> 16 local, fx * fz, and int weights do not
 * help. */
int MapHeight(MAPDATA *map, int x, int z)
{
    int tx, tz;
    unsigned int h00, h10, h01, h11, fx, fz, fxz, w00, w10, w01;

    tz = 0x400 - (z >> 16);
    tx = x >> 16;
    h00 = map->heights[(tx & 0x3ff) + (tz & 0x3ff) * 1024] << 7;
    h10 = map->heights[((tx + 1) & 0x3ff) + (tz & 0x3ff) * 1024] << 7;
    h01 = map->heights[(tx & 0x3ff) + (((tz << 10) - 1) & 0xffc00)] << 7;
    h11 = map->heights[((tx + 1) & 0x3ff) + (((tz << 10) - 1) & 0xffc00)] << 7;
    fz = z & 0xffff;
    fx = x & 0xffff;
    fxz = (fx * fz) >> 16;
    w00 = fxz - fz - fx + 0x10000;
    w01 = fz - fxz;
    w10 = fx - fxz;
    return (((h00 & 0xffff) * w00 + (h10 & 0xffff) * w10 + (h01 & 0xffff) * w01 + (h11 & 0xffff) * fxz) >> 16)
           + (h00 >> 16) * w00 + (h10 >> 16) * w10 + (h01 >> 16) * w01 + (h11 >> 16) * fxz;
}

int AddLogMessage(char *text);                                 /* 0x421b90: adds a line to the message box */
void ShowMessageLog(void);                                      /* 0x421c30: shows the message box */

/* 0x43ec80: shows how many items each blink group has. */
void ReportBlinkGroups(MENTRIES *m)
{
    char text[256] = "";
    int counts[127];
    int i;

    memset(counts, 0, sizeof(counts));
    for (i = 0; i < m->numitems; i++) {
        if (m->items[i].blink1)
            counts[m->items[i].blink1]++;
        if (m->items[i].blink2)
            counts[m->items[i].blink2]++;
    }
    for (i = 0; i < 127; i++) {
        if (counts[i]) {
            sprintf(text, "Blink Group %d:  %d", i, counts[i]);
            AddLogMessage(text);
        }
    }
    if (!text[0])
        sprintf(text, "No Items assigned to Blink Groups");
    ShowMessageLog();
}

/* 0x43ed70: makes the heights of the items that follow the ground
 * relative to the sea level (adds the height of the ground). */
void ItemsToAbsolute(MENTRIES *m)
{
    int i;

    for (i = 0; i < m->numitems; i++) {
        if (m->items[i].onground) {
            m->items[i].y += GroundHeight((MISTERRAIN *)m, m->items[i].x, m->items[i].z);
            m->items[i].f128 += GroundHeight((MISTERRAIN *)m, m->items[i].x, m->items[i].z);
        }
    }
}

/* 0x43ede0: makes the heights of the items that follow the ground
 * relative to the ground (subtracts the height of the ground). */
void ItemsToRelative(MENTRIES *m)
{
    int i;

    for (i = 0; i < m->numitems; i++) {
        if (m->items[i].onground) {
            m->items[i].y -= GroundHeight((MISTERRAIN *)m, m->items[i].x, m->items[i].z);
            m->items[i].f128 -= GroundHeight((MISTERRAIN *)m, m->items[i].x, m->items[i].z);
        }
    }
}

/* A key and its value of a parsed file. */
typedef struct PARSEITEM {
    int unknown00;
    char *key;                                  /* +0x04 */
    char *value;                                /* +0x08 */
} PARSEITEM;

int ParseFile(char *name, int (*fn)(PARSEITEM *), int key); /* 0x444ff0 */

#define ENVNAME(m) ((char *)(m) + 0x194fa68)

/* 0x43ee50: the parse function of the .env file. */
int env_Parse(PARSEITEM *p)
{
    char *m = g_38a25a0[g_849833c].data;

    if (p && !_stricmp(p->key, "enviro_name"))
        strcpy(ENVNAME(m), p->value);
    return 0;
}

/* 0x43eeb0: reads the name of the environment from the .env file of
 * the mission. Gives 0 if the file is bad. */
int LoadEnvName(MENTRIES *m)
{
    char name[256];

    strcpy(name, (char *)m + 0x194fa38);
    SetExtension(name, "env");
    strcpy(ENVNAME(m), "");
    if (!file_ExistsEx(name))
        return 1;
    return !ParseFile(name, env_Parse, 0x2a5a8ead);
}

/* The bounds of a model (at +0x84 of the model). */
typedef struct BOUNDS {
    char unknown00[0x18];
    int f18, f1c, f20, f24, f28;                /* +0x18 */
} BOUNDS;

/* 0x43ef50: gives 0 if a selected item goes below the sea level.
 * near: retail loads y before b->f28 (the order of the two fild and
 * fadd); no change of the source order changes ours. */
int SelectionAboveZero(MENTRIES *m)
{
    int i;
    MITEM *it;
    float sa, ca, sb, a;
    int y;
    char *model;
    BOUNDS *b;

    for (i = 0; i < m->numsel; i++) {
        a = m->items[m->sel[i]].f18 * 0.01745328f;
        sa = (float)sin(a);
        ca = (float)cos(a);
        it = &m->items[m->sel[i]];
        sb = (float)sin(it->f1c * 0.01745328f);
        y = it->y;
        y += GroundHeight((MISTERRAIN *)m, it->x, it->z);
        model = g_8c082c0[m->items[m->sel[i]].fd8].model;
        if (model) {
            b = *(BOUNDS **)(model + 0x84);
            if ((b->f24 * sa - b->f1c * ca) * sb + y + b->f28 < 0.0f)
                return 0;
            if ((b->f20 * sa - b->f18 * ca) * sb + y + b->f28 < 0.0f)
                return 0;
        }
    }
    return 1;
}

/* 0x43f090: adds a copy of the item, moved by dx, dz, dy, to the mission
 * and selects it. With ground, the height of the ground is taken from
 * its y. */
void AddItemMoved(MENTRIES *m, MITEM *src, int dx, int dz, int dy, int ground)
{
    MITEM it;
    int n, j;

    it = *src;
    it.x += dx;
    it.z += dz;
    it.y += dy;
    it.fdc = 0;
    if (ground)
        it.y -= GroundHeight(&g_38a25a0[g_849833c], it.x, it.z);
    n = AddItem(m, &it, 0);
    if (n < 0)
        return;
    for (j = 0; j < m->numsel; j++) {
        if (m->sel[j] == n)
            return;
    }
    if (n < m->numitems) {
        m->sel[m->numsel] = n;
        m->numsel++;
    }
}

int ItemIsUsed(MENTRIES *m, MITEM *it);
void RelinkItem(MENTRIES *m, MITEM *it);

/* 0x43f170: gives new ids to the items, in the order of their types
 * (3, 1, 6 and 10, 7, 5, then the others; first the items that
 * ItemIsUsed accepts). Updates the links between the items.
 * near: in the first passes, ours loads the type to a register and
 * puts the lea of the item before the jne (retail: cmpl $n, mem), and
 * the third pass biases its pointer to the type (retail: to order).
 * Nested ifs and m->items + i do not change it. */
void RenumberItems(MENTRIES *m)
{
    int i, j, k;

    k = 0;
    for (i = 0; i < m->numitems; i++)
        m->items[i].order = 0;
    for (i = 0; i < m->numitems; i++) {
        if (!m->items[i].order && m->items[i].type == 3 && ItemIsUsed(m, &m->items[i]))
            m->items[i].order = ++k;
    }
    for (i = 0; i < m->numitems; i++) {
        if (!m->items[i].order && m->items[i].type == 1 && ItemIsUsed(m, &m->items[i]))
            m->items[i].order = ++k;
    }
    for (i = 0; i < m->numitems; i++) {
        if (!m->items[i].order && (m->items[i].type == 6 || m->items[i].type == 10)
            && ItemIsUsed(m, &m->items[i]))
            m->items[i].order = ++k;
    }
    for (i = 0; i < m->numitems; i++) {
        if (!m->items[i].order && m->items[i].type == 7 && ItemIsUsed(m, &m->items[i]))
            m->items[i].order = ++k;
    }
    for (i = 0; i < m->numitems; i++) {
        if (!m->items[i].order && m->items[i].type == 5 && ItemIsUsed(m, &m->items[i]))
            m->items[i].order = ++k;
    }
    for (i = 0; i < m->numitems; i++) {
        if (!m->items[i].order && m->items[i].type == 3)
            m->items[i].order = ++k;
    }
    for (i = 0; i < m->numitems; i++) {
        if (!m->items[i].order && m->items[i].type == 1)
            m->items[i].order = ++k;
    }
    for (i = 0; i < m->numitems; i++) {
        if (!m->items[i].order && (m->items[i].type == 6 || m->items[i].type == 10))
            m->items[i].order = ++k;
    }
    for (i = 0; i < m->numitems; i++) {
        if (!m->items[i].order && m->items[i].type == 7)
            m->items[i].order = ++k;
    }
    for (i = 0; i < m->numitems; i++) {
        if (!m->items[i].order && m->items[i].type == 5)
            m->items[i].order = ++k;
    }
    for (i = 0; i < m->numitems; i++) {
        if (!m->items[i].order)
            m->items[i].order = ++k;
    }
    for (i = 0; i < m->numitems; i++) {
        RelinkItem(m, &m->items[i]);
        if (m->items[i].link) {
            for (j = 0; j < m->numitems; j++) {
                if (m->items[j].id == m->items[i].link && m->items[j].order)
                    m->items[i].link = m->items[j].order;
            }
        }
    }
    for (i = 0; i < m->numitems; i++) {
        if (m->items[i].order) {
            m->items[i].id = m->items[i].order;
            m->items[i].order = 0;
        }
    }
    for (i = 0; i < m->count; i++) {
        for (j = 0; j < m->e[i].num1; j++)
            m->e[i].rec1[j].data[3] &= 0xfffffff;
        for (j = 0; j < m->e[i].num2; j++)
            m->e[i].rec2[j].data[1] &= 0xfffffff;
    }
}

#define R1 m->e[i].rec1[j].data
#define R2 m->e[i].rec2[j].data

/* 0x43f560: gives 1 if a record of an entry of the mission uses the id
 * of the item.
 * near: the registers (esi/edi swapped) and the tail merge of the
 * compares in the second switch: retail biases the record pointer of the
 * second loop to R2[3] (ours R2[2]) and joins the R2[5] test of case 19
 * with the R2[4] test of case 42 through ebx. The case sets agree with
 * the jump tables of retail. */
int ItemIsUsed(MENTRIES *m, MITEM *it)
{
    int i, j;

    for (i = 0; i < m->count; i++) {
        for (j = 0; j < m->e[i].num1; j++) {
            if (R1[1] == 1) {
                if (R1[2] >= 15 && R1[2] <= 17 && R1[4] == it->id)
                    return 1;
            } else if (R1[1] == 2) {
                switch (R1[2]) {
                case 1: case 2: case 3: case 4: case 5: case 6: case 7:
                case 9: case 10: case 11: case 12: case 13: case 14:
                    if (R1[3] == it->id)
                        return 1;
                    break;
                case 15: case 16: case 17:
                    if (R1[3] == it->id || R1[4] == it->id)
                        return 1;
                    break;
                }
            }
        }
        for (j = 0; j < m->e[i].num2; j++) {
            switch (R2[1]) {
            case 1:
                if (R2[4] == 0x7d && R2[5] == it->id)
                    return 1;
                break;
            case 19:
                if (R2[3] == it->id)
                    return 1;
                if (R2[4] == 0x7d && R2[5] == it->id)
                    return 1;
                break;
            case 21:
                if (R2[2] == 0x1f || R2[2] == 0x2c) {
                    if (R2[3] == it->id || R2[4] == it->id)
                        return 1;
                } else if (R2[3] == it->id)
                    return 1;
                break;
            case 3:
                if ((R2[2] == 0x1f || R2[2] == 0x2c) && R2[4] == it->id)
                    return 1;
                break;
            case 39:
                if (R2[2] > 0 && R2[2] <= 3 && R2[3] == it->id)
                    return 1;
                break;
            case 20: case 22: case 23: case 24: case 25: case 26:
            case 33: case 37: case 44: case 45:
                if (R2[3] == it->id)
                    return 1;
                break;
            case 42: case 43:
                if (R2[3] == it->id || R2[4] == it->id)
                    return 1;
                break;
            case 46: case 47:
                if (R2[4] == it->id)
                    return 1;
                break;
            }
        }
    }
    return 0;
}

/* The flags of the second word of a record: the fields that
 * RelinkItem has already changed. */
#define RF_3 0x80000000
#define RF_4 0x40000000
#define RF_5 0x20000000

#define RELINK(r, f, k)                                 \
    if (!((r)[1] & (f)) && (r)[k] == it->id) {          \
        (r)[1] |= (f);                                  \
        (r)[k] = it->order;                             \
    }

#define RELINK5(r)                                                      \
    if (!((r)[1] & RF_5) && (r)[4] == 0x7d && (r)[5] == it->id) {       \
        (r)[1] |= RF_5;                                                 \
        (r)[5] = it->order;                                             \
    }

/* 0x43f760: changes the id of the item to its new id (order) in the
 * records of the entries of the mission. A flag in the second word of
 * the record marks each changed field: it is not changed again. */
void RelinkItem(MENTRIES *m, MITEM *it)
{
    int i, j;

    for (i = 0; i < m->count; i++) {
        for (j = 0; j < m->e[i].num1; j++) {
            switch (R1[1] & 0xfffffff) {
            case 1:
                if (R1[2] >= 15 && R1[2] <= 17)
                    RELINK(R1, RF_4, 4)
                break;
            case 2:
                switch (R1[2]) {
                case 1: case 2: case 3: case 4: case 5: case 6: case 7:
                case 8: case 9: case 10: case 11: case 12: case 13: case 14:
                    RELINK(R1, RF_3, 3)
                    break;
                case 15: case 16: case 17:
                    RELINK(R1, RF_3, 3)
                    RELINK(R1, RF_4, 4)
                    break;
                }
                break;
            }
        }
        for (j = 0; j < m->e[i].num2; j++) {
            switch (R2[1] & 0xfffffff) {
            case 19:
                RELINK(R2, RF_3, 3)
                RELINK5(R2)
                break;
            case 1:
                RELINK5(R2)
                break;
            case 21:
                if (R2[2] == 0x1f || R2[2] == 0x2c) {
                    RELINK(R2, RF_3, 3)
                    RELINK(R2, RF_4, 4)
                } else
                    RELINK(R2, RF_3, 3)
                break;
            case 3:
                if (R2[2] == 0x1f || R2[2] == 0x2c)
                    RELINK(R2, RF_4, 4)
                break;
            case 39:
                if (R2[2] > 0 && R2[2] <= 3)
                    RELINK(R2, RF_3, 3)
                break;
            case 20: case 22: case 23: case 24: case 25: case 26:
            case 33: case 37:
                RELINK(R2, RF_3, 3)
                break;
            case 42: case 43:
                RELINK(R2, RF_3, 3)
                RELINK(R2, RF_4, 4)
                break;
            case 44: case 45:
                RELINK(R2, RF_3, 3)
                /* no break */
            case 46: case 47:
                RELINK(R2, RF_4, 4)
                break;
            }
        }
    }
}

#undef RELINK
#undef RELINK5
#undef R1
#undef R2

int MedAddItem(MENTRIES *m, int type, int x, int z, int y);  /* 0x43ce10 (mission.c): adds an item */
void med_DeleteSelected(char *app);                                 /* 0x42ee60 */
void med_LoadModels(void);                                      /* 0x42b0c0 */

/* Copies of MedSelectItem (0x43d280) and MedDeselectItem (0x43d2e0)
 * of mission.c: retail inlines them in the same file. */
static __inline int SelectItem(MENTRIES *m, int item)
{
    int i;

    for (i = 0; i < m->numsel; i++)
        if (m->sel[i] == item)
            return 0;
    if (item < m->numitems) {
        m->sel[m->numsel] = item;
        m->numsel++;
        return 1;
    }
    return 0;
}

static __inline int DeselectItem(MENTRIES *m, int item)
{
    int i, j;

    for (i = 0; i < m->numsel; i++) {
        if (m->sel[i] == item) {
            for (j = i; j < m->numsel; j++)
                m->sel[j] = m->sel[j + 1];
            m->numsel--;
            return 1;
        }
    }
    return 0;
}

#define IDC_OBJECTS 1001
#define IDC_REPLACEMENTS 1002

static MENTRIES *s_switchmis;                               /* 0x5686a4 */

/* 0x43fae0: the procedure of the dialog 101 ("Mis Object Switcher"):
 * replaces each item of the type of the list "Objects" with one item of
 * each type selected in the list "Replacements". */
BOOL CALLBACK ObjectSwitcherDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    char text[256];
    int i, k, idx, n, type, *types;

    switch (msg) {
    case WM_INITDIALOG:
        s_switchmis = (MENTRIES *)lp;
        for (i = 0; i < s_switchmis->numitems - 1; i++) {
            if (s_switchmis->sel[i]) {
                sprintf(text, "%s", g_8c082c0[FindObjDef(s_switchmis->items[i].f00)].name);
                idx = SendMessageA(GetDlgItem(hwnd, IDC_OBJECTS), LB_ADDSTRING, 0, (LPARAM)text);
                SendMessageA(GetDlgItem(hwnd, IDC_OBJECTS), LB_SETITEMDATA, idx, s_switchmis->items[i].f00);
            }
        }
        for (i = 0; i < g_8c082c4; i++) {
            if (strlen(g_8c082c0[i].name)) {
                sprintf(text, "%s", g_8c082c0[i].name);
                idx = SendMessageA(GetDlgItem(hwnd, IDC_REPLACEMENTS), LB_ADDSTRING, 0, (LPARAM)text);
                SendMessageA(GetDlgItem(hwnd, IDC_REPLACEMENTS), LB_SETITEMDATA, idx, g_8c082c0[i].id);
            }
        }
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDOK:
            idx = SendMessageA(GetDlgItem(hwnd, IDC_OBJECTS), LB_GETCURSEL, 0, 0);
            type = SendMessageA(GetDlgItem(hwnd, IDC_OBJECTS), LB_GETITEMDATA, idx, 0);
            n = SendMessageA(GetDlgItem(hwnd, IDC_REPLACEMENTS), LB_GETSELCOUNT, 0, 0);
            types = (int *)malloc(n * sizeof(int));
            SendMessageA(GetDlgItem(hwnd, IDC_REPLACEMENTS), LB_GETSELITEMS, n, (LPARAM)types);
            for (i = 0; i < s_switchmis->numitems - 1; i++) {
                if (s_switchmis->items[i].f00 == type && s_switchmis->sel[i]) {
                    DeselectItem(s_switchmis, i);
                    for (k = 0; k < n; k++) {
                        idx = SendMessageA(GetDlgItem(hwnd, IDC_REPLACEMENTS), LB_GETITEMDATA, types[k], 0);
                        idx = MedAddItem(s_switchmis, idx, s_switchmis->items[i].x, s_switchmis->items[i].z,
                                         s_switchmis->items[i].y);
                        SelectItem(s_switchmis, idx);
                    }
                }
            }
            med_DeleteSelected(GetMed());
            free(types);
            med_LoadModels();
            SendMessageA(GetDlgItem(hwnd, IDC_OBJECTS), LB_RESETCONTENT, 0, 0);
            SendMessageA(GetDlgItem(hwnd, IDC_REPLACEMENTS), LB_RESETCONTENT, 0, 0);
            for (i = 0; i < s_switchmis->numitems - 1; i++) {
                sprintf(text, "%s", g_8c082c0[FindObjDef(s_switchmis->items[i].f00)].name);
                idx = SendMessageA(GetDlgItem(hwnd, IDC_OBJECTS), LB_ADDSTRING, 0, (LPARAM)text);
                SendMessageA(GetDlgItem(hwnd, IDC_OBJECTS), LB_SETITEMDATA, idx, s_switchmis->items[i].f00);
            }
            for (i = 0; i < g_8c082c4; i++) {
                if (strlen(g_8c082c0[i].name)) {
                    sprintf(text, "%s", g_8c082c0[i].name);
                    idx = SendMessageA(GetDlgItem(hwnd, IDC_REPLACEMENTS), LB_ADDSTRING, 0, (LPARAM)text);
                    SendMessageA(GetDlgItem(hwnd, IDC_REPLACEMENTS), LB_SETITEMDATA, idx, g_8c082c0[i].id);
                }
            }
            break;
        }
        break;
    case WM_CLOSE:
        EndDialog(hwnd, 0);
        break;
    }
    return FALSE;
}

/* 0x4400a0: opens the dialog 0x65 (its procedure is med_43fae0). */
int OpenDialog65(LPARAM param)
{
    return DialogBoxParamA(*(HINSTANCE *)(GetMed() + 0x18), MAKEINTRESOURCE(0x65),
                           *(HWND *)(GetMed() + 0x20), ObjectSwitcherDlgProc, param);
}

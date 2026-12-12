/* meddlg.c -- dialogs of the mission editor: the item attributes
 * (dialog 102), the numeric move/copy (NUMERICMC) and the waypoint list
 * (EDITWAYPOINTS).
 * Reconstructed for dfsrc from dfbhdmed.exe (0x409280..0x40f16e). These
 * three functions are a part of a larger C file of the editor (the
 * main window and the dialogs, 0x401000..0x41fe16): its string run
 * and its use of "Dialog Message" continue before and after them.
 */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The waypoint lists of a mission (0x60c bytes). */
typedef struct WAYPOINT {
    char name[0x500];                           /* +0x000 */
    unsigned int flags;                         /* +0x500: 1 no loop, 2 blue team, 4 red team */
    int color;                                  /* +0x504: the item data of the colour combo */
    int count;                                  /* +0x508 */
    int points[64];                             /* +0x50c: the SSNs of the markers */
} WAYPOINT;

/* An item of a mission (0x17c bytes). The names of most fields are
 * those of the controls of dialog 102 that show them. */
typedef struct MEDITEM {
    int type;                                   /* +0x000: the id of its definition */
    int ssn;                                    /* +0x004 */
    int itemclass;                              /* +0x008: CLASS_ */
    int x;                                      /* +0x00c: 16.16 */
    int y;                                      /* +0x010 */
    int z;                                      /* +0x014 */
    int heading;                                /* +0x018 */
    int pitch;                                  /* +0x01c */
    int u20;                                    /* +0x020 */
    int team;                                   /* +0x024 */
    int u28;                                    /* +0x028 */
    unsigned int flags;                         /* +0x02c */
    int lessthan;                               /* +0x030 */
    int morethan;                               /* +0x034 */
    int name;                                   /* +0x038: the index in "PeopleNames" */
    int weapon;                                 /* +0x03c */
    int u40;                                    /* +0x040 */
    int group;                                  /* +0x044 */
    int waypoints;                              /* +0x048 */
    int wpnumber;                               /* +0x04c */
    int wpdistance;                             /* +0x050 */
    int u54;                                    /* +0x054 */
    int alert;                                  /* +0x058 */
    int u5c;                                    /* +0x05c */
    int u60;                                    /* +0x060 */
    int u64;                                    /* +0x064 */
    int u68;                                    /* +0x068 */
    int u6c;                                    /* +0x06c */
    int u70;                                    /* +0x070 */
    int accuracy1;                              /* +0x074 */
    int accuracy2;                              /* +0x078 */
    int u7c;                                    /* +0x07c */
    int u80;                                    /* +0x080 */
    int u84;                                    /* +0x084 */
    int u88;                                    /* +0x088 */
    int u8c;                                    /* +0x08c */
    char unknown090[0xc9 - 0x90];
    unsigned char uc9;                          /* +0x0c9 */
    unsigned char uca;                          /* +0x0ca */
    char ucb;                                   /* +0x0cb */
    char ucc;                                   /* +0x0cc */
    char ucd;                                   /* +0x0cd */
    char uce;                                   /* +0x0ce */
    char ucf;                                   /* +0x0cf */
    char ud0;                                   /* +0x0d0 */
    char ud1;                                   /* +0x0d1 */
    char unknown0d2[0xd8 - 0xd2];
    int ud8;                                    /* +0x0d8 */
    char unknown0dc[0xe0 - 0xdc];
    int layer;                                  /* +0x0e0 */
    char unknown0e4[0xfc - 0xe4];
    int group2;                                 /* +0x0fc */
    int wpname;                                 /* +0x100: the index in "WPNames" */
    int healthrate;                             /* +0x104 */
    int manarate;                               /* +0x108 */
    int music3;                                 /* +0x10c */
    int reverb;                                 /* +0x110 */
    int music4;                                 /* +0x114 */
    unsigned int flags2;                        /* +0x118 */
    char missionlink[12];                       /* +0x11c */
    int shinelength;                            /* +0x128 */
    char aitext[0x14];                          /* +0x12c */
    char particle[0x24];                        /* +0x140 */
    int navwaypoint;                            /* +0x164 */
    int heightlock;                             /* +0x168 */
    int advtrigger;                             /* +0x16c */
    int nextssn;                                /* +0x170 */
    int ssn2;                                   /* +0x174 */
    int color;                                  /* +0x178 */
} MEDITEM;

/* A group of a mission (0x110 bytes). */
typedef struct MEDGROUP {
    char name[0x110];
} MEDGROUP;

/* An area trigger of a mission (0x55c bytes). */
typedef struct MEDAREA {
    char name[0x55c];
} MEDAREA;

/* A mission (0x1951ec8 bytes). */
typedef struct MISSION {
    char unknown0000000[0x15c137c];
    int numitems;                               /* +0x15c137c */
    MEDITEM items[8096];                        /* +0x15c1380 */
    int numsel;                                 /* +0x18b0500 */
    int sel[8096];                              /* +0x18b0504: the selected items */
    WAYPOINT waypoints[128];                    /* +0x18b8384 */
    MEDGROUP groups[64];                        /* +0x18e8984 */
    int numareas;                               /* +0x18ecd84 */
    MEDAREA areas[1];                           /* +0x18ecd88 */
    char unknown18ed2e4[0x1944e8c - 0x18ed2e4];
    char layers[32][0x104];                     /* +0x1944e8c */
    char unknown1946f0c[0x1951ec8 - 0x1946f0c];
} MISSION;

/* The editor (0x8498380): the main window and the state of each mission. */
typedef struct MEDAPP {
    char unknown000000[0x20];
    HWND hwndMap;                               /* +0x000020 */
    char unknown000024[0x60 - 0x24];
    HWND hwnd3D;                                /* +0x000060 */
    char unknown000064[0x753540 - 0x64];
    void *res[2];                               /* +0x753540: the texts of each mission */
    void *medres;                               /* +0x753548: the texts of the editor */
    char unknown75354c[0x758670 - 0x75354c];
    int modified[2];                            /* +0x758670: one for each mission */
} MEDAPP;

/* A colour of the combo boxes (0x24 bytes). */
typedef struct MEDCOLOR {
    int value;                                  /* +0x00 */
    char name[0x20];                            /* +0x04: the key in "Colors" */
} MEDCOLOR;

#define NUM_COLORS          23

extern MISSION g_38a25a0[];                                     /* 0x38a25a0, the missions */
extern int g_849833c;                                           /* 0x849833c, the current mission */
extern MEDCOLOR g_Colors[NUM_COLORS];                           /* 0x4a8640 (map2d.c), the colours */

char *textbin_Find(char *section, char *key);                     /* 0x444c60 (e10?), a text of the language file */
MEDAPP *GetMed(void);                                       /* 0x425ae0, the editor */
int MedSelectItem(MISSION *m, int ssn);                            /* 0x43d280, select an item */
void SelectComboData(HWND combo, int data);                          /* 0x43eae0, select the combo entry with this item data */
void SaveTextFile3(HWND hDlg, MISSION *m);                         /* 0x41c830, print the waypoint list to a text file */

/* An object definition (0x358 bytes). */
typedef struct MEDOBJDEF {
    char unknown000[0x20];
    int id;                                     /* +0x20 */
    unsigned int flags;                         /* +0x24: 0x100 hidden, 0x2000 not placeable */
    int itemclass;                              /* +0x28 */
    char unknown02c[0x358 - 0x2c];
} MEDOBJDEF;

/* The name of an object definition (0x94 bytes). */
typedef struct MEDOBJNAME {
    char name[0x60];                            /* +0x00 */
    char aitext[0x20];                          /* +0x60: the default AI text file */
    int variants;                               /* +0x80: the number of the variants (name_01 ...) */
    char unknown84[0x94 - 0x84];
} MEDOBJNAME;

/* A value and the key of its name, in a table that ends with a NULL key. */
typedef struct MEDVALUE {
    int value;
    char *name;
} MEDVALUE;

/* A file of a list of FindFiles. */
typedef struct MEDFILE {
    int u0;
    struct MEDFILE *next;                       /* +0x04 */
    int u8;
    char *name;                                 /* +0x0c */
} MEDFILE;

extern MEDOBJNAME *g_8c082b0;                                   /* 0x8c082b0, the names of the object definitions */
extern MEDOBJDEF *g_8c082c0;                                    /* 0x8c082c0, the object definitions */
extern int g_8c082c4;                                           /* 0x8c082c4, their count */
extern int g_cmdShowAll;                                           /* 0x8c096e4, /SHOWALL */
extern unsigned int g_8498300;                                  /* 0x8498300, the options of the editor */
extern MEDVALUE g_4a72a0[];                                     /* 0x4a72a0, the weapons */
extern MEDVALUE g_4a7478[];                                     /* 0x4a7478, the colours of the 2D map */
extern char g_EffectNames[256][0x40];                                /* 0x4afe68, the particle effects ([0] is "NULL") */
extern char g_8c05480[];                                        /* 0x8c05480, a text buffer */

void ShowItemControls(HWND hDlg, MISSION *m, int type);               /* 0x406490, show the controls for this item type */
int FindObjDefName(char *name);                                     /* 0x423a20, the index of the definition of a name */
int FindObjDef(int type);                                       /* 0x423a70, the index of the definition of a type */
int GroundHeight(MISSION *m, int x, int y);                       /* 0x424f90, the ground height */
char **text_Find(void *res, char *section, char *key);         /* 0x48f290, find a text of a resource */
MEDFILE **FindFiles(char *pattern);
void med_SaveUndoTransform(MEDAPP *app, int x, int y, int z, int heading, int pitch, int changed, int abs); /* 0x42f620, move the selected items */
int SelectionAboveZero(MISSION *m);                                     /* 0x43ef50, 0 when an item has no geometry */                            /* 0x444060, the files that match a pattern */

#define CURMISSION          g_38a25a0[g_849833c]

#define HIDE(id) \
    SetWindowLong(GetDlgItem(hDlg, id), GWL_STYLE, GetWindowLong(GetDlgItem(hDlg, id), GWL_STYLE) & ~WS_VISIBLE)

/* Copy a value into a field of each selected item when it is not the
 * value of the item that the dialog shows. */
#define SETALL(field, v) \
    if ((v) != ITEM.field) \
        for (i = 0; i < m->numsel; i++) \
            m->items[m->sel[i]].field = (v)

/* The same, with the field first in the compare. */
#define SETALLR(field, v) \
    if (ITEM.field != (v)) \
        for (i = 0; i < m->numsel; i++) \
            m->items[m->sel[i]].field = (v)

/* The same for a byte flag of a check box. */
#define SETBYTE(field, id) \
    n = IsDlgButtonChecked(hDlg, id) == BST_CHECKED; \
    if (n != (ITEM.field != 0)) \
        for (i = 0; i < m->numsel; i++) \
            m->items[m->sel[i]].field = n

/* The same for one bit of a field. */
#define SETBIT(field, bit, shift, chk) \
    n = (chk) == BST_CHECKED; \
    if (n != ((ITEM.field >> (shift)) & 1)) \
        for (i = 0; i < m->numsel; i++) { \
            if (n) \
                m->items[m->sel[i]].field |= (bit); \
            else \
                m->items[m->sel[i]].field &= ~(bit); \
        }

/* The same for an integer field that the dialog shows as a float. */
#define SETFLOAT(field, id) \
    GetDlgItemText(hDlg, id, text, 35); \
    fv = (float)atof(text); \
    if ((float)ITEM.field != fv) \
        for (i = 0; i < m->numsel; i++) \
            m->items[m->sel[i]].field = (int)fv

/* The same for an integer edit field. */
#define SETTEXT(field, id) \
    GetDlgItemText(hDlg, id, text, 35); \
    n = atoi(text); \
    SETALL(field, n)

/* The same for a combo box. */
#define SETCOMBO(field, id) \
    n = SendMessage(GetDlgItem(hDlg, id), CB_GETCURSEL, 0, 0); \
    SETALL(field, n)
#define SETCOMBOR(field, id) \
    n = SendMessage(GetDlgItem(hDlg, id), CB_GETCURSEL, 0, 0); \
    SETALLR(field, n)

/* The item that the dialog shows: the last selected one. */
#define ITEM                (((MISSION *)item)->items[0])

/* 0x409280 */
/* near: the frame (0x29c), the prologue and the statements are those of
 * retail (20076 bytes, retail 20060; with the registers masked, 99% of
 * the instructions agree). The item pointer is m + index * 0x17c (the
 * offset of the items goes into each field access): only the cast below
 * gave this. The BOOL of GetDlgItemInt is a block local in each branch of
 * IDOK: retail has it at a different stack slot in each branch.
 * What is different: the stack slots of the spilled values (ours: the
 * item at 0x14 and fv at 0x10, retail the reverse; the declaration order
 * and the scope of fv do not change this) and the register allocation
 * that follows from it (retail keeps hDlg in ebp in IDOK and spills the
 * particle name; ours keeps the name in ebp). In case 1246 retail does
 * not join the two tails (other registers in each branch). */
BOOL CALLBACK ItemAttribDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    MISSION *m = &CURMISSION;
    MEDITEM *item = (MEDITEM *)((char *)m + m->sel[m->numsel - 1] * sizeof(MEDITEM));
    int i;
    int n;
    int count;
    int abs;
    int h;
    HWND hwnd;
    char **e;
    char *str;
    MEDFILE **files;
    MEDFILE *f;
    char *p;
    int changed;
    int x, y, z, heading, pitch;
    int a, b, c, d, v;
    float fv;
    char text[300];
    char link[12];
    char name[64];
    char key[256];
    char *pfx;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDCANCEL:
            count = SendDlgItemMessage(hDlg, 1027, CB_GETCOUNT, 0, 0);
            for (i = 0; i < count; i++)
                free((void *)SendDlgItemMessage(hDlg, 1027, CB_GETITEMDATA, i, 0));
            EndDialog(hDlg, 0);
            return TRUE;
        case IDOK: {
            BOOL ok;

            n = IsDlgButtonChecked(hDlg, 1065);
            SETALL(navwaypoint, n);
            n = GetDlgItemInt(hDlg, 1061, &ok, FALSE);
            SETALL(nextssn, n);
            n = GetDlgItemInt(hDlg, 1002, &ok, FALSE);
            SETALL(ssn2, n);
            n = SendMessage(GetDlgItem(hDlg, 1030), CB_GETCURSEL, 0, 0);
            n = SendMessage(GetDlgItem(hDlg, 1030), CB_GETITEMDATA, n, 0);
            SETALL(color, n);
            n = SendMessage(GetDlgItem(hDlg, 4045), CB_GETCURSEL, 0, 0);
            count = SendMessage(GetDlgItem(hDlg, 4045), CB_GETITEMDATA, n, 0);
            if (ITEM.type == 0x17c8) {
                pfx = g_EffectNames[count];
                if (_stricmp(pfx, ITEM.particle)) {
                    for (i = 0; i < m->numsel; i++) {
                        if (m->items[m->sel[i]].type == 0x17c8) {
                            if (count)
                                strcpy(m->items[m->sel[i]].particle, pfx);
                            else
                                m->items[m->sel[i]].particle[0] = 0;
                        }
                    }
                }
            }
            GetMed()->modified[g_849833c] = 1;
            n = SendMessage(GetDlgItem(hDlg, 1027), CB_GETCURSEL, 0, 0);
            str = (char *)SendMessage(GetDlgItem(hDlg, 1027), CB_GETITEMDATA, n, 0);
            if (str && str != (char *)-1) {
                for (p = str; *p; p++) {
                    if (*p == '.') {
                        *p = 0;
                        break;
                    }
                }
                if (_stricmp(m->items[m->sel[m->numsel - 1]].aitext, str))
                    for (i = 0; i < m->numsel; i++)
                        strcpy(m->items[m->sel[i]].aitext, str);
            }
            for (i = 0; i < m->numsel; i++)
                if (!_stricmp(m->items[m->sel[i]].aitext, textbin_Find("Dialog Message", "NULL")))
                    m->items[m->sel[i]].aitext[0] = 0;
            count = SendDlgItemMessage(hDlg, 1027, CB_GETCOUNT, 0, 0);
            for (i = 0; i < count; i++)
                free((void *)SendDlgItemMessage(hDlg, 1027, CB_GETITEMDATA, i, 0));
            n = SendMessage(GetDlgItem(hDlg, 4000), CB_GETCURSEL, 0, 0);
            n = SendMessage(GetDlgItem(hDlg, 4000), CB_GETITEMDATA, n, 0);
            if (ITEM.type != n) {
                ITEM.type = n;
                ITEM.ud8 = FindObjDef(n);
                if (g_8c082b0[ITEM.ud8].variants > 0) {
                    n = SendMessage(GetDlgItem(hDlg, 4000), CB_GETCURSEL, 0, 0);
                    SendMessage(GetDlgItem(hDlg, 4000), CB_GETLBTEXT, n, (LPARAM)name);
                    p = strrchr(name, '_');
                    if (p)
                        p[1] = 0;
                    for (i = 0; i < m->numsel; i++) {
                        if (m->items[m->sel[i]].itemclass == ITEM.itemclass) {
                            sprintf(text, "%s%02i", name, rand() % g_8c082b0[ITEM.ud8].variants + 1);
                            n = FindObjDefName(text);
                            m->items[m->sel[i]].ud8 = n;
                            m->items[m->sel[i]].type = g_8c082c0[n].id;
                        }
                    }
                } else {
                    for (i = 0; i < m->numsel; i++) {
                        if (m->items[m->sel[i]].itemclass == ITEM.itemclass) {
                            m->items[m->sel[i]].type = ITEM.type;
                            m->items[m->sel[i]].ud8 = ITEM.ud8;
                        }
                    }
                }
                InvalidateRect(GetMed()->hwndMap, NULL, FALSE);
            }
            SETCOMBO(layer, 4044);
            SETCOMBO(u28, 4045);
            SETCOMBOR(waypoints, 4006);
            SETCOMBOR(group, 4008);
            hwnd = GetDlgItem(hDlg, 4109);
            n = SendMessage(hwnd, CB_GETCURSEL, 0, 0);
            n = SendMessage(hwnd, CB_GETITEMDATA, n, 0);
            SETALLR(advtrigger, n);
            SETBIT(flags, 0x400000, 22, IsDlgButtonChecked(hDlg, 1296));
            SETBYTE(uce, 1252);
            SETBYTE(ucf, 1253);
            SETBYTE(ud0, 1254);
            SETBYTE(ud1, 1255);
            SETCOMBOR(group2, 4009);
            SETCOMBOR(team, 4030);
            SETCOMBOR(alert, 4019);
            n = GetDlgItemInt(hDlg, 1002, &ok, FALSE);
            SETALL(ssn2, n);
            changed = 1;
            GetDlgItemText(hDlg, 4004, text, 35);
            n = atoi(text);
            if (n != ITEM.heading) {
                heading = n;
                changed = 0x11;
            }
            GetDlgItemText(hDlg, 4013, text, 35);
            n = atoi(text);
            if (n != ITEM.pitch) {
                pitch = n;
                changed |= 0x20;
            }
            GetDlgItemText(hDlg, 4001, text, 35);
            n = atoi(text) << 16;
            GetDlgItemText(hDlg, 4010, text, 35);
            n += atoi(text) & 0xffff;
            if (n != ITEM.x) {
                x = n;
                changed |= 2;
            }
            GetDlgItemText(hDlg, 4002, text, 35);
            n = atoi(text) << 16;
            GetDlgItemText(hDlg, 4011, text, 35);
            n += atoi(text) & 0xffff;
            if (n != ITEM.y) {
                y = n;
                changed |= 4;
            }
            GetDlgItemText(hDlg, 4003, text, 35);
            z = atoi(text) << 16;
            GetDlgItemText(hDlg, 4012, text, 35);
            z += atoi(text) & 0xffff;
            if (g_8498300 & 0x800000) {
                if (z - GroundHeight(m, ITEM.x, ITEM.y) != ITEM.z)
                    changed |= 8;
            } else if (z != ITEM.z)
                changed |= 8;
            if (changed > 1)
                med_SaveUndoTransform(GetMed(), x, y, z, heading, pitch, changed, g_8498300 & 0x800000);
            GetDlgItemText(hDlg, 4007, text, 35);
            n = atoi(text);
            if (n >= 32 && ITEM.type == 0x1775) {
                sprintf(key, textbin_Find("Dialog Message", "TOO_MANY_WAYPOINTS"), 32);
                MessageBox(hDlg, key, textbin_Find("Dialog Message", "MAX_NUM_WAYPOINTS"), MB_ICONHAND);
            } else if (n >= 100 && ITEM.type == 0x177d) {
                sprintf(key, textbin_Find("Dialog Message", "TOO_MANY_AREA_TRIGGERS"), 99);
                MessageBox(hDlg, key, textbin_Find("Dialog Message", "MAX_NUM_AREA_TRIGGERS"), MB_ICONHAND);
            } else
                SETALL(wpnumber, n);
            SETTEXT(lessthan, 4015);
            SETTEXT(morethan, 4017);
            SETFLOAT(accuracy1, 1287);
            SETFLOAT(accuracy2, 1288);
            n = SendDlgItemMessage(hDlg, 4043, CB_GETCURSEL, 0, 0);
            SETALL(name, n);
            GetDlgItemText(hDlg, 4037, text, 35);
            fv = (float)atoi(text);
            if ((float)ITEM.u5c != fv)
                for (i = 0; i < m->numsel; i++)
                    m->items[m->sel[i]].u5c = (int)fv;
            SETTEXT(u84, 4025);
            SETTEXT(u88, 4023);
            SETTEXT(u8c, 4024);
            SETTEXT(wpdistance, 4029);
            n = SendDlgItemMessage(hDlg, 4032, CB_GETCURSEL, 0, 0);
            SETALL(wpname, n);
            SETBIT(flags, 0x10, 4, IsDlgButtonChecked(hDlg, 4014));
            SETBIT(flags, 0x20, 5, IsDlgButtonChecked(hDlg, 4016));
            SETBIT(flags, 0x40, 6, IsDlgButtonChecked(hDlg, 4018));
            SETBIT(flags, 0x80, 7, IsDlgButtonChecked(hDlg, 4032));
            SETBIT(flags, 0x1, 0, IsDlgButtonChecked(hDlg, 4089));
            SETBIT(flags, 0x100000, 20, IsDlgButtonChecked(hDlg, 4055));
            SETBIT(flags, 0x4000, 14, IsDlgButtonChecked(hDlg, 4033));
            SETBIT(flags, 0x40000, 18, IsDlgButtonChecked(hDlg, 4036));
            SETBIT(flags, 0x80000, 19, IsDlgButtonChecked(hDlg, 4054));
            SETBIT(flags, 0x2, 1, IsDlgButtonChecked(hDlg, 4026));
            SETBIT(flags, 0x200000, 21, IsDlgButtonChecked(hDlg, 1098));
            SETBIT(flags, 0x4, 2, IsDlgButtonChecked(hDlg, 4027));
            SETBIT(flags, 0x8, 3, IsDlgButtonChecked(hDlg, 4028));
            SETBIT(flags, 0x100, 8, IsDlgButtonChecked(hDlg, 4034));
            SETBIT(flags, 0x200, 9, IsDlgButtonChecked(hDlg, 4035));
            SETBIT(flags, 0x400, 10, IsDlgButtonChecked(hDlg, 4046));
            SETBIT(flags, 0x800, 11, IsDlgButtonChecked(hDlg, 4047));
            SETBIT(flags, 0x1000, 12, IsDlgButtonChecked(hDlg, 4048));
            SETBIT(flags, 0x2000, 13, IsDlgButtonChecked(hDlg, 4049));
            SETBIT(flags, 0x8000, 15, IsDlgButtonChecked(hDlg, 4051));
            SETBIT(flags, 0x10000, 16, IsDlgButtonChecked(hDlg, 4052));
            SETBIT(flags, 0x20000, 17, IsDlgButtonChecked(hDlg, 4053));
            if (ITEM.itemclass == 101) {
                BOOL ok;

                a = GetDlgItemInt(hDlg, 1007, &ok, TRUE);
                b = GetDlgItemInt(hDlg, 1018, &ok, TRUE);
                for (i = 0; i < m->numsel; i++) {
                    m->items[m->sel[i]].itemclass = 101;
                    m->items[m->sel[i]].shinelength = (a << 16) + b;
                }
            } else if (ITEM.itemclass == 4 && ITEM.type == 0x1776) {
                BOOL ok;

                a = GetDlgItemInt(hDlg, 1007, &ok, TRUE);
                b = GetDlgItemInt(hDlg, 1018, &ok, TRUE);
                c = GetDlgItemInt(hDlg, 1008, &ok, TRUE);
                d = GetDlgItemInt(hDlg, 1019, &ok, TRUE);
                c = (c << 16) + d;
                if (g_8498300 & 0x800000) {
                    ITEM.z = c - GroundHeight(m, ITEM.x, ITEM.y);
                    ITEM.shinelength = (a << 16) + c + b - GroundHeight(m, ITEM.x, ITEM.y);
                } else {
                    ITEM.z = c;
                    ITEM.shinelength = (a << 16) + c + b;
                }
            } else if (ITEM.itemclass == 4 && (ITEM.type == 0x1775 || ITEM.type == 0x178a || ITEM.type == 0x178b
                       || ITEM.type == 0x178c || ITEM.type == 0x17cc || ITEM.type == 0x17cd)) {
                v = 0x7fffffff;
                n = GetDlgItemInt(hDlg, 4007, NULL, FALSE);
                SETALL(wpnumber, n);
                for (i = 0; i < m->numsel; i++)
                    if (ITEM.waypoints == m->items[m->sel[i]].waypoints && m->items[m->sel[i]].waypoints
                        && !m->items[m->sel[i]].wpnumber && m->items[m->sel[i]].ssn < v)
                        v = m->items[m->sel[i]].ssn;
                for (i = 0; i < m->numsel; i++)
                    if (ITEM.waypoints == m->items[m->sel[i]].waypoints && m->items[m->sel[i]].waypoints
                        && !m->items[m->sel[i]].wpnumber)
                        m->items[m->sel[i]].wpnumber = m->items[m->sel[i]].ssn - v;
            } else if (ITEM.wpnumber && ITEM.itemclass == 4 && ITEM.type == 0x177d) {
                BOOL ok;

                GetDlgItemInt(hDlg, 1007, &ok, TRUE);
                GetDlgItemInt(hDlg, 1018, &ok, TRUE);
                GetDlgItemInt(hDlg, 1008, &ok, TRUE);
                GetDlgItemInt(hDlg, 1019, &ok, TRUE);
                a = GetDlgItemInt(hDlg, 1259, &ok, TRUE);
                b = GetDlgItemInt(hDlg, 1257, &ok, TRUE);
                c = GetDlgItemInt(hDlg, 1028, &ok, TRUE);
                d = GetDlgItemInt(hDlg, 1025, &ok, TRUE);
                v = GetDlgItemInt(hDlg, 1049, &ok, TRUE);
                GetDlgItemText(hDlg, 1029, link, 9);
                /* the two loops are the same */
                if (g_8498300 & 0x800000) {
                    for (i = 0; i < m->numitems; i++) {
                        if (m->items[i].type == 0x177d && m->items[i].itemclass == 4
                            && m->items[i].wpnumber == ITEM.wpnumber) {
                            m->items[i].healthrate = a;
                            m->items[i].manarate = b;
                            m->items[i].music3 = c;
                            m->items[i].reverb = d;
                            m->items[i].music4 = v;
                            m->items[i].flags2 = 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1258) == BST_CHECKED ? 2 : 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1256) == BST_CHECKED ? 4 : 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1031) == BST_CHECKED ? 0x20 : 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1024) == BST_CHECKED ? 0x10 : 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1023) == BST_CHECKED ? 8 : 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1051) == BST_CHECKED ? 0x40 : 0;
                            strcpy(m->items[i].missionlink, link);
                        }
                    }
                } else {
                    for (i = 0; i < m->numitems; i++) {
                        if (m->items[i].type == 0x177d && m->items[i].itemclass == 4
                            && m->items[i].wpnumber == ITEM.wpnumber) {
                            m->items[i].healthrate = a;
                            m->items[i].manarate = b;
                            m->items[i].music3 = c;
                            m->items[i].reverb = d;
                            m->items[i].music4 = v;
                            m->items[i].flags2 = 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1258) == BST_CHECKED ? 2 : 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1256) == BST_CHECKED ? 4 : 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1031) == BST_CHECKED ? 0x20 : 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1024) == BST_CHECKED ? 0x10 : 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1023) == BST_CHECKED ? 8 : 0;
                            m->items[i].flags2 |= IsDlgButtonChecked(hDlg, 1051) == BST_CHECKED ? 0x40 : 0;
                            strcpy(m->items[i].missionlink, link);
                        }
                    }
                }
            }
            n = GetDlgItemInt(hDlg, 1002, NULL, FALSE);
            if (n != ITEM.ucb) {
                if (n > 127)
                    n = 127;
                for (i = 0; i < m->numsel; i++)
                    m->items[m->sel[i]].ucb = n;
            }
            n = GetDlgItemInt(hDlg, 1006, NULL, FALSE);
            if (n != ITEM.ucc) {
                if (n > 127)
                    n = 127;
                for (i = 0; i < m->numsel; i++)
                    m->items[m->sel[i]].ucc = n;
            }
            SETBIT(uc9, 1, 0, IsDlgButtonChecked(hDlg, 1241));
            SETBIT(uca, 1, 0, IsDlgButtonChecked(hDlg, 1243));
            n = IsDlgButtonChecked(hDlg, 1247) == BST_CHECKED;
            if (n != ITEM.heightlock)
                for (i = 0; i < m->numsel; i++) {
                    if (n)
                        m->items[m->sel[i]].heightlock = 1;
                    else
                        m->items[m->sel[i]].heightlock = 0;
                }
            if (!SelectionAboveZero(m))
                MessageBox(hDlg, textbin_Find("Dialog Message", "GEOM_ZERO"), textbin_Find("Dialog Message", "WARNING"), MB_OK);
            EndDialog(hDlg, 1);
            return TRUE;
        }
        case 1023:
            EnableWindow(GetDlgItem(hDlg, 1029), IsDlgButtonChecked(hDlg, 1023));
            break;
        case 1024:
            EnableWindow(GetDlgItem(hDlg, 1025), IsDlgButtonChecked(hDlg, 1024));
            break;
        case 1031:
            EnableWindow(GetDlgItem(hDlg, 1028), IsDlgButtonChecked(hDlg, 1031));
            break;
        case 1051:
            EnableWindow(GetDlgItem(hDlg, 1049), IsDlgButtonChecked(hDlg, 1051));
            break;
        case 1256:
            EnableWindow(GetDlgItem(hDlg, 1257), IsDlgButtonChecked(hDlg, 1256));
            break;
        case 1246:
            h = GroundHeight(m, ITEM.x, ITEM.y);
            z = GetDlgItemInt(hDlg, 4003, NULL, TRUE) << 16;
            z += GetDlgItemInt(hDlg, 4012, NULL, TRUE) & 0xffff;
            a = GetDlgItemInt(hDlg, 1008, NULL, TRUE) << 16;
            a += GetDlgItemInt(hDlg, 1019, NULL, TRUE) & 0xffff;
            b = GetDlgItemInt(hDlg, 1007, NULL, TRUE) << 16;
            b += GetDlgItemInt(hDlg, 1018, NULL, TRUE) & 0xffff;
            if (IsDlgButtonChecked(hDlg, 1246)) {
                if (!(g_8498300 & 0x800000)) {
                    g_8498300 |= 0x800000;
                    z += h;
                    sprintf(text, "%i", z >> 16);
                    SetDlgItemText(hDlg, 4003, text);
                    sprintf(text, "%i", z & 0xffff);
                    SetDlgItemText(hDlg, 4012, text);
                    a += h;
                    SetDlgItemInt(hDlg, 1008, a >> 16, TRUE);
                    SetDlgItemInt(hDlg, 1019, a & 0xffff, FALSE);
                    SetDlgItemInt(hDlg, 1007, b >> 16, TRUE);
                    SetDlgItemInt(hDlg, 1018, b & 0xffff, FALSE);
                }
            } else if (g_8498300 & 0x800000) {
                g_8498300 &= ~0x800000;
                z -= h;
                sprintf(text, "%i", z >> 16);
                SetDlgItemText(hDlg, 4003, text);
                sprintf(text, "%i", z & 0xffff);
                SetDlgItemText(hDlg, 4012, text);
                a -= h;
                SetDlgItemInt(hDlg, 1008, a >> 16, TRUE);
                SetDlgItemInt(hDlg, 1019, a & 0xffff, FALSE);
                SetDlgItemInt(hDlg, 1007, b >> 16, TRUE);
                SetDlgItemInt(hDlg, 1018, b & 0xffff, FALSE);
            }
            InvalidateRect(GetMed()->hwnd3D, NULL, TRUE);
            break;
        case 1258:
            EnableWindow(GetDlgItem(hDlg, 1259), IsDlgButtonChecked(hDlg, 1258));
            break;
        case 4000:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                n = SendMessage(GetDlgItem(hDlg, 4000), CB_GETCURSEL, 0, 0);
                n = SendMessage(GetDlgItem(hDlg, 4000), CB_GETITEMDATA, n, 0);
                ShowItemControls(hDlg, m, n);
                n = FindObjDef(n);
                count = SendMessage(GetDlgItem(hDlg, 1027), CB_GETCOUNT, 0, 0);
                for (i = 1; i < count; i++) {
                    str = (char *)SendMessage(GetDlgItem(hDlg, 1027), CB_GETITEMDATA, i, 0);
                    if (!_strnicmp(str, g_8c082b0[n].aitext, strlen(str))) {
                        SendMessage(GetDlgItem(hDlg, 1027), CB_SETCURSEL, i, 0);
                        break;
                    }
                }
                if (i >= count)
                    SendMessage(GetDlgItem(hDlg, 1027), CB_SETCURSEL, 0, 0);
            }
            break;
        }
        break;

    case WM_INITDIALOG:
        SetWindowText(hDlg, textbin_Find("Dialog Message", "ITEMATTRIB"));
        SetDlgItemText(hDlg, 1207, textbin_Find("Dialog Message", "LAYER"));
        SetDlgItemText(hDlg, 1222, textbin_Find("Dialog Message", "SUBTYPE"));
        SetDlgItemText(hDlg, 1219, textbin_Find("Dialog Message", "POSITION"));
        SetDlgItemText(hDlg, 1216, textbin_Find("Dialog Message", "X_COORD"));
        SetDlgItemText(hDlg, 1217, textbin_Find("Dialog Message", "Y_COORD"));
        SetDlgItemText(hDlg, 1218, textbin_Find("Dialog Message", "Z_COORD"));
        SetDlgItemText(hDlg, 1246, textbin_Find("Med Window Text", "ABSOLUTE_HEIGHT"));
        SetDlgItemText(hDlg, 1247, textbin_Find("Med Window Text", "HEIGHT_LOCK"));
        SetDlgItemText(hDlg, 1001, textbin_Find("Dialog Message", "FACING"));
        SetDlgItemText(hDlg, 1209, textbin_Find("Dialog Message", "HEADING"));
        SetDlgItemText(hDlg, 1208, textbin_Find("Dialog Message", "PITCH"));
        SetDlgItemText(hDlg, 1220, textbin_Find("Dialog Message", "MAP_SYMBOL"));
        SetDlgItemText(hDlg, 1221, textbin_Find("Dialog Message", "REMOVE_IF"));
        SetDlgItemText(hDlg, 4014, textbin_Find("Dialog Message", "LESS_THAN"));
        SetDlgItemText(hDlg, 1223, textbin_Find("Dialog Message", "PLAYERS"));
        SetDlgItemText(hDlg, 4016, textbin_Find("Dialog Message", "MORE_THAN"));
        SetDlgItemText(hDlg, 1224, textbin_Find("Dialog Message", "PLAYERS"));
        SetDlgItemText(hDlg, 4018, textbin_Find("Dialog Message", "MULTIPLAYER"));
        SetDlgItemText(hDlg, 1293, textbin_Find("Dialog Message", "SPINMAP_OVERRIDE"));
        SetDlgItemText(hDlg, 1017, textbin_Find("Dialog Message", "ADVTEXT"));
        SetDlgItemText(hDlg, 123, textbin_Find("Dialog Message", "MAXATTACKDIST"));
        SetDlgItemText(hDlg, 122, textbin_Find("Dialog Message", "MAXDIST"));
        SetDlgItemText(hDlg, 1169, textbin_Find("Dialog Message", "MINDIST"));
        SetDlgItemText(hDlg, 1225, textbin_Find("Dialog Message", "AI_VARIABLES"));
        SetDlgItemText(hDlg, 1292, textbin_Find("Dialog Message", "ACTIVE_AREA"));
        SetDlgItemText(hDlg, 1215, textbin_Find("Dialog Message", "GROUP"));
        SetDlgItemText(hDlg, 1005, textbin_Find("Dialog Message", "TEAM"));
        SetDlgItemText(hDlg, 1011, textbin_Find("Dialog Message", "NAME"));
        SetDlgItemText(hDlg, 1212, textbin_Find("Dialog Message", "FOV"));
        SetDlgItemText(hDlg, 1285, textbin_Find("Dialog Message", "WEAPON_ACCURACY1"));
        SetDlgItemText(hDlg, 1286, textbin_Find("Dialog Message", "WEAPON_ACCURACY2"));
        SetDlgItemText(hDlg, 1214, textbin_Find("Dialog Message", "PERCEPTION"));
        SetDlgItemText(hDlg, 1012, textbin_Find("Dialog Message", "NPC_WEAPON"));
        SetDlgItemText(hDlg, 1226, textbin_Find("Dialog Message", "WAYPOINTS"));
        SetDlgItemText(hDlg, 1227, textbin_Find("Dialog Message", "LIST"));
        SetDlgItemText(hDlg, 1000, textbin_Find("Dialog Message", "NUMBER"));
        SetDlgItemText(hDlg, 1211, textbin_Find("Dialog Message", "NAME"));
        SetDlgItemText(hDlg, 1210, textbin_Find("Dialog Message", "DISTANCE"));
        SetDlgItemText(hDlg, 1205, textbin_Find("Dialog Message", "WP_ADVANCEMENT_EVENT"));
        SetDlgItemText(hDlg, 1296, textbin_Find("Dialog Message", "NAVIGATION_WAYPT"));
        SetDlgItemText(hDlg, 1003, textbin_Find("Dialog Message", "AI_ATTRIBUTES"));
        SetDlgItemText(hDlg, 4054, textbin_Find("Dialog Message", "IGNORE_FOOTSTEPS"));
        SetDlgItemText(hDlg, 4055, textbin_Find("Dialog Message", "DEAF"));
        SetDlgItemText(hDlg, 4089, textbin_Find("Dialog Message", "BLIND"));
        SetDlgItemText(hDlg, 4026, textbin_Find("Dialog Message", "GUARDING"));
        SetDlgItemText(hDlg, 1098, textbin_Find("Dialog Message", "INDESTRUCTABLE"));
        SetDlgItemText(hDlg, 4034, textbin_Find("Dialog Message", "STANDING"));
        SetDlgItemText(hDlg, 4035, textbin_Find("Dialog Message", "PRONE"));
        SetDlgItemText(hDlg, 4027, textbin_Find("Dialog Message", "BREAK_LEFT"));
        SetDlgItemText(hDlg, 4028, textbin_Find("Dialog Message", "BREAK_RIGHT"));
        SetDlgItemText(hDlg, 4046, textbin_Find("Dialog Message", "SILENT"));
        SetDlgItemText(hDlg, 4049, textbin_Find("Dialog Message", "NO_WATER"));
        SetDlgItemText(hDlg, 4051, textbin_Find("Dialog Message", "ROLLS_OVER"));
        SetDlgItemText(hDlg, 1231, textbin_Find("Dialog Message", "PENAME"));
        SetDlgItemText(hDlg, 1021, textbin_Find("Dialog Message", "ELEVATION"));
        SetDlgItemText(hDlg, 1020, textbin_Find("Dialog Message", "HEIGHT"));
        SetDlgItemText(hDlg, 1026, textbin_Find("Dialog Message", "LENGTH"));
        SetDlgItemText(hDlg, 1022, textbin_Find("Dialog Message", "SHINEBOX"));
        SetDlgItemText(hDlg, 1062, textbin_Find("Dialog Message", "NEXTSSN"));
        SetDlgItemText(hDlg, 1065, textbin_Find("Dialog Message", "MISSION_CRITICAL_ITEM"));
        SetDlgItemText(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        SetDlgItemText(hDlg, IDCANCEL, textbin_Find("Dialog Message", "CANCEL"));
        HIDE(1013);
        HIDE(4037);
        HIDE(1228);
        HIDE(4039);
        HIDE(1016);
        HIDE(4041);
        HIDE(1017);
        HIDE(4050);
        HIDE(4048);
        HIDE(1229);
        HIDE(1252);
        HIDE(1253);
        HIDE(1254);
        HIDE(1255);
        HIDE(4022);
        HIDE(1214);
        HIDE(4020);
        HIDE(1212);
        HIDE(4031);
        HIDE(1012);
        HIDE(1248);
        HIDE(1249);
        HIDE(4043);
        HIDE(1011);
        ShowItemControls(hDlg, m, -1);
        for (i = 0; i < 32; i++) {
            if (strlen(CURMISSION.layers[i]))
                sprintf(text, "%2i - %s", i + 1, CURMISSION.layers[i]);
            else
                sprintf(text, textbin_Find("Dialog Message", "LAYERNAME"), i + 1);
            SendMessage(GetDlgItem(hDlg, 4044), CB_ADDSTRING, 0, (LPARAM)text);
        }
        SendMessage(GetDlgItem(hDlg, 4044), CB_SETCURSEL, ITEM.layer, 0);
        n = ITEM.itemclass;
        for (i = 0; i < g_8c082c4; i++) {
            if ((g_cmdShowAll || (g_8c082c0[i].itemclass == n && !(g_8c082c0[i].flags & 0x100)))
                && !(g_8c082c0[i].flags & 0x2000)) {
                count = SendMessage(GetDlgItem(hDlg, 4000), CB_ADDSTRING, 0, (LPARAM)g_8c082b0[i].name);
                SendMessage(GetDlgItem(hDlg, 4000), CB_SETITEMDATA, count, g_8c082c0[i].id);
            }
        }
        SelectComboData(GetDlgItem(hDlg, 4000), ITEM.type);
        SetDlgItemInt(hDlg, 1002, ITEM.ssn2, FALSE);
        SendMessage(GetDlgItem(hDlg, 4008), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Med Resources", "NONE"));
        for (i = 1; i < 64; i++) {
            sprintf(text, "%2i - %s", i, m->groups[i].name);
            SendMessage(GetDlgItem(hDlg, 4008), CB_ADDSTRING, 0, (LPARAM)text);
        }
        SendMessage(GetDlgItem(hDlg, 4008), CB_SETCURSEL, ITEM.group, 0);
        SendMessage(GetDlgItem(hDlg, 4009), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Med Resources", "NONE"));
        for (i = 1; i < 64; i++) {
            sprintf(text, "%2i - %s", i, m->groups[i].name);
            SendMessage(GetDlgItem(hDlg, 4009), CB_ADDSTRING, 0, (LPARAM)text);
        }
        SendMessage(GetDlgItem(hDlg, 4009), CB_SETCURSEL, ITEM.group2, 0);
        SendMessage(GetDlgItem(hDlg, 4006), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Med Resources", "NONE"));
        for (i = 1; i < 128; i++) {
            sprintf(text, "%2i - %s", i, CURMISSION.waypoints[i].name);
            SendMessage(GetDlgItem(hDlg, 4006), CB_ADDSTRING, 0, (LPARAM)text);
        }
        SendMessage(GetDlgItem(hDlg, 4006), CB_SETCURSEL, ITEM.waypoints, 0);
        hwnd = GetDlgItem(hDlg, 4030);
        SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Teams", "NEUTRALTEAM"));
        SendMessage(hwnd, CB_ADDSTRING, 1, (LPARAM)textbin_Find("Teams", "GOODTEAM"));
        SendMessage(hwnd, CB_ADDSTRING, 2, (LPARAM)textbin_Find("Teams", "EVILTEAM"));
        SendMessage(hwnd, CB_ADDSTRING, 3, (LPARAM)textbin_Find("Teams", "YELLOWTEAM"));
        SendMessage(hwnd, CB_ADDSTRING, 4, (LPARAM)textbin_Find("Teams", "VIOLETTEAM"));
        SendMessage(GetDlgItem(hDlg, 4030), CB_SETCURSEL, ITEM.team, 0);
        hwnd = GetDlgItem(hDlg, 1030);
        for (i = 0; g_4a7478[i].name; i++) {
            n = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", g_4a7478[i].name));
            SendMessage(hwnd, CB_SETITEMDATA, n, g_4a7478[i].value);
        }
        SelectComboData(hwnd, ITEM.color);
        SendMessage(GetDlgItem(hDlg, 4019), CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", "GREEN"));
        SendMessage(GetDlgItem(hDlg, 4019), CB_ADDSTRING, 1, (LPARAM)textbin_Find("Colors", "YELLOW"));
        SendMessage(GetDlgItem(hDlg, 4019), CB_ADDSTRING, 2, (LPARAM)textbin_Find("Colors", "RED"));
        SendMessage(GetDlgItem(hDlg, 4019), CB_SETCURSEL, ITEM.alert, 0);
        hwnd = GetDlgItem(hDlg, 4031);
        for (i = 0; g_4a72a0[i].name; i++) {
            n = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Weapons", g_4a72a0[i].name));
            SendMessage(hwnd, CB_SETITEMDATA, n, g_4a72a0[i].value);
        }
        SelectComboData(hwnd, ITEM.weapon);
        switch (ITEM.itemclass) {
        case 3:
            SetDlgItemText(hDlg, 4005, textbin_Find("Item Type", "TYPE_PERSON"));
            break;
        case 1:
            SetDlgItemText(hDlg, 4005, textbin_Find("Item Type", "TYPE_VEHICLE"));
            break;
        case 5:
            SetDlgItemText(hDlg, 4005, textbin_Find("Item Type", "TYPE_BUILDING"));
            break;
        case 9:
            SetDlgItemText(hDlg, 4005, textbin_Find("Item Type", "TYPE_FOLIAGE"));
            break;
        case 2:
            SetDlgItemText(hDlg, 4005, textbin_Find("Item Type", "TYPE_DECORATION"));
            break;
        case 6:
            SetDlgItemText(hDlg, 4005, textbin_Find("Item Type", "TYPE_OBJECT"));
            break;
        case 10:
            SetDlgItemText(hDlg, 4005, textbin_Find("Item Type", "TYPE_POWERUP"));
            break;
        case 4:
            SetDlgItemText(hDlg, 4005, textbin_Find("Item Type", "TYPE_MARKER"));
            break;
        }
        n = 0;
        sprintf(key, "STRWPNAME%0.3i", n);
        e = text_Find(GetMed()->res[g_849833c], "WPNames", key);
        while (e) {
            SendDlgItemMessage(hDlg, 4032, CB_ADDSTRING, 0, (LPARAM)*e);
            sprintf(key, "STRWPNAME%0.3i", ++n);
            e = text_Find(GetMed()->res[g_849833c], "WPNames", key);
        }
        SendDlgItemMessage(hDlg, 4032, CB_SETCURSEL, ITEM.wpname, 0);
        hwnd = GetDlgItem(hDlg, 4109);
        sprintf(g_8c05480, textbin_Find("Dialog Message", "NONE"));
        n = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)g_8c05480);
        SendMessage(hwnd, CB_SETITEMDATA, n, -1);
        for (i = 0; i < CURMISSION.numareas; i++) {
            sprintf(g_8c05480, "(%i) %s", i, CURMISSION.areas[i].name);
            n = SendMessage(hwnd, CB_ADDSTRING, 0, (LPARAM)g_8c05480);
            SendMessage(hwnd, CB_SETITEMDATA, n, i);
        }
        SelectComboData(hwnd, ITEM.advtrigger);
        CheckDlgButton(hDlg, 1296, (ITEM.flags >> 22) & 1);
        CheckDlgButton(hDlg, 1252, ITEM.uce != 0);
        CheckDlgButton(hDlg, 1253, ITEM.ucf != 0);
        CheckDlgButton(hDlg, 1254, ITEM.ud0 != 0);
        CheckDlgButton(hDlg, 1255, ITEM.ud1 != 0);
        n = 0;
        sprintf(key, "STRNAME%0.3i", n);
        e = text_Find(GetMed()->res[g_849833c], "PeopleNames", key);
        while (e) {
            SendDlgItemMessage(hDlg, 4043, CB_ADDSTRING, 0, (LPARAM)*e);
            sprintf(key, "STRNAME%0.3i", ++n);
            e = text_Find(GetMed()->res[g_849833c], "PeopleNames", key);
        }
        SendDlgItemMessage(hDlg, 4043, CB_SETCURSEL, ITEM.name, 0);
        sprintf(text, textbin_Find("Items", "SSN"), ITEM.ssn);
        SetDlgItemText(hDlg, 4042, text);
        sprintf(text, "%i", ITEM.x >> 16);
        SetDlgItemText(hDlg, 4001, text);
        sprintf(text, "%i", ITEM.x & 0xffff);
        SetDlgItemText(hDlg, 4010, text);
        sprintf(text, "%i", ITEM.y >> 16);
        SetDlgItemText(hDlg, 4002, text);
        sprintf(text, "%i", ITEM.y & 0xffff);
        SetDlgItemText(hDlg, 4011, text);
        abs = (g_8498300 >> 23) & 1;
        CheckDlgButton(hDlg, 1246, abs);
        if (abs == 1) {
            h = GroundHeight(m, ITEM.x, ITEM.y);
            sprintf(text, "%i", (ITEM.z + h) >> 16);
            SetDlgItemText(hDlg, 4003, text);
            sprintf(text, "%i", (ITEM.z + h) & 0xffff);
            SetDlgItemText(hDlg, 4012, text);
        } else {
            sprintf(text, "%i", ITEM.z >> 16);
            SetDlgItemText(hDlg, 4003, text);
            sprintf(text, "%i", ITEM.z & 0xffff);
            SetDlgItemText(hDlg, 4012, text);
        }
        sprintf(text, "%i", ITEM.heading);
        SetDlgItemText(hDlg, 4004, text);
        sprintf(text, "%i", ITEM.pitch);
        SetDlgItemText(hDlg, 4013, text);
        sprintf(text, "%i", ITEM.wpnumber);
        SetDlgItemText(hDlg, 4007, text);
        CheckDlgButton(hDlg, 4014, (ITEM.flags >> 4) & 1);
        CheckDlgButton(hDlg, 4016, (ITEM.flags >> 5) & 1);
        CheckDlgButton(hDlg, 4018, (ITEM.flags >> 6) & 1);
        CheckDlgButton(hDlg, 4032, (ITEM.flags >> 7) & 1);
        SetDlgItemText(hDlg, 1029, ITEM.missionlink);
        SetDlgItemInt(hDlg, 1259, ITEM.healthrate, TRUE);
        SetDlgItemInt(hDlg, 1257, ITEM.manarate, TRUE);
        SetDlgItemInt(hDlg, 1028, ITEM.music3, FALSE);
        SetDlgItemInt(hDlg, 1025, ITEM.reverb, FALSE);
        SetDlgItemInt(hDlg, 1049, ITEM.music4, FALSE);
        CheckDlgButton(hDlg, 1258, (ITEM.flags2 >> 1) & 1);
        CheckDlgButton(hDlg, 1256, (ITEM.flags2 >> 2) & 1);
        CheckDlgButton(hDlg, 1031, (ITEM.flags2 >> 5) & 1);
        CheckDlgButton(hDlg, 1024, (ITEM.flags2 >> 4) & 1);
        CheckDlgButton(hDlg, 1023, (ITEM.flags2 >> 3) & 1);
        CheckDlgButton(hDlg, 1051, (ITEM.flags2 >> 6) & 1);
        EnableWindow(GetDlgItem(hDlg, 1259), (ITEM.flags2 >> 1) & 1);
        EnableWindow(GetDlgItem(hDlg, 1257), (ITEM.flags2 >> 2) & 1);
        EnableWindow(GetDlgItem(hDlg, 1028), (ITEM.flags2 >> 5) & 1);
        EnableWindow(GetDlgItem(hDlg, 1025), (ITEM.flags2 >> 4) & 1);
        EnableWindow(GetDlgItem(hDlg, 1029), (ITEM.flags2 >> 3) & 1);
        EnableWindow(GetDlgItem(hDlg, 1049), (ITEM.flags2 >> 6) & 1);
        abs = (g_8498300 >> 23) & 1;
        CheckDlgButton(hDlg, 1246, abs);
        if (abs == 1) {
            h = GroundHeight(m, ITEM.x, ITEM.y);
            SetDlgItemInt(hDlg, 1008, (ITEM.z + h) >> 16, TRUE);
            SetDlgItemInt(hDlg, 1019, (ITEM.z + h) & 0xffff, FALSE);
            SetDlgItemInt(hDlg, 1007, ITEM.shinelength >> 16, TRUE);
            SetDlgItemInt(hDlg, 1018, ITEM.shinelength & 0xffff, FALSE);
        } else {
            SetDlgItemInt(hDlg, 1008, ITEM.z >> 16, TRUE);
            SetDlgItemInt(hDlg, 1019, ITEM.z & 0xffff, FALSE);
            SetDlgItemInt(hDlg, 1007, ITEM.shinelength >> 16, TRUE);
            SetDlgItemInt(hDlg, 1018, ITEM.shinelength & 0xffff, FALSE);
        }
        sprintf(text, "%i", ITEM.lessthan);
        SetDlgItemText(hDlg, 4015, text);
        sprintf(text, "%i", ITEM.morethan);
        SetDlgItemText(hDlg, 4017, text);
        sprintf(text, "%i", ITEM.u54);
        SetDlgItemText(hDlg, 4020, text);
        sprintf(text, "%i", ITEM.accuracy1);
        SetDlgItemText(hDlg, 1287, text);
        sprintf(text, "%i", ITEM.accuracy2);
        SetDlgItemText(hDlg, 1288, text);
        sprintf(text, "%i", ITEM.ucd);
        SetDlgItemText(hDlg, 1248, text);
        sprintf(text, "%i", ITEM.u7c);
        SetDlgItemText(hDlg, 4022, text);
        sprintf(text, "%i", ITEM.u5c);
        SetDlgItemText(hDlg, 4037, text);
        sprintf(text, "%i", ITEM.u88);
        SetDlgItemText(hDlg, 4023, text);
        sprintf(text, "%i", ITEM.u84);
        SetDlgItemText(hDlg, 4025, text);
        sprintf(text, "%i", ITEM.u8c);
        SetDlgItemText(hDlg, 4024, text);
        sprintf(text, "%i", ITEM.wpdistance);
        SetDlgItemText(hDlg, 4029, text);
        sprintf(text, "%i", ITEM.u60);
        SetDlgItemText(hDlg, 4038, text);
        sprintf(text, "%i", ITEM.u64);
        SetDlgItemText(hDlg, 4039, text);
        sprintf(text, "%i", ITEM.u6c);
        SetDlgItemText(hDlg, 4041, text);
        sprintf(text, "%i", ITEM.u70);
        SetDlgItemText(hDlg, 4050, text);
        CheckDlgButton(hDlg, 4089, ITEM.flags & 1);
        CheckDlgButton(hDlg, 4055, (ITEM.flags >> 20) & 1);
        CheckDlgButton(hDlg, 4033, (ITEM.flags >> 14) & 1);
        CheckDlgButton(hDlg, 4036, (ITEM.flags >> 18) & 1);
        CheckDlgButton(hDlg, 4054, (ITEM.flags >> 19) & 1);
        CheckDlgButton(hDlg, 4026, (ITEM.flags >> 1) & 1);
        CheckDlgButton(hDlg, 1098, (ITEM.flags >> 21) & 1);
        CheckDlgButton(hDlg, 4027, (ITEM.flags >> 2) & 1);
        CheckDlgButton(hDlg, 4028, (ITEM.flags >> 3) & 1);
        CheckDlgButton(hDlg, 4034, (ITEM.flags >> 8) & 1);
        CheckDlgButton(hDlg, 4035, (ITEM.flags >> 9) & 1);
        CheckDlgButton(hDlg, 4046, (ITEM.flags >> 10) & 1);
        CheckDlgButton(hDlg, 4047, (ITEM.flags >> 11) & 1);
        CheckDlgButton(hDlg, 4048, (ITEM.flags >> 12) & 1);
        CheckDlgButton(hDlg, 4049, (ITEM.flags >> 13) & 1);
        CheckDlgButton(hDlg, 4051, (ITEM.flags >> 15) & 1);
        CheckDlgButton(hDlg, 4052, (ITEM.flags >> 16) & 1);
        CheckDlgButton(hDlg, 4053, (ITEM.flags >> 17) & 1);
        CheckDlgButton(hDlg, 1247, ITEM.heightlock != 0);
        if (ITEM.type == 0x17c8) {
            SendMessage(GetDlgItem(hDlg, 4045), CB_RESETCONTENT, 0, 0);
            n = 1;
            for (i = 1; g_EffectNames[i][0] && i < 256; i++) {
                sprintf(key, "STR_PE_%s", &g_EffectNames[i][7]);
                e = text_Find(GetMed()->medres, "ParticleEffects", key);
                if (e)
                    count = SendMessage(GetDlgItem(hDlg, 4045), CB_ADDSTRING, -1, (LPARAM)*e);
                else
                    count = SendMessage(GetDlgItem(hDlg, 4045), CB_ADDSTRING, -1, (LPARAM)g_EffectNames[i]);
                SendMessage(GetDlgItem(hDlg, 4045), CB_SETITEMDATA, count, n);
                n++;
            }
            sprintf(key, "STR_PE_%s", "NULL");
            e = text_Find(GetMed()->medres, "ParticleEffects", key);
            if (e)
                count = SendMessage(GetDlgItem(hDlg, 4045), CB_INSERTSTRING, 0, (LPARAM)*e);
            else
                count = SendMessage(GetDlgItem(hDlg, 4045), CB_INSERTSTRING, 0, (LPARAM)"NULL");
            SendMessage(GetDlgItem(hDlg, 4045), CB_SETITEMDATA, count, 0);
            count = SendDlgItemMessage(hDlg, 4045, CB_GETCOUNT, 0, 0);
            for (i = 0; i < count; i++) {
                n = SendMessage(GetDlgItem(hDlg, 4045), CB_GETITEMDATA, i, 0);
                if (!_stricmp(g_EffectNames[n], ITEM.particle)) {
                    SendDlgItemMessage(hDlg, 4045, CB_SETCURSEL, i, 0);
                    break;
                }
            }
            if (i == count)
                SendDlgItemMessage(hDlg, 4045, CB_SETCURSEL, 0, 0);
        }
        SetDlgItemInt(hDlg, 1061, ITEM.nextssn, FALSE);
        CheckDlgButton(hDlg, 1065, ITEM.navwaypoint != 0);
        for (i = 0; i < m->numsel; i++) {
            if (!m->items[m->sel[i]].aitext[0])
                strcpy(m->items[m->sel[i]].aitext, textbin_Find("Dialog Message", "NULL"));
        }
        files = FindFiles("*.aip");
        if (files) {
            for (f = *files; f; f = f->next) {
                str = malloc(256);
                f->name[strlen(f->name) - 4] = 0;
                _strupr(f->name);
                sprintf(key, "STR_AIP_%s", f->name);
                e = text_Find(GetMed()->medres, "AIP", key);
                if (e)
                    n = SendMessage(GetDlgItem(hDlg, 1027), CB_ADDSTRING, -1, (LPARAM)*e);
                else
                    n = SendMessage(GetDlgItem(hDlg, 1027), CB_ADDSTRING, -1, (LPARAM)f->name);
                strcpy(str, f->name);
                SendMessage(GetDlgItem(hDlg, 1027), CB_SETITEMDATA, n, (LPARAM)str);
            }
            n = SendMessage(GetDlgItem(hDlg, 1027), CB_INSERTSTRING, 0, (LPARAM)textbin_Find("Dialog Message", "NONE"));
            str = malloc(256);
            strcpy(str, textbin_Find("Dialog Message", "NULL"));
            SendMessage(GetDlgItem(hDlg, 1027), CB_SETITEMDATA, n, (LPARAM)str);
            count = SendDlgItemMessage(hDlg, 1027, CB_GETCOUNT, 0, 0);
            for (i = 0; i < count; i++) {
                str = (char *)SendDlgItemMessage(hDlg, 1027, CB_GETITEMDATA, i, 0);
                if (!_stricmp(str, ITEM.aitext)) {
                    SendDlgItemMessage(hDlg, 1027, CB_SETCURSEL, i, 0);
                    break;
                }
            }
        }
        return TRUE;
    }
    return FALSE;
}

/* The control ids of NUMERICMC (dfbhdmed.rc). */
#define IDC_NUM_DX          3000
#define IDC_NUM_DY          3001
#define IDC_NUM_DZ          3002
#define IDC_NUM_COPY        3003
#define IDC_NUM_MOVE        3004
#define IDC_NUM_DXFRAC      3010
#define IDC_NUM_DYFRAC      3011
#define IDC_NUM_DZFRAC      3012

/* The result of NUMERICMC: move (1) or copy (0), the offsets in 16.16
 * fixed point, and 1 when the user cancelled. */
int g_NumMove;                                                  /* 0x8c09c40 */
int g_NumDX;                                                    /* 0x8c09c44 */
int g_NumDY;                                                    /* 0x8c09c48 */
int g_NumDZ;                                                    /* 0x8c09c4c */
int g_NumCancel;                                                /* 0x8c09c50 */

/* 0x40e110 */
BOOL CALLBACK NumericMCDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char buf[100];

    switch (msg) {
    case WM_INITDIALOG:
        if (g_NumMove)
            CheckRadioButton(hDlg, IDC_NUM_COPY, IDC_NUM_MOVE, IDC_NUM_MOVE);
        else
            CheckRadioButton(hDlg, IDC_NUM_COPY, IDC_NUM_MOVE, IDC_NUM_COPY);
        sprintf(buf, "%i", g_NumDX >> 16);
        SetDlgItemText(hDlg, IDC_NUM_DX, buf);
        sprintf(buf, "%i", g_NumDY >> 16);
        SetDlgItemText(hDlg, IDC_NUM_DY, buf);
        sprintf(buf, "%i", g_NumDZ >> 16);
        SetDlgItemText(hDlg, IDC_NUM_DZ, buf);
        sprintf(buf, "%i", g_NumDX & 0xffff);
        SetDlgItemText(hDlg, IDC_NUM_DXFRAC, buf);
        sprintf(buf, "%i", g_NumDY & 0xffff);
        SetDlgItemText(hDlg, IDC_NUM_DYFRAC, buf);
        sprintf(buf, "%i", g_NumDZ & 0xffff);
        SetDlgItemText(hDlg, IDC_NUM_DZFRAC, buf);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            g_NumMove = IsDlgButtonChecked(hDlg, IDC_NUM_MOVE) == BST_CHECKED;
            GetDlgItemText(hDlg, IDC_NUM_DX, buf, 98);
            g_NumDX = atoi(buf) << 16;
            GetDlgItemText(hDlg, IDC_NUM_DXFRAC, buf, 98);
            g_NumDX += atoi(buf) & 0xffff;
            GetDlgItemText(hDlg, IDC_NUM_DY, buf, 98);
            g_NumDY = atoi(buf) << 16;
            GetDlgItemText(hDlg, IDC_NUM_DYFRAC, buf, 98);
            g_NumDY += atoi(buf) & 0xffff;
            GetDlgItemText(hDlg, IDC_NUM_DZ, buf, 98);
            g_NumDZ = atoi(buf) << 16;
            GetDlgItemText(hDlg, IDC_NUM_DZFRAC, buf, 98);
            g_NumDZ += atoi(buf) & 0xffff;
            g_NumCancel = 0;
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            g_NumCancel = 1;
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/* The control ids of EDITWAYPOINTS (dfbhdmed.rc). */
#define IDC_WP_COLORTEXT    1000
#define IDC_WP_DESCTEXT     1194
#define IDC_WP_LIST         4100
#define IDC_WP_NAME         4101
#define IDC_WP_SIZE         4102
#define IDC_WP_SELECT       4104
#define IDC_WP_COLOR        4105
#define IDC_WP_NOLOOP       4106
#define IDC_WP_BLUE         4107
#define IDC_WP_RED          4108
#define IDC_WP_PRINT        4109

int g_4bd920;                                                   /* 0x4bd920, 1: do not save the controls */
int g_4bd934;                                                   /* 0x4bd934, the current waypoint list */

/* Copy the controls of EDITWAYPOINTS into the current waypoint list. */
static __inline void SaveWaypoint(HWND hDlg)
{
    char text[300];
    int sel;
    WAYPOINT *wp = &CURMISSION.waypoints[g_4bd934];

    GetDlgItemText(hDlg, IDC_WP_NAME, text, 250);
    strcpy(wp->name, text);
    sel = SendDlgItemMessage(hDlg, IDC_WP_COLOR, CB_GETCURSEL, 0, 0);
    wp->color = SendDlgItemMessage(hDlg, IDC_WP_COLOR, CB_GETITEMDATA, sel, 0);
    if (IsDlgButtonChecked(hDlg, IDC_WP_NOLOOP) == BST_CHECKED)
        wp->flags |= 1;
    else
        wp->flags &= ~1;
    if (IsDlgButtonChecked(hDlg, IDC_WP_BLUE) == BST_CHECKED)
        wp->flags |= 2;
    else
        wp->flags &= ~2;
    if (IsDlgButtonChecked(hDlg, IDC_WP_RED) == BST_CHECKED)
        wp->flags |= 4;
    else
        wp->flags &= ~4;
}

/* 0x40e3e0 */
BOOL CALLBACK EditWaypointsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    HWND combo;
    int n;
    int i;
    char text[256];

    switch (msg) {
    case WM_INITDIALOG:
        SetWindowText(hDlg, textbin_Find("Dialog Message", "WAYPOINTS"));
        SetDlgItemText(hDlg, IDC_WP_DESCTEXT, textbin_Find("Dialog Message", "DESCRIPTION"));
        SetDlgItemText(hDlg, IDC_WP_COLORTEXT, textbin_Find("Dialog Message", "COLOR"));
        SetDlgItemText(hDlg, IDC_WP_NOLOOP, textbin_Find("Dialog Message", "WAYPOINT_NOLOOP"));
        SetDlgItemText(hDlg, IDC_WP_BLUE, textbin_Find("Dialog Message", "WAYPOINT_BLUE"));
        SetDlgItemText(hDlg, IDC_WP_RED, textbin_Find("Dialog Message", "WAYPOINT_RED"));
        SetDlgItemText(hDlg, IDC_WP_SELECT, textbin_Find("Dialog Message", "SELECT_MARKERS"));
        SetDlgItemText(hDlg, IDC_WP_PRINT, textbin_Find("Dialog Message", "PRINT_LIST"));
        SetDlgItemText(hDlg, IDOK, textbin_Find("Dialog Message", "OK"));
        for (n = 1; n < 128; n++) {
            sprintf(text, "%2i - %s", n, CURMISSION.waypoints[n].name);
            SendMessage(GetDlgItem(hDlg, IDC_WP_LIST), LB_ADDSTRING, 0, (LPARAM)text);
        }
        SendMessage(GetDlgItem(hDlg, IDC_WP_LIST), LB_SETCURSEL, 0, 0);
        combo = GetDlgItem(hDlg, IDC_WP_COLOR);
        for (i = 0; i < NUM_COLORS; i++) {
            n = SendMessage(combo, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Colors", g_Colors[i].name));
            SendMessage(combo, CB_SETITEMDATA, n, i);
        }
        /* retail bug: i is NUM_COLORS here, not the first waypoint list */
        SelectComboData(combo, CURMISSION.waypoints[i].color);
        CheckDlgButton(hDlg, IDC_WP_NOLOOP, CURMISSION.waypoints[i].flags & 1);
        CheckDlgButton(hDlg, IDC_WP_BLUE, (CURMISSION.waypoints[i].flags >> 1) & 1);
        CheckDlgButton(hDlg, IDC_WP_RED, (CURMISSION.waypoints[i].flags >> 2) & 1);
        g_4bd934 = 1;
        g_4bd920 = 1;
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            GetMed()->modified[g_849833c] = 1;
            SaveWaypoint(hDlg);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDCANCEL:
            SaveWaypoint(hDlg);
            EndDialog(hDlg, 1);
            return TRUE;
        case IDC_WP_LIST:
            if (!g_4bd920)
                SaveWaypoint(hDlg);
            else
                g_4bd920 = 0;
            g_4bd934 = SendMessage(GetDlgItem(hDlg, IDC_WP_LIST), LB_GETCURSEL, 0, 0) + 1;
            if (g_4bd934 >= 125 && g_4bd934 <= 127) {
                EnableWindow(GetDlgItem(hDlg, IDC_WP_NAME), FALSE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_COLOR), FALSE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_NOLOOP), FALSE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_BLUE), FALSE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_RED), FALSE);
            } else {
                EnableWindow(GetDlgItem(hDlg, IDC_WP_NAME), TRUE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_COLOR), TRUE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_NOLOOP), TRUE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_BLUE), TRUE);
                EnableWindow(GetDlgItem(hDlg, IDC_WP_RED), TRUE);
            }
            sprintf(text, textbin_Find("Dialog Message", "SIZE"), CURMISSION.waypoints[g_4bd934].count);
            SetWindowText(GetDlgItem(hDlg, IDC_WP_SIZE), text);
            SelectComboData(GetDlgItem(hDlg, IDC_WP_COLOR), CURMISSION.waypoints[g_4bd934].color);
            CheckDlgButton(hDlg, IDC_WP_NOLOOP, CURMISSION.waypoints[g_4bd934].flags & 1);
            CheckDlgButton(hDlg, IDC_WP_BLUE, (CURMISSION.waypoints[g_4bd934].flags >> 1) & 1);
            CheckDlgButton(hDlg, IDC_WP_RED, (CURMISSION.waypoints[g_4bd934].flags >> 2) & 1);
            SetWindowText(GetDlgItem(hDlg, IDC_WP_NAME), CURMISSION.waypoints[g_4bd934].name);
            return TRUE;
        case IDC_WP_NAME:
            if (HIWORD(wParam) == EN_CHANGE && !g_4bd920) {
                SaveWaypoint(hDlg);
                SendDlgItemMessage(hDlg, IDC_WP_LIST, LB_DELETESTRING, g_4bd934 - 1, 0);
                sprintf(text, "%2i - %s", g_4bd934, CURMISSION.waypoints[g_4bd934].name);
                SendDlgItemMessage(hDlg, IDC_WP_LIST, LB_INSERTSTRING, g_4bd934 - 1, (LPARAM)text);
                SendDlgItemMessage(hDlg, IDC_WP_LIST, LB_SETCURSEL, g_4bd934 - 1, 0);
            }
            return TRUE;
        case IDC_WP_SELECT:
            SaveWaypoint(hDlg);
            for (i = 0; i < CURMISSION.waypoints[g_4bd934].count; i++)
                MedSelectItem(&CURMISSION, CURMISSION.waypoints[g_4bd934].points[i]);
            InvalidateRect(GetMed()->hwndMap, NULL, FALSE);
            UpdateWindow(GetMed()->hwndMap);
            return TRUE;
        case IDC_WP_PRINT:
            SaveTextFile3(hDlg, &CURMISSION);
            return TRUE;
        case IDC_WP_COLOR:
            if (HIWORD(wParam) == CBN_SELCHANGE && !g_4bd920) {
                SaveWaypoint(hDlg);
                InvalidateRect(GetMed()->hwndMap, NULL, FALSE);
                UpdateWindow(GetMed()->hwndMap);
            }
            return TRUE;
        case IDC_WP_NOLOOP:
            if (!g_4bd920) {
                SaveWaypoint(hDlg);
                InvalidateRect(GetMed()->hwndMap, NULL, FALSE);
                UpdateWindow(GetMed()->hwndMap);
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}

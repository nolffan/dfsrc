/* mission.h: the mission of the editor in memory (items, selection,
   waypoint lists) and its text file (the "mission metafile").
   The offsets are those of the retail code. Write wave 1, range e09. */
#ifndef MED_MISSION_H
#define MED_MISSION_H

#include <stdio.h>

typedef struct MEDITEM {
    int type_id;  /* 0x0 */
    int id;  /* 0x4 */
    int cls;  /* 0x8 */
    int pos[3];  /* 0xc */
    int facing[2];  /* 0x18 */
    int f_20;  /* 0x20 */
    int team;  /* 0x24 */
    int map_symbol;  /* 0x28 */
    int bmsi_attributes;  /* 0x2c */
    int nolessthan;  /* 0x30 */
    int nomorethan;  /* 0x34 */
    int name_index;  /* 0x38 */
    int weapon_type;  /* 0x3c */
    int sweapon_type;  /* 0x40 */
    int group_id;  /* 0x44 */
    int waypoint_id;  /* 0x48 */
    int wpnumber;  /* 0x4c */
    int wpdistance;  /* 0x50 */
    int fov;  /* 0x54 */
    int alert_state;  /* 0x58 */
    int obliqueness;  /* 0x5c */
    int movetimer;  /* 0x60 */
    int crouchtimer;  /* 0x64 */
    int shoottimer;  /* 0x68 */
    int attention;  /* 0x6c */
    int advancetimer;  /* 0x70 */
    int waccuracy1;  /* 0x74 */
    int waccuracy2;  /* 0x78 */
    int perception2;  /* 0x7c */
    int perfectionist2;  /* 0x80 */
    int f_84;  /* 0x84 */
    int edistances[2];  /* 0x88 */
    char pad_90[0x39];
    char f_c9;  /* 0xc9 */
    char f_ca;  /* 0xca */
    char f_cb;  /* 0xcb */
    char f_cc;  /* 0xcc */
    char grenades;  /* 0xcd */
    char wpgoal[4];  /* 0xce */
    char pad_d2[0x2];
    int attributes;  /* 0xd4 */
    int def;  /* 0xd8 */
    int hidden;  /* 0xdc */
    int layer;  /* 0xe0 */
    int flags;  /* 0xe4 */
    char pad_e8[0x14];
    int group_rel;  /* 0xfc */
    int ttoolindex;  /* 0x100 */
    int f_104;  /* 0x104 */
    int f_108;  /* 0x108 */
    int f_10c;  /* 0x10c */
    int f_110;  /* 0x110 */
    int f_114;  /* 0x114 */
    int f_118;  /* 0x118 */
    char f_11c[0xc];  /* 0x11c */
    int f_128;  /* 0x128 */
    char ai_textfile[0x14];  /* 0x12c */
    char f_140[0x24];  /* 0x140 */
    int f_164;  /* 0x164 */
    int f_168;  /* 0x168 */
    int wp_adv_trigger;  /* 0x16c */
    int f_170;  /* 0x170 */
    int f_174;  /* 0x174 */
    int f_178;  /* 0x178 */
} MEDITEM; /* 0x17c bytes */

typedef struct MEDWPLIST {
    int n;  /* 0x0 */
    int ids[0x182];  /* 0x4 */
} MEDWPLIST; /* 0x60c bytes */

typedef struct MEDGROUP {
    char description[0x100];  /* 0x0 */
    int f_100;  /* 0x100 */
    int f_104;  /* 0x104 */
    int f_108;  /* 0x108 */
    int nitems;  /* 0x10c */
} MEDGROUP; /* 0x110 bytes */

typedef struct MEDAREA {
    int id;  /* 0x0 */
    int first;  /* 0x4 */
    int x0;  /* 0x8 */
    int y1;  /* 0xc */
    int x1;  /* 0x10 */
    int y0;  /* 0x14 */
    int z1;  /* 0x18 */
    int z0;  /* 0x1c */
    char pad_20[0x118];
} MEDAREA; /* 0x138 bytes */

typedef struct MEDTRIG {
    int v[8];  /* 0x0 */
} MEDTRIG; /* 0x20 bytes */

typedef struct MEDEVENT {
    char name[0x40];  /* 0x0 */
    int attrib;  /* 0x40 */
    int reset_value;  /* 0x44 */
    int delay_value;  /* 0x48 */
    int ntriggers;  /* 0x4c */
    int nactions;  /* 0x50 */
    MEDTRIG triggers[20];  /* 0x54 */
    MEDTRIG actions[20];  /* 0x2d4 */
    char pad_554[0x8];
} MEDEVENT; /* 0x55c bytes */

typedef struct MEDMAP {
    char pad_0[0xa0];
    char path[0x100];  /* 0xa0 */
    char terrain[0x100];  /* 0x1a0 */
    char pad_2a0[0x228];
    int f_4c8;  /* 0x4c8 */
    char pad_4cc[0x4];
    int f_4d0;  /* 0x4d0 */
    char pad_4d4[0x40];
    int img[0x100000];  /* 0x514 */
    int depth[0x100000];  /* 0x400514 */
    char pad_800514[0x400000];
    int f_c00514[0x40000];  /* 0xc00514 */
    int f_d00514[0xc0];  /* 0xd00514 */
    int f_d00814[0x100000];  /* 0xd00814 */
    int f_1100814[0x100000];  /* 0x1100814 */
    char pad_1500814[0x4];
    int f_1500818[0x30000];  /* 0x1500818 */
    int f_15c0818;  /* 0x15c0818 */
    char pad_15c081c[0x38];
    int f_15c0854;  /* 0x15c0854 */
    int f_15c0858[0x2c7];  /* 0x15c0858 */
    int f_15c1374;  /* 0x15c1374 */
    int f_15c1378;  /* 0x15c1378 */
    int nitems;  /* 0x15c137c */
    MEDITEM items[0x1fa0];  /* 0x15c1380 */
    int nsel;  /* 0x18b0500 */
    int sel[0x1fa0];  /* 0x18b0504 */
    char pad_18b8384[0x508];
    MEDWPLIST wplist[0x7f];  /* 0x18b888c */
    char pad_18e8880[0x104];
    MEDGROUP groups[0x40];  /* 0x18e8984 */
    int nevents;  /* 0x18ecd84 */
    MEDEVENT events[0x100];  /* 0x18ecd88 */
    char pad_1942988[0x468c];
    MEDAREA areas[100];  /* 0x1947014 */
    char pad_194e9f4[0x10b4];
    int f_194faa8[4];  /* 0x194faa8 */
    char pad_194fab8[0x2410];
} MEDMAP; /* 0x1951ec8 bytes */

typedef struct MEDAPP {
    char pad_0[0x20];
    void* hwnd;  /* 0x20 */
    char pad_24[0x75351c];
    int f_753540[0x10];  /* 0x753540 */
    char pad_753580[0x50f0];
    int dirty[0x10];  /* 0x758670 */
    char pad_7586b0[0x144c8];
    int f_76cb78[0x10];  /* 0x76cb78 */
    char pad_76cbb8[0x448];
} MEDAPP; /* 0x76d000 bytes */

/* the application (0x8498380); med_425ae0 gives its address */
MEDAPP *med_425ae0(void);               /* 0x425ae0 (e07) */
extern int g_849833c;                   /* 0x849833c: the index of the current map */
extern MEDMAP g_38a25a0[];              /* 0x38a25a0: the maps */

#endif

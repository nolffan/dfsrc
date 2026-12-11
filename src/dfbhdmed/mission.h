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
    int max_attack_distance;  /* 0x84 */
    int edistances[2];  /* 0x88 */
    char bumper[4];  /* 0x90 */
    int camo_type;  /* 0x94 */
    int speed;  /* 0x98 */
    int ai;  /* 0x9c */
    int advance;  /* 0xa0 */
    int formation;  /* 0xa4 */
    int icon_value;  /* 0xa8 */
    int ammo_50_cal;  /* 0xac */
    int ammo_tow;  /* 0xb0 */
    int ammo_stinger;  /* 0xb4 */
    int ammo_grenade;  /* 0xb8 */
    int delay;  /* 0xbc */
    int smoke_time;  /* 0xc0 */
    char name_override[4];  /* 0xc4 */
    char pad_c8[0x1];
    char blink_parent_a;  /* 0xc9 */
    char blink_parent_b;  /* 0xca */
    char blink_group_a;  /* 0xcb */
    char blink_group_b;  /* 0xcc */
    char grenades;  /* 0xcd */
    char wpgoal[4];  /* 0xce */
    char pad_d2[0x2];
    int attributes;  /* 0xd4 */
    int def;  /* 0xd8 */
    int hidden;  /* 0xdc */
    int layer;  /* 0xe0 */
    int flags;  /* 0xe4 */
    char pad_e8[0x4];
    char loadoutfile[0x10];  /* 0xec */
    int group_rel;  /* 0xfc */
    int ttoolindex;  /* 0x100 */
    int extra_val[5];  /* 0x104 */
    int extra_valmode;  /* 0x118 */
    char extra_mlink[0xc];  /* 0x11c */
    int extra_bheight;  /* 0x128 */
    char ai_textfile[0x14];  /* 0x12c */
    char gen_string[0x24];  /* 0x140 */
    int mission_critical;  /* 0x164 */
    int height_lock;  /* 0x168 */
    int wp_adv_trigger;  /* 0x16c */
    int next_ssn;  /* 0x170 */
    int active_area;  /* 0x174 */
    int color_override;  /* 0x178 */
} MEDITEM; /* 0x17c bytes */

typedef struct MEDWP {
    char description[0x100];  /* 0x0 */
    char pad_100[0x400];
    int attrib;  /* 0x500 */
    int color;  /* 0x504 */
    int n;  /* 0x508 */
    int ids[0x40];  /* 0x50c */
} MEDWP; /* 0x60c bytes */

typedef struct MEDWAV {
    char description[0x100];  /* 0x0 */
    char file_name[0x28];  /* 0x100 */
} MEDWAV; /* 0x128 bytes */

typedef struct MEDLAYER {
    char description[0x100];  /* 0x0 */
    int color;  /* 0x100 */
} MEDLAYER; /* 0x104 bytes */

typedef struct MEDGROUP {
    char description[0x100];  /* 0x0 */
    int attrib;  /* 0x100 */
    int color;  /* 0x104 */
    int commander;  /* 0x108 */
    int nitems;  /* 0x10c */
} MEDGROUP; /* 0x110 bytes */

typedef struct MEDAREA {
    char description[0x100];  /* 0x0 */
    int attrib;  /* 0x100 */
    int color;  /* 0x104 */
    int id;  /* 0x108 */
    int first;  /* 0x10c */
    int x0;  /* 0x110 */
    int y1;  /* 0x114 */
    int x1;  /* 0x118 */
    int y0;  /* 0x11c */
    int z1;  /* 0x120 */
    int z0;  /* 0x124 */
    char pad_128[0x10];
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

typedef struct MEDTERRINFO {
    char pad_0[0x400];
    char cpt[0x100];  /* 0x400 */
    char pad_500[0x61c];
} MEDTERRINFO; /* 0xb1c bytes */

typedef struct MEDTERR {
    char pad_0[0x204];
    char jpg[0x20];  /* 0x204 */
    char pcx[0x10];  /* 0x224 */
    char tga[0x20];  /* 0x234 */
    char pad_254[0x8c];
    int f_2e0;  /* 0x2e0 */
    char pad_2e4[0x40];
    MEDTERRINFO info;  /* 0x324 */
    int f_e40;  /* 0xe40 */
    int f_e44;  /* 0xe44 */
} MEDTERR; /* 0xe48 bytes */

typedef struct MEDVDEF {
    char pad_0[0x28];
    int cls;  /* 0x28 */
    char pad_2c[0x32c];
} MEDVDEF; /* 0x358 bytes */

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

typedef struct MEDREC {
    int type_id;  /* 0x0 */
    int name_index;  /* 0x4 */
    int id;  /* 0x8 */
    int bmsi_attributes;  /* 0xc */
    int pos[3];  /* 0x10 */
    int wpdistance;  /* 0x1c */
    short waccuracy2;  /* 0x20 */
    short waccuracy1;  /* 0x22 */
    int perception2;  /* 0x24 */
    int perfectionist2;  /* 0x28 */
    int edistances[2];  /* 0x2c */
    short facing[2];  /* 0x34 */
    short fov;  /* 0x38 */
    short movetimer;  /* 0x3a */
    short crouchtimer;  /* 0x3c */
    short shoottimer;  /* 0x3e */
    short attention;  /* 0x40 */
    char alert_state;  /* 0x42 */
    char team;  /* 0x43 */
    char nomorethan;  /* 0x44 */
    char nolessthan;  /* 0x45 */
    char weapon_type;  /* 0x46 */
    char sweapon_type;  /* 0x47 */
    char group_id;  /* 0x48 */
    char waypoint_id;  /* 0x49 */
    char wpnumber;  /* 0x4a */
    char obliqueness;  /* 0x4b */
    char map_symbol;  /* 0x4c */
    char pad_4d[0x3];
    int group_rel;  /* 0x50 */
    int advancetimer;  /* 0x54 */
    int ttoolindex;  /* 0x58 */
    char f_5c;  /* 0x5c */
    char f_5d;  /* 0x5d */
    char f_5e;  /* 0x5e */
    char f_5f;  /* 0x5f */
    char grenades;  /* 0x60 */
    char wpgoal[4];  /* 0x61 */
    char iai_name[8];  /* 0x65 */
    char ai_textfile[8];  /* 0x6d */
    char f_75[0x21];  /* 0x75 */
    char f_96;  /* 0x96 */
    char pad_97[0x1];
    short wp_adv_trigger;  /* 0x98 */
    char pad_9a[0x2];
    int f_9c;  /* 0x9c */
    int f_a0;  /* 0xa0 */
    int f_a4;  /* 0xa4 */
    char f_a8;  /* 0xa8 */
    char pad_a9[0x7];
} MEDREC; /* 0xb0 bytes */

typedef struct MEDDEF {
    char pad_0[0x40];
    char iai_name[8];  /* 0x40 */
    char pad_48[0x4c];
} MEDDEF; /* 0x94 bytes */

typedef struct MEDTGA {
    char pad_0[0x20];
    short w;  /* 0x20 */
    short h;  /* 0x22 */
    char pad_24[0x4];
    int* data;  /* 0x28 */
} MEDTGA; /* 0x2c bytes */

typedef struct MEDPCX {
    char pad_0[0x28];
    int* data;  /* 0x28 */
    int* pal;  /* 0x2c */
} MEDPCX; /* 0x30 bytes */

typedef struct MEDWIND {
    char name[0x18];  /* 0x0 */
    int start;  /* 0x18 */
    int stop;  /* 0x1c */
    short heading;  /* 0x20 */
    short speed;  /* 0x22 */
    char pad_24[0x4];
    void* next;  /* 0x28 */
} MEDWIND; /* 0x2c bytes */

typedef struct MEDMAP {
    char name[0x50];  /* 0x0 */
    char designer[0x50];  /* 0x50 */
    char path[0x100];  /* 0xa0 */
    char terrain[0x10];  /* 0x1a0 */
    char cnv_file[0x10];  /* 0x1b0 */
    char tt_file[0x10];  /* 0x1c0 */
    int terrain_color;  /* 0x1d0 */
    int attrib;  /* 0x1d4 */
    int visible_if;  /* 0x1d8 */
    int notvisible_if;  /* 0x1dc */
    int arty;  /* 0x1e0 */
    int water_level;  /* 0x1e4 */
    int fog_level;  /* 0x1e8 */
    int fog_color;  /* 0x1ec */
    int weather_type;  /* 0x1f0 */
    char default_primary[0x40];  /* 0x1f4 */
    char default_secondary[0x40];  /* 0x234 */
    char default_accessory[0x40];  /* 0x274 */
    int weapons[0x80];  /* 0x2b4 */
    char pad_4b4[0x8];
    int wind[2];  /* 0x4bc */
    char pad_4c4[0x4];
    int layer;  /* 0x4c8 */
    int lowest_elev;  /* 0x4cc */
    int f_4d0;  /* 0x4d0 */
    int wp_names_blue[8];  /* 0x4d4 */
    int wp_names_red[8];  /* 0x4f4 */
    int img[0x100000];  /* 0x514 */
    int depth[0x100000];  /* 0x400514 */
    int edge[0x100000];  /* 0x800514 */
    int f_c00514[0x40000];  /* 0xc00514 */
    int f_d00514[0xc0];  /* 0xd00514 */
    int f_d00814[0x100000];  /* 0xd00814 */
    int f_1100814[0x100000];  /* 0x1100814 */
    char pad_1500814[0x4];
    int f_1500818[0x30000];  /* 0x1500818 */
    int f_15c0818;  /* 0x15c0818 */
    char pad_15c081c[0x38];
    int f_15c0854;  /* 0x15c0854 */
    MEDTERRINFO tinfo;  /* 0x15c0858 */
    int f_15c1374;  /* 0x15c1374 */
    int f_15c1378;  /* 0x15c1378 */
    int nitems;  /* 0x15c137c */
    MEDITEM items[0x1fa0];  /* 0x15c1380 */
    int nsel;  /* 0x18b0500 */
    int sel[0x1fa0];  /* 0x18b0504 */
    MEDWP wps[0x80];  /* 0x18b8384 */
    MEDGROUP groups[0x40];  /* 0x18e8984 */
    int nevents;  /* 0x18ecd84 */
    MEDEVENT events[0x100];  /* 0x18ecd88 */
    char pad_1942988[0x4];
    MEDWAV wavs[0x20];  /* 0x194298c */
    MEDLAYER layers[0x20];  /* 0x1944e8c */
    MEDAREA areas[100];  /* 0x1946f0c */
    char pad_194e8ec[0x1028];
    MEDWIND* winds;  /* 0x194f914 */
    char pad_194f918[0x4];
    int time_limit;  /* 0x194f91c */
    int tank_loadout;  /* 0x194f920 */
    char pad_194f924[0x4];
    char briefing[0x100];  /* 0x194f928 */
    char subgoals_win[8];  /* 0x194fa28 */
    char subgoals_lose[8];  /* 0x194fa30 */
    char sunset[0x10];  /* 0x194fa38 */
    char loadoutfile[0x10];  /* 0x194fa48 */
    char terrain_tile_tga[0x50];  /* 0x194fa58 */
    int gen_def_val[4];  /* 0x194faa8 */
    char pad_194fab8[0x23e0];
    unsigned char hardwin;  /* 0x1951e98 */
    unsigned char hardlose;  /* 0x1951e99 */
    short win_scores[8];  /* 0x1951e9a */
    short lose_scores[8];  /* 0x1951eaa */
    char player_type;  /* 0x1951eba */
    char pad_1951ebb[0x1];
    int max_saves;  /* 0x1951ebc */
    int bonus_expiration;  /* 0x1951ec0 */
    float map_zoom;  /* 0x1951ec4 */
} MEDMAP; /* 0x1951ec8 bytes */

typedef struct MEDWEAPON {
    char name[0x40];  /* 0x0 */
    int f_40;  /* 0x40 */
    char pad_44[0x10];
} MEDWEAPON; /* 0x54 bytes */

/* a line of a text file, in words (0x4451b0 gives it to its callback) */
typedef struct MEDTOK {
    int argc;
    char *argv[32];
} MEDTOK;

/* the application (0x8498380); med_425ae0 gives its address */
MEDAPP *med_425ae0(void);               /* 0x425ae0 (e07) */
extern int g_849833c;                   /* 0x849833c: the index of the current map */
extern MEDMAP g_38a25a0[];              /* 0x38a25a0: the maps */
extern MEDDEF *g_8c082b0;               /* 0x8c082b0: the definitions of the item types */
extern MEDVDEF *g_8c082c0;              /* 0x8c082c0: the definitions of the vehicles */

#endif

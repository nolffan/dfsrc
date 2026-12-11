/*
 * trigtext.c: the texts of the triggers. For a condition or an action of a
 * trigger, the functions give the labels of its parameters and the
 * functions that fill the combo boxes of the parameters.
 *
 * The file starts at 0x4312a0 (a new run of strings and tables at
 * 0x4ab480). The strings of the fill functions (0x434e90..0x4364b0) and
 * of 0x436680 continue the same run, thus they are in this file. The
 * memory functions 0x4364b0 and 0x4365f0 (medmem.c) use no strings; they
 * can be in this file too. 0x436aa0 (the load of a mission) is not
 * written yet.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <commctrl.h>
#include "medmap.h"

typedef void (*FillFn)(HWND combo);


/* the functions that fill the combo boxes (trigdlg.c) */
void med_435120(HWND combo);    /* 0x435120: the areas */
void med_4352d0(HWND combo);    /* 0x4352d0: the mission variables */
void med_435330(HWND combo);    /* 0x435330: the events */
void med_4353b0(HWND combo);    /* 0x4353b0: the groups */
void med_435460(HWND combo);    /* 0x435460: the values */
void med_435620(HWND combo);    /* 0x435620: the persons */
void med_435780(HWND combo);    /* 0x435780: the persons and the player */
void med_4359f0(HWND combo);    /* 0x4359f0: the times */
void med_435a50(HWND combo);    /* 0x435a50: the numbers of units */
void med_435ab0(HWND combo);    /* 0x435ab0: the numbers of hits */
void med_436080(HWND combo);    /* 0x436080: the waypoint lists */
void med_436130(HWND combo);    /* 0x436130: the waypoints */
void med_436350(HWND combo);    /* 0x436350: the wave lists */

/* A name and its value. */
typedef struct MedName {
    int id;
    char *name;
} MedName;

/* A type and the list of its sub types (the end is -1). */
typedef struct MedList {
    int type;
    int *subs;
} MedList;

/* the data of the file (0x4ab480..0x4ab940) */
int g_4ab480[8] = { 0x10d0, 0x10d1, 0x10d2, 0x10d3, 0x10d4, 0x10d5, 0x10d6, 0x10d7 };   /* 0x4ab480: the ids of the labels of the parameters */
int g_4ab4a0[8] = { 0x1131, 0x1132, 0x1133, 0x1134, 0x1135, 0x1136, 0x1137, 0x1138 };   /* 0x4ab4a0: the ids of the combo boxes of the parameters */
MedName g_4ab4c0[] = {    /* 0x4ab4c0: the teams */
    { 0, "NEUTRALTEAM" },
    { 1, "GOODTEAM" },
    { 2, "EVILTEAM" },
    { 0, 0 }
};
MedName g_4ab4e0[] = {    /* 0x4ab4e0: the weapons of the support */
    { 0, "NONE" },
    { 1, "20MMCANNON" },
    { 2, "HYDRAROCKETS" },
    { 3, "STINGERPACK" },
    { 4, "HELLFIRE" },
    { 5, "ARTILLARY" },
    { 8, "EFAMEJECT" },
    { -1, 0 }
};
MedName g_4ab520[] = {    /* 0x4ab520: the HUD items */
    { 0, "ALTITUDE_AGL" },
    { 1, "ALTITUDE_ASL" },
    { 2, "SIHLOUETTE" },
    { 3, "COMPASS" },
    { 4, "COMPASS_LOLLYPOP" },
    { 5, "COMPASS_WPKARAT" },
    { 6, "TARGETCAM" },
    { 7, "RADAR" },
    { 8, "RADAR_CIRCLES" },
    { 9, "RADAR_TRIANGLES" },
    { 10, "RADAR_CROSSES" },
    { 11, "RADAR_SQUARES" },
    { 12, "RADAR_BLUES" },
    { 13, "RADAR_REDS" },
    { 14, "FARPKARAT" },
    { 15, "RADAR_FARP" },
    { -1, 0 }
};
MedName g_4ab5a8[] = {    /* 0x4ab5a8: the skills */
    { 0, "FSMPOOR" },
    { 1, "FSMFAIR" },
    { 2, "FSMAVG" },
    { 3, "FSMGOOD" },
    { 4, "FSMACE" },
    { -1, 0 }
};
MedName g_4ab5d8[] = {    /* 0x4ab5d8: the AI states */
    { 1, "FSMFORMATION" },
    { 2, "FSMRTB" },
    { 3, "FSMPRETTY" },
    { 4, "FSMLAND" },
    { 5, "FSMFOLLOWWP" },
    { -1, 0 }
};
MedName g_4ab608[] = {    /* 0x4ab608: the play types of an animation */
    { 1, "FSMANIMPLAY" },
    { 0, "FSMANIMSTOP" },
    { -1, "FSMANIMREV" },
    { -1, 0 }
};
MedName g_4ab628[] = {    /* 0x4ab628: the play types of an animation (short) */
    { 1, "FSMANIMPLAY" },
    { 0, "FSMANIMSTOP" },
    { -1, 0 }
};
int g_4ab640[] = { 0, -1 };   /* 0x4ab640 */
int g_4ab648[] = { 0, 2, 13, 3, 14, 4, 5, 6, 7, 9, 10, 11, 12, 15, 17, -1 };   /* 0x4ab648 */
int g_4ab688[] = { 0, 2, 13, 3, 14, 4, 5, 6, 7, 9, 10, 11, 12, 15, 17, -1 };   /* 0x4ab688 */
int g_4ab6c8[] = { 0, 3, -1 };   /* 0x4ab6c8 */
int g_4ab6d4[] = { 0, 18, 19, 20, 21, 34, 35, 36, 37, -1 };   /* 0x4ab6d4 */
int g_4ab6fc[] = { 0, 1, 2, 3, 4, 5, -1 };   /* 0x4ab6fc */
MedList g_4ab718[] = {   /* 0x4ab718: the sub types of each type */
    { 0, g_4ab640 },
    { 1, g_4ab648 },
    { 2, g_4ab688 },
    { 3, g_4ab640 },
    { 4, g_4ab6fc },
    { 5, g_4ab640 },
    { 6, g_4ab6c8 },
    { -1, 0 }
};
int g_4ab758[] = { 0, -1 };   /* 0x4ab758 */
int g_4ab760[] = { 0, 2, 5, 22, 6, 8, 15, 16, 17, 21, 26, 27, 28, 29, 30, 44, 32, 33, 41, 42, 43, 31, 45, 46, -1 };   /* 0x4ab760 */
int g_4ab7c4[] = { 35, 36, 37, 38, -1 };   /* 0x4ab7c4 */
int g_4ab7d8[] = { 0, 2, 3, -1 };   /* 0x4ab7d8 */
int g_4ab7e8[] = { 0, 1, 2, 3, 4, 5, -1, 0 };   /* 0x4ab7e8 (the last 0 at 0x4ab804: not known) */
MedList g_4ab808[] = {   /* 0x4ab808: the sub types of each type */
    { 0, g_4ab758 },
    { 1, g_4ab758 },
    { 2, g_4ab758 },
    { 3, g_4ab760 },
    { 4, g_4ab758 },
    { 5, g_4ab7e8 },
    { 8, g_4ab758 },
    { 9, g_4ab758 },
    { 14, g_4ab758 },
    { 15, g_4ab758 },
    { 16, g_4ab758 },
    { 17, g_4ab758 },
    { 18, g_4ab758 },
    { 19, g_4ab758 },
    { 20, g_4ab758 },
    { 21, g_4ab760 },
    { 22, g_4ab758 },
    { 24, g_4ab758 },
    { 25, g_4ab758 },
    { 26, g_4ab758 },
    { 27, g_4ab758 },
    { 32, g_4ab758 },
    { 33, g_4ab758 },
    { 34, g_4ab758 },
    { 35, g_4ab758 },
    { 36, g_4ab758 },
    { 37, g_4ab758 },
    { 38, g_4ab758 },
    { 39, g_4ab7d8 },
    { 40, g_4ab758 },
    { 42, g_4ab758 },
    { 43, g_4ab758 },
    { 44, g_4ab758 },
    { 45, g_4ab758 },
    { 46, g_4ab758 },
    { 47, g_4ab758 },
    { 48, g_4ab758 },
    { 49, g_4ab758 },
    { -1, 0 }
};

/* 0x4312a0: the parameters of a condition. */
/* near: cases 6 and 7 of the type use other registers for n and sub. */
void med_4312a0(char **label, FillFn *fill, int type, int sub, int *n)
{
    label[0] = label[1] = label[2] = label[3] = med_444c60("Triggers", "NULL");
    fill[0] = fill[1] = fill[2] = fill[3] = 0;
    switch (type) {
    case 0:
    case 5:
        *n = 0;
        break;
    case 1:
        *n = 1;
        switch (sub) {
        case 1:
        case 2:
        case 13:
            label[0] = med_444c60("Triggers", "GROUP1");
            fill[0] = med_4353b0;
            label[1] = med_444c60("Triggers", "GROUP2");
            fill[1] = med_4353b0;
            break;
        case 3:
        case 4:
        case 5:
        case 9:
        case 14:
            label[0] = med_444c60("Triggers", "GROUP1");
            fill[0] = med_4353b0;
            break;
        case 7:
            label[0] = med_444c60("Triggers", "GROUP1");
            fill[0] = med_4353b0;
            label[1] = med_444c60("Triggers", "WAYPOINT_LIST");
            fill[1] = med_436080;
            label[2] = med_444c60("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_436130;
            break;
        case 6:
        case 12:
            label[0] = med_444c60("Triggers", "GROUP1");
            fill[0] = med_4353b0;
            label[1] = med_444c60("Triggers", "NUM_UNITS");
            fill[1] = med_435a50;
            break;
        case 10:
            label[0] = med_444c60("Triggers", "GROUP");
            fill[0] = med_4353b0;
            label[1] = med_444c60("Triggers", "AREA");
            fill[1] = med_435120;
            break;
        case 11:
            label[0] = med_444c60("Triggers", "GROUP");
            fill[0] = med_4353b0;
            label[1] = med_444c60("Triggers", "ITEM_GROUP");
            fill[1] = med_4353b0;
            break;
        case 15:
        case 16:
        case 17:
            label[0] = med_444c60("Triggers", "GROUP1");
            fill[0] = med_4353b0;
            label[1] = med_444c60("Triggers", "SINGLE2");
            fill[1] = med_435620;
            break;
        }
        break;
    case 2:
        *n = 1;
        switch (sub) {
        case 3:
        case 14:
            label[0] = med_444c60("Triggers", "SINGLE1");
            fill[0] = med_435620;
            break;
        case 4:
        case 5:
        case 9:
            label[0] = med_444c60("Triggers", "SINGLE1");
            fill[0] = med_435780;
            break;
        case 7:
            label[0] = med_444c60("Triggers", "SINGLE1");
            fill[0] = med_435780;
            label[1] = med_444c60("Triggers", "WAYPOINT_LIST");
            fill[1] = med_436080;
            label[2] = med_444c60("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_436130;
            break;
        case 6:
        case 12:
            label[0] = med_444c60("Triggers", "SINGLE1");
            fill[0] = med_435780;
            label[1] = med_444c60("Triggers", "NUM_HITS");
            fill[1] = med_435ab0;
            break;
        case 10:
            label[0] = med_444c60("Triggers", "SINGLE");
            fill[0] = med_435780;
            label[1] = med_444c60("Triggers", "AREA");
            fill[1] = med_435120;
            break;
        case 11:
            label[0] = med_444c60("Triggers", "SINGLE");
            fill[0] = med_435780;
            label[1] = med_444c60("Triggers", "ITEM_GROUP");
            fill[1] = med_4353b0;
            break;
        case 15:
        case 16:
        case 17:
            label[0] = med_444c60("Triggers", "SINGLE1");
            fill[0] = med_435780;
            label[1] = med_444c60("Triggers", "SINGLE2");
            fill[1] = med_435780;
            break;
        case 1:
        case 2:
        case 13:
            label[0] = med_444c60("Triggers", "SINGLE1");
            fill[0] = med_435620;
            label[1] = med_444c60("Triggers", "GROUP2");
            fill[1] = med_4353b0;
            break;
        }
        break;
    case 3:
        *n = 0;
        label[0] = med_444c60("Triggers", "EVENT_NUMBER_STRING");
        fill[0] = med_435330;
        break;
    case 4:
        *n = 1;
        if (sub > 0 && sub <= 5) {
            label[0] = med_444c60("Triggers", "VARIABLE_NUMBER_STRING");
            fill[0] = med_4352d0;
            label[1] = med_444c60("Triggers", "VALUE");
            fill[1] = med_435460;
        }
        break;
    case 6:
        *n = 1;
        break;
    case 7:
        *n = 1;
        switch (sub) {
        case 0x22:
        case 0x23:
            label[0] = med_444c60("Triggers", "WAV_LIST_NUMBER");
            fill[0] = med_436350;
            break;
        case 0x24:
            label[0] = med_444c60("Triggers", "TIME_SEC");
            fill[0] = med_4359f0;
            break;
        case 0x25:
            label[0] = med_444c60("Triggers", "AREA");
            fill[0] = med_435120;
            break;
        }
        break;
    }
}

void med_435270(HWND combo);    /* 0x435270: on or off */
void med_435990(HWND combo);    /* 0x435990: the angles */
void med_435b10(HWND combo);    /* 0x435b10: the percents */
void med_436230(HWND combo);    /* 0x436230: the AI states */
void med_436290(HWND combo);    /* 0x436290: the skills */
void med_4362f0(HWND combo);    /* 0x4362f0: the play types of an animation */
void med_4363b0(HWND combo);    /* 0x4363b0: the times of an animation */
void med_436450(HWND combo);    /* 0x436450: the HUD items */

/* 0x431760: the label of the parameter of a property of a person. */
char *med_431760(int type, FillFn *fill, int sub)
{
    char *s;

    s = med_444c60("Triggers", "NULL");
    *fill = 0;
    switch (type) {
    case 2:
        if (sub == 0) {
            s = med_444c60("Triggers", "GUARD_BIT");
            *fill = med_435270;
        }
        break;
    case 8:
        if (sub == 0) {
            s = med_444c60("Triggers", "ACCURACY_100");
            *fill = med_435b10;
        }
        break;
    case 15:
        if (sub == 0) {
            s = med_444c60("Triggers", "BLIND_BIT");
            *fill = med_435270;
        }
        break;
    case 16:
        if (sub == 0) {
            s = med_444c60("Triggers", "BERSERK_BIT");
            *fill = med_435270;
        }
        break;
    case 17:
        if (sub == 0) {
            s = med_444c60("Triggers", "CLIMBER_BIT");
            *fill = med_435270;
        }
        break;
    case 21:
        if (sub == 0) {
            s = med_444c60("Triggers", "COWARD_BIT");
            *fill = med_435270;
        }
        break;
    case 26:
    case 27:
        if (sub == 0) {
            s = med_444c60("Triggers", "SKILL");
            *fill = med_436290;
        }
        break;
    case 28:
        if (sub == 0) {
            s = med_444c60("Triggers", "AISTATE");
            *fill = med_436230;
        }
        break;
    case 29:
    case 30:
        if (sub == 0) {
            s = med_444c60("Triggers", "SPEEDKMH");
            *fill = med_4359f0;
        }
        break;
    case 31:
    case 44:
        if (sub == 0) {
            s = med_444c60("Triggers", "TARGETSSN");
            *fill = med_435780;
        }
        break;
    case 34:
        switch (sub) {
        case 0:
            s = med_444c60("Triggers", "ANIMNUM");
            *fill = med_4359f0;
            break;
        case 1:
            s = med_444c60("Triggers", "ANIMPLAYTYPE");
            *fill = med_4362f0;
            break;
        case 2:
            s = med_444c60("Triggers", "ANIMTIME");
            *fill = med_4363b0;
            break;
        }
        break;
    case 37:
        switch (sub) {
        case 0:
            s = med_444c60("Triggers", "HUDITEM");
            *fill = med_436450;
            break;
        case 1:
            s = med_444c60("Triggers", "TICKS");
            *fill = med_4359f0;
            break;
        }
        break;
    case 39:
        if (sub == 0) {
            s = med_444c60("Triggers", "TMATESTATUS");
            *fill = med_435270;
        }
        break;
    case 40:
        if (sub == 0) {
            s = med_444c60("Triggers", "AINODEPATH_BIT");
            *fill = med_435270;
        }
        break;
    case 41:
        if (sub == 0) {
            s = med_444c60("Triggers", "ATTACKDISTANCE_VALUE");
            *fill = med_4359f0;
        }
        break;
    case 42:
        switch (sub) {
        case 0:
            s = med_444c60("Triggers", "ENGAGEDISTANCE_MINVALUE");
            *fill = med_4359f0;
            break;
        case 1:
            s = med_444c60("Triggers", "ENGAGEDISTANCE_MAXVALUE");
            *fill = med_4359f0;
            break;
        }
        break;
    case 43:
        if (sub == 0) {
            s = med_444c60("Triggers", "INDESTRUCTABLE_BIT");
            *fill = med_435270;
        }
        break;
    case 45:
        if (sub == 0) {
            s = med_444c60("Triggers", "STARTFIRING_BIT");
            *fill = med_435270;
        }
        break;
    case 46:
        if (sub == 0) {
            s = med_444c60("Triggers", "FIRING_ANGLE");
            *fill = med_435990;
        }
        break;
    }
    return s;
}

/* An action of a trigger. */
typedef struct MedAction {
    int x0;                     /* 0x0 */
    int type;                   /* 0x4 */
    int sub;                    /* 0x8 */
    int xc;                     /* 0xc */
    int x10;                    /* 0x10 */
    int x14;                    /* 0x14 */
    int x18;                    /* 0x18 */
} MedAction;

void med_4354c0(HWND combo);    /* 0x4354c0 */
void med_435920(HWND combo);    /* 0x435920 */
void med_435b80(HWND combo);    /* 0x435b80: the win conditions */
void med_435ca0(HWND combo);    /* 0x435ca0: the lose conditions */
void med_435dc0(HWND combo);    /* 0x435dc0 */
void med_435f00(HWND combo);    /* 0x435f00: the teams */
void med_435f60(HWND combo);    /* 0x435f60: the teleport targets */
void med_4361b0(HWND combo);    /* 0x4361b0 */

/* 0x431a70: the parameters of an action. */
/* near: retail keeps the bodies of the cases 9 and 10 apart and case 2 jumps
   into the body of the cases 4 and 31 after the store to n; VC6 here merges
   the same bodies. */
void med_431a70(char **label, FillFn *fill, MedAction *act, int *n)
{
    label[0] = label[1] = label[2] = label[3] = med_444c60("Triggers", "NULL");
    fill[3] = 0;
    fill[2] = 0;
    fill[1] = 0;
    fill[0] = 0;
    switch (act->type) {
    case 0:
    case 8:
    case 41:
        *n = 0;
        break;
    case 1:
        *n = 0;
        label[0] = med_444c60("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = med_444c60("Triggers", "WAYPOINT_LIST");
        fill[1] = med_436080;
        label[2] = med_444c60("Triggers", "WAYPOINT_NUMBER");
        if (act->x10 < 125) {
            label[2] = med_444c60("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_4361b0;
        } else if (act->x10 == 125) {
            label[2] = med_444c60("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_435620;
        }
        break;
    case 2:
        *n = 0;
        label[0] = med_444c60("Triggers", "GROUP");
        fill[0] = med_4353b0;
        break;
    case 3:
        *n = 1;
        label[0] = med_444c60("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = med_431760(act->sub, &fill[1], 0);
        label[2] = med_431760(act->sub, &fill[2], 1);
        label[3] = med_431760(act->sub, &fill[3], 2);
        break;
    case 5:
        *n = 1;
        switch (act->sub) {
        case 1:
        case 2:
        case 3:
            label[0] = med_444c60("Triggers", "MISSION_VARIABLE");
            fill[0] = med_4352d0;
            label[1] = med_444c60("Triggers", "VALUE");
            fill[1] = med_435460;
            break;
        case 4:
        case 5:
            label[0] = med_444c60("Triggers", "MISSION_VARIABLE");
            fill[0] = med_4352d0;
            break;
        }
        break;
    case 6:
        *n = 0;
        label[0] = med_444c60("Triggers", "TEXT_ID");
        fill[0] = med_4359f0;
        break;
    case 7:
        *n = 0;
        label[0] = med_444c60("Triggers", "WAV_LIST_NUMBER");
        fill[0] = med_436350;
        label[1] = med_444c60("Triggers", "PLAY_AFTER_END");
        fill[1] = med_435270;
        break;
    case 9:
        *n = 0;
        break;
    case 10:
        *n = 0;
        break;
    case 11:
        *n = 0;
        label[0] = med_444c60("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = med_444c60("Triggers", "VELOCITY_KPH");
        fill[1] = med_435b10;
        break;
    case 12:
    case 13:
        *n = 1;
        label[0] = med_444c60("Triggers", "AREA_ID");
        fill[0] = med_435120;
        label[1] = med_431760(act->sub, &fill[1], 0);
        label[2] = med_431760(act->sub, &fill[2], 1);
        label[3] = med_431760(act->sub, &fill[3], 2);
        break;
    case 14:
        *n = 0;
        label[0] = med_444c60("Triggers", "SUB_GOAL_NUMBER");
        fill[0] = med_435b80;
        break;
    case 15:
        *n = 0;
        label[0] = med_444c60("Triggers", "SUB_GOAL_NUMBER");
        fill[0] = med_435ca0;
        break;
    case 16:
        *n = 0;
        label[0] = med_444c60("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = med_444c60("Triggers", "TEAM");
        fill[1] = med_435f00;
        break;
    case 18:
        *n = 0;
        label[0] = med_444c60("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = med_444c60("Triggers", "TELEPORT_TARGET_NUM");
        fill[1] = med_435f60;
        break;
    case 19:
        *n = 0;
        label[0] = med_444c60("Triggers", "SINGLE");
        fill[0] = med_435620;
        label[1] = med_444c60("Triggers", "WAYPOINT_LIST");
        fill[1] = med_436080;
        if (act->x10 < 125) {
            label[2] = med_444c60("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_4361b0;
        } else if (act->x10 == 125) {
            label[2] = med_444c60("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_435620;
        }
        break;
    case 20:
        *n = 0;
        label[0] = med_444c60("Triggers", "SINGLE");
        fill[0] = med_435780;
        break;
    case 21:
        *n = 1;
        label[0] = med_444c60("Triggers", "SINGLE");
        fill[0] = med_435780;
        label[1] = med_431760(act->sub, &fill[1], 0);
        label[2] = med_431760(act->sub, &fill[2], 1);
        label[3] = med_431760(act->sub, &fill[3], 2);
        break;
    case 22:
        *n = 0;
        label[0] = med_444c60("Triggers", "SINGLE");
        fill[0] = med_435920;
        break;
    case 23:
        *n = 0;
        label[0] = med_444c60("Triggers", "SINGLE");
        fill[0] = med_435620;
        label[1] = med_444c60("Triggers", "VELOCITY_KPH");
        fill[1] = med_435b10;
        break;
    case 24:
        *n = 0;
        label[0] = med_444c60("Triggers", "SINGLE");
        fill[0] = med_435620;
        label[1] = med_444c60("Triggers", "TEAM");
        fill[1] = med_435f00;
        break;
    case 25:
        *n = 0;
        label[0] = med_444c60("Triggers", "SINGLE");
        fill[0] = med_435620;
        label[1] = med_444c60("Triggers", "GROUP");
        fill[1] = med_4353b0;
        break;
    case 26:
        *n = 0;
        label[0] = med_444c60("Triggers", "SINGLE");
        fill[0] = med_435920;
        label[1] = med_444c60("Triggers", "TELEPORT_TARGET_NUM");
        fill[1] = med_435f60;
        break;
    case 27:
        *n = 0;
        label[0] = med_444c60("Triggers", "TELEPORT_TARGET_NUM");
        fill[0] = med_435f60;
        break;
    case 30:
        *n = 0;
        label[0] = med_444c60("Triggers", "GROUP");
        fill[0] = med_4353b0;
        break;
    case 4:
    case 31:
        *n = 0;
        label[0] = med_444c60("Triggers", "GROUP");
        fill[0] = med_4353b0;
        break;
    case 32:
        *n = 0;
        label[0] = med_444c60("Triggers", "GROUP");
        fill[0] = med_4353b0;
        break;
    case 33:
        *n = 0;
        label[0] = med_444c60("Triggers", "SINGLE");
        fill[0] = med_435620;
        break;
    case 34:
        *n = 0;
        label[0] = med_444c60("Triggers", "EVENT_NUMBER_STRING");
        fill[0] = med_435330;
        break;
    case 35:
        *n = 0;
        label[0] = med_444c60("Triggers", "SUB_GOAL_NUMBER");
        fill[0] = med_435b80;
        label[1] = med_444c60("Triggers", "VARIABLE_STATUS");
        fill[1] = med_435270;
        break;
    case 36:
        *n = 0;
        label[0] = med_444c60("Triggers", "SUB_GOAL_NUMBER");
        fill[0] = med_435ca0;
        label[1] = med_444c60("Triggers", "VARIABLE_STATUS");
        fill[1] = med_435270;
        break;
    case 37:
        *n = 0;
        label[0] = med_444c60("Triggers", "SINGLE");
        fill[0] = med_435620;
        break;
    case 38:
        *n = 0;
        label[0] = med_444c60("Triggers", "VARIABLE_NUMBER_STRING");
        fill[0] = med_4359f0;
        label[1] = med_444c60("Triggers", "VARIABLE_STATUS");
        fill[1] = med_435270;
        break;
    case 39:
        *n = 1;
        switch (act->sub) {
        case 1:
        case 2:
            label[0] = med_444c60("Triggers", "TEAMMATES");
            fill[0] = med_435dc0;
            label[1] = med_444c60("Triggers", "TELEPORT_TARGET_NUM");
            fill[1] = med_435f60;
            break;
        case 3:
            label[0] = med_444c60("Triggers", "TEAMMATES");
            fill[0] = med_435dc0;
            label[1] = med_444c60("Triggers", "AREA");
            fill[1] = med_435120;
            break;
        }
        break;
    case 40:
        *n = 0;
        label[0] = med_444c60("Triggers", "SHOW_WAYPOINTS");
        fill[0] = med_435270;
        break;
    case 42:
    case 43:
        *n = 0;
        label[0] = med_444c60("Triggers", "PERSON");
        fill[0] = med_4354c0;
        label[1] = med_444c60("Triggers", "SINGLE");
        fill[1] = med_435780;
        break;
    case 44:
    case 45:
        *n = 0;
        label[0] = med_444c60("Triggers", "PERSON");
        fill[0] = med_4354c0;
        label[1] = med_444c60("Triggers", "GROUP");
        fill[1] = med_4353b0;
        break;
    case 46:
    case 47:
        *n = 0;
        label[0] = med_444c60("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = med_444c60("Triggers", "SINGLE");
        fill[1] = med_435780;
        break;
    case 17:
    case 48:
    case 49:
        *n = 0;
        label[0] = med_444c60("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = med_444c60("Triggers", "GROUP");
        fill[1] = med_4353b0;
        break;
    }
}

/* 0x4323e0 */
char *med_4323e0(int type)
{
    switch (type) {
    case 0:
        return med_444c60("Triggers", "NULL");
    case 1:
        return med_444c60("Triggers", "GROUP");
    case 2:
        return med_444c60("Triggers", "SINGLE");
    case 3:
        return med_444c60("Triggers", "EVENT");
    case 4:
        return med_444c60("Triggers", "MISSION_VARIABLE");
    case 5:
        return med_444c60("Triggers", "SECOND_TIME");
    case 6:
        return med_444c60("Triggers", "TEAMMATES");
    case 7:
        return med_444c60("Triggers", "PLAYER");
    }
    return med_444c60("Triggers", "UNKNOWN");
}

/* 0x4324c0 */
char *med_4324c0(int type)
{
    switch (type) {
    case 0:
        return med_444c60("Triggers", "NULL");
    case 1:
        return med_444c60("Triggers", "REDIRECT_GROUP_TO");
    case 2:
        return med_444c60("Triggers", "KILL_GROUP");
    case 3:
        return med_444c60("Triggers", "CHANGE_GROUP_AI");
    case 4:
        return med_444c60("Triggers", "VAPORIZE_GROUP");
    case 5:
        return med_444c60("Triggers", "MISVAR_CHANGE");
    case 6:
        return med_444c60("Triggers", "OUTPUT_TEXT");
    case 7:
        return med_444c60("Triggers", "PLAY_WAVLIST");
    case 8:
        return med_444c60("Triggers", "BLUE_WIN");
    case 9:
        return med_444c60("Triggers", "RED_WIN");
    case 10:
        return med_444c60("Triggers", "GREEN_WIN");
    case 11:
        return med_444c60("Triggers", "GROUP_VELOCITY");
    case 12:
        return med_444c60("Triggers", "AREA_AI_RED");
    case 13:
        return med_444c60("Triggers", "AREA_AI_BLUE");
    case 14:
        return med_444c60("Triggers", "SUB_GOAL_WON");
    case 15:
        return med_444c60("Triggers", "SUB_GOAL_LOST");
    case 16:
        return med_444c60("Triggers", "CHANGE_GTEAM_ACTION");
    case 17:
        return med_444c60("Triggers", "CHANGE_GROUP_ACTION");
    case 18:
        return med_444c60("Triggers", "GROUP_TELEPORT_ACTION");
    case 19:
        return med_444c60("Triggers", "REDIRECT_SINGLE_TO");
    case 20:
        return med_444c60("Triggers", "KILL_SINGLE");
    case 21:
        return med_444c60("Triggers", "CHANGE_SINGLE_AI");
    case 22:
        return med_444c60("Triggers", "VAPORIZE_SINGLE");
    case 23:
        return med_444c60("Triggers", "SINGLE_VELOCITY");
    case 24:
        return med_444c60("Triggers", "CHANGE_STEAM_ACTION");
    case 25:
        return med_444c60("Triggers", "SINGLE_CHANGE_GROUP");
    case 26:
        return med_444c60("Triggers", "SINGLE_TELEPORT_ACTION");
    case 27:
        return med_444c60("Triggers", "PARTICLE_EFFECT_ACTION");
    case 30:
        return med_444c60("Triggers", "GROUP_OPEN_DOOR_ACTION");
    case 31:
        return med_444c60("Triggers", "GROUP_CLOSE_DOOR_ACTION");
    case 32:
        return med_444c60("Triggers", "GROUP_RESET_HASVISITED");
    case 33:
        return med_444c60("Triggers", "SINGLE_RESET_HASVISITED");
    case 34:
        return med_444c60("Triggers", "RESET_EVENT");
    case 35:
        return med_444c60("Triggers", "SHOW_WIN_SUBGOAL");
    case 36:
        return med_444c60("Triggers", "SHOW_LOSE_SUBGOAL");
    case 37:
        return med_444c60("Triggers", "ATTACH_TO_EMPLACED");
    case 38:
        return med_444c60("Triggers", "SET_LIGHT_STATE");
    case 39:
        return med_444c60("Triggers", "TEAMMATES");
    case 40:
        return med_444c60("Triggers", "SHOW_WAYPOINTS");
    case 41:
        return med_444c60("Triggers", "EXECUTE_WAC");
    case 43:
        return med_444c60("Triggers", "SSN_TARGET_SSN_EXC");
    case 42:
        return med_444c60("Triggers", "SSN_TARGET_SSN_PRI");
    case 45:
        return med_444c60("Triggers", "SSN_TARGET_GROUP_EXC");
    case 44:
        return med_444c60("Triggers", "SSN_TARGET_GROUP_PRI");
    case 47:
        return med_444c60("Triggers", "GROUP_TARGET_SSN_EXC");
    case 46:
        return med_444c60("Triggers", "GROUP_TARGET_SSN_PRI");
    case 49:
        return med_444c60("Triggers", "GROUP_TARGET_GROUP_EXC");
    case 48:
        return med_444c60("Triggers", "GROUP_TARGET_GROUP_PRI");
    }
    return med_444c60("Triggers", "UNKNOWN");
}

/* 0x432940 */
char *med_432940(int type, int sub)
{
    switch (type) {
    case 3:
    case 12:
    case 13:
    case 21:
        switch (sub) {
        case 2:
            return med_444c60("Triggers", "GUARDER");
        case 5:
            return med_444c60("Triggers", "RED_ALERT");
        case 22:
            return med_444c60("Triggers", "YELLOW_ALERT");
        case 6:
            return med_444c60("Triggers", "GREEN_ALERT");
        case 8:
            return med_444c60("Triggers", "ACCURACY");
        case 15:
            return med_444c60("Triggers", "BLIND");
        case 16:
            return med_444c60("Triggers", "BERSERK");
        case 21:
            return med_444c60("Triggers", "COWARD");
        case 44:
            return med_444c60("Triggers", "TARGETSSN");
        case 29:
            return med_444c60("Triggers", "COMBATSPEED");
        case 30:
            return med_444c60("Triggers", "PATROLSPEED");
        case 41:
            return med_444c60("Triggers", "ATTACKDISTANCE");
        case 42:
            return med_444c60("Triggers", "ENGAGEDISTANCE");
        case 43:
            return med_444c60("Triggers", "INDESTRUCTABLE");
        case 45:
            return med_444c60("Triggers", "STARTFIRING");
        case 46:
            return med_444c60("Triggers", "FIRING_ANGLE");
        case 17:
            return med_444c60("Triggers", "CLIMBER");
        case 26:
            return med_444c60("Triggers", "DRIVESKILL");
        case 27:
            return med_444c60("Triggers", "AIMSKILL");
        case 34:
            return med_444c60("Triggers", "PLAYPARTANIM");
        case 28:
            return med_444c60("Triggers", "AISETSTATE");
        case 40:
            return med_444c60("Triggers", "AINODEPATH");
        case 32:
            return med_444c60("Triggers", "AIUSEWPZ");
        case 33:
            return med_444c60("Triggers", "AICLEARWPZ");
        case 31:
            return med_444c60("Triggers", "FIND_AND_USE");
        case 0:
            return med_444c60("Triggers", "NULL");
        }
        return med_444c60("Triggers", "UNKNOWN");
    case 5:
        switch (sub) {
        case 1:
            return med_444c60("Triggers", "SET_VARIABLE");
        case 2:
            return med_444c60("Triggers", "ADD_VARIABLE");
        case 3:
            return med_444c60("Triggers", "SUB_VARIABLE");
        case 4:
            return med_444c60("Triggers", "INCREMENT_VARIABLE");
        case 5:
            return med_444c60("Triggers", "DECREMENT_VARIABLE");
        case 0:
            return med_444c60("Triggers", "NULL");
        }
        return med_444c60("Triggers", "UNKNOWN");
    case 39:
        switch (sub) {
        case 1:
            return med_444c60("Triggers", "TEAMMATE_CALL_MEDIC");
        case 2:
            return med_444c60("Triggers", "TEAMMATE_CALL_EVAC_TT");
        case 3:
            return med_444c60("Triggers", "TEAMMATE_CALL_EVAC_AT");
        case 0:
            return med_444c60("Triggers", "NULL");
        }
        return med_444c60("Triggers", "UNKNOWN");
    case 0:
        return med_444c60("Triggers", "NULL");
    }
    if (sub == 0)
        return med_444c60("Triggers", "NULL");
    return med_444c60("Triggers", "UNKNOWN");
}

/* 0x432d40 */
char *med_432d40(int type, int sub)
{
    switch (type) {
    case 1:
        switch (sub) {
        case 4:
            return med_444c60("Triggers", "ALL_DESTROYED");
        case 5:
            return med_444c60("Triggers", "ANY_ALIVE");
        case 9:
            return med_444c60("Triggers", "ALL_INTACT");
        case 6:
            return med_444c60("Triggers", "LOST_X_UNITS");
        case 12:
            return med_444c60("Triggers", "HAS_X_UNITS");
        case 3:
            return med_444c60("Triggers", "CONDITION_RED");
        case 14:
            return med_444c60("Triggers", "CONDITION_YELLOW");
        case 7:
            return med_444c60("Triggers", "REACHED_WAYPOINT");
        case 10:
            return med_444c60("Triggers", "AREA_TRIGGER");
        case 11:
            return med_444c60("Triggers", "HOLDS_ITEM");
        case 16:
            return med_444c60("Triggers", "SAW_SINGLE");
        case 15:
            return med_444c60("Triggers", "TARGETED_SINGLE");
        case 17:
            return med_444c60("Triggers", "SHOT_SINGLE");
        case 2:
            return med_444c60("Triggers", "TARGETED_GROUP");
        case 1:
            return med_444c60("Triggers", "SAW_GROUP");
        case 13:
            return med_444c60("Triggers", "SHOT_GROUP");
        case 0:
            return med_444c60("Triggers", "NULL");
        }
        return med_444c60("Triggers", "UNKNOWN");
    case 2:
        switch (sub) {
        case 3:
            return med_444c60("Triggers", "CONDITION_RED");
        case 14:
            return med_444c60("Triggers", "CONDITION_YELLOW");
        case 4:
            return med_444c60("Triggers", "DEAD");
        case 5:
            return med_444c60("Triggers", "ALIVE");
        case 7:
            return med_444c60("Triggers", "REACHED_WAYPOINT");
        case 9:
            return med_444c60("Triggers", "FULL_HP");
        case 6:
            return med_444c60("Triggers", "LOST_X_HP");
        case 10:
            return med_444c60("Triggers", "AREA_TRIGGER");
        case 11:
            return med_444c60("Triggers", "HOLDS_ITEM");
        case 12:
            return med_444c60("Triggers", "HAS_X_HP");
        case 16:
            return med_444c60("Triggers", "SAW_SINGLE");
        case 15:
            return med_444c60("Triggers", "TARGETED_SINGLE");
        case 17:
            return med_444c60("Triggers", "SHOT_SINGLE");
        case 2:
            return med_444c60("Triggers", "TARGETED_GROUP");
        case 1:
            return med_444c60("Triggers", "SAW_GROUP");
        case 13:
            return med_444c60("Triggers", "SHOT_GROUP");
        case 0:
            return med_444c60("Triggers", "NULL");
        }
        return med_444c60("Triggers", "UNKNOWN");
    case 4:
        switch (sub) {
        case 1:
            return med_444c60("Triggers", "EQUALS");
        case 2:
            return med_444c60("Triggers", "LESS_THAN");
        case 3:
            return med_444c60("Triggers", "GREATER_THAN");
        case 4:
            return med_444c60("Triggers", "LESS_THAN_EQUAL");
        case 5:
            return med_444c60("Triggers", "GREATER_THAN_EQUAL");
        case 0:
            return med_444c60("Triggers", "NULL");
        }
        return med_444c60("Triggers", "UNKNOWN");
    case 6:
        switch (sub) {
        case 1:
            return med_444c60("Triggers", "TEAMMATE_ENABLED");
        case 2:
            return med_444c60("Triggers", "TEAMMATE_MEDIC");
        case 3:
            return med_444c60("Triggers", "TEAMMATE_EVAC");
        case 0:
            return med_444c60("Triggers", "NULL");
        }
        return med_444c60("Triggers", "UNKNOWN");
    case 7:
        switch (sub) {
        case 18:
            return med_444c60("Triggers", "PLAYER_BERSERK_TEST");
        case 19:
            return med_444c60("Triggers", "PLAYER_1STPERSON_TEST");
        case 20:
            return med_444c60("Triggers", "PLAYER_3RDPERSON_TEST");
        case 21:
            return med_444c60("Triggers", "PLAYER_COCKPITVIEW_TEST");
        case 34:
            return med_444c60("Triggers", "PLAYER_DLGDONE_TEST");
        case 35:
            return med_444c60("Triggers", "PLAYER_DLGFINISHED_TEST");
        case 36:
            return med_444c60("Triggers", "PLAYER_AWOL_TEST");
        case 37:
            return med_444c60("Triggers", "PLAYER_SATCHEL_TEST");
        case 0:
            return med_444c60("Triggers", "NULL");
        }
        return med_444c60("Triggers", "UNKNOWN");
    case 0:
    case 3:
    case 5:
        return med_444c60("Triggers", "NULL");
    }
    if (sub == 0)
        return med_444c60("Triggers", "NULL");
    return med_444c60("Triggers", "UNKNOWN");
}

/* A condition of a trigger. */
typedef struct MedCond {
    int flags;                  /* 0x0: 1 not, 2 or, 4 xor */
    int type;                   /* 0x4 */
    int sub;                    /* 0x8 */
    int xc;                     /* 0xc */
    int x10;                    /* 0x10 */
    int x14;                    /* 0x14 */
} MedCond;

char g_568428[300];             /* 0x568428: the text of a condition or an action */

/* 0x4331e0: the text of a condition (in g_568428). */
/* near: the waypoint cases (the order of the loads of the three values and
   the test of the flag) and the branch of the "OR" text. */
char *med_4331e0(MedCond *c, int nologic)
{
    if (c->type == 0) {
        strcpy(g_568428, med_444c60("Triggers", "NULL"));
    } else if (c->type == 1) {
        switch (c->sub) {
        case 0:
            sprintf(g_568428, med_444c60("Triggers", "GROUP-NULL"));
            break;
        case 1:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_NOT_SEES_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_SEES_GROUP"), c->xc, c->x10);
            break;
        case 2:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_NOT_TARGETED_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_TARGETED_GROUP"), c->xc, c->x10);
            break;
        case 13:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_NOT_SHOT_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_SHOT_GROUP"), c->xc, c->x10);
            break;
        case 3:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_NOT_AT_RED_ALERT"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_AT_RED_ALERT"), c->xc);
            break;
        case 14:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_NOT_AT_YELLOW_ALERT"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_AT_YELLOW_ALERT"), c->xc);
            break;
        case 4:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_NOT_DESTROYED"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_DESTROYED"), c->xc);
            break;
        case 5:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_NOT_ALIVE"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_ALIVE"), c->xc);
            break;
        case 7:
            /* near: retail loads the three values before the test of the flag */
            sprintf(g_568428, (c->flags & 1) ? med_444c60("Triggers", "GROUP_NOT_AT_WAYPOINT") : med_444c60("Triggers", "GROUP_AT_WAYPOINT"),
                    c->xc, c->x10, c->x14);
            break;
        case 9:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_NOT_INTACT"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_INTACT"), c->xc);
            break;
        case 6:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_NOT_LOST_MORE_UNITS"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_LOST_MORE_UNITS"), c->xc, c->x10);
            break;
        case 10:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_IS_NOT_WITHIN_AREA"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_IS_WITHIN_AREA"), c->xc, c->x10);
            break;
        case 11:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_NOT_HOLDING_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HOLDING_GROUP"), c->xc, c->x10);
            break;
        case 12:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_LESS_THAN"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_MORE_UNITS"), c->xc, c->x10);
            break;
        case 16:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_NOT_SEES_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_SEES_SINGLE"), c->xc, c->x10);
            break;
        case 15:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_NOT_TARGETED_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_TARGETED_SINGLE"), c->xc, c->x10);
            break;
        case 17:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_NOT_SHOT_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_SHOT_SINGLE"), c->xc, c->x10);
            break;
        }
    } else if (c->type == 2) {
        switch (c->sub) {
        case 0:
            sprintf(g_568428, med_444c60("Triggers", "GROUP-NULL"));
            break;
        case 3:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_NOT_AT_RED_ALERT"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_AT_RED_ALERT"), c->xc);
            break;
        case 14:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_NOT_AT_YELLOW_ALERT"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_AT_YELLOW_ALERT"), c->xc);
            break;
        case 4:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_NOT_DESTROYED"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_DESTROYED"), c->xc);
            break;
        case 5:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_NOT_ALIVE"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_ALIVE"), c->xc);
            break;
        case 7:
            /* near: retail loads the three values before the test of the flag */
            sprintf(g_568428, (c->flags & 1) ? med_444c60("Triggers", "SINGLE_NOT_AT_WAYPOINT") : med_444c60("Triggers", "SINGLE_AT_WAYPOINT"),
                    c->xc, c->x10, c->x14);
            break;
        case 9:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_NOT_INTACT"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_INTACT"), c->xc);
            break;
        case 6:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_HAS_NOT_LOST_MORE_UNITS"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_HAS_LOST_MORE_UNITS"), c->xc, c->x10);
            break;
        case 10:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_IS_NOT_WITHIN_AREA"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_IS_WITHIN_AREA"), c->xc, c->x10);
            break;
        case 11:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_NOT_HOLDING_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_HOLDING_GROUP"), c->xc, c->x10);
            break;
        case 12:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_LESS_THAN"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_HAS_MORE_UNITS"), c->xc, c->x10);
            break;
        case 16:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_NOT_SEES_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_SEES_SINGLE"), c->xc, c->x10);
            break;
        case 15:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_HAS_NOT_TARGETED_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_HAS_TARGETED_SINGLE"), c->xc, c->x10);
            break;
        case 17:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_NOT_SHOT_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "GROUP_HAS_SHOT_SINGLE"), c->xc, c->x10);
            break;
        case 1:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_NOT_SEES_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_SEES_GROUP"), c->xc, c->x10);
            break;
        case 2:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_HAS_NOT_TARGETED_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_HAS_TARGETED_GROUP"), c->xc, c->x10);
            break;
        case 13:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_HAS_NOT_SHOT_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "SINGLE_HAS_SHOT_GROUP"), c->xc, c->x10);
            break;
        }
    } else if (c->type == 3) {
        if (c->flags & 1)
            sprintf(g_568428, med_444c60("Triggers", "EVENT_NOT_TRIGGERED"), c->xc);
        else
            sprintf(g_568428, med_444c60("Triggers", "EVENT_TRIGGERED"), c->xc);
    } else if (c->type == 4) {
        switch (c->sub) {
        case 0:
            sprintf(g_568428, med_444c60("Triggers", "MISVAR-NULL"));
            break;
        case 1:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "MISVAR_IS_NOT_EQUAL"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "MISVAR_IS_EQUAL"), c->xc, c->x10);
            break;
        case 2:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "MISVAR_IS_GTE"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "MISVAR_IS_LT"), c->xc, c->x10);
            break;
        case 3:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "MISVAR_IS_LTE"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "MISVAR_IS_GT"), c->xc, c->x10);
            break;
        case 4:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "MISVAR_IS_GT"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "MISVAR_IS_LTE"), c->xc, c->x10);
            break;
        case 5:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "MISVAR_IS_LT"), c->xc, c->x10);
            else
                sprintf(g_568428, med_444c60("Triggers", "MISVAR_IS_GTE"), c->xc, c->x10);
            break;
        }
    } else if (c->type == 5) {
        if (c->flags & 1)
            sprintf(g_568428, med_444c60("Triggers", "NOT_SECOND_TIME_THROUGH"));
        else
            sprintf(g_568428, med_444c60("Triggers", "SECOND_TIME_THROUGH"));
    } else if (c->type == 6) {
        switch (c->sub) {
        case 0:
            sprintf(g_568428, med_444c60("Triggers", "TEAMMATE-NULL"));
            break;
        case 1:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "TEAMMATE_IS_DISABLED"));
            else
                sprintf(g_568428, med_444c60("Triggers", "TEAMMATE_IS_ENABLED"));
            break;
        case 2:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "TEAMMATE_MEDIC_ASSISTING_NOT"));
            else
                sprintf(g_568428, med_444c60("Triggers", "TEAMMATE_MEDIC_ASSISTING"));
            break;
        case 3:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "TEAMMATE_EVACUATING_NOT"));
            else
                sprintf(g_568428, med_444c60("Triggers", "TEAMMATE_EVACUATING"));
            break;
        }
    } else if (c->type == 7) {
        switch (c->sub) {
        case 0:
            sprintf(g_568428, med_444c60("Triggers", "PLAYER-NULL"));
            break;
        case 18:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_BERSERK_NOT"));
            else
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_BERSERK"));
            break;
        case 19:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_1STPERSON_NOT"));
            else
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_1STPERSON"));
            break;
        case 20:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_3RDPERSON_NOT"));
            else
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_3RDPERSON"));
            break;
        case 21:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_COCKPITVIEW_NOT"));
            else
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_COCKPITVIEW"));
            break;
        case 34:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_DLGDONE_NOT"), med_425ae0()->dlgs[g_849833c][c->xc].name);
            else
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_DLGDONE"), med_425ae0()->dlgs[g_849833c][c->xc].name);
            break;
        case 35:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_DLGFINISHED_NOT"), med_425ae0()->dlgs[g_849833c][c->xc].name);
            else
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_DLGFINISHED"), med_425ae0()->dlgs[g_849833c][c->xc].name);
            break;
        case 36:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_AWOL_NOT"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_AWOL"), c->xc);
            break;
        case 37:
            if (c->flags & 1)
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_SATCHEL_NOT"), c->xc);
            else
                sprintf(g_568428, med_444c60("Triggers", "PLAYER_SATCHEL"), c->xc);
            break;
        }
    } else {
        strcpy(g_568428, "???");
    }
    if (!nologic) {
        int flags = c->flags;
        char *p = g_568428 + strlen(g_568428);

        sprintf(p, med_444c60("Trigger Logic", (flags & 2) ? "OR" : (flags & 4) ? "XOR" : "AND"));
    }
    return g_568428;
}

char g_5682fc[300];             /* 0x5682fc: the text of the change of a property */

/* The index of the value id in a list of names (0 if it is not there). */
static __inline int FindName(MedName *tab, int id)
{
    int i, n;

    n = 0;
    for (i = 0; tab[i].name; i++) {
        if (tab[i].id == id) {
            n = i;
            break;
        }
    }
    return n;
}

/* 0x433ef0: the text of the change of a property of a person or a group. */
char *med_433ef0(MedAction *a)
{
    switch (a->sub) {
    case 0:
        sprintf(g_5682fc, med_444c60("Triggers", "NULL"));
        break;
    case 2:
        if (a->x10)
            sprintf(g_5682fc, med_444c60("Triggers", "GUARD_ON"));
        else
            sprintf(g_5682fc, med_444c60("Triggers", "GUARD_OFF"));
        break;
    case 5:
        sprintf(g_5682fc, med_444c60("Triggers", "TO_RED_ALERT"));
        break;
    case 22:
        sprintf(g_5682fc, med_444c60("Triggers", "TO_YELLOW_ALERT"));
        break;
    case 6:
        sprintf(g_5682fc, med_444c60("Triggers", "TO_GREEN_ALERT"));
        break;
    case 8:
        sprintf(g_5682fc, med_444c60("Triggers", "ACCURACY_TO"), a->x10);
        break;
    case 15:
        if (a->x10)
            sprintf(g_5682fc, med_444c60("Triggers", "BLIND_ON"));
        else
            sprintf(g_5682fc, med_444c60("Triggers", "BLIND_OFF"));
        break;
    case 16:
        if (a->x10)
            sprintf(g_5682fc, med_444c60("Triggers", "BERSERK_ON"));
        else
            sprintf(g_5682fc, med_444c60("Triggers", "BERSERK_OFF"));
        break;
    case 17:
        if (a->x10)
            sprintf(g_5682fc, med_444c60("Triggers", "CLIMBER_ON"));
        else
            sprintf(g_5682fc, med_444c60("Triggers", "CLIMBER_OFF"));
        break;
    case 21:
        if (a->x10)
            sprintf(g_5682fc, med_444c60("Triggers", "COWARD_ON"));
        else
            sprintf(g_5682fc, med_444c60("Triggers", "COWARD_OFF"));
        break;
    case 26:
        sprintf(g_5682fc, med_444c60("Triggers", "AIDRIVESKILL_TO"),
                med_444c60("Fsm", g_4ab5a8[FindName(g_4ab5a8, a->x10)].name));
        break;
    case 27:
        sprintf(g_5682fc, med_444c60("Triggers", "AIAIMSKILL_TO"),
                med_444c60("Fsm", g_4ab5a8[FindName(g_4ab5a8, a->x10)].name));
        break;
    case 28:
        sprintf(g_5682fc, med_444c60("Triggers", "AISTATE_TO"),
                med_444c60("Fsm", g_4ab5d8[FindName(g_4ab5d8, a->x10)].name));
        break;
    case 29:
        sprintf(g_5682fc, med_444c60("Triggers", "AICOMBAT_TO"), a->x10);
        break;
    case 30:
        sprintf(g_5682fc, med_444c60("Triggers", "AIPATROL_TO"), a->x10);
        break;
    case 44:
        sprintf(g_5682fc, med_444c60("Triggers", "AITARGET_TO"), a->x10);
        break;
    case 32:
        sprintf(g_5682fc, med_444c60("Triggers", "AIUSEWPZ_TO"));
        break;
    case 33:
        sprintf(g_5682fc, med_444c60("Triggers", "AICLEARWPZ_TO"));
        break;
    case 34: {
        int i = FindName(g_4ab608, a->x14);
        int t;

        if (a->x14 && (t = a->x18) != 0)
            sprintf(g_5682fc, med_444c60("Triggers", "PLAYPARTANIM_TO_S"),
                    med_444c60("Fsm", g_4ab608[i].name), a->x10, (double)((float)t * (1.0f / 65536.0f)));
        else
            sprintf(g_5682fc, med_444c60("Triggers", "PLAYPARTANIM_TO"),
                    med_444c60("Fsm", g_4ab608[i].name), a->x10);
        break;
    }
    case 40:
        if (a->x10)
            sprintf(g_5682fc, med_444c60("Triggers", "AINODEPATH_ON"));
        else
            sprintf(g_5682fc, med_444c60("Triggers", "AINODEPATH_OFF"));
        break;
    case 36:
        sprintf(g_5682fc, med_444c60("Triggers", "PLAYER_STARTUP_STRING"));
        break;
    case 37:
        sprintf(g_5682fc, med_444c60("Triggers", "PLAYER_HUDFLASH_STRING"),
                med_444c60("Hud", g_4ab520[a->xc].name), a->x10);
        break;
    case 38:
        sprintf(g_5682fc, med_444c60("Triggers", "PLAYER_CLEARINPUT_STRING"));
        break;
    case 39:
        if (a->xc)
            sprintf(g_5682fc, med_444c60("Triggers", "TMATETOGGLE_ON"));
        else
            sprintf(g_5682fc, med_444c60("Triggers", "TMATETOGGLE_OFF"));
        break;
    case 41:
        sprintf(g_5682fc, med_444c60("Triggers", "ATTACK_DISTANCE_TO"), a->x10);
        break;
    case 42:
        sprintf(g_5682fc, med_444c60("Triggers", "ENGAGE_DISTANCE_TO"), a->x10, a->x14);
        break;
    case 43:
        if (a->x10)
            sprintf(g_5682fc, med_444c60("Triggers", "INDESTRUCTABLE_ON"));
        else
            sprintf(g_5682fc, med_444c60("Triggers", "INDESTRUCTABLE_OFF"));
        break;
    case 31:
        sprintf(g_5682fc, med_444c60("Triggers", "FIND_AND_USE_SSN"), a->x10);
        break;
    case 45:
        if (a->x10)
            sprintf(g_5682fc, med_444c60("Triggers", "STARTFIRING_ON"));
        else
            sprintf(g_5682fc, med_444c60("Triggers", "STARTFIRING_OFF"));
        break;
    case 46:
        sprintf(g_5682fc, med_444c60("Triggers", "FIRING_ANGLE_TO"), a->x10);
        break;
    }
    return g_5682fc;
}

char g_568554[300];             /* 0x568554: the text of an action */

/* 0x4343b0: the text of an action (in g_568554). */
char *med_4343b0(MedAction *a)
{
    switch (a->type) {
    case 0:
        strcpy(g_568554, med_444c60("Triggers", "NULL"));
        break;
    case 1:
        if (a->x14 == -1)
            sprintf(g_568554, med_444c60("Triggers", "GROUP_REDIRECT_TO"), a->xc, a->x10);
        else
            sprintf(g_568554, med_444c60("Triggers", "GROUP_REDIRECT_TO_POINT"), a->xc, a->x10, a->x14);
        break;
    case 2:
        sprintf(g_568554, med_444c60("Triggers", "KILL_GROUP_X"), a->xc);
        break;
    case 3:
        sprintf(g_568554, med_444c60("Triggers", "CHANGE_GROUP"), a->xc, med_433ef0(a));
        break;
    case 4:
        sprintf(g_568554, med_444c60("Triggers", "VAPORIZE_GROUP_NUM"), a->xc);
        break;
    case 5:
        switch (a->sub) {
        case 0:
            sprintf(g_568554, med_444c60("Triggers", "MISVAR-NULL"));
            break;
        case 1:
            sprintf(g_568554, med_444c60("Triggers", "MISVAR_SET"), a->xc, a->x10);
            break;
        case 2:
            sprintf(g_568554, med_444c60("Triggers", "MISVAR_ADD"), a->xc, a->x10);
            break;
        case 3:
            sprintf(g_568554, med_444c60("Triggers", "MISVAR_SUB"), a->xc, a->x10);
            break;
        case 4:
            sprintf(g_568554, med_444c60("Triggers", "MISVAR_INC"), a->xc);
            break;
        case 5:
            sprintf(g_568554, med_444c60("Triggers", "MISVAR_DEC"), a->xc);
            break;
        }
        break;
    case 6:
        sprintf(g_568554, med_444c60("Triggers", "TEXT_MESSAGE"), a->xc);
        break;
    case 7:
        sprintf(g_568554, med_444c60("Triggers", "PLAY_WAV_FILE_LIST"),
                med_425ae0()->dlgs[g_849833c][a->xc].name,
                a->x10 == 1 ? med_444c60("Triggers", "PLAYS_AFTER_END") : "");
        break;
    case 8:
        strcpy(g_568554, med_444c60("Triggers", "BLUE_WIN"));
        break;
    case 9:
        strcpy(g_568554, med_444c60("Triggers", "RED_WIN"));
        break;
    case 10:
        strcpy(g_568554, med_444c60("Triggers", "GREEN_WIN"));
        break;
    case 11:
        sprintf(g_568554, med_444c60("Triggers", "SET_GROUP_TO_SPEED"), a->xc, a->x10);
        break;
    case 12:
        sprintf(g_568554, med_444c60("Triggers", "CHANGE_ALL_RED_IN_AREA"), a->xc, med_433ef0(a));
        break;
    case 13:
        sprintf(g_568554, med_444c60("Triggers", "CHANGE_ALL_BLUE_IN_AREA"), a->xc, med_433ef0(a));
        break;
    case 14:
        sprintf(g_568554, med_444c60("Triggers", "SUB_GOAL_NUM_WON"), a->xc,
                (g_38a25a0[g_849833c].winGoals & (1 << (a->xc - 1))) ? med_444c60("Triggers", "MISSION_CRITICAL") : "");
        break;
    case 15:
        sprintf(g_568554, med_444c60("Triggers", "SUB_GOAL_NUM_LOST"), a->xc,
                (g_38a25a0[g_849833c].loseGoals & (1 << (a->xc - 1))) ? med_444c60("Triggers", "MISSION_CRITICAL") : "");
        break;
    case 16:
        sprintf(g_568554, med_444c60("Triggers", "CHANGE_GTEAM_STRING"), a->xc);
        if (a->x10 == 0)
            strcat(g_568554, med_444c60("Colors", "GREEN"));
        else if (a->x10 == 1)
            strcat(g_568554, med_444c60("Colors", "BLUE"));
        else if (a->x10 == 2)
            strcat(g_568554, med_444c60("Colors", "RED"));
        break;
    case 17:
        sprintf(g_568554, med_444c60("Triggers", "CHANGE_GROUP_STRING"), a->xc, a->x10);
        break;
    case 18:
        sprintf(g_568554, med_444c60("Triggers", "GROUP_TELEPORT_STRING"), a->xc, a->x10);
        break;
    case 19:
        if (a->x14 == -1)
            sprintf(g_568554, med_444c60("Triggers", "SINGLE_REDIRECT_TO"), a->xc, a->x10);
        else
            sprintf(g_568554, med_444c60("Triggers", "SINGLE_REDIRECT_TO_POINT"), a->xc, a->x10, a->x14);
        break;
    case 20:
        sprintf(g_568554, med_444c60("Triggers", "KILL_SINGLE_X"), a->xc);
        break;
    case 21:
        sprintf(g_568554, med_444c60("Triggers", "CHANGE_SINGLE"), a->xc, med_433ef0(a));
        break;
    case 22:
        sprintf(g_568554, med_444c60("Triggers", "VAPORIZE_SINGLE_NUM"), a->xc);
        break;
    case 23:
        sprintf(g_568554, med_444c60("Triggers", "SET_SINGLE_TO_SPEED"), a->xc, a->x10);
        break;
    case 24:
        sprintf(g_568554, med_444c60("Triggers", "CHANGE_STEAM_STRING"), a->xc);
        if (a->x10 == 0)
            strcat(g_568554, med_444c60("Colors", "GREEN"));
        else if (a->x10 == 1)
            strcat(g_568554, med_444c60("Colors", "BLUE"));
        else if (a->x10 == 2)
            strcat(g_568554, med_444c60("Colors", "RED"));
        break;
    case 25:
        sprintf(g_568554, med_444c60("Triggers", "CHANGE_SINGLE_STRING"), a->xc, a->x10);
        break;
    case 26:
        sprintf(g_568554, med_444c60("Triggers", "SINGLE_TELEPORT_STRING"), a->xc, a->x10);
        break;
    case 27:
        sprintf(g_568554, med_444c60("Triggers", "PARTICLE_EFFECT_STRING"), a->xc);
        break;
    case 30:
        sprintf(g_568554, med_444c60("Triggers", "GROUP_OPEN_DOOR_STRING"), a->xc);
        break;
    case 31:
        sprintf(g_568554, med_444c60("Triggers", "GROUP_CLOSE_DOOR_STRING"), a->xc);
        break;
    case 32:
        sprintf(g_568554, med_444c60("Triggers", "GROUP_RESET_HASVISITED_TO"), a->xc);
        break;
    case 33:
        sprintf(g_568554, med_444c60("Triggers", "SINGLE_RESET_HASVISITED_TO"), a->xc);
        break;
    case 34:
        sprintf(g_568554, med_444c60("Triggers", "RESET_EVENT_TO"), a->xc);
        break;
    case 35:
        if (a->x10)
            sprintf(g_568554, med_444c60("Triggers", "SHOW_WIN_SUBGOAL_TO"), a->xc);
        else
            sprintf(g_568554, med_444c60("Triggers", "HIDE_WIN_SUBGOAL_TO"), a->xc);
        break;
    case 36:
        if (a->x10)
            sprintf(g_568554, med_444c60("Triggers", "SHOW_LOSE_SUBGOAL_TO"), a->xc);
        else
            sprintf(g_568554, med_444c60("Triggers", "HIDE_LOSE_SUBGOAL_TO"), a->xc);
        break;
    case 37:
        sprintf(g_568554, med_444c60("Triggers", "ATTACH_TO_EMPLACED_TO"), a->xc);
        break;
    case 38:
        sprintf(g_568554, med_444c60("Triggers", "SET_LIGHT_STATE_TO"), a->xc,
                med_444c60("Dialog Message", a->x10 ? "ON" : "OFF"));
        break;
    case 39:
        switch (a->sub) {
        case 0:
            sprintf(g_568554, med_444c60("Triggers", "TEAMMATE-NULL"));
            break;
        case 1:
            sprintf(g_568554, med_444c60("Triggers", "TEAMMATE_MEDIC_ASSIST"), a->x10, a->xc);
            break;
        case 2:
            sprintf(g_568554, med_444c60("Triggers", "TEAMMATE_EVACUATE_TT"), a->xc, a->x10);
            break;
        case 3:
            sprintf(g_568554, med_444c60("Triggers", "TEAMMATE_EVACUATE_AT"), a->xc, a->x10);
            break;
        }
        break;
    case 40:
        if (a->xc)
            sprintf(g_568554, med_444c60("Triggers", "SHOW_WAYPOINTS_TO"));
        else
            sprintf(g_568554, med_444c60("Triggers", "HIDE_WAYPOINTS_TO"));
        break;
    case 41:
        sprintf(g_568554, med_444c60("Triggers", "EXECUTE_WAC"));
        break;
    case 43:
        sprintf(g_568554, med_444c60("Triggers", "SSN_TARGET_SSN_EXC_STR"), a->xc, a->x10);
        break;
    case 42:
        sprintf(g_568554, med_444c60("Triggers", "SSN_TARGET_SSN_PRI_STR"), a->xc, a->x10);
        break;
    case 45:
        sprintf(g_568554, med_444c60("Triggers", "SSN_TARGET_GROUP_EXC_STR"), a->xc, a->x10);
        break;
    case 44:
        sprintf(g_568554, med_444c60("Triggers", "SSN_TARGET_GROUP_PRI_STR"), a->xc, a->x10);
        break;
    case 47:
        sprintf(g_568554, med_444c60("Triggers", "GROUP_TARGET_SSN_EXC_STR"), a->xc, a->x10);
        break;
    case 46:
        sprintf(g_568554, med_444c60("Triggers", "GROUP_TARGET_SSN_PRI_STR"), a->xc, a->x10);
        break;
    case 49:
        sprintf(g_568554, med_444c60("Triggers", "GROUP_TARGET_GROUP_EXC_STR"), a->xc, a->x10);
        break;
    case 48:
        sprintf(g_568554, med_444c60("Triggers", "GROUP_TARGET_GROUP_PRI_STR"), a->xc, a->x10);
        break;
    default:
        strcpy(g_568554, med_444c60("Triggers", "RESERVED2"));
        break;
    }
    return g_568554;
}

void med_43eae0(HWND combo, int value);    /* 0x43eae0: select the item of the value */

/* 0x434e90: fill the combo boxes of the parameters of an action. */
void med_434e90(HWND dlg, MedAction *a, FillFn *fill)
{
    HWND h0, h1, h2, h3;

    h0 = GetDlgItem(dlg, g_4ab4a0[4]);
    h1 = GetDlgItem(dlg, g_4ab4a0[5]);
    h2 = GetDlgItem(dlg, g_4ab4a0[6]);
    h3 = GetDlgItem(dlg, g_4ab4a0[7]);
    SendMessageA(h0, CB_RESETCONTENT, 0, 0);
    SendMessageA(h1, CB_RESETCONTENT, 0, 0);
    SendMessageA(h2, CB_RESETCONTENT, 0, 0);
    SendMessageA(h3, CB_RESETCONTENT, 0, 0);
    if (!fill[0]) {
        EnableWindow(h0, FALSE);
    } else {
        EnableWindow(h0, TRUE);
        fill[0](h0);
        med_43eae0(h0, a->xc);
    }
    if (!fill[1]) {
        EnableWindow(h1, FALSE);
    } else {
        EnableWindow(h1, TRUE);
        fill[1](h1);
        med_43eae0(h1, a->x10);
    }
    if (!fill[2]) {
        EnableWindow(h2, FALSE);
    } else {
        EnableWindow(h2, TRUE);
        fill[2](h2);
        med_43eae0(h2, a->x14);
    }
    if (!fill[3]) {
        EnableWindow(h3, FALSE);
    } else {
        EnableWindow(h3, TRUE);
        fill[3](h3);
        med_43eae0(h3, a->x18);
    }
}

/* 0x434fd0: fill the combo boxes of the parameters of a condition. */
/* near: retail reads c again from the stack for each block (ebx keeps h3);
   the same source as 0x434e90 (identical) gives other registers. */
void med_434fd0(HWND dlg, MedAction *c, FillFn *fill)
{
    HWND h0, h1, h2, h3;

    h0 = GetDlgItem(dlg, g_4ab480[4]);
    h1 = GetDlgItem(dlg, g_4ab480[5]);
    h2 = GetDlgItem(dlg, g_4ab480[6]);
    h3 = GetDlgItem(dlg, g_4ab480[7]);
    SendMessageA(h0, CB_RESETCONTENT, 0, 0);
    SendMessageA(h1, CB_RESETCONTENT, 0, 0);
    SendMessageA(h2, CB_RESETCONTENT, 0, 0);
    SendMessageA(h3, CB_RESETCONTENT, 0, 0);
    if (!fill[0]) {
        EnableWindow(h0, FALSE);
    } else {
        EnableWindow(h0, TRUE);
        fill[0](h0);
        med_43eae0(h0, c->xc);
    }
    if (!fill[1]) {
        EnableWindow(h1, FALSE);
    } else {
        EnableWindow(h1, TRUE);
        fill[1](h1);
        med_43eae0(h1, c->x10);
    }
    if (!fill[2]) {
        EnableWindow(h2, FALSE);
    } else {
        EnableWindow(h2, TRUE);
        fill[2](h2);
        med_43eae0(h2, c->x14);
    }
    if (!fill[3]) {
        EnableWindow(h3, FALSE);
    } else {
        EnableWindow(h3, TRUE);
        fill[3](h3);
        med_43eae0(h3, c->x18);
    }
}

void med_43d870(MedMap *m);                             /* 0x43d870: update the areas of the map */
char **med_48f290(void *texts, char *section, char *key);  /* 0x48f290 (C library copy): find a text */

/* 0x435120: the areas that have an area object. */
void med_435120(HWND combo)
{
    char buf[128];
    int i, idx;
    MedObj *o;

    med_43d870(&g_38a25a0[g_849833c]);
    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)med_444c60("Triggers", "NULL"));
    SendMessageA(combo, CB_SETITEMDATA, idx, 0);
    for (i = 0; i < g_38a25a0[g_849833c].numObjs; i++) {
        o = &g_38a25a0[g_849833c].objs[i];
        if (o->x0 == 0x177d && o->area > 0 && o->area < 100) {
            sprintf(buf, "%2i ", o->area);
            if (SendMessageA(combo, CB_FINDSTRING, 0, (LPARAM)buf) == -1) {
                sprintf(buf, "%2i - %s", o->area, g_38a25a0[g_849833c].areas[o->area].name);
                idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
                SendMessageA(combo, CB_SETITEMDATA, idx, o->area);
            }
        }
    }
}

/* 0x435270: off and on. */
void med_435270(HWND combo)
{
    char buf[12];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; i <= 1; i++) {
        sprintf(buf, "%i", i);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x4352d0: the mission variables. */
void med_4352d0(HWND combo)
{
    char buf[80];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; i < 256; i++) {
        sprintf(buf, "%i", i);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x435330: the events. */
void med_435330(HWND combo)
{
    char buf[128];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; i < 256; i++) {
        sprintf(buf, "(%i) %s", i, g_38a25a0[g_849833c].events[i].name);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x4353b0: the groups. */
void med_4353b0(HWND combo)
{
    char buf[128];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 1; i < 64; i++) {
        sprintf(buf, "%2i - %s", i, g_38a25a0[g_849833c].groups[i].name);
        idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
    idx = SendMessageA(combo, CB_INSERTSTRING, 0, (LPARAM)med_444c60("Triggers", "NULL"));
    SendMessageA(combo, CB_SETITEMDATA, idx, 0);
}

/* 0x435460: the values. */
void med_435460(HWND combo)
{
    char buf[12];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = -10000; i <= 10000; i++) {
        sprintf(buf, "%5d", i);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x4354c0: the persons. */
void med_4354c0(HWND combo)
{
    char buf[128];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    sprintf(buf, "%4i - %s", 0, med_444c60("Triggers", "NULL"));
    idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
    SendMessageA(combo, CB_SETITEMDATA, idx, 0);
    for (i = 0; i < g_38a25a0[g_849833c].numObjs; i++) {
        if (_stricmp(g_8c082c0[g_38a25a0[g_849833c].objs[i].def].name, "NULL")
            && g_38a25a0[g_849833c].objs[i].kind == 3) {
            sprintf(buf, "%4i - %s", g_38a25a0[g_849833c].objs[i].id,
                    g_8c082c0[g_38a25a0[g_849833c].objs[i].def].name);
            idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
            SendMessageA(combo, CB_SETITEMDATA, idx, g_38a25a0[g_849833c].objs[i].id);
        }
    }
}

/* 0x435620: the objects. */
void med_435620(HWND combo)
{
    char buf[128];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    sprintf(buf, "%4i - %s", 0, med_444c60("Triggers", "NULL"));
    idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
    SendMessageA(combo, CB_SETITEMDATA, idx, 0);
    for (i = 0; i < g_38a25a0[g_849833c].numObjs; i++) {
        if (_stricmp(g_8c082c0[g_38a25a0[g_849833c].objs[i].def].name, "NULL")) {
            sprintf(buf, "%4i - %s", g_38a25a0[g_849833c].objs[i].id,
                    g_8c082c0[g_38a25a0[g_849833c].objs[i].def].name);
            idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
            SendMessageA(combo, CB_SETITEMDATA, idx, g_38a25a0[g_849833c].objs[i].id);
        }
    }
}

/* 0x435780: the objects and the player. */
void med_435780(HWND combo)
{
    char buf[128];
    int idx;

    med_435620(combo);
    sprintf(buf, "%s", med_444c60("Triggers", "PLAYER"));
    idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
    SendMessageA(combo, CB_SETITEMDATA, idx, 10000);
}

/* 0x4357f0: add the vehicles. */
void med_4357f0(HWND combo)
{
    char buf[128];
    int i, idx;

    for (i = 0; i < g_38a25a0[g_849833c].numObjs; i++) {
        if (_stricmp(g_8c082c0[g_38a25a0[g_849833c].objs[i].def].name, "NULL")
            && g_38a25a0[g_849833c].objs[i].kind == 4
            && g_38a25a0[g_849833c].objs[i].x0 != 0x1775
            && g_38a25a0[g_849833c].objs[i].x0 != 0x177d) {
            sprintf(buf, "%4i - %s", g_38a25a0[g_849833c].objs[i].id,
                    g_8c082c0[g_38a25a0[g_849833c].objs[i].def].name);
            idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
            SendMessageA(combo, CB_SETITEMDATA, idx, g_38a25a0[g_849833c].objs[i].id);
        }
    }
}

/* 0x435920: the objects, the player and the vehicles. */
void med_435920(HWND combo)
{
    char buf[128];
    int idx;

    med_435620(combo);
    sprintf(buf, "%s", med_444c60("Triggers", "PLAYER"));
    idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
    SendMessageA(combo, CB_SETITEMDATA, idx, 10000);
    med_4357f0(combo);
}

/* 0x435990: the angles. */
void med_435990(HWND combo)
{
    char buf[12];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; i >= -359; i--) {
        sprintf(buf, "%d", i);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x4359f0: the numbers 0..999. */
void med_4359f0(HWND combo)
{
    char buf[12];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; i <= 999; i++) {
        sprintf(buf, "%d", i);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x435a50: the numbers of units. */
void med_435a50(HWND combo)
{
    char buf[12];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; i <= 128; i++) {
        sprintf(buf, "%d", i);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x435ab0: the numbers of hits. */
void med_435ab0(HWND combo)
{
    char buf[12];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; i <= 5000; i++) {
        sprintf(buf, "%d", i);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x435b10: the percents. Retail bug: it sets the data of the item that
   CB_RESETCONTENT returns (0) before there is an item. */
void med_435b10(HWND combo)
{
    char buf[12];
    int i, idx;

    idx = SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    SendMessageA(combo, CB_SETITEMDATA, idx, 0);
    for (i = 0; i <= 100; i++) {
        sprintf(buf, "%d", i);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x435b80: the win conditions. */
void med_435b80(HWND combo)
{
    char key[32];
    char buf[128];
    char **t;
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 1; i <= 8; i++) {
        sprintf(key, "STRWINCOND%.3d", g_38a25a0[g_849833c].winConds[i - 1]);
        if (g_38a25a0[g_849833c].winConds[i - 1] != -1) {
            t = med_48f290(med_425ae0()->texts[g_849833c], "WinConditions", key);
            if (t && *t)
                sprintf(buf, "%d - %s", i, *t);
            else
                sprintf(buf, "%d - %s", i, "[undefined]");
        } else {
            sprintf(buf, "%d - %s", i, med_444c60("Triggers", "NULL"));
        }
        idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x435ca0: the lose conditions. */
void med_435ca0(HWND combo)
{
    char key[32];
    char buf[128];
    char **t;
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 1; i <= 8; i++) {
        sprintf(key, "STRLOSECOND%.3d", g_38a25a0[g_849833c].loseConds[i - 1]);
        if (g_38a25a0[g_849833c].loseConds[i - 1] != -1) {
            t = med_48f290(med_425ae0()->texts[g_849833c], "LoseConditions", key);
            if (t && *t)
                sprintf(buf, "%d - %s", i, *t);
            else
                sprintf(buf, "%d - %s", i, "[undefined]");
        } else {
            sprintf(buf, "%d - %s", i, med_444c60("Triggers", "NULL"));
        }
        idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x435dc0: the persons (the teammates). */
void med_435dc0(HWND combo)
{
    char buf[128];
    int i, idx;
    MedObj *o;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)med_444c60("Triggers", "000_NULL"));
    SendMessageA(combo, CB_SETITEMDATA, idx, 0);
    for (i = 0; i < g_38a25a0[g_849833c].numObjs; i++) {
        o = &g_38a25a0[g_849833c].objs[i];
        if (_stricmp(g_8c082c0[o->def].name, "NULL") && o->kind == 3) {
            sprintf(buf, "%.3i - %s", o->id, g_8c082c0[o->def].name);
            idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
            SendMessageA(combo, CB_SETITEMDATA, idx, o->id);
        }
    }
}

/* 0x435f00: the teams. */
void med_435f00(HWND combo)
{
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; g_4ab4c0[i].name; i++) {
        idx = SendMessageA(combo, CB_ADDSTRING, g_4ab4c0[i].id, (LPARAM)med_444c60("Teams", g_4ab4c0[i].name));
        SendMessageA(combo, CB_SETITEMDATA, idx, g_4ab4c0[i].id);
    }
}

/* 0x435f60: the teleport targets. */
void med_435f60(HWND combo)
{
    char buf[128];
    int i, idx;
    MedObj *o;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_38a25a0[g_849833c].numObjs; i++) {
        o = &g_38a25a0[g_849833c].objs[i];
        if (o->x0 == 0x17c8 && o->area > 0 && o->area < 100) {
            sprintf(buf, "%2i ", o->area);
            if (SendMessageA(combo, CB_FINDSTRING, 0, (LPARAM)buf) == -1) {
                sprintf(buf, med_444c60("Triggers", "TARGET_SSN"), o->area, o->id);
                idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
                SendMessageA(combo, CB_SETITEMDATA, idx, o->area);
            }
        }
    }
}

/* 0x436080: the waypoint lists. */
void med_436080(HWND combo)
{
    char buf[128];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)med_444c60("Triggers", "NULL"));
    SendMessageA(combo, CB_SETITEMDATA, idx, 0);
    for (i = 1; i < 128; i++) {
        sprintf(buf, "%2i - %s", i, g_38a25a0[g_849833c].wplists[i].name);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x436130: the waypoints. */
void med_436130(HWND combo)
{
    char buf[12];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)med_444c60("Triggers", "NULL"));
    SendMessageA(combo, CB_SETITEMDATA, idx, -1);
    for (i = 0; i < 32; i++) {
        sprintf(buf, "%i", i);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x4361b0: the waypoints and the nearest. */
void med_4361b0(HWND combo)
{
    char buf[12];
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)med_444c60("Triggers", "NEAREST"));
    SendMessageA(combo, CB_SETITEMDATA, idx, -1);
    for (i = 0; i < 32; i++) {
        sprintf(buf, "%i", i);
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x436230: the AI states. */
void med_436230(HWND combo)
{
    int i, idx;

    i = 0;
    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (; g_4ab5d8[i].name; i++) {
        idx = SendMessageA(combo, CB_INSERTSTRING, i, (LPARAM)med_444c60("Fsm", g_4ab5d8[i].name));
        SendMessageA(combo, CB_SETITEMDATA, idx, g_4ab5d8[i].id);
    }
}

/* 0x436290: the skills. */
void med_436290(HWND combo)
{
    int i, idx;

    i = 0;
    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (; g_4ab5a8[i].name; i++) {
        idx = SendMessageA(combo, CB_INSERTSTRING, i, (LPARAM)med_444c60("Fsm", g_4ab5a8[i].name));
        SendMessageA(combo, CB_SETITEMDATA, idx, g_4ab5a8[i].id);
    }
}

/* 0x4362f0: the play types of an animation. */
void med_4362f0(HWND combo)
{
    int i, idx;

    i = 0;
    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (; g_4ab608[i].name; i++) {
        idx = SendMessageA(combo, CB_INSERTSTRING, i, (LPARAM)med_444c60("Fsm", g_4ab608[i].name));
        SendMessageA(combo, CB_SETITEMDATA, idx, g_4ab608[i].id);
    }
}

/* 0x436350: the wave lists. */
void med_436350(HWND combo)
{
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; i < 128; i++) {
        idx = SendMessageA(combo, CB_INSERTSTRING, -1,
                           (LPARAM)med_425ae0()->dlgs[g_849833c][i].name);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x4363b0: the times of an animation (16.16 seconds). */
void med_4363b0(HWND combo)
{
    char buf[256];
    int s, f, t, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (s = 0; s < 5; s++) {
        for (f = 0; f < 256; f++) {
            t = (s << 16) + (f << 8);
            sprintf(buf, "%2.4f seconds", (double)((float)t * (1.0f / 65536.0f)));
            idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)buf);
            SendMessageA(combo, CB_SETITEMDATA, idx, t);
        }
    }
}

/* 0x436450: the HUD items. */
void med_436450(HWND combo)
{
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 0; g_4ab520[i].name; i++) {
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)med_444c60("Hud", g_4ab520[i].name));
        SendMessageA(combo, CB_SETITEMDATA, idx, g_4ab520[i].id);
    }
}

/* A field of a map that has no name in MedMap yet. */
#define MAPF(m, off, t) (*(t *)((char *)(m) + (off)))

/* A file that med_444060 finds. */
typedef struct MedFind {
    int x0;
    int x4;
    int x8;
    char *name;                 /* 0xc */
} MedFind;

MedFind **med_444060(char *pattern);                    /* 0x444060: find the files */
void med_444f70(char *path, char *ext);                 /* 0x444f70: set the extension */
int med_48fd40(char *path);                             /* 0x48fd40 (C library copy) */
void med_444ff0(char *path, void (*fn)(void), int key); /* 0x444ff0: read a file */
void med_43ee50(void);                                  /* 0x43ee50 */
void med_43e960(MedMap *m);                             /* 0x43e960 */
void med_425470(int x);                                 /* 0x425470 (e07) */
void *med_48f1f0(char *path);                           /* 0x48f1f0 (C library copy): load the texts */
extern char g_4bd950[];                                 /* 0x4bd950 */

int g_5686b0;                   /* 0x5686b0: 1 when the warning was shown */

/* 0x436680: make an empty map. */
void med_436680(MedMap *m)
{
    TCITEMA item;
    char buf[256];
    MedFind **t;
    MedFind *f;
    void *p;
    int i;

    memset(m, 0, sizeof(MedMap));
    if (!m->groups[2].name[0])
        strcpy(m->groups[2].name, med_444c60("Players", "BLUEPLAYERS"));
    if (!m->groups[3].name[0])
        strcpy(m->groups[3].name, med_444c60("Players", "REDPLAYERS"));
    med_43e960(m);
    strcpy((char *)m + 0x18e7760, med_444c60("Waypoints", "GOTO_SSN"));
    strcpy((char *)m + 0x18e7d6c, med_444c60("Waypoints", "GOTO_GROUP"));
    strcpy((char *)m + 0x18e8378, med_444c60("Waypoints", "GOTO_PLAYER"));
    if (m == &g_38a25a0[g_849833c]) {
        t = med_444060("*.env");
        if (t && (f = *t) != 0 && f->name) {
            f->name[strlen(f->name) - 4] = 0;
            strcpy((char *)m + 0x194fa38, f->name);
            strcpy(buf, (char *)m + 0x194fa38);
            med_444f70(buf, "env");
            MAPF(m, 0x194fa68, char) = g_4bd950[0];
            if (med_48fd40(buf))
                med_444ff0(buf, med_43ee50, 0x2a5a8ead);
        }
        strcpy((char *)m + 0x194fa48, med_444c60("Dialog Message", "DEFAULT"));
        med_425470(med_425ae0()->x76cb78[g_849833c]);
        med_425ae0()->x76cb78[g_849833c] = 0;
        med_425ae0()->x758688[g_849833c] = 3;
        med_425ae0()->x76cbac[g_849833c][0] = 0;
        med_425ae0()->x76cbac[g_849833c + 2][0] = 0;
        item.mask = TCIF_TEXT;
        item.iImage = -1;
        item.pszText = "Tiler";
        SendMessageA(med_425ae0()->x7581a0, TCM_SETITEMA, 2, (LPARAM)&item);
        p = med_48f1f0("medmssn.bin");
        med_425ae0()->texts[g_849833c] = p;
        if (!p && !g_5686b0) {
            MessageBoxA(med_425ae0()->hwnd, "Warning: Unable to load default waypoint bin file", 0, 0);
            g_5686b0 = 1;
        }
        MAPF(m, 0xa0, char) = 0;
    }
    MAPF(m, 0x194fab8, int) = 0;
    MAPF(m, 0x194faa8, int) = 0;
    MAPF(m, 0x194faac, int) = 0;
    MAPF(m, 0x194fab0, int) = 0;
    MAPF(m, 0x194fab4, int) = 0;
    strcpy((char *)m + 0x1f4, "WPN_CAR15AUTO");
    strcpy((char *)m + 0x234, "WPN_M9Berreta");
    strcpy((char *)m + 0x274, "WPN_CLAYMORE");
    for (i = 0; i < 128; i++)
        MAPF(m, 0x2b4 + i * 4, int) = 1;
    MAPF(m, 0x1951ec0, int) = 10;
    MAPF(m, 0x1951ebc, int) = 3;
    MAPF(m, 0x1951ec4, float) = 0.5f;
}

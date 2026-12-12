/*
 * trigtext.c: the texts of the triggers. For a condition or an action of a
 * trigger, the functions give the labels of its parameters and the
 * functions that fill the combo boxes of the parameters.
 *
 * The file starts at 0x4312a0 (a new run of strings and tables at
 * 0x4ab480). The strings of the fill functions (0x434e90..0x4364b0) and
 * of 0x436680 continue the same run, thus they are in this file. The
 * memory functions 0x4364b0 and 0x4365f0 (medmem.c) use no strings; they
 * can be in this file too. 0x436aa0 saves the mission as a binary
 * mission file (.bms); retail inlines two selection functions of
 * mission.c into it, thus the original file of 0x436680 and 0x436aa0 was
 * probably the start of mission.c (which keeps /Ob2).
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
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
/* near: cases 6 and 7 of the type use other registers for n and sub
   (retail: n in edx in case 6, n before sub in case 7). Tried: case 6
   after case 7 (case 7 then matches, case 6 does not), return in case 6. */
void med_4312a0(char **label, FillFn *fill, int type, int sub, int *n)
{
    label[0] = label[1] = label[2] = label[3] = textbin_Find("Triggers", "NULL");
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
            label[0] = textbin_Find("Triggers", "GROUP1");
            fill[0] = med_4353b0;
            label[1] = textbin_Find("Triggers", "GROUP2");
            fill[1] = med_4353b0;
            break;
        case 3:
        case 4:
        case 5:
        case 9:
        case 14:
            label[0] = textbin_Find("Triggers", "GROUP1");
            fill[0] = med_4353b0;
            break;
        case 7:
            label[0] = textbin_Find("Triggers", "GROUP1");
            fill[0] = med_4353b0;
            label[1] = textbin_Find("Triggers", "WAYPOINT_LIST");
            fill[1] = med_436080;
            label[2] = textbin_Find("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_436130;
            break;
        case 6:
        case 12:
            label[0] = textbin_Find("Triggers", "GROUP1");
            fill[0] = med_4353b0;
            label[1] = textbin_Find("Triggers", "NUM_UNITS");
            fill[1] = med_435a50;
            break;
        case 10:
            label[0] = textbin_Find("Triggers", "GROUP");
            fill[0] = med_4353b0;
            label[1] = textbin_Find("Triggers", "AREA");
            fill[1] = med_435120;
            break;
        case 11:
            label[0] = textbin_Find("Triggers", "GROUP");
            fill[0] = med_4353b0;
            label[1] = textbin_Find("Triggers", "ITEM_GROUP");
            fill[1] = med_4353b0;
            break;
        case 15:
        case 16:
        case 17:
            label[0] = textbin_Find("Triggers", "GROUP1");
            fill[0] = med_4353b0;
            label[1] = textbin_Find("Triggers", "SINGLE2");
            fill[1] = med_435620;
            break;
        }
        break;
    case 2:
        *n = 1;
        switch (sub) {
        case 3:
        case 14:
            label[0] = textbin_Find("Triggers", "SINGLE1");
            fill[0] = med_435620;
            break;
        case 4:
        case 5:
        case 9:
            label[0] = textbin_Find("Triggers", "SINGLE1");
            fill[0] = med_435780;
            break;
        case 7:
            label[0] = textbin_Find("Triggers", "SINGLE1");
            fill[0] = med_435780;
            label[1] = textbin_Find("Triggers", "WAYPOINT_LIST");
            fill[1] = med_436080;
            label[2] = textbin_Find("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_436130;
            break;
        case 6:
        case 12:
            label[0] = textbin_Find("Triggers", "SINGLE1");
            fill[0] = med_435780;
            label[1] = textbin_Find("Triggers", "NUM_HITS");
            fill[1] = med_435ab0;
            break;
        case 10:
            label[0] = textbin_Find("Triggers", "SINGLE");
            fill[0] = med_435780;
            label[1] = textbin_Find("Triggers", "AREA");
            fill[1] = med_435120;
            break;
        case 11:
            label[0] = textbin_Find("Triggers", "SINGLE");
            fill[0] = med_435780;
            label[1] = textbin_Find("Triggers", "ITEM_GROUP");
            fill[1] = med_4353b0;
            break;
        case 15:
        case 16:
        case 17:
            label[0] = textbin_Find("Triggers", "SINGLE1");
            fill[0] = med_435780;
            label[1] = textbin_Find("Triggers", "SINGLE2");
            fill[1] = med_435780;
            break;
        case 1:
        case 2:
        case 13:
            label[0] = textbin_Find("Triggers", "SINGLE1");
            fill[0] = med_435620;
            label[1] = textbin_Find("Triggers", "GROUP2");
            fill[1] = med_4353b0;
            break;
        }
        break;
    case 3:
        *n = 0;
        label[0] = textbin_Find("Triggers", "EVENT_NUMBER_STRING");
        fill[0] = med_435330;
        break;
    case 4:
        *n = 1;
        if (sub > 0 && sub <= 5) {
            label[0] = textbin_Find("Triggers", "VARIABLE_NUMBER_STRING");
            fill[0] = med_4352d0;
            label[1] = textbin_Find("Triggers", "VALUE");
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
            label[0] = textbin_Find("Triggers", "WAV_LIST_NUMBER");
            fill[0] = med_436350;
            break;
        case 0x24:
            label[0] = textbin_Find("Triggers", "TIME_SEC");
            fill[0] = med_4359f0;
            break;
        case 0x25:
            label[0] = textbin_Find("Triggers", "AREA");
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

    s = textbin_Find("Triggers", "NULL");
    *fill = 0;
    switch (type) {
    case 2:
        if (sub == 0) {
            s = textbin_Find("Triggers", "GUARD_BIT");
            *fill = med_435270;
        }
        break;
    case 8:
        if (sub == 0) {
            s = textbin_Find("Triggers", "ACCURACY_100");
            *fill = med_435b10;
        }
        break;
    case 15:
        if (sub == 0) {
            s = textbin_Find("Triggers", "BLIND_BIT");
            *fill = med_435270;
        }
        break;
    case 16:
        if (sub == 0) {
            s = textbin_Find("Triggers", "BERSERK_BIT");
            *fill = med_435270;
        }
        break;
    case 17:
        if (sub == 0) {
            s = textbin_Find("Triggers", "CLIMBER_BIT");
            *fill = med_435270;
        }
        break;
    case 21:
        if (sub == 0) {
            s = textbin_Find("Triggers", "COWARD_BIT");
            *fill = med_435270;
        }
        break;
    case 26:
    case 27:
        if (sub == 0) {
            s = textbin_Find("Triggers", "SKILL");
            *fill = med_436290;
        }
        break;
    case 28:
        if (sub == 0) {
            s = textbin_Find("Triggers", "AISTATE");
            *fill = med_436230;
        }
        break;
    case 29:
    case 30:
        if (sub == 0) {
            s = textbin_Find("Triggers", "SPEEDKMH");
            *fill = med_4359f0;
        }
        break;
    case 31:
    case 44:
        if (sub == 0) {
            s = textbin_Find("Triggers", "TARGETSSN");
            *fill = med_435780;
        }
        break;
    case 34:
        switch (sub) {
        case 0:
            s = textbin_Find("Triggers", "ANIMNUM");
            *fill = med_4359f0;
            break;
        case 1:
            s = textbin_Find("Triggers", "ANIMPLAYTYPE");
            *fill = med_4362f0;
            break;
        case 2:
            s = textbin_Find("Triggers", "ANIMTIME");
            *fill = med_4363b0;
            break;
        }
        break;
    case 37:
        switch (sub) {
        case 0:
            s = textbin_Find("Triggers", "HUDITEM");
            *fill = med_436450;
            break;
        case 1:
            s = textbin_Find("Triggers", "TICKS");
            *fill = med_4359f0;
            break;
        }
        break;
    case 39:
        if (sub == 0) {
            s = textbin_Find("Triggers", "TMATESTATUS");
            *fill = med_435270;
        }
        break;
    case 40:
        if (sub == 0) {
            s = textbin_Find("Triggers", "AINODEPATH_BIT");
            *fill = med_435270;
        }
        break;
    case 41:
        if (sub == 0) {
            s = textbin_Find("Triggers", "ATTACKDISTANCE_VALUE");
            *fill = med_4359f0;
        }
        break;
    case 42:
        switch (sub) {
        case 0:
            s = textbin_Find("Triggers", "ENGAGEDISTANCE_MINVALUE");
            *fill = med_4359f0;
            break;
        case 1:
            s = textbin_Find("Triggers", "ENGAGEDISTANCE_MAXVALUE");
            *fill = med_4359f0;
            break;
        }
        break;
    case 43:
        if (sub == 0) {
            s = textbin_Find("Triggers", "INDESTRUCTABLE_BIT");
            *fill = med_435270;
        }
        break;
    case 45:
        if (sub == 0) {
            s = textbin_Find("Triggers", "STARTFIRING_BIT");
            *fill = med_435270;
        }
        break;
    case 46:
        if (sub == 0) {
            s = textbin_Find("Triggers", "FIRING_ANGLE");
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
    label[0] = label[1] = label[2] = label[3] = textbin_Find("Triggers", "NULL");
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
        label[0] = textbin_Find("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = textbin_Find("Triggers", "WAYPOINT_LIST");
        fill[1] = med_436080;
        label[2] = textbin_Find("Triggers", "WAYPOINT_NUMBER");
        if (act->x10 < 125) {
            label[2] = textbin_Find("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_4361b0;
        } else if (act->x10 == 125) {
            label[2] = textbin_Find("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_435620;
        }
        break;
    case 2:
        *n = 0;
        label[0] = textbin_Find("Triggers", "GROUP");
        fill[0] = med_4353b0;
        break;
    case 3:
        *n = 1;
        label[0] = textbin_Find("Triggers", "GROUP");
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
            label[0] = textbin_Find("Triggers", "MISSION_VARIABLE");
            fill[0] = med_4352d0;
            label[1] = textbin_Find("Triggers", "VALUE");
            fill[1] = med_435460;
            break;
        case 4:
        case 5:
            label[0] = textbin_Find("Triggers", "MISSION_VARIABLE");
            fill[0] = med_4352d0;
            break;
        }
        break;
    case 6:
        *n = 0;
        label[0] = textbin_Find("Triggers", "TEXT_ID");
        fill[0] = med_4359f0;
        break;
    case 7:
        *n = 0;
        label[0] = textbin_Find("Triggers", "WAV_LIST_NUMBER");
        fill[0] = med_436350;
        label[1] = textbin_Find("Triggers", "PLAY_AFTER_END");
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
        label[0] = textbin_Find("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = textbin_Find("Triggers", "VELOCITY_KPH");
        fill[1] = med_435b10;
        break;
    case 12:
    case 13:
        *n = 1;
        label[0] = textbin_Find("Triggers", "AREA_ID");
        fill[0] = med_435120;
        label[1] = med_431760(act->sub, &fill[1], 0);
        label[2] = med_431760(act->sub, &fill[2], 1);
        label[3] = med_431760(act->sub, &fill[3], 2);
        break;
    case 14:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SUB_GOAL_NUMBER");
        fill[0] = med_435b80;
        break;
    case 15:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SUB_GOAL_NUMBER");
        fill[0] = med_435ca0;
        break;
    case 16:
        *n = 0;
        label[0] = textbin_Find("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = textbin_Find("Triggers", "TEAM");
        fill[1] = med_435f00;
        break;
    case 18:
        *n = 0;
        label[0] = textbin_Find("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = textbin_Find("Triggers", "TELEPORT_TARGET_NUM");
        fill[1] = med_435f60;
        break;
    case 19:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SINGLE");
        fill[0] = med_435620;
        label[1] = textbin_Find("Triggers", "WAYPOINT_LIST");
        fill[1] = med_436080;
        if (act->x10 < 125) {
            label[2] = textbin_Find("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_4361b0;
        } else if (act->x10 == 125) {
            label[2] = textbin_Find("Triggers", "WAYPOINT_NUMBER");
            fill[2] = med_435620;
        }
        break;
    case 20:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SINGLE");
        fill[0] = med_435780;
        break;
    case 21:
        *n = 1;
        label[0] = textbin_Find("Triggers", "SINGLE");
        fill[0] = med_435780;
        label[1] = med_431760(act->sub, &fill[1], 0);
        label[2] = med_431760(act->sub, &fill[2], 1);
        label[3] = med_431760(act->sub, &fill[3], 2);
        break;
    case 22:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SINGLE");
        fill[0] = med_435920;
        break;
    case 23:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SINGLE");
        fill[0] = med_435620;
        label[1] = textbin_Find("Triggers", "VELOCITY_KPH");
        fill[1] = med_435b10;
        break;
    case 24:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SINGLE");
        fill[0] = med_435620;
        label[1] = textbin_Find("Triggers", "TEAM");
        fill[1] = med_435f00;
        break;
    case 25:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SINGLE");
        fill[0] = med_435620;
        label[1] = textbin_Find("Triggers", "GROUP");
        fill[1] = med_4353b0;
        break;
    case 26:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SINGLE");
        fill[0] = med_435920;
        label[1] = textbin_Find("Triggers", "TELEPORT_TARGET_NUM");
        fill[1] = med_435f60;
        break;
    case 27:
        *n = 0;
        label[0] = textbin_Find("Triggers", "TELEPORT_TARGET_NUM");
        fill[0] = med_435f60;
        break;
    case 30:
        *n = 0;
        label[0] = textbin_Find("Triggers", "GROUP");
        fill[0] = med_4353b0;
        break;
    case 4:
    case 31:
        *n = 0;
        label[0] = textbin_Find("Triggers", "GROUP");
        fill[0] = med_4353b0;
        break;
    case 32:
        *n = 0;
        label[0] = textbin_Find("Triggers", "GROUP");
        fill[0] = med_4353b0;
        break;
    case 33:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SINGLE");
        fill[0] = med_435620;
        break;
    case 34:
        *n = 0;
        label[0] = textbin_Find("Triggers", "EVENT_NUMBER_STRING");
        fill[0] = med_435330;
        break;
    case 35:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SUB_GOAL_NUMBER");
        fill[0] = med_435b80;
        label[1] = textbin_Find("Triggers", "VARIABLE_STATUS");
        fill[1] = med_435270;
        break;
    case 36:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SUB_GOAL_NUMBER");
        fill[0] = med_435ca0;
        label[1] = textbin_Find("Triggers", "VARIABLE_STATUS");
        fill[1] = med_435270;
        break;
    case 37:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SINGLE");
        fill[0] = med_435620;
        break;
    case 38:
        *n = 0;
        label[0] = textbin_Find("Triggers", "VARIABLE_NUMBER_STRING");
        fill[0] = med_4359f0;
        label[1] = textbin_Find("Triggers", "VARIABLE_STATUS");
        fill[1] = med_435270;
        break;
    case 39:
        *n = 1;
        switch (act->sub) {
        case 1:
        case 2:
            label[0] = textbin_Find("Triggers", "TEAMMATES");
            fill[0] = med_435dc0;
            label[1] = textbin_Find("Triggers", "TELEPORT_TARGET_NUM");
            fill[1] = med_435f60;
            break;
        case 3:
            label[0] = textbin_Find("Triggers", "TEAMMATES");
            fill[0] = med_435dc0;
            label[1] = textbin_Find("Triggers", "AREA");
            fill[1] = med_435120;
            break;
        }
        break;
    case 40:
        *n = 0;
        label[0] = textbin_Find("Triggers", "SHOW_WAYPOINTS");
        fill[0] = med_435270;
        break;
    case 42:
    case 43:
        *n = 0;
        label[0] = textbin_Find("Triggers", "PERSON");
        fill[0] = med_4354c0;
        label[1] = textbin_Find("Triggers", "SINGLE");
        fill[1] = med_435780;
        break;
    case 44:
    case 45:
        *n = 0;
        label[0] = textbin_Find("Triggers", "PERSON");
        fill[0] = med_4354c0;
        label[1] = textbin_Find("Triggers", "GROUP");
        fill[1] = med_4353b0;
        break;
    case 46:
    case 47:
        *n = 0;
        label[0] = textbin_Find("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = textbin_Find("Triggers", "SINGLE");
        fill[1] = med_435780;
        break;
    case 17:
    case 48:
    case 49:
        *n = 0;
        label[0] = textbin_Find("Triggers", "GROUP");
        fill[0] = med_4353b0;
        label[1] = textbin_Find("Triggers", "GROUP");
        fill[1] = med_4353b0;
        break;
    }
}

/* 0x4323e0 */
char *med_4323e0(int type)
{
    switch (type) {
    case 0:
        return textbin_Find("Triggers", "NULL");
    case 1:
        return textbin_Find("Triggers", "GROUP");
    case 2:
        return textbin_Find("Triggers", "SINGLE");
    case 3:
        return textbin_Find("Triggers", "EVENT");
    case 4:
        return textbin_Find("Triggers", "MISSION_VARIABLE");
    case 5:
        return textbin_Find("Triggers", "SECOND_TIME");
    case 6:
        return textbin_Find("Triggers", "TEAMMATES");
    case 7:
        return textbin_Find("Triggers", "PLAYER");
    }
    return textbin_Find("Triggers", "UNKNOWN");
}

/* 0x4324c0 */
char *med_4324c0(int type)
{
    switch (type) {
    case 0:
        return textbin_Find("Triggers", "NULL");
    case 1:
        return textbin_Find("Triggers", "REDIRECT_GROUP_TO");
    case 2:
        return textbin_Find("Triggers", "KILL_GROUP");
    case 3:
        return textbin_Find("Triggers", "CHANGE_GROUP_AI");
    case 4:
        return textbin_Find("Triggers", "VAPORIZE_GROUP");
    case 5:
        return textbin_Find("Triggers", "MISVAR_CHANGE");
    case 6:
        return textbin_Find("Triggers", "OUTPUT_TEXT");
    case 7:
        return textbin_Find("Triggers", "PLAY_WAVLIST");
    case 8:
        return textbin_Find("Triggers", "BLUE_WIN");
    case 9:
        return textbin_Find("Triggers", "RED_WIN");
    case 10:
        return textbin_Find("Triggers", "GREEN_WIN");
    case 11:
        return textbin_Find("Triggers", "GROUP_VELOCITY");
    case 12:
        return textbin_Find("Triggers", "AREA_AI_RED");
    case 13:
        return textbin_Find("Triggers", "AREA_AI_BLUE");
    case 14:
        return textbin_Find("Triggers", "SUB_GOAL_WON");
    case 15:
        return textbin_Find("Triggers", "SUB_GOAL_LOST");
    case 16:
        return textbin_Find("Triggers", "CHANGE_GTEAM_ACTION");
    case 17:
        return textbin_Find("Triggers", "CHANGE_GROUP_ACTION");
    case 18:
        return textbin_Find("Triggers", "GROUP_TELEPORT_ACTION");
    case 19:
        return textbin_Find("Triggers", "REDIRECT_SINGLE_TO");
    case 20:
        return textbin_Find("Triggers", "KILL_SINGLE");
    case 21:
        return textbin_Find("Triggers", "CHANGE_SINGLE_AI");
    case 22:
        return textbin_Find("Triggers", "VAPORIZE_SINGLE");
    case 23:
        return textbin_Find("Triggers", "SINGLE_VELOCITY");
    case 24:
        return textbin_Find("Triggers", "CHANGE_STEAM_ACTION");
    case 25:
        return textbin_Find("Triggers", "SINGLE_CHANGE_GROUP");
    case 26:
        return textbin_Find("Triggers", "SINGLE_TELEPORT_ACTION");
    case 27:
        return textbin_Find("Triggers", "PARTICLE_EFFECT_ACTION");
    case 30:
        return textbin_Find("Triggers", "GROUP_OPEN_DOOR_ACTION");
    case 31:
        return textbin_Find("Triggers", "GROUP_CLOSE_DOOR_ACTION");
    case 32:
        return textbin_Find("Triggers", "GROUP_RESET_HASVISITED");
    case 33:
        return textbin_Find("Triggers", "SINGLE_RESET_HASVISITED");
    case 34:
        return textbin_Find("Triggers", "RESET_EVENT");
    case 35:
        return textbin_Find("Triggers", "SHOW_WIN_SUBGOAL");
    case 36:
        return textbin_Find("Triggers", "SHOW_LOSE_SUBGOAL");
    case 37:
        return textbin_Find("Triggers", "ATTACH_TO_EMPLACED");
    case 38:
        return textbin_Find("Triggers", "SET_LIGHT_STATE");
    case 39:
        return textbin_Find("Triggers", "TEAMMATES");
    case 40:
        return textbin_Find("Triggers", "SHOW_WAYPOINTS");
    case 41:
        return textbin_Find("Triggers", "EXECUTE_WAC");
    case 43:
        return textbin_Find("Triggers", "SSN_TARGET_SSN_EXC");
    case 42:
        return textbin_Find("Triggers", "SSN_TARGET_SSN_PRI");
    case 45:
        return textbin_Find("Triggers", "SSN_TARGET_GROUP_EXC");
    case 44:
        return textbin_Find("Triggers", "SSN_TARGET_GROUP_PRI");
    case 47:
        return textbin_Find("Triggers", "GROUP_TARGET_SSN_EXC");
    case 46:
        return textbin_Find("Triggers", "GROUP_TARGET_SSN_PRI");
    case 49:
        return textbin_Find("Triggers", "GROUP_TARGET_GROUP_EXC");
    case 48:
        return textbin_Find("Triggers", "GROUP_TARGET_GROUP_PRI");
    }
    return textbin_Find("Triggers", "UNKNOWN");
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
            return textbin_Find("Triggers", "GUARDER");
        case 5:
            return textbin_Find("Triggers", "RED_ALERT");
        case 22:
            return textbin_Find("Triggers", "YELLOW_ALERT");
        case 6:
            return textbin_Find("Triggers", "GREEN_ALERT");
        case 8:
            return textbin_Find("Triggers", "ACCURACY");
        case 15:
            return textbin_Find("Triggers", "BLIND");
        case 16:
            return textbin_Find("Triggers", "BERSERK");
        case 21:
            return textbin_Find("Triggers", "COWARD");
        case 44:
            return textbin_Find("Triggers", "TARGETSSN");
        case 29:
            return textbin_Find("Triggers", "COMBATSPEED");
        case 30:
            return textbin_Find("Triggers", "PATROLSPEED");
        case 41:
            return textbin_Find("Triggers", "ATTACKDISTANCE");
        case 42:
            return textbin_Find("Triggers", "ENGAGEDISTANCE");
        case 43:
            return textbin_Find("Triggers", "INDESTRUCTABLE");
        case 45:
            return textbin_Find("Triggers", "STARTFIRING");
        case 46:
            return textbin_Find("Triggers", "FIRING_ANGLE");
        case 17:
            return textbin_Find("Triggers", "CLIMBER");
        case 26:
            return textbin_Find("Triggers", "DRIVESKILL");
        case 27:
            return textbin_Find("Triggers", "AIMSKILL");
        case 34:
            return textbin_Find("Triggers", "PLAYPARTANIM");
        case 28:
            return textbin_Find("Triggers", "AISETSTATE");
        case 40:
            return textbin_Find("Triggers", "AINODEPATH");
        case 32:
            return textbin_Find("Triggers", "AIUSEWPZ");
        case 33:
            return textbin_Find("Triggers", "AICLEARWPZ");
        case 31:
            return textbin_Find("Triggers", "FIND_AND_USE");
        case 0:
            return textbin_Find("Triggers", "NULL");
        }
        return textbin_Find("Triggers", "UNKNOWN");
    case 5:
        switch (sub) {
        case 1:
            return textbin_Find("Triggers", "SET_VARIABLE");
        case 2:
            return textbin_Find("Triggers", "ADD_VARIABLE");
        case 3:
            return textbin_Find("Triggers", "SUB_VARIABLE");
        case 4:
            return textbin_Find("Triggers", "INCREMENT_VARIABLE");
        case 5:
            return textbin_Find("Triggers", "DECREMENT_VARIABLE");
        case 0:
            return textbin_Find("Triggers", "NULL");
        }
        return textbin_Find("Triggers", "UNKNOWN");
    case 39:
        switch (sub) {
        case 1:
            return textbin_Find("Triggers", "TEAMMATE_CALL_MEDIC");
        case 2:
            return textbin_Find("Triggers", "TEAMMATE_CALL_EVAC_TT");
        case 3:
            return textbin_Find("Triggers", "TEAMMATE_CALL_EVAC_AT");
        case 0:
            return textbin_Find("Triggers", "NULL");
        }
        return textbin_Find("Triggers", "UNKNOWN");
    case 0:
        return textbin_Find("Triggers", "NULL");
    }
    if (sub == 0)
        return textbin_Find("Triggers", "NULL");
    return textbin_Find("Triggers", "UNKNOWN");
}

/* 0x432d40 */
char *med_432d40(int type, int sub)
{
    switch (type) {
    case 1:
        switch (sub) {
        case 4:
            return textbin_Find("Triggers", "ALL_DESTROYED");
        case 5:
            return textbin_Find("Triggers", "ANY_ALIVE");
        case 9:
            return textbin_Find("Triggers", "ALL_INTACT");
        case 6:
            return textbin_Find("Triggers", "LOST_X_UNITS");
        case 12:
            return textbin_Find("Triggers", "HAS_X_UNITS");
        case 3:
            return textbin_Find("Triggers", "CONDITION_RED");
        case 14:
            return textbin_Find("Triggers", "CONDITION_YELLOW");
        case 7:
            return textbin_Find("Triggers", "REACHED_WAYPOINT");
        case 10:
            return textbin_Find("Triggers", "AREA_TRIGGER");
        case 11:
            return textbin_Find("Triggers", "HOLDS_ITEM");
        case 16:
            return textbin_Find("Triggers", "SAW_SINGLE");
        case 15:
            return textbin_Find("Triggers", "TARGETED_SINGLE");
        case 17:
            return textbin_Find("Triggers", "SHOT_SINGLE");
        case 2:
            return textbin_Find("Triggers", "TARGETED_GROUP");
        case 1:
            return textbin_Find("Triggers", "SAW_GROUP");
        case 13:
            return textbin_Find("Triggers", "SHOT_GROUP");
        case 0:
            return textbin_Find("Triggers", "NULL");
        }
        return textbin_Find("Triggers", "UNKNOWN");
    case 2:
        switch (sub) {
        case 3:
            return textbin_Find("Triggers", "CONDITION_RED");
        case 14:
            return textbin_Find("Triggers", "CONDITION_YELLOW");
        case 4:
            return textbin_Find("Triggers", "DEAD");
        case 5:
            return textbin_Find("Triggers", "ALIVE");
        case 7:
            return textbin_Find("Triggers", "REACHED_WAYPOINT");
        case 9:
            return textbin_Find("Triggers", "FULL_HP");
        case 6:
            return textbin_Find("Triggers", "LOST_X_HP");
        case 10:
            return textbin_Find("Triggers", "AREA_TRIGGER");
        case 11:
            return textbin_Find("Triggers", "HOLDS_ITEM");
        case 12:
            return textbin_Find("Triggers", "HAS_X_HP");
        case 16:
            return textbin_Find("Triggers", "SAW_SINGLE");
        case 15:
            return textbin_Find("Triggers", "TARGETED_SINGLE");
        case 17:
            return textbin_Find("Triggers", "SHOT_SINGLE");
        case 2:
            return textbin_Find("Triggers", "TARGETED_GROUP");
        case 1:
            return textbin_Find("Triggers", "SAW_GROUP");
        case 13:
            return textbin_Find("Triggers", "SHOT_GROUP");
        case 0:
            return textbin_Find("Triggers", "NULL");
        }
        return textbin_Find("Triggers", "UNKNOWN");
    case 4:
        switch (sub) {
        case 1:
            return textbin_Find("Triggers", "EQUALS");
        case 2:
            return textbin_Find("Triggers", "LESS_THAN");
        case 3:
            return textbin_Find("Triggers", "GREATER_THAN");
        case 4:
            return textbin_Find("Triggers", "LESS_THAN_EQUAL");
        case 5:
            return textbin_Find("Triggers", "GREATER_THAN_EQUAL");
        case 0:
            return textbin_Find("Triggers", "NULL");
        }
        return textbin_Find("Triggers", "UNKNOWN");
    case 6:
        switch (sub) {
        case 1:
            return textbin_Find("Triggers", "TEAMMATE_ENABLED");
        case 2:
            return textbin_Find("Triggers", "TEAMMATE_MEDIC");
        case 3:
            return textbin_Find("Triggers", "TEAMMATE_EVAC");
        case 0:
            return textbin_Find("Triggers", "NULL");
        }
        return textbin_Find("Triggers", "UNKNOWN");
    case 7:
        switch (sub) {
        case 18:
            return textbin_Find("Triggers", "PLAYER_BERSERK_TEST");
        case 19:
            return textbin_Find("Triggers", "PLAYER_1STPERSON_TEST");
        case 20:
            return textbin_Find("Triggers", "PLAYER_3RDPERSON_TEST");
        case 21:
            return textbin_Find("Triggers", "PLAYER_COCKPITVIEW_TEST");
        case 34:
            return textbin_Find("Triggers", "PLAYER_DLGDONE_TEST");
        case 35:
            return textbin_Find("Triggers", "PLAYER_DLGFINISHED_TEST");
        case 36:
            return textbin_Find("Triggers", "PLAYER_AWOL_TEST");
        case 37:
            return textbin_Find("Triggers", "PLAYER_SATCHEL_TEST");
        case 0:
            return textbin_Find("Triggers", "NULL");
        }
        return textbin_Find("Triggers", "UNKNOWN");
    case 0:
    case 3:
    case 5:
        return textbin_Find("Triggers", "NULL");
    }
    if (sub == 0)
        return textbin_Find("Triggers", "NULL");
    return textbin_Find("Triggers", "UNKNOWN");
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
char *med_4331e0(MedCond *c, int nologic)
{
    if (c->type == 0) {
        strcpy(g_568428, textbin_Find("Triggers", "NULL"));
    } else if (c->type == 1) {
        switch (c->sub) {
        case 0:
            sprintf(g_568428, textbin_Find("Triggers", "GROUP-NULL"));
            break;
        case 1:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_NOT_SEES_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_SEES_GROUP"), c->xc, c->x10);
            break;
        case 2:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_NOT_TARGETED_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_TARGETED_GROUP"), c->xc, c->x10);
            break;
        case 13:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_NOT_SHOT_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_SHOT_GROUP"), c->xc, c->x10);
            break;
        case 3:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_NOT_AT_RED_ALERT"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_AT_RED_ALERT"), c->xc);
            break;
        case 14:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_NOT_AT_YELLOW_ALERT"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_AT_YELLOW_ALERT"), c->xc);
            break;
        case 4:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_NOT_DESTROYED"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_DESTROYED"), c->xc);
            break;
        case 5:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_NOT_ALIVE"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_ALIVE"), c->xc);
            break;
        case 7:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_NOT_AT_WAYPOINT"), c->xc, c->x10, c->x14);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_AT_WAYPOINT"), c->xc, c->x10, c->x14);
            break;
        case 9:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_NOT_INTACT"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_INTACT"), c->xc);
            break;
        case 6:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_NOT_LOST_MORE_UNITS"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_LOST_MORE_UNITS"), c->xc, c->x10);
            break;
        case 10:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_IS_NOT_WITHIN_AREA"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_IS_WITHIN_AREA"), c->xc, c->x10);
            break;
        case 11:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_NOT_HOLDING_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HOLDING_GROUP"), c->xc, c->x10);
            break;
        case 12:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_LESS_THAN"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_MORE_UNITS"), c->xc, c->x10);
            break;
        case 16:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_NOT_SEES_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_SEES_SINGLE"), c->xc, c->x10);
            break;
        case 15:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_NOT_TARGETED_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_TARGETED_SINGLE"), c->xc, c->x10);
            break;
        case 17:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_NOT_SHOT_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_SHOT_SINGLE"), c->xc, c->x10);
            break;
        }
    } else if (c->type == 2) {
        switch (c->sub) {
        case 0:
            sprintf(g_568428, textbin_Find("Triggers", "GROUP-NULL"));
            break;
        case 3:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_NOT_AT_RED_ALERT"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_AT_RED_ALERT"), c->xc);
            break;
        case 14:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_NOT_AT_YELLOW_ALERT"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_AT_YELLOW_ALERT"), c->xc);
            break;
        case 4:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_NOT_DESTROYED"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_DESTROYED"), c->xc);
            break;
        case 5:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_NOT_ALIVE"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_ALIVE"), c->xc);
            break;
        case 7:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_NOT_AT_WAYPOINT"), c->xc, c->x10, c->x14);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_AT_WAYPOINT"), c->xc, c->x10, c->x14);
            break;
        case 9:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_NOT_INTACT"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_INTACT"), c->xc);
            break;
        case 6:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_HAS_NOT_LOST_MORE_UNITS"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_HAS_LOST_MORE_UNITS"), c->xc, c->x10);
            break;
        case 10:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_IS_NOT_WITHIN_AREA"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_IS_WITHIN_AREA"), c->xc, c->x10);
            break;
        case 11:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_NOT_HOLDING_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_HOLDING_GROUP"), c->xc, c->x10);
            break;
        case 12:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_LESS_THAN"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_HAS_MORE_UNITS"), c->xc, c->x10);
            break;
        case 16:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_NOT_SEES_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_SEES_SINGLE"), c->xc, c->x10);
            break;
        case 15:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_HAS_NOT_TARGETED_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_HAS_TARGETED_SINGLE"), c->xc, c->x10);
            break;
        case 17:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_NOT_SHOT_SINGLE"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "GROUP_HAS_SHOT_SINGLE"), c->xc, c->x10);
            break;
        case 1:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_NOT_SEES_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_SEES_GROUP"), c->xc, c->x10);
            break;
        case 2:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_HAS_NOT_TARGETED_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_HAS_TARGETED_GROUP"), c->xc, c->x10);
            break;
        case 13:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_HAS_NOT_SHOT_GROUP"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "SINGLE_HAS_SHOT_GROUP"), c->xc, c->x10);
            break;
        }
    } else if (c->type == 3) {
        if (c->flags & 1)
            sprintf(g_568428, textbin_Find("Triggers", "EVENT_NOT_TRIGGERED"), c->xc);
        else
            sprintf(g_568428, textbin_Find("Triggers", "EVENT_TRIGGERED"), c->xc);
    } else if (c->type == 4) {
        switch (c->sub) {
        case 0:
            sprintf(g_568428, textbin_Find("Triggers", "MISVAR-NULL"));
            break;
        case 1:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "MISVAR_IS_NOT_EQUAL"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "MISVAR_IS_EQUAL"), c->xc, c->x10);
            break;
        case 2:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "MISVAR_IS_GTE"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "MISVAR_IS_LT"), c->xc, c->x10);
            break;
        case 3:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "MISVAR_IS_LTE"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "MISVAR_IS_GT"), c->xc, c->x10);
            break;
        case 4:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "MISVAR_IS_GT"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "MISVAR_IS_LTE"), c->xc, c->x10);
            break;
        case 5:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "MISVAR_IS_LT"), c->xc, c->x10);
            else
                sprintf(g_568428, textbin_Find("Triggers", "MISVAR_IS_GTE"), c->xc, c->x10);
            break;
        }
    } else if (c->type == 5) {
        if (c->flags & 1)
            sprintf(g_568428, textbin_Find("Triggers", "NOT_SECOND_TIME_THROUGH"));
        else
            sprintf(g_568428, textbin_Find("Triggers", "SECOND_TIME_THROUGH"));
    } else if (c->type == 6) {
        switch (c->sub) {
        case 0:
            sprintf(g_568428, textbin_Find("Triggers", "TEAMMATE-NULL"));
            break;
        case 1:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "TEAMMATE_IS_DISABLED"));
            else
                sprintf(g_568428, textbin_Find("Triggers", "TEAMMATE_IS_ENABLED"));
            break;
        case 2:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "TEAMMATE_MEDIC_ASSISTING_NOT"));
            else
                sprintf(g_568428, textbin_Find("Triggers", "TEAMMATE_MEDIC_ASSISTING"));
            break;
        case 3:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "TEAMMATE_EVACUATING_NOT"));
            else
                sprintf(g_568428, textbin_Find("Triggers", "TEAMMATE_EVACUATING"));
            break;
        }
    } else if (c->type == 7) {
        switch (c->sub) {
        case 0:
            sprintf(g_568428, textbin_Find("Triggers", "PLAYER-NULL"));
            break;
        case 18:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_BERSERK_NOT"));
            else
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_BERSERK"));
            break;
        case 19:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_1STPERSON_NOT"));
            else
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_1STPERSON"));
            break;
        case 20:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_3RDPERSON_NOT"));
            else
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_3RDPERSON"));
            break;
        case 21:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_COCKPITVIEW_NOT"));
            else
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_COCKPITVIEW"));
            break;
        case 34:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_DLGDONE_NOT"), GetMed()->dlgs[g_849833c][c->xc].name);
            else
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_DLGDONE"), GetMed()->dlgs[g_849833c][c->xc].name);
            break;
        case 35:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_DLGFINISHED_NOT"), GetMed()->dlgs[g_849833c][c->xc].name);
            else
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_DLGFINISHED"), GetMed()->dlgs[g_849833c][c->xc].name);
            break;
        case 36:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_AWOL_NOT"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_AWOL"), c->xc);
            break;
        case 37:
            if (c->flags & 1)
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_SATCHEL_NOT"), c->xc);
            else
                sprintf(g_568428, textbin_Find("Triggers", "PLAYER_SATCHEL"), c->xc);
            break;
        }
    } else {
        strcpy(g_568428, "???");
    }
    if (!nologic) {
        int flags = c->flags;
        char *p = g_568428 + strlen(g_568428);

        if (flags & 2)
            sprintf(p, textbin_Find("Trigger Logic", "OR"));
        else if (flags & 4)
            sprintf(p, textbin_Find("Trigger Logic", "XOR"));
        else
            sprintf(p, textbin_Find("Trigger Logic", "AND"));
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
        sprintf(g_5682fc, textbin_Find("Triggers", "NULL"));
        break;
    case 2:
        if (a->x10)
            sprintf(g_5682fc, textbin_Find("Triggers", "GUARD_ON"));
        else
            sprintf(g_5682fc, textbin_Find("Triggers", "GUARD_OFF"));
        break;
    case 5:
        sprintf(g_5682fc, textbin_Find("Triggers", "TO_RED_ALERT"));
        break;
    case 22:
        sprintf(g_5682fc, textbin_Find("Triggers", "TO_YELLOW_ALERT"));
        break;
    case 6:
        sprintf(g_5682fc, textbin_Find("Triggers", "TO_GREEN_ALERT"));
        break;
    case 8:
        sprintf(g_5682fc, textbin_Find("Triggers", "ACCURACY_TO"), a->x10);
        break;
    case 15:
        if (a->x10)
            sprintf(g_5682fc, textbin_Find("Triggers", "BLIND_ON"));
        else
            sprintf(g_5682fc, textbin_Find("Triggers", "BLIND_OFF"));
        break;
    case 16:
        if (a->x10)
            sprintf(g_5682fc, textbin_Find("Triggers", "BERSERK_ON"));
        else
            sprintf(g_5682fc, textbin_Find("Triggers", "BERSERK_OFF"));
        break;
    case 17:
        if (a->x10)
            sprintf(g_5682fc, textbin_Find("Triggers", "CLIMBER_ON"));
        else
            sprintf(g_5682fc, textbin_Find("Triggers", "CLIMBER_OFF"));
        break;
    case 21:
        if (a->x10)
            sprintf(g_5682fc, textbin_Find("Triggers", "COWARD_ON"));
        else
            sprintf(g_5682fc, textbin_Find("Triggers", "COWARD_OFF"));
        break;
    case 26:
        sprintf(g_5682fc, textbin_Find("Triggers", "AIDRIVESKILL_TO"),
                textbin_Find("Fsm", g_4ab5a8[FindName(g_4ab5a8, a->x10)].name));
        break;
    case 27:
        sprintf(g_5682fc, textbin_Find("Triggers", "AIAIMSKILL_TO"),
                textbin_Find("Fsm", g_4ab5a8[FindName(g_4ab5a8, a->x10)].name));
        break;
    case 28:
        sprintf(g_5682fc, textbin_Find("Triggers", "AISTATE_TO"),
                textbin_Find("Fsm", g_4ab5d8[FindName(g_4ab5d8, a->x10)].name));
        break;
    case 29:
        sprintf(g_5682fc, textbin_Find("Triggers", "AICOMBAT_TO"), a->x10);
        break;
    case 30:
        sprintf(g_5682fc, textbin_Find("Triggers", "AIPATROL_TO"), a->x10);
        break;
    case 44:
        sprintf(g_5682fc, textbin_Find("Triggers", "AITARGET_TO"), a->x10);
        break;
    case 32:
        sprintf(g_5682fc, textbin_Find("Triggers", "AIUSEWPZ_TO"));
        break;
    case 33:
        sprintf(g_5682fc, textbin_Find("Triggers", "AICLEARWPZ_TO"));
        break;
    case 34: {
        int i = FindName(g_4ab608, a->x14);
        int t;

        if (a->x14 && (t = a->x18) != 0)
            sprintf(g_5682fc, textbin_Find("Triggers", "PLAYPARTANIM_TO_S"),
                    textbin_Find("Fsm", g_4ab608[i].name), a->x10, (double)((float)t * (1.0f / 65536.0f)));
        else
            sprintf(g_5682fc, textbin_Find("Triggers", "PLAYPARTANIM_TO"),
                    textbin_Find("Fsm", g_4ab608[i].name), a->x10);
        break;
    }
    case 40:
        if (a->x10)
            sprintf(g_5682fc, textbin_Find("Triggers", "AINODEPATH_ON"));
        else
            sprintf(g_5682fc, textbin_Find("Triggers", "AINODEPATH_OFF"));
        break;
    case 36:
        sprintf(g_5682fc, textbin_Find("Triggers", "PLAYER_STARTUP_STRING"));
        break;
    case 37:
        sprintf(g_5682fc, textbin_Find("Triggers", "PLAYER_HUDFLASH_STRING"),
                textbin_Find("Hud", g_4ab520[a->xc].name), a->x10);
        break;
    case 38:
        sprintf(g_5682fc, textbin_Find("Triggers", "PLAYER_CLEARINPUT_STRING"));
        break;
    case 39:
        if (a->xc)
            sprintf(g_5682fc, textbin_Find("Triggers", "TMATETOGGLE_ON"));
        else
            sprintf(g_5682fc, textbin_Find("Triggers", "TMATETOGGLE_OFF"));
        break;
    case 41:
        sprintf(g_5682fc, textbin_Find("Triggers", "ATTACK_DISTANCE_TO"), a->x10);
        break;
    case 42:
        sprintf(g_5682fc, textbin_Find("Triggers", "ENGAGE_DISTANCE_TO"), a->x10, a->x14);
        break;
    case 43:
        if (a->x10)
            sprintf(g_5682fc, textbin_Find("Triggers", "INDESTRUCTABLE_ON"));
        else
            sprintf(g_5682fc, textbin_Find("Triggers", "INDESTRUCTABLE_OFF"));
        break;
    case 31:
        sprintf(g_5682fc, textbin_Find("Triggers", "FIND_AND_USE_SSN"), a->x10);
        break;
    case 45:
        if (a->x10)
            sprintf(g_5682fc, textbin_Find("Triggers", "STARTFIRING_ON"));
        else
            sprintf(g_5682fc, textbin_Find("Triggers", "STARTFIRING_OFF"));
        break;
    case 46:
        sprintf(g_5682fc, textbin_Find("Triggers", "FIRING_ANGLE_TO"), a->x10);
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
        strcpy(g_568554, textbin_Find("Triggers", "NULL"));
        break;
    case 1:
        if (a->x14 == -1)
            sprintf(g_568554, textbin_Find("Triggers", "GROUP_REDIRECT_TO"), a->xc, a->x10);
        else
            sprintf(g_568554, textbin_Find("Triggers", "GROUP_REDIRECT_TO_POINT"), a->xc, a->x10, a->x14);
        break;
    case 2:
        sprintf(g_568554, textbin_Find("Triggers", "KILL_GROUP_X"), a->xc);
        break;
    case 3:
        sprintf(g_568554, textbin_Find("Triggers", "CHANGE_GROUP"), a->xc, med_433ef0(a));
        break;
    case 4:
        sprintf(g_568554, textbin_Find("Triggers", "VAPORIZE_GROUP_NUM"), a->xc);
        break;
    case 5:
        switch (a->sub) {
        case 0:
            sprintf(g_568554, textbin_Find("Triggers", "MISVAR-NULL"));
            break;
        case 1:
            sprintf(g_568554, textbin_Find("Triggers", "MISVAR_SET"), a->xc, a->x10);
            break;
        case 2:
            sprintf(g_568554, textbin_Find("Triggers", "MISVAR_ADD"), a->xc, a->x10);
            break;
        case 3:
            sprintf(g_568554, textbin_Find("Triggers", "MISVAR_SUB"), a->xc, a->x10);
            break;
        case 4:
            sprintf(g_568554, textbin_Find("Triggers", "MISVAR_INC"), a->xc);
            break;
        case 5:
            sprintf(g_568554, textbin_Find("Triggers", "MISVAR_DEC"), a->xc);
            break;
        }
        break;
    case 6:
        sprintf(g_568554, textbin_Find("Triggers", "TEXT_MESSAGE"), a->xc);
        break;
    case 7:
        sprintf(g_568554, textbin_Find("Triggers", "PLAY_WAV_FILE_LIST"),
                GetMed()->dlgs[g_849833c][a->xc].name,
                a->x10 == 1 ? textbin_Find("Triggers", "PLAYS_AFTER_END") : "");
        break;
    case 8:
        strcpy(g_568554, textbin_Find("Triggers", "BLUE_WIN"));
        break;
    case 9:
        strcpy(g_568554, textbin_Find("Triggers", "RED_WIN"));
        break;
    case 10:
        strcpy(g_568554, textbin_Find("Triggers", "GREEN_WIN"));
        break;
    case 11:
        sprintf(g_568554, textbin_Find("Triggers", "SET_GROUP_TO_SPEED"), a->xc, a->x10);
        break;
    case 12:
        sprintf(g_568554, textbin_Find("Triggers", "CHANGE_ALL_RED_IN_AREA"), a->xc, med_433ef0(a));
        break;
    case 13:
        sprintf(g_568554, textbin_Find("Triggers", "CHANGE_ALL_BLUE_IN_AREA"), a->xc, med_433ef0(a));
        break;
    case 14:
        sprintf(g_568554, textbin_Find("Triggers", "SUB_GOAL_NUM_WON"), a->xc,
                (g_38a25a0[g_849833c].winGoals & (1 << (a->xc - 1))) ? textbin_Find("Triggers", "MISSION_CRITICAL") : "");
        break;
    case 15:
        sprintf(g_568554, textbin_Find("Triggers", "SUB_GOAL_NUM_LOST"), a->xc,
                (g_38a25a0[g_849833c].loseGoals & (1 << (a->xc - 1))) ? textbin_Find("Triggers", "MISSION_CRITICAL") : "");
        break;
    case 16:
        sprintf(g_568554, textbin_Find("Triggers", "CHANGE_GTEAM_STRING"), a->xc);
        if (a->x10 == 0)
            strcat(g_568554, textbin_Find("Colors", "GREEN"));
        else if (a->x10 == 1)
            strcat(g_568554, textbin_Find("Colors", "BLUE"));
        else if (a->x10 == 2)
            strcat(g_568554, textbin_Find("Colors", "RED"));
        break;
    case 17:
        sprintf(g_568554, textbin_Find("Triggers", "CHANGE_GROUP_STRING"), a->xc, a->x10);
        break;
    case 18:
        sprintf(g_568554, textbin_Find("Triggers", "GROUP_TELEPORT_STRING"), a->xc, a->x10);
        break;
    case 19:
        if (a->x14 == -1)
            sprintf(g_568554, textbin_Find("Triggers", "SINGLE_REDIRECT_TO"), a->xc, a->x10);
        else
            sprintf(g_568554, textbin_Find("Triggers", "SINGLE_REDIRECT_TO_POINT"), a->xc, a->x10, a->x14);
        break;
    case 20:
        sprintf(g_568554, textbin_Find("Triggers", "KILL_SINGLE_X"), a->xc);
        break;
    case 21:
        sprintf(g_568554, textbin_Find("Triggers", "CHANGE_SINGLE"), a->xc, med_433ef0(a));
        break;
    case 22:
        sprintf(g_568554, textbin_Find("Triggers", "VAPORIZE_SINGLE_NUM"), a->xc);
        break;
    case 23:
        sprintf(g_568554, textbin_Find("Triggers", "SET_SINGLE_TO_SPEED"), a->xc, a->x10);
        break;
    case 24:
        sprintf(g_568554, textbin_Find("Triggers", "CHANGE_STEAM_STRING"), a->xc);
        if (a->x10 == 0)
            strcat(g_568554, textbin_Find("Colors", "GREEN"));
        else if (a->x10 == 1)
            strcat(g_568554, textbin_Find("Colors", "BLUE"));
        else if (a->x10 == 2)
            strcat(g_568554, textbin_Find("Colors", "RED"));
        break;
    case 25:
        sprintf(g_568554, textbin_Find("Triggers", "CHANGE_SINGLE_STRING"), a->xc, a->x10);
        break;
    case 26:
        sprintf(g_568554, textbin_Find("Triggers", "SINGLE_TELEPORT_STRING"), a->xc, a->x10);
        break;
    case 27:
        sprintf(g_568554, textbin_Find("Triggers", "PARTICLE_EFFECT_STRING"), a->xc);
        break;
    case 30:
        sprintf(g_568554, textbin_Find("Triggers", "GROUP_OPEN_DOOR_STRING"), a->xc);
        break;
    case 31:
        sprintf(g_568554, textbin_Find("Triggers", "GROUP_CLOSE_DOOR_STRING"), a->xc);
        break;
    case 32:
        sprintf(g_568554, textbin_Find("Triggers", "GROUP_RESET_HASVISITED_TO"), a->xc);
        break;
    case 33:
        sprintf(g_568554, textbin_Find("Triggers", "SINGLE_RESET_HASVISITED_TO"), a->xc);
        break;
    case 34:
        sprintf(g_568554, textbin_Find("Triggers", "RESET_EVENT_TO"), a->xc);
        break;
    case 35:
        if (a->x10)
            sprintf(g_568554, textbin_Find("Triggers", "SHOW_WIN_SUBGOAL_TO"), a->xc);
        else
            sprintf(g_568554, textbin_Find("Triggers", "HIDE_WIN_SUBGOAL_TO"), a->xc);
        break;
    case 36:
        if (a->x10)
            sprintf(g_568554, textbin_Find("Triggers", "SHOW_LOSE_SUBGOAL_TO"), a->xc);
        else
            sprintf(g_568554, textbin_Find("Triggers", "HIDE_LOSE_SUBGOAL_TO"), a->xc);
        break;
    case 37:
        sprintf(g_568554, textbin_Find("Triggers", "ATTACH_TO_EMPLACED_TO"), a->xc);
        break;
    case 38:
        sprintf(g_568554, textbin_Find("Triggers", "SET_LIGHT_STATE_TO"), a->xc,
                textbin_Find("Dialog Message", a->x10 ? "ON" : "OFF"));
        break;
    case 39:
        switch (a->sub) {
        case 0:
            sprintf(g_568554, textbin_Find("Triggers", "TEAMMATE-NULL"));
            break;
        case 1:
            sprintf(g_568554, textbin_Find("Triggers", "TEAMMATE_MEDIC_ASSIST"), a->x10, a->xc);
            break;
        case 2:
            sprintf(g_568554, textbin_Find("Triggers", "TEAMMATE_EVACUATE_TT"), a->xc, a->x10);
            break;
        case 3:
            sprintf(g_568554, textbin_Find("Triggers", "TEAMMATE_EVACUATE_AT"), a->xc, a->x10);
            break;
        }
        break;
    case 40:
        if (a->xc)
            sprintf(g_568554, textbin_Find("Triggers", "SHOW_WAYPOINTS_TO"));
        else
            sprintf(g_568554, textbin_Find("Triggers", "HIDE_WAYPOINTS_TO"));
        break;
    case 41:
        sprintf(g_568554, textbin_Find("Triggers", "EXECUTE_WAC"));
        break;
    case 43:
        sprintf(g_568554, textbin_Find("Triggers", "SSN_TARGET_SSN_EXC_STR"), a->xc, a->x10);
        break;
    case 42:
        sprintf(g_568554, textbin_Find("Triggers", "SSN_TARGET_SSN_PRI_STR"), a->xc, a->x10);
        break;
    case 45:
        sprintf(g_568554, textbin_Find("Triggers", "SSN_TARGET_GROUP_EXC_STR"), a->xc, a->x10);
        break;
    case 44:
        sprintf(g_568554, textbin_Find("Triggers", "SSN_TARGET_GROUP_PRI_STR"), a->xc, a->x10);
        break;
    case 47:
        sprintf(g_568554, textbin_Find("Triggers", "GROUP_TARGET_SSN_EXC_STR"), a->xc, a->x10);
        break;
    case 46:
        sprintf(g_568554, textbin_Find("Triggers", "GROUP_TARGET_SSN_PRI_STR"), a->xc, a->x10);
        break;
    case 49:
        sprintf(g_568554, textbin_Find("Triggers", "GROUP_TARGET_GROUP_EXC_STR"), a->xc, a->x10);
        break;
    case 48:
        sprintf(g_568554, textbin_Find("Triggers", "GROUP_TARGET_GROUP_PRI_STR"), a->xc, a->x10);
        break;
    default:
        strcpy(g_568554, textbin_Find("Triggers", "RESERVED2"));
        break;
    }
    return g_568554;
}

void SelectComboData(HWND combo, int value);    /* 0x43eae0: select the item of the value */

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
        SelectComboData(h0, a->xc);
    }
    if (!fill[1]) {
        EnableWindow(h1, FALSE);
    } else {
        EnableWindow(h1, TRUE);
        fill[1](h1);
        SelectComboData(h1, a->x10);
    }
    if (!fill[2]) {
        EnableWindow(h2, FALSE);
    } else {
        EnableWindow(h2, TRUE);
        fill[2](h2);
        SelectComboData(h2, a->x14);
    }
    if (!fill[3]) {
        EnableWindow(h3, FALSE);
    } else {
        EnableWindow(h3, TRUE);
        fill[3](h3);
        SelectComboData(h3, a->x18);
    }
}

/* 0x434fd0: fill the combo boxes of the parameters of a condition. */
/* Retail bug: the last block selects the value of the fourth parameter in
   the first combo box (h0), not in h3 (docs/RETAIL_BUGS.md). */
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
        SelectComboData(h0, c->xc);
    }
    if (!fill[1]) {
        EnableWindow(h1, FALSE);
    } else {
        EnableWindow(h1, TRUE);
        fill[1](h1);
        SelectComboData(h1, c->x10);
    }
    if (!fill[2]) {
        EnableWindow(h2, FALSE);
    } else {
        EnableWindow(h2, TRUE);
        fill[2](h2);
        SelectComboData(h2, c->x14);
    }
    if (!fill[3]) {
        EnableWindow(h3, FALSE);
    } else {
        EnableWindow(h3, TRUE);
        fill[3](h3);
        SelectComboData(h0, c->x18);
    }
}

void MedBuildAreas(MedMap *m);                             /* 0x43d870: update the areas of the map */
char **text_Find(void *texts, char *section, char *key);  /* 0x48f290 (C library copy): find a text */

/* 0x435120: the areas that have an area object. */
void med_435120(HWND combo)
{
    char buf[128];
    int i, idx;
    MedObj *o;

    MedBuildAreas(&g_38a25a0[g_849833c]);
    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)textbin_Find("Triggers", "NULL"));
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
    idx = SendMessageA(combo, CB_INSERTSTRING, 0, (LPARAM)textbin_Find("Triggers", "NULL"));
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
    sprintf(buf, "%4i - %s", 0, textbin_Find("Triggers", "NULL"));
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
    sprintf(buf, "%4i - %s", 0, textbin_Find("Triggers", "NULL"));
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
    sprintf(buf, "%s", textbin_Find("Triggers", "PLAYER"));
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
    sprintf(buf, "%s", textbin_Find("Triggers", "PLAYER"));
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
            t = text_Find(GetMed()->texts[g_849833c], "WinConditions", key);
            if (t && *t)
                sprintf(buf, "%d - %s", i, *t);
            else
                sprintf(buf, "%d - %s", i, "[undefined]");
        } else {
            sprintf(buf, "%d - %s", i, textbin_Find("Triggers", "NULL"));
        }
        idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)buf);
        SendMessageA(combo, CB_SETITEMDATA, idx, i);
    }
}

/* 0x435ca0: the lose conditions. */
void med_435ca0(HWND combo)
{
    char key[32];
    char buf[512];
    char **t;
    int i, idx;

    SendMessageA(combo, CB_RESETCONTENT, 0, 0);
    for (i = 1; i <= 8; i++) {
        sprintf(key, "STRLOSECOND%.3d", g_38a25a0[g_849833c].loseConds[i - 1]);
        if (g_38a25a0[g_849833c].loseConds[i - 1] != -1) {
            t = text_Find(GetMed()->texts[g_849833c], "LoseConditions", key);
            if (t && *t)
                sprintf(buf, "%d - %s", i, *t);
            else
                sprintf(buf, "%d - %s", i, "[undefined]");
        } else {
            sprintf(buf, "%d - %s", i, textbin_Find("Triggers", "NULL"));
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
    idx = SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)textbin_Find("Triggers", "000_NULL"));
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
        idx = SendMessageA(combo, CB_ADDSTRING, g_4ab4c0[i].id, (LPARAM)textbin_Find("Teams", g_4ab4c0[i].name));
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
                sprintf(buf, textbin_Find("Triggers", "TARGET_SSN"), o->area, o->id);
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
    idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)textbin_Find("Triggers", "NULL"));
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
    idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)textbin_Find("Triggers", "NULL"));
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
    idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)textbin_Find("Triggers", "NEAREST"));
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
        idx = SendMessageA(combo, CB_INSERTSTRING, i, (LPARAM)textbin_Find("Fsm", g_4ab5d8[i].name));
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
        idx = SendMessageA(combo, CB_INSERTSTRING, i, (LPARAM)textbin_Find("Fsm", g_4ab5a8[i].name));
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
        idx = SendMessageA(combo, CB_INSERTSTRING, i, (LPARAM)textbin_Find("Fsm", g_4ab608[i].name));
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
                           (LPARAM)GetMed()->dlgs[g_849833c][i].name);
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
        idx = SendMessageA(combo, CB_INSERTSTRING, -1, (LPARAM)textbin_Find("Hud", g_4ab520[i].name));
        SendMessageA(combo, CB_SETITEMDATA, idx, g_4ab520[i].id);
    }
}

/* A field of a map that has no name in MedMap yet. */
#define MAPF(m, off, t) (*(t *)((char *)(m) + (off)))

/* A file that FindFiles finds. */
typedef struct MedFind {
    int x0;
    int x4;
    int x8;
    char *name;                 /* 0xc */
} MedFind;

MedFind **FindFiles(char *pattern);                    /* 0x444060: find the files */
void SetExtension(char *path, char *ext);                 /* 0x444f70: set the extension */
int file_ExistsEx(char *path);                             /* 0x48fd40 (C library copy) */
void ParseFile(char *path, void (*fn)(void), int key); /* 0x444ff0: read a file */
void env_Parse(void);                                  /* 0x43ee50 */
void SetMissionColors(MedMap *m);                             /* 0x43e960 */
void ClearMapTiles(int x);                                 /* 0x425470 (e07) */
void *text_LoadFile(char *path);                           /* 0x48f1f0 (C library copy): load the texts */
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
        strcpy(m->groups[2].name, textbin_Find("Players", "BLUEPLAYERS"));
    if (!m->groups[3].name[0])
        strcpy(m->groups[3].name, textbin_Find("Players", "REDPLAYERS"));
    SetMissionColors(m);
    strcpy((char *)m + 0x18e7760, textbin_Find("Waypoints", "GOTO_SSN"));
    strcpy((char *)m + 0x18e7d6c, textbin_Find("Waypoints", "GOTO_GROUP"));
    strcpy((char *)m + 0x18e8378, textbin_Find("Waypoints", "GOTO_PLAYER"));
    if (m == &g_38a25a0[g_849833c]) {
        t = FindFiles("*.env");
        if (t && (f = *t) != 0 && f->name) {
            f->name[strlen(f->name) - 4] = 0;
            strcpy((char *)m + 0x194fa38, f->name);
            strcpy(buf, (char *)m + 0x194fa38);
            SetExtension(buf, "env");
            MAPF(m, 0x194fa68, char) = g_4bd950[0];
            if (file_ExistsEx(buf))
                ParseFile(buf, env_Parse, 0x2a5a8ead);
        }
        strcpy((char *)m + 0x194fa48, textbin_Find("Dialog Message", "DEFAULT"));
        ClearMapTiles(GetMed()->x76cb78[g_849833c]);
        GetMed()->x76cb78[g_849833c] = 0;
        GetMed()->x758688[g_849833c] = 3;
        GetMed()->x76cbac[g_849833c][0] = 0;
        GetMed()->x76cbac[g_849833c + 2][0] = 0;
        item.mask = TCIF_TEXT;
        item.iImage = -1;
        item.pszText = "Tiler";
        SendMessageA(GetMed()->x7581a0, TCM_SETITEMA, 2, (LPARAM)&item);
        p = text_LoadFile("medmssn.bin");
        GetMed()->texts[g_849833c] = p;
        if (!p && !g_5686b0) {
            MessageBoxA(GetMed()->hwnd, "Warning: Unable to load default waypoint bin file", 0, 0);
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

/*
 * The mission in the form of mission.c (mission.h of range e09), with the
 * names of this file. The save of the binary mission file (0x436aa0) uses
 * them.
 */
typedef struct MSITEM {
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
} MSITEM; /* 0x17c bytes */

typedef struct MSWP {
    char description[0x100];  /* 0x0 */
    char pad_100[0x400];
    int attrib;  /* 0x500 */
    int color;  /* 0x504 */
    int n;  /* 0x508 */
    int ids[0x40];  /* 0x50c */
} MSWP; /* 0x60c bytes */

typedef struct MSWAV {
    char description[0x100];  /* 0x0 */
    char file_name[0x28];  /* 0x100 */
} MSWAV; /* 0x128 bytes */

typedef struct MSLAYER {
    char description[0x100];  /* 0x0 */
    int color;  /* 0x100 */
} MSLAYER; /* 0x104 bytes */

typedef struct MSGROUP {
    char description[0x100];  /* 0x0 */
    int attrib;  /* 0x100 */
    int color;  /* 0x104 */
    int commander;  /* 0x108 */
    int nitems;  /* 0x10c */
} MSGROUP; /* 0x110 bytes */

typedef struct MSAREA {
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
} MSAREA; /* 0x138 bytes */

typedef struct MSTRIG {
    int v[8];  /* 0x0 */
} MSTRIG; /* 0x20 bytes */

typedef struct MSEVENT {
    char name[0x40];  /* 0x0 */
    int attrib;  /* 0x40 */
    int reset_value;  /* 0x44 */
    int delay_value;  /* 0x48 */
    int ntriggers;  /* 0x4c */
    int nactions;  /* 0x50 */
    MSTRIG triggers[20];  /* 0x54 */
    MSTRIG actions[20];  /* 0x2d4 */
    int firsttrig;  /* 0x554: the index of the first trigger in the file */
    int firstact;  /* 0x558: the index of the first action in the file */
} MSEVENT; /* 0x55c bytes */

typedef struct MSTERRINFO {
    char pad_0[0x400];
    char cpt[0x100];  /* 0x400 */
    char pad_500[0x61c];
} MSTERRINFO; /* 0xb1c bytes */

typedef struct MSWIND {
    char name[0x18];  /* 0x0 */
    int start;  /* 0x18 */
    int stop;  /* 0x1c */
    short heading;  /* 0x20 */
    short speed;  /* 0x22 */
    char pad_24[0x4];
    void* next;  /* 0x28 */
} MSWIND; /* 0x2c bytes */

typedef struct MSMAP {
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
    MSTERRINFO tinfo;  /* 0x15c0858 */
    int f_15c1374;  /* 0x15c1374 */
    int f_15c1378;  /* 0x15c1378 */
    int nitems;  /* 0x15c137c */
    MSITEM items[0x1fa0];  /* 0x15c1380 */
    int nsel;  /* 0x18b0500 */
    int sel[0x1fa0];  /* 0x18b0504 */
    MSWP wps[0x80];  /* 0x18b8384 */
    MSGROUP groups[0x40];  /* 0x18e8984 */
    int nevents;  /* 0x18ecd84 */
    MSEVENT events[0x100];  /* 0x18ecd88 */
    char pad_1942988[0x4];
    MSWAV wavs[0x20];  /* 0x194298c */
    MSLAYER layers[0x20];  /* 0x1944e8c */
    MSAREA areas[100];  /* 0x1946f0c */
    char pad_194e8ec[0x1028];
    MSWIND* winds;  /* 0x194f914 */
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
} MSMAP; /* 0x1951ec8 bytes */

/* The header of the binary mission file (0x268 bytes). */
typedef struct MSHDR {
    char magic[4];              /* 0x0: "BMS" and the version (0x11) */
    char name[0x20];            /* 0x4 */
    char designer[0x20];        /* 0x24 */
    char terrain[0x10];         /* 0x44 */
    char cnv_file[0x10];        /* 0x54 */
    char tt_file[0x10];         /* 0x64 */
    char loadoutfile[0x10];     /* 0x74 */
    int terrain_color;          /* 0x84 */
    int attrib;                 /* 0x88 */
    int visible_if;             /* 0x8c */
    int notvisible_if;          /* 0x90 */
    int arty;                   /* 0x94 */
    int water_level;            /* 0x98 */
    int fog_level;              /* 0x9c */
    int fog_color;              /* 0xa0 */
    int nitems;                 /* 0xa4: the number of items (not the others below) */
    int ndecor;                 /* 0xa8 */
    int nmarkers;               /* 0xac */
    int norganics;              /* 0xb0 */
    int nevents;                /* 0xb4 */
    int weather_type;           /* 0xb8 */
    char subgoals_win[8];       /* 0xbc */
    char subgoals_lose[8];      /* 0xc4 */
    char padcc[0x10];           /* 0xcc */
    char sunset[0x10];          /* 0xdc */
    char padec[0x10];           /* 0xec */
    int wind[2];                /* 0xfc */
    char pad104[2];             /* 0x104 */
    unsigned char hardwin;      /* 0x106 */
    unsigned char hardlose;     /* 0x107 */
    int gen_def_val[4];         /* 0x108 */
    char terrain_tile_tga[0x10]; /* 0x118 */
    char briefing[0x100];       /* 0x128 */
    char pad228;                /* 0x228 */
    char ncritical;             /* 0x229: the number of the mission critical items */
    char player_type;           /* 0x22a */
    char max_saves;             /* 0x22b */
    char win_scores[8];         /* 0x22c: the scores / 100 */
    char lose_scores[8];        /* 0x234: the scores / 100 */
    float map_zoom;             /* 0x23c */
    short nareas;               /* 0x240 */
    short loadoutsize;          /* 0x242 */
    short bonus_expiration;     /* 0x244 */
    short selsize;              /* 0x246 */
    char pad248[0x20];          /* 0x248 */
} MSHDR;

/* A waypoint list in the file (0x88 bytes). */
typedef struct MSWPREC {
    int attrib;
    int n;
    int count[32];
} MSWPREC;

/* A group, a wave or an area in the file (up to 0x20 bytes). */
typedef struct MSREC {
    int v[8];
} MSREC;

/* An event in the file (0x18 bytes). */
typedef struct MSEVREC {
    int attrib;                 /* 0x0 */
    int firsttrig;              /* 0x4 */
    int firstact;               /* 0x8 */
    short padc;                 /* 0xc */
    short reset;                /* 0xe: reset_value << 6 */
    short pad10;                /* 0x10 */
    short delay;                /* 0x12: delay_value << 6 */
    char pad14;                 /* 0x14 */
    char ntriggers;             /* 0x15 */
    char nactions;              /* 0x16 */
    char pad17;                 /* 0x17 */
} MSEVREC;

/* A wave in the file (0x14 bytes). */
typedef struct MSWAVREC {
    int x0;
    char file_name[16];
} MSWAVREC;

extern char g_8c05480[];        /* 0x8c05480: a message buffer */
HFILE file_Create(char *name);  /* 0x48fa00 (file.c) */
UINT file_Write(void *buf, UINT size);  /* 0x48fb50 (file.c) */
HFILE file_Close(void);         /* 0x48fb20 (file.c) */
char *MakeLoadout(char *primary, char *secondary, char *accessory, short *size); /* 0x424130 (loadout.c) */
char *MakeSelectable(int *states, short *size);         /* 0x424430 (loadout.c) */
void ExportMarks(MSMAP *m);                             /* 0x424810 (medexport.c) */
int SavePageTiles(void *mgr);                           /* 0x424f50 (medexport.c) */
int GroundHeight(MSMAP *m, int x, int y);                 /* 0x424f90: the height of the ground */
void med_LoadStx(MedWnd *med, char *name, int x, int y, int z); /* 0x42fc90 (medmain.c) */
void MedItemToRecord(MSITEM *src, void *dst);                /* 0x43d020 (mission.c): the record of an item */
void MedBuildWaypointLists(MSMAP *m);                              /* 0x43d690 (mission.c) */
void MedDeleteSelected(MSMAP *m);                              /* 0x43d3d0 (mission.c): delete the selection */

/* The copies of MedClearSelection (0x43d260) and MedSelectItem (0x43d280)
   of mission.c that retail inlines here. */
static __inline void ClearSel(MSMAP *m)
{
    int i;

    m->nsel = 0;
    for (i = 0; i < m->nitems; i++)
        m->items[i].flags &= ~2;
}

static __inline int SelectItem(MSMAP *m, int item)
{
    int i;

    for (i = 0; i < m->nsel; i++)
        if (m->sel[i] == item)
            return 0;
    if (item < m->nitems) {
        m->sel[m->nsel] = item;
        m->nsel++;
        return 1;
    }
    return 0;
}

/* 0x436aa0: save the mission as a binary mission file (.bms). With
   selonly, only the selected items are written. */
int med_436aa0(MSMAP *m, char *path, int selonly)
{
    int npers;                  /* the persons (class 1) */
    int norg;                   /* the organics (class 3) */
    int k;
    int i, j;
    int nev, ntrig, nact;
    int h;
    MSHDR hdr;
    char buf[256];
    char rec[0xb0];
    MSWPREC wrec;
    MSITEM tmp;
    WIN32_FIND_DATAA fd;
    int saved[256];
    MSREC r;
    char *loadout, *sel;
    int z;

    norg = 0;
    npers = 0;
    /* Retail bug: the find handle is not closed. */
    if (FindFirstFileA(path, &fd) != INVALID_HANDLE_VALUE && (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY)) {
        sprintf(g_8c05480, textbin_Find("Dialog Message", "OPENNING_READONLY"), path);
        MessageBoxA(GetMed()->hwnd, g_8c05480, 0, 0);
    }
    for (i = m->nitems - 1; i >= 0; i--) {
        _itoa(MAPF(&g_8c082c0[m->items[i].def], 0x20, int) + 100000, buf, 10);
        med_LoadStx(GetMed(), buf, m->items[i].pos[0], m->items[i].pos[1], m->items[i].pos[2]);
    }
    for (i = 0; i < m->nitems; i++) {
        h = GroundHeight(m, m->items[i].pos[0], m->items[i].pos[1]);
        m->items[i].pos[2] += h;
        m->items[i].extra_bheight += h;
    }
    for (i = 0; i < m->nitems - 1; i++) {
        for (j = i + 1; j < m->nitems; j++) {
            if (m->items[i].type_id > m->items[j].type_id) {
                if (selonly) {
                    for (k = 0; k < m->nsel; k++) {
                        if (m->sel[k] == i)
                            m->sel[k] = j;
                        else if (m->sel[k] == j)
                            m->sel[k] = i;
                    }
                }
                tmp = m->items[i];
                m->items[i] = m->items[j];
                m->items[j] = tmp;
            } else if (m->items[i].type_id == m->items[j].type_id
                       && m->items[i].wpnumber > m->items[j].wpnumber) {
                tmp = m->items[i];
                m->items[i] = m->items[j];
                m->items[j] = tmp;
                if (selonly) {
                    for (k = 0; k < m->nsel; k++) {
                        if (m->sel[k] == i)
                            m->sel[k] = j;
                        else if (m->sel[k] == j)
                            m->sel[k] = i;
                    }
                }
            }
        }
    }
    MedBuildAreas((MedMap *)m);
    if (file_Create(path) == HFILE_ERROR)
        return 0;

    memset(&hdr, 0, sizeof(hdr));
    hdr.magic[0] = 'B';
    hdr.magic[1] = 'M';
    hdr.magic[2] = 'S';
    hdr.magic[3] = 0x11;
    strcpy(hdr.name, m->name);
    strcpy(hdr.designer, m->designer);
    strcpy(hdr.terrain, m->terrain);
    strcpy(hdr.cnv_file, m->cnv_file);
    strcpy(hdr.tt_file, m->tt_file);
    strcpy(hdr.loadoutfile, m->loadoutfile);
    strcpy(hdr.terrain_tile_tga, m->terrain_tile_tga);
    hdr.terrain_color = m->terrain_color;
    hdr.attrib = m->attrib;
    hdr.visible_if = m->visible_if;
    hdr.notvisible_if = m->notvisible_if;
    hdr.arty = m->arty;
    hdr.water_level = m->water_level;
    hdr.fog_level = m->fog_level;
    hdr.fog_color = m->fog_color;
    hdr.gen_def_val[0] = m->gen_def_val[0];
    hdr.gen_def_val[1] = m->gen_def_val[1];
    hdr.gen_def_val[2] = m->gen_def_val[2];
    hdr.gen_def_val[3] = m->gen_def_val[3];
    hdr.weather_type = m->weather_type;
    hdr.subgoals_win[0] = m->subgoals_win[0];
    hdr.subgoals_win[1] = m->subgoals_win[1];
    hdr.subgoals_win[2] = m->subgoals_win[2];
    hdr.subgoals_win[3] = m->subgoals_win[3];
    hdr.subgoals_win[4] = m->subgoals_win[4];
    hdr.subgoals_win[5] = m->subgoals_win[5];
    hdr.subgoals_win[6] = m->subgoals_win[6];
    hdr.subgoals_win[7] = m->subgoals_win[7];
    hdr.subgoals_lose[0] = m->subgoals_lose[0];
    hdr.subgoals_lose[1] = m->subgoals_lose[1];
    hdr.subgoals_lose[2] = m->subgoals_lose[2];
    hdr.subgoals_lose[3] = m->subgoals_lose[3];
    hdr.subgoals_lose[4] = m->subgoals_lose[4];
    hdr.subgoals_lose[5] = m->subgoals_lose[5];
    hdr.subgoals_lose[6] = m->subgoals_lose[6];
    hdr.subgoals_lose[7] = m->subgoals_lose[7];
    hdr.wind[0] = m->wind[0];
    hdr.wind[1] = m->wind[1];
    hdr.win_scores[0] = m->win_scores[0] / 100;
    hdr.win_scores[1] = m->win_scores[1] / 100;
    hdr.win_scores[2] = m->win_scores[2] / 100;
    hdr.win_scores[3] = m->win_scores[3] / 100;
    hdr.win_scores[4] = m->win_scores[4] / 100;
    hdr.win_scores[5] = m->win_scores[5] / 100;
    hdr.win_scores[6] = m->win_scores[6] / 100;
    hdr.win_scores[7] = m->win_scores[7] / 100;
    hdr.lose_scores[0] = m->lose_scores[0] / 100;
    hdr.lose_scores[1] = m->lose_scores[1] / 100;
    hdr.lose_scores[2] = m->lose_scores[2] / 100;
    hdr.lose_scores[3] = m->lose_scores[3] / 100;
    hdr.lose_scores[4] = m->lose_scores[4] / 100;
    hdr.lose_scores[5] = m->lose_scores[5] / 100;
    hdr.lose_scores[6] = m->lose_scores[6] / 100;
    hdr.lose_scores[7] = m->lose_scores[7] / 100;
    hdr.hardwin = m->hardwin;
    hdr.hardlose = m->hardlose;
    hdr.player_type = m->player_type;
    hdr.max_saves = m->max_saves;
    hdr.map_zoom = m->map_zoom;
    hdr.bonus_expiration = m->bonus_expiration;
    strcpy(hdr.sunset, m->sunset);

    hdr.ncritical = 0;
    for (i = 0; i < m->nitems; i++)
        if (m->items[i].mission_critical == 1)
            hdr.ncritical++;

    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].cls == 4) {
            if (m->items[i].type_id != 0x177d)
                hdr.nmarkers++;
        } else if (m->items[i].cls == 2 || m->items[i].cls == 9 || m->items[i].cls == 5) {
            hdr.ndecor++;
        } else if (m->items[i].cls == 3) {
            hdr.norganics++;
            norg++;
        } else if (m->items[i].cls != 0x65) {
            hdr.nitems++;
            if (m->items[i].cls == 1)
                npers++;
        }
    }
    for (i = 0; i < 100; i++)
        if (m->areas[i].id && m->items[m->areas[i].first].extra_valmode == 0)
            hdr.nareas++;
    if (hdr.ndecor > 1200) {
        sprintf(buf, textbin_Find("Dialog Message", "TOO_MANY_DECOR"), hdr.ndecor, 1200);
        MessageBoxA(GetMed()->hwnd, buf, textbin_Find("Dialog Message", "WARNING"), 0);
        hdr.ndecor = 1200;
    }
    if (hdr.nmarkers > 0x300) {
        sprintf(buf, textbin_Find("Dialog Message", "TOO_MANY_MARKERS"), hdr.nmarkers, 0x300);
        MessageBoxA(GetMed()->hwnd, buf, textbin_Find("Dialog Message", "WARNING"), 0);
        hdr.nmarkers = 0x300;
    }
    if (hdr.norganics > 0x100) {
        sprintf(buf, textbin_Find("Dialog Message", "TOO_MANY_ORGANICS"), hdr.norganics, 0x100);
        MessageBoxA(GetMed()->hwnd, buf, textbin_Find("Dialog Message", "WARNING"), 0);
        hdr.norganics = 0x100;
    }
    if (hdr.nitems > 1200) {
        sprintf(buf, textbin_Find("Dialog Message", "TOO_MANY_ITEMS"), hdr.nitems, 1200);
        MessageBoxA(GetMed()->hwnd, buf, textbin_Find("Dialog Message", "WARNING"), 0);
        hdr.nitems = 1200;
    }
    if (hdr.attrib & 0xf7800000) {
        npers++;
        if (selonly) {
            /* Retail bug: the index is i (100 after the loop of the
               areas), not j. */
            for (j = 0; j < m->nsel; j++) {
                if (m->items[m->sel[i]].cls == 1 && (m->items[m->sel[i]].bmsi_attributes & 0x40))
                    npers--;
                else if (m->items[m->sel[i]].cls == 3 && (m->items[m->sel[i]].bmsi_attributes & 0x40))
                    norg--;
            }
        } else {
            for (i = 0; i < m->nitems; i++) {
                if (m->items[i].cls == 1 && (m->items[i].bmsi_attributes & 0x40))
                    npers--;
                else if (m->items[i].cls == 3 && (m->items[i].bmsi_attributes & 0x40))
                    norg--;
            }
        }
        if (npers + norg > 0x40) {
            sprintf(buf, textbin_Find("Dialog Message", "TOO_MANY_OPLUSMITEMSNET"), npers + norg, 0x40);
            MessageBoxA(GetMed()->hwnd, buf, textbin_Find("Dialog Message", "WARNING"), 0);
        }
    } else {
        npers++;
        if (npers > 0x100) {
            sprintf(buf, textbin_Find("Dialog Message", "TOO_MANY_MITEMS"), npers, 0x100);
            MessageBoxA(GetMed()->hwnd, buf, textbin_Find("Dialog Message", "WARNING"), 0);
        }
    }
    hdr.nevents = m->nevents;
    strcpy(hdr.briefing, m->briefing);
    loadout = MakeLoadout(m->default_primary, m->default_secondary, m->default_accessory, &hdr.loadoutsize);
    sel = MakeSelectable(m->weapons, &hdr.selsize);
    file_Write(&hdr, sizeof(hdr));
    if (hdr.loadoutsize)
        file_Write(loadout, hdr.loadoutsize);
    if (hdr.selsize)
        file_Write(sel, hdr.selsize);

    /* the items */
    j = 0;
    for (i = 0; i < m->nitems; i++) {
        if (selonly) {
            for (k = 0; k < m->nsel; k++)
                if (m->sel[k] == i)
                    break;
            if (k == m->nsel)
                continue;
        }
        if (m->items[i].cls != 2 && m->items[i].cls != 9 && m->items[i].cls != 5
            && m->items[i].cls != 4 && m->items[i].cls != 3 && m->items[i].cls != 0x65) {
            MedItemToRecord(&m->items[i], rec);
            file_Write(rec, sizeof(rec));
            if (++j >= hdr.nitems)
                break;
        }
    }
    /* the decor */
    j = 0;
    for (i = 0; i < m->nitems; i++) {
        if (selonly) {
            for (k = 0; k < m->nsel; k++)
                if (m->sel[k] == i)
                    break;
            if (k == m->nsel)
                continue;
        }
        if (m->items[i].cls == 2 || m->items[i].cls == 9 || m->items[i].cls == 5) {
            MedItemToRecord(&m->items[i], rec);
            file_Write(rec, sizeof(rec));
            if (++j >= hdr.ndecor)
                break;
        }
    }
    /* the markers (also when selonly) */
    j = 0;
    for (i = 0; i < m->nitems; i++) {
        z = m->items[i].pos[2];
        if (m->items[i].cls == 4 && m->items[i].type_id != 0x177d) {
            MedItemToRecord(&m->items[i], rec);
            file_Write(rec, sizeof(rec));
            m->items[i].pos[2] = z;
            if (++j >= hdr.nmarkers)
                break;
        }
    }
    /* the organics */
    j = 0;
    for (i = 0; i < m->nitems; i++) {
        if (selonly) {
            for (k = 0; k < m->nsel; k++)
                if (m->sel[k] == i)
                    break;
            if (k == m->nsel)
                continue;
        }
        if (m->items[i].cls == 3) {
            MedItemToRecord(&m->items[i], rec);
            file_Write(rec, sizeof(rec));
            if (++j >= hdr.norganics)
                break;
        }
    }
    MedBuildWaypointLists(m);

    /* the waypoint lists */
    for (i = 0; i < 128; i++) {
        wrec.n = m->wps[i].n;
        wrec.attrib = m->wps[i].attrib;
        for (j = 0; j < 32; j++) {
            wrec.count[j] = 0;
            /* Retail bug: k counts the items, but the test of the type is
               on item i (the index of the list). */
            for (k = 0; k < m->wps[i].ids[j]; k++)
                if (m->items[k].cls == 4 && m->items[i].type_id != 0x177d)
                    wrec.count[j]++;
        }
        file_Write(&wrec, sizeof(wrec));
    }

    /* the groups */
    for (i = 0; i < 64; i++)
        m->groups[i].nitems = 0;
    for (i = 0; i < m->nitems; i++)
        if (m->items[i].group_id)
            m->groups[m->items[i].group_id].nitems++;
    for (i = 0; i < 64; i++) {
        memset(&r, 0, sizeof(r));
        r.v[0] = 0;
        r.v[2] = m->groups[i].commander;
        r.v[3] = 10;
        if (m->groups[i].attrib & 1)
            r.v[0] = 1;
        if (m->groups[i].attrib & 2)
            r.v[0] |= 2;
        file_Write(&r, 0x20);
    }

    /* the waves */
    for (i = 0; i < 32; i++) {
        memset(&r, 0, sizeof(MSWAVREC));
        strcpy(((MSWAVREC *)&r)->file_name, m->wavs[i].file_name);
        file_Write(&r, sizeof(MSWAVREC));
    }

    /* the areas */
    for (i = 0; i < 100; i++) {
        if (m->areas[i].id && m->items[m->areas[i].first].extra_valmode == 0) {
            memset(&r, 0, sizeof(r));
            r.v[0] = m->areas[i].id;
            r.v[1] = m->areas[i].x0;
            r.v[2] = m->areas[i].x1;
            r.v[3] = m->areas[i].y0;
            r.v[4] = m->areas[i].y1;
            r.v[5] = m->areas[i].z0;
            r.v[6] = m->areas[i].z1;
            r.v[7] = m->areas[i].attrib;
            file_Write(&r, 0x20);
        }
    }

    /* the events */
    nev = m->nevents;
    ntrig = 0;
    nact = 0;
    for (i = 0; i < m->nevents; i++) {
        m->events[i].firsttrig = ntrig;
        m->events[i].firstact = nact;
        ntrig += m->events[i].ntriggers;
        nact += m->events[i].nactions;
    }
    file_Write(&nev, 4);
    file_Write(&ntrig, 4);
    file_Write(&nact, 4);
    for (i = 0; i < m->nevents; i++) {
        memset(&r, 0, sizeof(MSEVREC));
        ((MSEVREC *)&r)->attrib = m->events[i].attrib;
        ((MSEVREC *)&r)->reset = m->events[i].reset_value << 6;
        ((MSEVREC *)&r)->delay = m->events[i].delay_value << 6;
        ((MSEVREC *)&r)->ntriggers = m->events[i].ntriggers;
        ((MSEVREC *)&r)->nactions = m->events[i].nactions;
        ((MSEVREC *)&r)->firsttrig = m->events[i].firsttrig;
        ((MSEVREC *)&r)->firstact = m->events[i].firstact;
        file_Write(&r, sizeof(MSEVREC));
    }
    for (i = 0; i < m->nevents; i++) {
        for (j = 0; j < m->events[i].ntriggers; j++) {
            saved[j] = m->events[i].triggers[j].v[1];
            m->events[i].triggers[j].v[1] &= 0x3fffffff;
        }
        if (m->events[i].ntriggers)
            file_Write(m->events[i].triggers, m->events[i].ntriggers << 5);
        for (j = 0; j < m->events[i].ntriggers; j++)
            m->events[i].triggers[j].v[1] = saved[j];
    }
    for (i = 0; i < m->nevents; i++) {
        for (j = 0; j < m->events[i].nactions; j++) {
            saved[j] = m->events[i].actions[j].v[1];
            m->events[i].actions[j].v[1] &= 0x3fffffff;
        }
        if (m->events[i].nactions)
            file_Write(m->events[i].actions, m->events[i].nactions << 5);
        for (j = 0; j < m->events[i].nactions; j++)
            m->events[i].actions[j].v[1] = saved[j];
    }
    ExportMarks(m);
    file_Close();
    SavePageTiles((void *)GetMed()->x76cb78[g_849833c]);

    for (i = 0; i < m->nitems; i++) {
        h = GroundHeight(m, m->items[i].pos[0], m->items[i].pos[1]);
        m->items[i].pos[2] -= h;
        m->items[i].extra_bheight -= h;
    }
    MedBuildAreas((MedMap *)m);
    ClearSel(m);
    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].extra_valmode & 0x80000000) {
            SelectItem(m, i);
            MedDeleteSelected(m);
            i--;
        }
    }
    return 1;
}

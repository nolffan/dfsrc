// psp.cpp -- the weapons of the players that the server keeps, the texts
// of the web reports of the server ("psp": the spaces and the special
// characters of a text become '+'), the switches of the reports, the
// doors.
// Reconstructed for dfsrc from dfbhd.exe (0x4aba70..0x4ad230). The name
// of the file is ours.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "server.h"

extern "C" {
int FindWeaponIndex(char *name);                             // 0x4cacb0
WEAPONDEF *WeaponDef(int i);                                 // 0x4cab90
void SetWeapon(WEAPON *w, WEAPONDEF *def, OBJECT *owner);    // 0x4c8b80
void SetSlotAmmo(int slot, OBJECT *obj, int n);              // 0x4cd420
void ServerReport(int a);                                    // 0x4ad230
}

extern int g_9dda30;                                         // 0x9dda30
extern int g_9dda34;                                         // 0x9dda34
extern int g_9dda38;                                         // 0x9dda38
int g_ReportOn;                                              // 0x9e064c
extern int g_Replay;                                         // 0x9f2190
extern int g_71573c;                                         // 0x71573c, the used entries of g_ObjectsB
extern int g_DoorNext;                                       // 0x9ed648

// 0x4ac1a0: the player pl gets the weapons of its list of names.
void GivePlayerWeapons(SVRPLAYER *pl)
{
    char *name;
    WEAPONDEF *def;
    int n;

    name = &pl->wpnames[0][1];
    for (n = 60; n; n--, name += 0x28) {
        if (!name[-1])
            continue;
        def = WeaponDef(FindWeaponIndex(name));
        if (!def)
            continue;
        SetWeapon(&pl->weapons[def->slot][def->index], def, pl->obj);
        SetSlotAmmo(def->ammoslot, pl->obj, 0);
    }
}

// 0x4ac220
void Set9dda30(int v)
{
    g_9dda30 = v;
}

// 0x4ac880: the text src for a web address (dst; "---" if it is empty).
void WebText(char *dst, char *src)
{
    int n;
    int i;

    if (!strlen(src)) {
        strcpy(dst, "---");
        return;
    }
    strcpy(dst, src);
    n = strlen(dst);
    for (i = 0; i < n; i++)
        if (dst[i] == ' ')
            dst[i] = '+';
    for (i = 0; i < n; i++)
        if (dst[i] == '?')
            dst[i] = '+';
    for (i = 0; i < n; i++)
        if (dst[i] == '@')
            dst[i] = '+';
    for (i = 0; i < n; i++)
        if (dst[i] == '=')
            dst[i] = '+';
}

// 0x4ac940
void Toggle9dda38(void)
{
    g_9dda38 ^= 1;
}

// 0x4ac950
int Toggle9dda34(void)
{
    return g_9dda34 ^= 1;
}

// 0x4ac960: the reports of the server on or off.
int ToggleReport(void)
{
    g_ReportOn ^= 1;
    ServerReport(0);
    return g_ReportOn;
}

// 0x4acd10: in a network game, the place of the next door of the static
// things to the players in the states 8, 9 (one door at each call).
void ServerNextDoor(void)
{
    OBJECT *obj;
    int n;
    int i;
    int kind;

    if (!g_Replay)
        return;
    n = 0;
    for (i = 0, obj = g_ObjectsB; i < g_71573c; i++, obj++) {
        if (!obj->def)
            continue;
        kind = obj->def->kind;
        if (kind == 0xffb || kind == 0xffd || kind == 0xfff) {
            if (n == g_DoorNext) {
                SendDoor(obj);
                g_DoorNext++;
                break;
            }
            n++;
        }
    }
    if (i >= g_71573c)
        g_DoorNext = 0;
}

// 0x4ace00: the place of a door to the players in the states 8, 9
// (message 0x2b).
void ServerDoor(OBJECT *obj)
{
    SendDoor(obj);
}

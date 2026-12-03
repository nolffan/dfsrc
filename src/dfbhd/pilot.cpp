// pilot.cpp -- the commands of the player: the table of the commands of
// the keyboard (their keys, mouse buttons and joystick axes), the queue of
// the commands of a frame, their record and replay files, the functions
// of the menu elements by their name.
// Reconstructed for dfsrc from dfbhd.exe (0x45f7e0..0x460550).

#include <stdio.h>
#include <string.h>
#include "pilot.h"

int g_CmdMode;                                               // 0x87a7c0
CMDQUEUE g_Cmds;                                             // 0x8733f8
CMDQUEUE g_Cmds2;                                            // 0x878810
FILE *g_CmdRecord;                                           // 0x87239c
FILE *g_CmdReplay;                                           // 0x8723a0
TEXTLOG g_TextLogs[4];                                       // 0x873800
int g_MouseCount[5][5];                                      // 0x879b54 (pilot.h: C linkage)
int g_NumActiveCmds;                                         // 0x879bb8 (player.cpp)
// The size is not known: the next address that the code uses is 0x87a6e8.
int g_JoyCmds[715];                                          // 0x879bbc (pilot.h: C linkage)

// 0x45f7e0: the functions of a menu element by its name (the game's
// table, then the default one; else the first of the game's table).
void FindElemFns(char *name, char *elem)
{
    ELEMFNS *e;
    int n;

    e = g_ElemFns;
    for (n = g_NumElemFns; n > 0; e++, n--) {
        if (!_stricmp(e->name, name)) {
            ((void **)(elem + 0x148))[0] = e->fn[0];
            ((void **)(elem + 0x148))[1] = e->fn[1];
            ((void **)(elem + 0x148))[2] = e->fn[2];
            return;
        }
    }
    e = g_DefElemFns;
    for (n = g_NumDefElemFns; n > 0; e++, n--) {
        if (!_stricmp(e->name, name)) {
            ((void **)(elem + 0x148))[0] = e->fn[0];
            ((void **)(elem + 0x148))[1] = e->fn[1];
            ((void **)(elem + 0x148))[2] = e->fn[2];
            return;
        }
    }
    ((void **)(elem + 0x148))[0] = g_ElemFns[0].fn[0];
    ((void **)(elem + 0x148))[1] = g_ElemFns[0].fn[1];
    ((void **)(elem + 0x148))[2] = g_ElemFns[0].fn[2];
}

// 0x45f8b0
void SetCmdMode(int mode)
{
    g_CmdMode = mode;
}

// 0x45f8c0: adds a command to the queue of the frame (and to the record
// file).
void QueueCommand(int cmd, int target, int a, int b, int c)
{
    CMDREC rec;

    if (g_Cmds.count < 32
        && (g_CmdMode != 1 || !(g_KeyCmdDefs[cmd].flags & 0x1000000))
        && (!g_Multiplayer || !(g_KeyCmdDefs[cmd].flags & 0x2000000))) {
        if (!target)
            target = g_Frame;
        g_Cmds.cmds[g_Cmds.count].cmd = cmd;
        g_Cmds.cmds[g_Cmds.count].target = target;
        g_Cmds.cmds[g_Cmds.count].a = a;
        g_Cmds.cmds[g_Cmds.count].b = b;
        g_Cmds.cmds[g_Cmds.count].c = c;
        if (g_CmdRecord && cmd != 0x7f && cmd != 1) {
            rec.cmd = cmd;
            rec.target = target;
            rec.a = a;
            rec.b = b;
            rec.c = c;
            fwrite(&rec, sizeof(rec), 1, g_CmdRecord);
        }
        g_Cmds.count++;
    }
}

// 0x45f9c0
void QueueCommand2(int cmd, int target, int a, int b, int c)
{
    if (g_Cmds2.count < 32) {
        g_Cmds2.cmds[g_Cmds2.count].cmd = cmd;
        g_Cmds2.cmds[g_Cmds2.count].target = target;
        g_Cmds2.cmds[g_Cmds2.count].a = a;
        g_Cmds2.cmds[g_Cmds2.count].b = b;
        g_Cmds2.cmds[g_Cmds2.count].c = c;
        g_Cmds2.count++;
    }
}

// 0x45fa30: the command i from its mouse button.
int MouseCommand(int i, int target)
{
    int b;
    unsigned int bit;

    if (g_KeyCmdDefs[i].button) {
        b = g_KeyCmdDefs[i].button - 1;
        bit = 1 << (b & 31);
        if (g_JoyState.bits[b >> 5] & bit) {
            if (g_KeyCmdDefs[i].flags & 4) {
                QueueCommand(g_KeyCmdDefs[i].id, target, 0, g_MouseCount[b >> 5][b & 31], 0);
                return 1;
            }
            if (!(g_JoyState.bits[5 + (b >> 5)] & bit)) {
                g_JoyState.bits[5 + (b >> 5)] |= bit;
                QueueCommand(g_KeyCmdDefs[i].id, target, 0, 0, 0);
                return 1;
            }
        }
    }
    return 0;
}

// 0x45fae0: the command i from a joystick axis.
int JoyAxisCommand(int i, int target)
{
    unsigned int flags;

    flags = g_KeyCmdDefs[i].flags;
    if ((flags & 0x1000) && g_JoyState.axis[0]) {
        QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[0], 0, 0);
        return 1;
    }
    if ((flags & 0x2000) && g_JoyState.axis[1]) {
        if (g_InvertAxis1)
            QueueCommand(g_KeyCmdDefs[i].id, target, -g_JoyState.axis[1], 0, 0);
        else
            QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[1], 0, 0);
        return 1;
    }
    if ((flags & 0x4000) && g_JoyState.axis[2]) {
        if (g_InvertAxis2)
            QueueCommand(g_KeyCmdDefs[i].id, target, -g_JoyState.axis[2], 0, 0);
        else
            QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[2], 0, 0);
        return 1;
    }
    if ((flags & 0x8000) && g_JoyState.axis[3]) {
        if (g_InvertAxis3)
            QueueCommand(g_KeyCmdDefs[i].id, target, -g_JoyState.axis[3], 0, 0);
        else
            QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[3], 0, 0);
        return 1;
    }
    if ((flags & 0x10000) && g_JoyState.axis[4]) {
        QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[4], 0, 0);
        return 1;
    }
    if ((flags & 0x20000) && g_JoyState.axis[5]) {
        QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[5], 0, 0);
        return 1;
    }
    if ((flags & 0x40000) && g_JoyState.axis[6]) {
        QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[6], 0, 0);
        return 1;
    }
    if ((flags & 0x80000) && g_JoyState.axis[7]) {
        QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[7], 0, 0);
        return 1;
    }
    return 0;
}

// A command from a joystick axis (when its flags say so), else from its
// mouse button.
static inline int AxisOrMouse(int c, int target)
{
    if ((g_KeyCmdDefs[c].flags & g_AxisMask) && JoyAxisCommand(c, target))
        return 1;
    return MouseCommand(c, target);
}

// 0x45fbe0: the commands of the joystick.
// near: register allocation (esi and edi are exchanged).
void JoyCommands(int target)
{
    KEYCMD *k;
    int c;
    int b;
    int i;

    if (g_JoyOn) {
        joy_Update();
        for (i = 0; i < g_NumJoyCmds; i++) {
            c = g_JoyCmds[i];
            k = &g_KeyCmdDefs[c];
            if (k->key3 && g_KeyDown[k->key3]) {
                if (AxisOrMouse(c, target))
                    continue;
            }
            if (k->button2) {
                b = k->button2 - 1;
                if (g_JoyState.bits[b >> 5] & (1 << (b & 31))) {
                    if (AxisOrMouse(c, target))
                        continue;
                }
            }
            if (!k->key3 && !k->button2)
                AxisOrMouse(c, target);
        }
    }
}

// 0x45fd30: the commands of the keys that are held.
void HeldKeyCommands(int target)
{
    int key;
    int c;
    int i;

    for (i = 0; i < g_NumHeldCmds; i++) {
        c = g_HeldCmds[i];
        key = g_KeyCmdDefs[c].key;
        if (g_KeyDown[key] && (!(g_KeyCmdDefs[c].flags & 0x80) || g_KeyDown[0x12])
            && (!g_CmdFilter || g_KeyCmdDefs[c].type == g_CmdFilter)
            && ((g_KeyCmdDefs[c].type != 8 && g_KeyCmdDefs[c].type != 12)
                || g_KeyCmdDefs[c].type == g_CmdFilter))
            QueueCommand(g_KeyCmdDefs[c].id, target, 0, g_KeyTime[key] << 2, 0);
    }
}

// 0x4601b0
void ClearTextLogs(void)
{
    memset(g_TextLogs[0].lines, 0, sizeof(g_TextLogs[0].lines));
    g_TextLogs[0].count = 0;
    memset(g_TextLogs[1].lines, 0, sizeof(g_TextLogs[1].lines));
    g_TextLogs[1].count = 0;
    memset(g_TextLogs[2].lines, 0, sizeof(g_TextLogs[2].lines));
    g_TextLogs[2].count = 0;
    memset(g_TextLogs[3].lines, 0, sizeof(g_TextLogs[3].lines));
    g_TextLogs[3].count = 0;
}

// 0x460200
void StopReplay(void)
{
    if (g_CmdReplay) {
        fclose(g_CmdReplay);
        g_CmdReplay = 0;
        g_GameState = 2;
    }
    g_95b9e4 = 0;
}

// 0x460240
void StopRecord(void)
{
    if (g_CmdRecord) {
        fclose(g_CmdRecord);
        g_CmdRecord = 0;
    }
}

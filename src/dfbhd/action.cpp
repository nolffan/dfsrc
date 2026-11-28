// action.cpp -- the action table: named actions (particle effects, sound
// sets, animations, functions), parsed from the game's action scripts.
// Reconstructed for dfsrc from dfbhd.exe (0x401000..); the first object of
// the link.
//
// The table is 512 entries of 0xbc bytes (0x663480), set up the first
// time it is searched. Only the fields that the code below touches are
// named yet.

#include <string.h>

struct ACTION {
    int (*handler)(ACTION *action, char *args, int count);  // +0x00
    int unknown04;
    int unknown08;
    int unknown0c;
    int unknown10;
    int unknown14;                                           // -1 when free
    int unknown18;
    int unknown1c;                                           // 0x2000
    char unknown20[0x6a - 0x20];
    char name[0xbc - 0x6a];                                  // +0x6a
};

int DefaultAction(ACTION *action, char *args, int count);   // 0x401100

ACTION g_Actions[512] = {{0}};                               // 0x663480
int g_ActionsInit;                                           // 0x67ac80

// 0x4010b0
void InitAction(ACTION *action)
{
    memset(action, 0, sizeof(ACTION));
    action->handler = DefaultAction;
    action->unknown08 = 0;
    action->unknown0c = 0;
    action->unknown14 = -1;
    action->unknown1c = 0x2000;
}

// 0x401000
ACTION *FindAction(char *name)
{
    ACTION *action = g_Actions;
    int i;

    if (!g_ActionsInit) {
        g_ActionsInit = 1;
        for (i = 0; i < 512; i++)
            InitAction(&g_Actions[i]);
    }
    for (i = 0; i < 512; i++, action++)
        if (action->name[0] && !_stricmp(name, action->name))
            return action;
    return 0;
}

// 0x4010e0
ACTION *FreeAction(void)
{
    ACTION *action = g_Actions;
    int i;

    for (i = 0; i < 512; i++, action++)
        if (!action->name[0])
            return action;
    return 0;
}

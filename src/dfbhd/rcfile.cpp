// rcfile.cpp -- the record files of the commands (dfvrcNNN.rcf) and the
// switches of the overlays.
// Reconstructed for dfsrc from dfbhd.exe (0x464080..0x464350).

#include <stdio.h>
#include "pilot.h"

// 0x464080: opens the first record file that does not exist yet.
void StartRecord(void)
{
    char name[0x100];
    int i;

    for (i = 0; i < 1000; i++) {
        sprintf(name, "dfvrc%0.3i.rcf", i);
        if (!file_Exists(name))
            break;
    }
    if (i < 1000) {
        g_CmdRecord = fopen(name, "wb");
        if (g_CmdRecord)
            WritePlayerRec();
    }
}

#define g_Unknownf64edc (g_KeyDown[0x10])                    // 0xf64edc, VK_SHIFT (g_Keys)

// 0x4640f0: an input event for the command cmd: when its kind fits the
// event (and the command is for a joystick when joy), it is queued.
// Returns 1 when it is queued.
int CommandEvent(int event, int cmd, int a, int b, int c, int d, int joy)
{
    int target;

    if (!g_Unknownf64edc && !(g_KeyCmdDefs[cmd].flags & 0x200))
        target = 0;
    else
        target = 0x80000000;
    if ((joy && (g_KeyCmdDefs[cmd].flags & 4)) | (!joy && !(g_KeyCmdDefs[cmd].flags & 4))) {
        switch (event) {
        case 2:
            if (g_KeyCmdDefs[cmd].key2 == 1) {
                QueueCommand(g_KeyCmdDefs[cmd].id | target, a, b, c, d);
                return 1;
            }
            break;
        case 8:
            if (g_KeyCmdDefs[cmd].key2 == 2) {
                QueueCommand(g_KeyCmdDefs[cmd].id | target, a, b, c, d);
                return 1;
            }
            break;
        case 0x10:
            if (g_KeyCmdDefs[cmd].key2 == 2 && (g_KeyCmdDefs[cmd].flags & 0x400000)) {
                QueueCommand(g_KeyCmdDefs[cmd].id | target, a, b, c, d);
                return 1;
            }
            break;
        case 0x20:
            if (g_KeyCmdDefs[cmd].key2 == 0x10) {
                QueueCommand(g_KeyCmdDefs[cmd].id | target, a, b, c, d);
                return 1;
            }
            break;
        }
    }
    switch (event) {
    case 0x200:
        if (g_KeyCmdDefs[cmd].key2 == 0x800) {
            QueueCommand(g_KeyCmdDefs[cmd].id | target, a, b, c, d);
            return 1;
        }
        break;
    case 0x100:
        if (g_KeyCmdDefs[cmd].key2 == 0x400) {
            QueueCommand(g_KeyCmdDefs[cmd].id | target, a, b, c, d);
            return 1;
        }
        break;
    case 0x10:
        if (g_KeyCmdDefs[cmd].key2 == 2 && (g_KeyCmdDefs[cmd].flags & 0x400000)) {
            QueueCommand(g_KeyCmdDefs[cmd].id | target, a, b, c, d);
            return 1;
        }
        break;
    }
    return 0;
}

// 0x464310: hides all the overlays.
void HideOverlays(void)
{
    g_Unknown9f36a4 = 0;
    g_Unknown9f36a8 = 0;
    g_Unknown9f36ac = 0;
    g_ShowHelp = 0;
    g_ShowLegend = 0;
    g_Unknown9f36b0 = 0;
    g_Unknown9f36cc = 0;
    g_ShowMap = 0;
    g_Unknown9f36c0 = 0;
    g_Unknown9f36c4 = 0;
    g_Unknown9f36d0 = 0;
    g_Unknown9f36d4 = 0;
}

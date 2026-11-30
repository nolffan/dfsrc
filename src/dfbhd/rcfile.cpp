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

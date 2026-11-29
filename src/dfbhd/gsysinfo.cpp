// gsysinfo.cpp -- GLib2's hardware object g_Ghw and the report of the
// system (the speed of the CPU, the memory) in GHW.TXT.
// Reconstructed for dfsrc from dfbhd.exe (0x5af170..0x5afcd0).

#include <windows.h>
#include <d3d8.h>
#include "glib.h"

// 0x5af170: its initialiser clears it; its destructor (0x5af190) is empty.
GHW g_Ghw;                          // 0xe9e560

// 0x5af1a0: the speed of the CPU (rdtsc against QueryPerformanceCounter), todo.
// 0x5af3b0: GHW::LogSysInfo, todo.

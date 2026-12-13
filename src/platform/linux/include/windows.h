/* windows.h -- Linux: DXVK Native's windows.h (ext/dxvk, the types of COM
 * and Direct3D), then the rest of Win32 that the game uses
 * (dfsrc_win32.h). docs/PORTING.md tells the design. */
#ifndef DFSRC_LINUX_WINDOWS_H
#define DFSRC_LINUX_WINDOWS_H
/* DXVK's MEMORYSTATUS has only 2 of the 8 fields: renamed out of the way,
 * dfsrc_win32.h has the whole structure */
#define MEMORYSTATUS dxvk_MEMORYSTATUS
#include_next <windows.h>
#undef MEMORYSTATUS
#include "dfsrc_win32.h"
/* as Windows' windows.h, without WIN32_LEAN_AND_MEAN */
#ifndef WIN32_LEAN_AND_MEAN
#include <mmsystem.h>
#include <winsock.h>
#endif
#endif

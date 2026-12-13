/* dsound.h -- Linux: nothing. The modern build (DFSRC_MODERN) plays the
 * sound through SDL2 and calls no DirectSound (dsound.c), and the Linux
 * build is the modern build. */
#ifndef DFSRC_LINUX_DSOUND_H
#define DFSRC_LINUX_DSOUND_H
#include <windows.h>
#include <mmreg.h>
#ifndef DFSRC_MODERN
#error "dsound.h: the Linux build is the modern build (DFSRC_MODERN)"
#endif
#endif

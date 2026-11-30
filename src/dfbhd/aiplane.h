// aiplane.h -- the AI of the aircraft (aiplane.cpp, package P3).

#ifndef AIPLANE_H
#define AIPLANE_H

#include "tokfile.h"

extern "C" {
int ParseFile(char *file, PARSEFN fn, int magic);            // 0x4c6230
int ParsePlane(TOKENS *tokens, int line);                    // 0x449900
void ClearPlanes(void);                                      // 0x4498b0
int ComparePlaneWeapons(const void *a, const void *b);       // 0x44b680
}

#endif

// aiplane.h -- the AI of the aircraft (aiplane.cpp, package P3).

#ifndef AIPLANE_H
#define AIPLANE_H

extern "C" {
void ClearPlanes(void);                                      // 0x4498b0
int ComparePlaneWeapons(const void *a, const void *b);       // 0x44b680
}

#endif

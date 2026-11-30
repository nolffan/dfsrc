// vehicle.h -- the vehicles: the controls, the helicopters and their
// weapon bays, the rotors, the FARP (P3 adds to it through P2).
// Owner: P2.

#ifndef VEHICLE_H
#define VEHICLE_H

#include "object.h"

#define HELI_BAYS   14                          // 6 inner bays, 8 bays on the wings

#define HELI_WINGS  0x40                        // HELI.flags: the wings are on
#define HELI_INNER  0x800                       // HELI.flags: the inner bays can be used

// The part of OBJECT that a helicopter uses (from OBJECT+0x18c).
struct HELI {
    unsigned int flags;                         // +0x00 (OBJECT+0x18c)
    char unknown04[0x44 - 0x04];
    short rounds;                               // +0x44 (0x1d0), the rounds of the gun
    unsigned char bays[HELI_BAYS];              // +0x46 (0x1d2): the weapon (low 4 bits) and its count
    char unknown54[0x64 - 0x54];
    short boost;                                // +0x64 (0x1f0)
    char unknown66;
    char unknown67;                             // +0x67 (0x1f3)
};

#define HELIOF(o) ((HELI *)((char *)(o) + 0x18c))

// The ranges of the sensors (OBJECT+0x146, +0x148).
#define OBJ_NEAR(o) (*(short *)((char *)(o) + 0x146))
#define OBJ_FAR(o) (*(short *)((char *)(o) + 0x148))

#endif

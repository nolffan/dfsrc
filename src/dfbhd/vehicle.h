// vehicle.h -- the vehicles: the controls, the helicopters and their
// weapon bays, the rotors, the FARP (P3 adds to it through P2).
// Owner: P2.

#ifndef VEHICLE_H
#define VEHICLE_H

#include "object.h"

// A field of an object that object.h does not name yet (as dialog.h).
#ifndef OBJ_FIELD
#define OBJ_FIELD(o, type, off) (*(type *)((char *)(o) + (off)))
#endif

#define HELI_BAYS   14                          // 6 inner bays, 8 bays on the wings

#define HELI_WINGS  0x40                        // HELI.flags: the wings are on
#define HELI_INNER  0x800                       // HELI.flags: the inner bays can be used

// The part of OBJECT that a helicopter uses (from OBJECT+0x18c).
struct HELI {
    unsigned int flags;                         // +0x00 (OBJECT+0x18c)
    unsigned int unknown04;                     // +0x04 (0x190)
    unsigned int unknown08;                     // +0x08 (0x194)
    int collective;                             // +0x0c (0x198), the last value of the throttle axis
    int throttle;                               // +0x10 (0x19c), 0..0x1fff
    int wantthrottle;                           // +0x14 (0x1a0), the throttle of an altitude key (0: none)
    int oldthrottle;                            // +0x18 (0x1a4), the throttle of the last frame
    int clearance;                              // +0x1c (0x1a8), the height of the model over the ground
    struct OBJECT *aimtarget;                   // +0x20 (0x1ac), the object in the line of the gun
    short pedal;                                // +0x24 (0x1b0), the turn of the tail rotor
    unsigned short unknown26;                   // +0x26 (0x1b2)
    unsigned short gauges[4];                   // +0x28 (0x1b4)
    char unknown30[0x34 - 0x30];
    short viewx;                                // +0x34 (0x1c0), the angles of the view
    short viewy;                                // +0x36 (0x1c2)
    short viewdx;                               // +0x38 (0x1c4), their change in a frame
    short viewdy;                               // +0x3a (0x1c6)
    short unknown3c;                            // +0x3c (0x1c8)
    short unknown3e;                            // +0x3e (0x1ca)
    short unknown40;                            // +0x40 (0x1cc)
    unsigned short unknown42;                   // +0x42 (0x1ce)
    short rounds;                               // +0x44 (0x1d0), the rounds of the gun
    unsigned char bays[HELI_BAYS];              // +0x46 (0x1d2): the weapon (low 4 bits) and its count
    char unknown54[0x60 - 0x54];
    unsigned short sound;                       // +0x60 (0x1ec)
    short unknown62;                            // +0x62 (0x1ee)
    short boost;                                // +0x64 (0x1f0)
    char unknown66;                             // +0x66 (0x1f2)
    char unknown67;                             // +0x67 (0x1f3)
};

#define HELIOF(o) ((HELI *)((char *)(o) + 0x18c))

// The ranges of the sensors (OBJECT+0x146, +0x148).
#define OBJ_NEAR(o) (*(short *)((char *)(o) + 0x146))
#define OBJ_FAR(o) (*(short *)((char *)(o) + 0x148))

// The names of the bays (0x625910) and of the weapons (0x625980) in the
// loadout files (airweapons.cpp).
struct BAYNAME {
    char *name;
    int bay;
};

struct WEAPONNAME {
    char *name;
    int weapon;
};

// A weapon of the bays (0x6259a8, 8 bytes): its weapon slot, and its
// weight: mul for each round and add.
struct BAYWEAPON {
    int slot;                                   // +0x00
    unsigned char mul;                          // +0x04
    unsigned char add;                          // +0x05
    short unknown06;
};

// The state of the force feedback of the player's helicopter (0x817658,
// farp.cpp; 0x2c bytes): the shared file mapping of the FARP gets a copy
// of it. A byte that is 0xff starts its effect, then counts down.
struct FFSTATE {
    int unknown00[4];                           // +0x00
    int rotor;                                  // +0x10 (0x817668)
    int angle;                                  // +0x14 (0x81766c)
    int unknown18;                              // +0x18
    int rumble;                                 // +0x1c (0x817674)
    unsigned char spring;                       // +0x20 (0x817678)
    unsigned char crash;                        // +0x21 (0x817679)
    unsigned char flare;                        // +0x22 (0x81767a)
    unsigned char left;                         // +0x23 (0x81767b), a weapon of the left wing fired
    unsigned char right;                        // +0x24 (0x81767c)
    unsigned char unknown25;                    // +0x25 (0x81767d)
    unsigned char baymove;                      // +0x26 (0x81767e): 1 open, 0xff closed
    unsigned char baydone;                      // +0x27 (0x81767f)
    unsigned char gearmove;                     // +0x28 (0x817680): 1 down, 0xff up
    unsigned char geardone;                     // +0x29 (0x817681)
    char unknown2a[2];
};

#endif

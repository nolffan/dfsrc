// arty.cpp -- the artillery ("ARTYRND", "USEGUN") and the weapons of the
// vehicles: the ammunition of a vehicle (OBJECT+0x190; -1: it does not
// run out; the maximum is in its definition) and its weapon (+0x1a4).
// Reconstructed for dfsrc from dfbhd.exe (0x4d2200..0x4d4e00 in the map;
// its boundaries are not proven). The name of the file is ours.
// Written: the ammunition of the vehicles 0x4d47b0..0x4d4880. Todo: the
// other functions.

#include "object.h"
#include "action.h"
#include "game.h"

extern "C" {
WEAPON *VehicleWeapon(OBJECT *obj);
int VehicleAmmo(OBJECT *obj, int cls);
int VehicleUseAmmo(int n, OBJECT *obj, int cls);
int VehicleAddAmmo(OBJECT *obj, int n, int cls);
int VehicleSetAmmo(OBJECT *obj, int n, int cls);
}

// The ammunition of a vehicle and its maximum (the definition at +0x1dc).
#define VEHAMMO(obj) OBJFIELD(obj, 0x190)
#define VEHMAXAMMO(obj) (((int *)OBJFIELD(obj, 0x1dc))[4])

// 0x4d47b0: the weapon of the vehicle obj (its definition has the flag
// 0x20), or 0.
WEAPON *VehicleWeapon(OBJECT *obj)
{
    if (obj->def && (obj->def->flags & 0x20))
        return (WEAPON *)((char *)obj + 0x1a4);
    return 0;
}

// 0x4d47d0: the rounds of the vehicle obj (of every class).
int VehicleAmmo(OBJECT *obj, int cls)
{
    return VEHAMMO(obj);
}

// 0x4d47e0: takes n rounds from the vehicle obj.
int VehicleUseAmmo(int n, OBJECT *obj, int cls)
{
    int a;

    a = VEHAMMO(obj);
    if (a == -1)
        return a;
    a -= n;
    if (a < 0)
        a = 0;
    VEHAMMO(obj) = a;
    return a;
}

// 0x4d4810: gives n rounds to the vehicle obj, to its maximum.
int VehicleAddAmmo(OBJECT *obj, int n, int cls)
{
    int a;
    int max;

    a = VEHAMMO(obj);
    if (a == -1)
        return a;
    a = VEHAMMO(obj) + n;
    max = VEHMAXAMMO(obj);
    if (a > max)
        a = max;
    VEHAMMO(obj) = a;
    return a;
}

// 0x4d4850: sets the rounds of the vehicle obj to n, to its maximum.
int VehicleSetAmmo(OBJECT *obj, int n, int cls)
{
    int a;
    int max;

    if (VEHAMMO(obj) == -1)
        return -1;
    a = n;
    max = VEHMAXAMMO(obj);
    if (a > max)
        a = max;
    VEHAMMO(obj) = a;
    return a;
}

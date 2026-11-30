// guns.cpp -- the AI of the armed vehicles (the guns: "20mm", "agun").
// Reconstructed for dfsrc from dfbhd.exe (0x450a00..0x4545a0).

#include "dialog.h"

extern "C" {
int Unknown44d6d0(OBJECT *obj, int *msg);                    // 0x44d6d0
int Unknown44d9f0(OBJECT *obj, int *msg);                    // 0x44d9f0
void Unknown450630(OBJECT *obj);                             // 0x450630
void Unknown4539d0(OBJECT *obj);                             // 0x4539d0
void Unknown4545a0(OBJECT *obj);                             // 0x4545a0
}

// 0x450c20
int VehicleCommand450c20(OBJECT *obj, int *msg)
{
    if (VEHAI_OF(obj)) {
        if (*msg != 4)
            return 0;
        VEHAI_OF(obj)->state = 15;
    }
    return 1;
}

// 0x450d20
void VehicleMode40(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    ai->mode = 0x40;
    obj->info->unknown108 = 0;
    ai->unknownc0 = 0;
    ai->unknownbc = 0;
}

// 0x450d50: near: VC6 keeps zero in a register (9 bytes). A dead vehicle sends the command 5.
void VehicleDead(OBJECT *obj)
{
    VEHMSG msg;

    if (VEHAI_OF(obj) && obj->health <= 0) {
        msg.type = 5;
        msg.vehicle = VEHAI_OF(obj) - g_VehAIs;
        msg.unknown04 = 0;
        msg.unknown08 = 0;
        AddVehMsg(&msg);
    }
}

// 0x450dd0
int VehicleCommand450dd0(OBJECT *obj, int *msg)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai && !Unknown44d6d0(obj, msg) && !Unknown44d9f0(obj, msg)) {
        if (*msg != 5)
            return 0;
        ai->state = 15;
    }
    return 1;
}

// 0x4523a0
void ClearAI314(OBJECT *obj)
{
    if (VEHAI_OF(obj))
        VEHAI_OF(obj)->unknown314 = 0;
}

// 0x4539b0
void SetAIMode10(OBJECT *obj)
{
    if (VEHAI_OF(obj))
        VEHAI_OF(obj)->mode = 0x10;
}

// 0x453d30
void VehicleMode10b(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai) {
        obj->info->unknown108 = 0;
        ai->unknownc0 = 0;
        ai->unknownbc = 0;
        ai->mode = 0x10;
    }
}

// 0x453d60
void Call4539d0(OBJECT *obj)
{
    Unknown4539d0(obj);
}

// 0x454040
int VehicleCommand454040(OBJECT *obj, int *msg)
{
    if (VEHAI_OF(obj)) {
        if (*msg != 4)
            return 0;
        VEHAI_OF(obj)->state = 24;
    }
    return 1;
}

// 0x454120
void VehicleMode40b(OBJECT *obj)
{
    VEHAI *ai = VEHAI_OF(obj);

    if (ai) {
        obj->info->unknown108 = 0;
        ai->unknownc0 = 0;
        ai->unknownbc = 0;
        ai->mode = 0x40;
    }
}

// 0x454580
void Call4545a0(OBJECT *obj)
{
    Unknown4545a0(obj);
}

/* extcall.c -- a call of the game through a function that is given at
 * run time (a structure of 0x20 bytes that starts with the value 0x2c).
 * Nothing in the image sets the function: without it the call gives -1.
 * Reconstructed for dfsrc from dfbhd.exe (0x56f1f0..0x56f250); a C object
 * of NovaLogic's C library (its statics are 0xe939b8 and 0xe939c0).
 */

#include <string.h>
#include "nlib.h"

static int s_Available;
static EXTFUNC s_Func;

/* 0x56f1f0: 0, or -1 if the function is not there or fails. */
int ext_Call(int a, int b, int c)
{
    EXTARGS args;

    if (!s_Available)
        return -1;
    memset(&args, 0, sizeof(args));
    args.a = a;
    args.size = 0x2c;
    args.b = b;
    args.c = c;
    return s_Func(&args) >= 0 ? 0 : -1;
}

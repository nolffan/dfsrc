// dplay_none.cpp -- Linux: in the place of src/dfbhd/dplay.cpp, the
// DirectPlay driver of NetAPI. DirectPlay (its TCP/IP, modem, serial and
// IPX sessions and its lobby) does not exist on Linux: the driver's Init
// fails, as dplay.cpp's when DirectPlay does not start, and NetAPI then
// has no session through it. The game's own driver (g_InetDriver, the
// sockets of netsock.cpp) is the network. docs/PORTING.md.
//
// The other files use three of dplay.cpp's names: g_DPlayDriver (netapi.cpp),
// dplay_FindError (gateapi.c) and dplay_Nop (the empty function of many
// tables).

#include <string.h>
#include <windows.h>
#include "netlib.h"

struct DPLAYERROR {
    HRESULT code;
    const char *name;
};

extern "C" {

void dplay_Nop(void) {}
int dplay_Zero(void) { return 0; }

// the search of an error's name in a table that ends with a null name
// (gateapi.c's GATEERROR has this layout)
DPLAYERROR *dplay_FindError(DPLAYERROR *t, HRESULT code)
{
    if (t) {
        while (t->name) {
            if (t->code == code)
                return t;
            t++;
        }
    }
    return 0;
}

static int Fail(void) { return -1; }
static int FailP(void *) { return -1; }
static int FailOpen(NETOPEN *) { return -1; }
static int FailJoin(NETAPISESSION *, const char *) { return -1; }
static int FailHost(const char *, int, int, const char *, int, int, int, int) { return -1; }
static int FailCreate(const char *, int, void *, int) { return -1; }
static void *NoMessage(void) { return 0; }
static int FailSend(void *, int) { return -1; }
static int FailSendTo(void *, int, int) { return -1; }
static char *NoName(int) { return 0; }
static int FailSetName(int, char *) { return -1; }
static int FailId(int) { return -1; }
static int FailPorts(short, unsigned short) { return -1; }
static int FailMode(int) { return -1; }
static int FailPort(unsigned long *) { return -1; }
static int FailAddr(int, int *) { return -1; }
static int FailRaw(void *, int, int, short) { return -1; }
static int FailAddrPort(int, int *, unsigned short *) { return -1; }

NETDRIVER g_DPlayDriver = {
    Fail, dplay_Nop, FailOpen, FailP, FailP,
    Fail, dplay_Nop, Fail, Fail,
    FailJoin, FailHost, Fail, FailCreate,
    Fail, dplay_Zero, NoMessage, FailSend,
    FailSend, FailSendTo, FailSendTo, FailSend, NoName,
    FailSetName, FailId,
    dplay_Nop, FailPorts,
    FailMode, FailPort,
    FailMode, FailAddr,
    FailRaw, Fail,
    FailAddrPort, dplay_Nop,
};

}

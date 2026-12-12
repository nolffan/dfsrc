/*
 * blk_nwgate.h -- a block of globals (gblocks.h tells why it is one object).
 */
#ifndef BLK_NWGATE_H
#define BLK_NWGATE_H

/* 0x9ddb10, 0x194 bytes (serverlog.cpp): the reply of the NovaWorld gate.
 * NwGateLogin (0x485640, novaworld.cpp) clears it; the status reports of
 * the server (serverlog.cpp, serverstat.cpp) use the names of its fields
 * from +0x100. */
struct NWGATE {
    char unknown00[0x20];
    char cus[0x20];                             /* +0x20, "CUS" */
    char pvt[0x20];                             /* +0x40, "PVT" */
    char unknown60[0x100 - 0x60];
    char key[0x20];                             /* +0x100, pvt with a host password, else cus */
    unsigned long postaddr;                     /* +0x120, "POSTIPADDRESS" */
    int postport;                               /* +0x124, "POSTIPPORT" */
    char unknown128[0x14c - 0x128];
    char metaddr[0x20];                         /* +0x14c, "METIPADDRESS" */
    int metport;                                /* +0x16c, "METIPPORT" */
    char metlabel[0x20];                        /* +0x170, "METLABEL" */
    unsigned long addr;                         /* +0x190, the address of metaddr */
};
extern struct NWGATE g_NwGate;                               // 0x9ddb10
/* 0x6c bytes: key .. metaddr; +0x20 the address, +0x24 the port */
#define g_StatusLobby (g_NwGate.key)                         // 0x9ddc10
#define g_StatusPort (g_NwGate.metport)                      // 0x9ddc7c
#define g_StatusLabel (g_NwGate.metlabel)                    // 0x9ddc80
#define g_StatusAddr (*(int *)&g_NwGate.addr)                // 0x9ddca0

#ifdef DFSRC_MODERN  /* the offsets (the scored build declares no more names) */
#include "gblocks.h"
GBLOCK_AT(struct NWGATE, addr, 0x190);
typedef char gblock_check_nwgate[sizeof(struct NWGATE) == 0x194 ? 1 : -1];
#endif

#endif /* BLK_NWGATE_H */

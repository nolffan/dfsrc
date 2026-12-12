/*
 * nwgate.h -- the reply of the NovaWorld gate (g_NwGate, 0x194 bytes at
 * 0x9ddb10).
 *
 * NwGateLogin (novaworld.cpp) clears the 0x194 bytes and fills the fields
 * from the reply of the gate. The status reports of the server
 * (serverlog.cpp, serverstat.cpp) read the key, the address and the port
 * of the meeting server from the same object. Before, our source declared
 * these as separate globals (g_StatusLobby, g_StatusPort, g_StatusLabel,
 * g_StatusAddr): the reports did not see what the gate wrote. Now they are
 * names of the fields.
 */
#ifndef NWGATE_H
#define NWGATE_H

struct NWGATE {
    char unknown00[0x20];
    char cus[0x20];                             // +0x20, "CUS"
    char pvt[0x20];                             // +0x40, "PVT"
    char unknown60[0x100 - 0x60];
    char key[0x20];                             // +0x100, pvt with a host password, else cus
    unsigned long postaddr;                     // +0x120, "POSTIPADDRESS"
    int postport;                               // +0x124, "POSTIPPORT"
    char unknown128[0x14c - 0x128];
    char metaddr[0x20];                         // +0x14c, "METIPADDRESS"
    int metport;                                // +0x16c, "METIPPORT"
    char metlabel[0x20];                        // +0x170, "METLABEL"
    unsigned long addr;                         // +0x190, the address of metaddr
};
extern NWGATE g_NwGate;                                      // 0x9ddb10 (serverlog.cpp)

// The names that the status reports use: +0x20 the address, +0x24 the port.
#define g_StatusLobby (g_NwGate.key)                         // 0x9ddc10
#define g_StatusPort (g_NwGate.metport)                      // 0x9ddc7c
#define g_StatusLabel (g_NwGate.metlabel)                    // 0x9ddc80
#define g_StatusAddr (g_NwGate.addr)                         // 0x9ddca0

#endif /* NWGATE_H */

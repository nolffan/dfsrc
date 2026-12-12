/*
 * dfsrc_net.h -- the network additions of the modern build
 * (src/dfbhd/netcfg.cpp; docs/MULTIPLAYER.md).
 *
 * Without DFSRC_MODERN this header declares nothing: the scored build
 * must compile to the retail bytes.
 *
 * The settings are in network.cfg, in the game directory:
 *   master = <host>[:<port>]     the master server (tools/dfmaster.py)
 *   host = <host>[:<port>]       a server for the search of "LAN IP" games
 *   novaworld = <host>[:<port>]  the NovaWorld gate
 */
#ifndef DFSRC_NET_H
#define DFSRC_NET_H

#ifdef DFSRC_MODERN

#ifdef __cplusplus
extern "C" {
#endif

/* reads network.cfg (writes a commented one when there is none); gives
   the NovaWorld gate (*nwserver empty and *nwport 0 when not set) */
void DfsrcNetLoad(char *nwserver, int size, int *nwport);
/* 1 when network.cfg gives a master server */
int DfsrcNetMasterSet(void);
/* the address (network order) and the port of the master server; 0 when
   there is none or its name has no address */
int DfsrcNetMaster(unsigned long *addr, unsigned short *port);
/* the lobby name in the reports of a "LAN IP" server to the master */
const char *DfsrcNetLobby(void);
/* the search thread (connect.cpp): first 1 at the start of a search.
   Asks the master for its list and sends the search request to each
   server of network.cfg and of the list. */
void DfsrcNetEnum(int first);
/* a datagram of the search thread: 1 when it was the list of the master */
int DfsrcNetHandle(void *data, int size, unsigned long from, int port);
/* the reply of the NovaWorld gate (novaworld.cpp's g_NwGate, 0x194
   bytes): in retail g_StatusLobby .. g_StatusAddr are its fields */
char *DfsrcNwGate(void);

#ifdef __cplusplus
}
#endif

#define g_StatusLobby (DfsrcNwGate() + 0x100)                      /* 0x9ddc10 */
#define g_StatusPort  (*(int *)(DfsrcNwGate() + 0x16c))            /* 0x9ddc7c */
#define g_StatusLabel (DfsrcNwGate() + 0x170)                      /* 0x9ddc80 */
#define g_StatusAddr  (*(int *)(DfsrcNwGate() + 0x190))            /* 0x9ddca0 */

#endif /* DFSRC_MODERN */

#endif

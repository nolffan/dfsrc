// session.h -- the description of the network session (SESSION, 0xb0
// bytes, g_Session 0x9fb150, gameloop.cpp): its keys, its id, the options
// of the game and the names. The command map (cmap.cpp) shows the names
// and the options; other files test the options.

#ifndef SESSION_H
#define SESSION_H

#include <string.h>

// The description of the session (0xb0 bytes, g_Session at 0x9fb150).
struct SESSION {
    unsigned char key[32];                      // +0x00, random
    int id;                                     // +0x20, random, not 0
    int maxplayers;                             // +0x24, at most 51
    int unknown28;                              // +0x28
    unsigned int flags;                         // +0x2c, the options of the game
    char name[32];                              // +0x30, the host
    char unknown50[32];                         // +0x50
    char game[32];                              // +0x70, the name of the game
    unsigned char key2[32];                     // +0x90, random

    SESSION() { memset(this, 0, sizeof(*this)); Reset(); }
    void Reset(void);
    void Start(void);
};

extern "C" SESSION g_Session;                                // 0x9fb150 (gameloop.cpp)

// The fields of g_Session that other files use by their own names.
#define g_GameFlags (g_Session.flags)                        // 0x9fb17c
#define g_HostName (g_Session.name)                          // 0x9fb180
#define g_GameName (g_Session.game)                          // 0x9fb1c0

#endif

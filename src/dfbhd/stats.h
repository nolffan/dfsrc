// stats.h -- the statistics of the end of a game (GAMESCORE, 0x2bb8 bytes,
// g_GameStats 0x9f72e0, gameloop.cpp). clientmsg.cpp reads them from the
// message of the server, clientutil.cpp sets the winner and the scores of
// the teams, scores.cpp and score.cpp show them.

#ifndef STATS_H
#define STATS_H

// A column of the statistics (8 bytes).
struct STATSCOLUMN {
    int kind;                                   // +0x00
    char flags;                                 // +0x04
};

// A player of the statistics (0xa4 bytes).
struct STATSPLAYER {
    int id;                                     // +0x00
    char name[0x20];                            // +0x04, "name clan"
    char side;                                  // +0x24
    char unknown25;                             // +0x25
    int unknown28;                              // +0x28
    int unknown2c;                              // +0x2c
    int unknown30;                              // +0x30
    int unknown34;                              // +0x34
    int unknown38;                              // +0x38
    int unknown3c;                              // +0x3c
    int unknown40;                              // +0x40
    int values[24];                             // +0x44, one for each column
};

// The statistics of the end of the game (0x9f72e0). The values of the
// teams are five lines: g_ServerText (0x9f9e98) follows them.
struct GAMESCORE {
    int winner;                                 // +0x00, the team that won (1..4)
    int bluescore;                              // +0x04
    int redscore;                               // +0x08
    int numcols;                                // +0x0c
    STATSCOLUMN cols[24];                       // +0x10
    int numplayers;                             // +0xd0
    STATSPLAYER players[64];                    // +0xd4
    int numteams;                               // +0x29d4
    int teams[5][24];                           // +0x29d8, by the id of the column
};

extern GAMESCORE g_GameStats;                                // 0x9f72e0 (gameloop.cpp)

#endif

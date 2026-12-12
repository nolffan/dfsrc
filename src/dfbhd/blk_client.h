/*
 * blk_client.h -- a block of globals (gblocks.h tells why it is one object).
 */
#ifndef BLK_CLIENT_H
#define BLK_CLIENT_H

/* 0x71f4b8, 0xa7d94 bytes (dcb.cpp): the state of the client. InitClient
 * (0x4258d0) clears the block. The types of the parts: CNetClient
 * (client.h, netmsg.h), KILLENTRY, SCORETEAMS (client.h), NEXTLINK. */
struct CLIENTBLOCK {
    int done;                                   /* +0x00000, 0x71f4b8 */
    int u71f4bc;                                /* +0x00004 */
    int connected;                              /* +0x00008 */
    int u71f4c4;                                /* +0x0000c */
    int level;                                  /* +0x00010, 0x71f4c8 */
    int u71f4cc;                                /* +0x00014 */
    int ping;                                   /* +0x00018, 0x71f4d0 */
    char net[0xa7050];                          /* +0x0001c, 0x71f4d4, CNetClient */
    char s7c6524[0x40];                         /* +0xa706c, 0x7c6524 */
    int s7c6564;                                /* +0xa70ac */
    int overlaymode;                            /* +0xa70b0, 0x7c6568 */
    int s7c656c;                                /* +0xa70b4, the page of the list */
    int s7c6570;                                /* +0xa70b8, the entries of the kill list */
    char kills[64][0x30];                       /* +0xa70bc, 0x7c6574, KILLENTRY */
    char scoreteams[0x54];                      /* +0xa7cbc, 0x7c7174, SCORETEAMS */
    int joined;                                 /* +0xa7d10, 0x7c71c8 */
    int u7c71cc[3];                             /* +0xa7d14 */
    int gameevents;                             /* +0xa7d20, 0x7c71d8 */
    int u7c71dc;                                /* +0xa7d24 */
    int gamestate2;                             /* +0xa7d28, 0x7c71e0 */
    int gamestate3;                             /* +0xa7d2c */
    int gamestate4;                             /* +0xa7d30 */
    int gamestate1;                             /* +0xa7d34 */
    int s7c71f0;                                /* +0xa7d38 */
    short score1;                               /* +0xa7d3c, 0x7c71f4 */
    short u7c71f6;
    int score2;                                 /* +0xa7d40 */
    int score3;                                 /* +0xa7d44 */
    int s7c7200;                                /* +0xa7d48, 0x7c7200 */
    struct OBJECT *counterobj;                  /* +0xa7d4c, what the player takes over */
    int counterkind;                            /* +0xa7d50 */
    int counterstate;                           /* +0xa7d54 */
    int countertime;                            /* +0xa7d58 */
    int countertime2;                           /* +0xa7d5c */
    int countertime3;                           /* +0xa7d60 */
    struct OBJECT *s7c721c;                     /* +0xa7d64, the flag carrier */
    unsigned long time0;                        /* +0xa7d68, 0x7c7220 */
    unsigned long time1;                        /* +0xa7d6c */
    unsigned long time2;                        /* +0xa7d70 */
    int u7c722c;                                /* +0xa7d74 */
    int s7c7230;                                /* +0xa7d78, 0x7c7230 */
    unsigned char s7c7234;                      /* +0xa7d7c, the slot of the player */
    char s7c7235;                               /* +0xa7d7d */
    char s7c7236;                               /* +0xa7d7e */
    char u7c7237;
    int nextlink;                               /* +0xa7d80, 0x7c7238, NEXTLINK */
    int mscount;                                /* +0xa7d84, the ping time */
    int s7c7240;                                /* +0xa7d88 */
    unsigned short s7c7244;                     /* +0xa7d8c */
    unsigned short s7c7246;                     /* +0xa7d8e */
    unsigned short s7c7248;                     /* +0xa7d90 */
    unsigned short u7c724a;
};
extern struct CLIENTBLOCK g_ClientBlock;                     // 0x71f4b8
#define g_ClientDone (g_ClientBlock.done)                    // 0x71f4b8
#define g_ClientUnknown71f4bc (g_ClientBlock.u71f4bc)        // 0x71f4bc
#define g_ClientConnected (g_ClientBlock.connected)          // 0x71f4c0
#define g_ClientUnknown71f4c4 (g_ClientBlock.u71f4c4)        // 0x71f4c4
#define g_ClientLevel (g_ClientBlock.level)                  // 0x71f4c8
#define g_Ping (g_ClientBlock.ping)                          // 0x71f4d0
#define g_Net (*(CNetClient *)g_ClientBlock.net)             // 0x71f4d4
#define g_7c6524 (g_ClientBlock.s7c6524)                     // 0x7c6524
#define g_7c6564 (g_ClientBlock.s7c6564)                     // 0x7c6564
#define g_OverlayMode (g_ClientBlock.overlaymode)            // 0x7c6568
#define g_7c656c (g_ClientBlock.s7c656c)                     // 0x7c656c, the page of the list
#define g_7c6570 (g_ClientBlock.s7c6570)                     // 0x7c6570, the entries of the kill list
#define g_Kills (*(KILLENTRY (*)[64])g_ClientBlock.kills)    // 0x7c6574
#define g_ScoreTeams (*(SCORETEAMS *)g_ClientBlock.scoreteams) // 0x7c7174
#define g_ClientJoined (g_ClientBlock.joined)                // 0x7c71c8
#define g_GameEvents (g_ClientBlock.gameevents)              // 0x7c71d8
#define g_GameState2 (g_ClientBlock.gamestate2)              // 0x7c71e0
#define g_GameState3 (g_ClientBlock.gamestate3)              // 0x7c71e4
#define g_GameState4 (g_ClientBlock.gamestate4)              // 0x7c71e8
#define g_GameState1 (g_ClientBlock.gamestate1)              // 0x7c71ec
#define g_7c71f0 (g_ClientBlock.s7c71f0)                     // 0x7c71f0
#define g_Score1 (g_ClientBlock.score1)                      // 0x7c71f4
#define g_Score2 (g_ClientBlock.score2)                      // 0x7c71f8
#define g_Score3 (g_ClientBlock.score3)                      // 0x7c71fc
#define g_7c7200 (g_ClientBlock.s7c7200)                     // 0x7c7200
#define g_CounterObj (g_ClientBlock.counterobj)              // 0x7c7204
#define g_CounterKind (g_ClientBlock.counterkind)            // 0x7c7208
#define g_CounterState (g_ClientBlock.counterstate)          // 0x7c720c
#define g_CounterTime (g_ClientBlock.countertime)            // 0x7c7210
#define g_CounterTime2 (g_ClientBlock.countertime2)          // 0x7c7214
#define g_CounterTime3 (g_ClientBlock.countertime3)          // 0x7c7218
#define g_7c721c (g_ClientBlock.s7c721c)                     // 0x7c721c
#define g_ClientTime0 (g_ClientBlock.time0)                  // 0x7c7220
#define g_ClientTime1 (g_ClientBlock.time1)                  // 0x7c7224
#define g_ClientTime2 (g_ClientBlock.time2)                  // 0x7c7228
#define g_7c7230 (g_ClientBlock.s7c7230)                     // 0x7c7230
#define g_7c7234 (g_ClientBlock.s7c7234)                     // 0x7c7234
#define g_7c7235 (g_ClientBlock.s7c7235)                     // 0x7c7235
#define g_7c7236 (g_ClientBlock.s7c7236)                     // 0x7c7236
#define g_NextLink (*(NEXTLINK *)&g_ClientBlock.nextlink)    // 0x7c7238
#define g_MsCount (g_ClientBlock.mscount)                    // 0x7c723c
#define g_7c7240 (g_ClientBlock.s7c7240)                     // 0x7c7240
#define g_7c7244 (g_ClientBlock.s7c7244)                     // 0x7c7244
#define g_7c7246 (g_ClientBlock.s7c7246)                     // 0x7c7246
#define g_7c7248 (g_ClientBlock.s7c7248)                     // 0x7c7248

#ifdef DFSRC_MODERN  /* the offsets (the scored build declares no more names) */
#include "gblocks.h"
GBLOCK_AT(struct CLIENTBLOCK, net, 0x1c);
GBLOCK_AT(struct CLIENTBLOCK, s7c6524, 0x7c6524 - 0x71f4b8);
GBLOCK_AT(struct CLIENTBLOCK, kills, 0x7c6574 - 0x71f4b8);
GBLOCK_AT(struct CLIENTBLOCK, scoreteams, 0x7c7174 - 0x71f4b8);
GBLOCK_AT(struct CLIENTBLOCK, joined, 0x7c71c8 - 0x71f4b8);
GBLOCK_AT(struct CLIENTBLOCK, gameevents, 0x7c71d8 - 0x71f4b8);
GBLOCK_AT(struct CLIENTBLOCK, score1, 0x7c71f4 - 0x71f4b8);
GBLOCK_AT(struct CLIENTBLOCK, s7c7200, 0x7c7200 - 0x71f4b8);
GBLOCK_AT(struct CLIENTBLOCK, time0, 0x7c7220 - 0x71f4b8);
GBLOCK_AT(struct CLIENTBLOCK, s7c7230, 0x7c7230 - 0x71f4b8);
GBLOCK_AT(struct CLIENTBLOCK, nextlink, 0x7c7238 - 0x71f4b8);
GBLOCK_AT(struct CLIENTBLOCK, s7c7244, 0x7c7244 - 0x71f4b8);
typedef char gblock_check_clientblock[sizeof(struct CLIENTBLOCK) == 0xa7d94 ? 1 : -1];
#endif

#endif /* BLK_CLIENT_H */

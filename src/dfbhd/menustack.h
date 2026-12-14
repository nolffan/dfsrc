// menustack.h -- the stack of the menu records (dbf.cpp, 0xa02250..
// 0xa03390). The menus (menu.h) and dbf.cpp share it.

#ifndef MENUSTACK_H
#define MENUSTACK_H
#include "dfint.h"

// The record of a menu screen that the menus go to and come back from
// (0x54 bytes; dbf.cpp).
struct MENUREC {
    char name[0x20];                            // +0x00, the screen that it leaves
    DFINT unknown20;                              // +0x20
    DFINT unknown24;                              // +0x24
    DFINT unknown28;                              // +0x28
    void (*unknown2c)(void);                    // +0x2c, a function (mnucursor.cpp)
    DFINT unknown30;                              // +0x30
    char next[0x20];                            // +0x34, the screen that it goes to
};

// The stack of the menu records (0x1138 bytes, dbf.cpp). The top is one
// structure with the records: retail loads it again after each store to a
// record, and loads a pointer after each store to the top (MenuBack).
struct MENUSTACK {
    MENUREC *ptrs[50];                          // 0xa02258, the records the menus came from
    MENUREC rec[50];                            // 0xa02320 (rec[i].next: 0xa02354)
    int unknown;                                // 0xa03388, a flag of the menus (0 or 1)
    int top;                                    // 0xa0338c
};

extern MENUREC *g_CurMenu;                                   // 0xa02250 (dbf.cpp)
extern MENUSTACK g_Menus;                                    // 0xa02258 (dbf.cpp)
extern MENUREC g_GameLoopRec;                                // 0x63fc40 (gameloop.cpp)
extern MENUREC g_PostMenuRec;                                // 0x648a78 (mnupost.cpp)

#endif

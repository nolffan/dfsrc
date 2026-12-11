/*
 * medmain.c: the main window of the mission editor (range e07).
 *
 * The functions 0x42a290..0x42fbc0 of dfbhdmed.exe: the creation of the
 * main window, the check marks of the menus, the texts of the menus, the
 * buttons of the map, the start of the editor and the preferences.
 */
#include <windows.h>
#include <math.h>
#include <commctrl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* An item of a page (an object of the mission). The size is 0x17c. */
typedef struct MEDITEM {
    int f0;                     /* +0x00 */
    int f4;                     /* +0x04 */
    int type;                   /* +0x08 */
    int x;                      /* +0x0c */
    int y;                      /* +0x10 */
    int z;                      /* +0x14 */
    int f18;                    /* +0x18 */
    int f1c;                    /* +0x1c */
    char unknown20[0x24 - 0x20];
    int f24;                    /* +0x24 */
    char unknown28[0x50 - 0x28];
    int f50;                    /* +0x50 */
    int f54;                    /* +0x54 */
    char unknown58[0x5c - 0x58];
    int f5c;                    /* +0x5c */
    int f60;                    /* +0x60 */
    int f64;                    /* +0x64 */
    int f68;                    /* +0x68 */
    int f6c;                    /* +0x6c */
    int f70;                    /* +0x70 */
    int f74;                    /* +0x74 */
    int f78;                    /* +0x78 */
    int f7c;                    /* +0x7c */
    int f80;                    /* +0x80 */
    int f84;                    /* +0x84 */
    int f88;                    /* +0x88 */
    int f8c;                    /* +0x8c */
    char unknown90[0xcb - 0x90];
    signed char group1;         /* +0xcb */
    signed char group2;         /* +0xcc */
    char unknowncd[0xd8 - 0xcd];
    int model;                  /* +0xd8 the index in the model table */
    char unknowndc[0xe0 - 0xdc];
    int fe0;                    /* +0xe0 */
    char unknowne4[0x104 - 0xe4];
    int f104;                   /* +0x104 */
    int f108;                   /* +0x108 */
    int f10c;                   /* +0x10c */
    int f110;                   /* +0x110 */
    int f114;                   /* +0x114 */
    int f118;                   /* +0x118 */
    char f11c;                  /* +0x11c */
    char unknown11d[0x128 - 0x11d];
    int f128;                   /* +0x128 */
    char f12c;                  /* +0x12c */
    char unknown12d[0x17c - 0x12d];
} MEDITEM;

/* A page (a mission). The editor has two (PAGE_1, PAGE_2). The size is
   0x1951ec8. */
typedef struct MEDPAGE {
    char unknown0[0xa0];
    char fa0[0x4c8 - 0xa0];     /* +0xa0 */
    int f4c8;                   /* +0x4c8 */
    char unknown4cc[0x15c137c - 0x4cc];
    int nitems;                 /* +0x15c137c */
    MEDITEM items[8096];        /* +0x15c1380 */
    int nsel;                   /* +0x18b0500 the number of selected items */
    int sel[1];                 /* +0x18b0504 the indices of the selected items */
    char unknown18b0508[0x194fa58 - 0x18b0508];
    char tilestrip[0x1951ec8 - 0x194fa58]; /* +0x194fa58 */
} MEDPAGE;

/* A model of the model table (g_8c082c0). The size is 0x358. */
typedef struct MEDMODEL {
    char unknown0[0x20];
    int f20;                    /* +0x20 */
    char unknown24[0x28 - 0x24];
    int f28;                    /* +0x28 */
    char name[0x9c - 0x2c];     /* +0x2c */
    int f9c;                    /* +0x9c the loaded model */
    char unknowna0[0x358 - 0xa0];
} MEDMODEL;

extern MEDPAGE g_5fe7e0;    /* 0x5fe7e0 the page of the clipboard */
extern MEDPAGE g_1f506c0;   /* 0x1f506c0 a page for the copies */
extern MEDPAGE g_38a25a0[2];
extern MEDPAGE g_6b46340;   /* 0x6b46340 a page for the copies of tiles */    /* 0x38a25a0 the two pages */
extern int g_849833c;       /* 0x849833c the current page */

/* A list of the editor (0x444360..0x444c47: _STRINGLIST). The size is 0x14. */
typedef struct MEDLIST {
    void *head;                 /* +0x00 */
    void *tail;                 /* +0x04 */
    void *cur;                  /* +0x08 */
    void *mark;                 /* +0x0c */
    int count;                  /* +0x10 */
} MEDLIST;

/* A record of the undo list: the values (type, ...), then the items. */
typedef struct MEDUNDO {
    MEDLIST vals;               /* +0x00 */
    MEDLIST items;              /* +0x14 */
} MEDUNDO;

/* A ruler of an item type. The size is 0x24. */
typedef struct MEDRULER {
    char name[0x20];            /* +0x00 */
    int scale;                  /* +0x20 */
} MEDRULER;

/* The state of the editor (g_8498380). The other ranges use its fields
   as single globals (g_84983a0 = hwnd, ...). */
/* The image of a button (0x41fe30..0x421c74). The size is 0x2c. */
typedef struct MEDIMAGE {
    char unknown0[0x20];
    short w;                    /* +0x20 */
    short h;                    /* +0x22 */
    char unknown24[0x2c - 0x24];
} MEDIMAGE;

typedef struct MED {
    char classname[0x18];       /* +0x00 0x8498380 */
    HINSTANCE hinst;            /* +0x18 0x8498398 */
    char *cmdline;              /* +0x1c 0x849839c the command line */
    HWND hwnd;                  /* +0x20 0x84983a0 */
    char unknown24[0x60 - 0x24];
    HWND view3d;                /* +0x60 0x84983e0 */
    char unknown64[0x70 - 0x64];
    HMENU menu;                 /* +0x70 0x84983f0 */
    char unknown74[0x7c - 0x74];
    int unit;                   /* +0x7c 0x84983fc the width unit of the floater */
    int unith;                  /* +0x80 0x8498400 the height unit of the floater */
    char unknown84[0x108 - 0x84];
    HGDIOBJ f108;               /* +0x108 */
    char unknown10c[0x7581a0 - 0x10c];
    HWND list;                  /* +0x7581a0 0x8bf0520 */
    char unknown7581a4[0x758670 - 0x7581a4];
    int changed[2];             /* +0x758670 0x8bf09f0 the page was changed */
    int f758678;                /* +0x758678 */
    int f75867c;                /* +0x75867c */
    int f758680;                /* +0x758680 */
    int f758684;                /* +0x758684 */
    int nrulers[2];             /* +0x758688 */
    MEDRULER rulers[2][255];    /* +0x758690 the rulers of the item types */
    int nundosel;               /* +0x75ce48 the number of items in undosel */
    int undosel[(0x764ccc - 0x75ce4c) / 4]; /* +0x75ce4c the selection before an undo */
    int nsaved;                 /* +0x764ccc the number of saved selected items */
    int saved[(0x76cb50 - 0x764cd0) / 4]; /* +0x764cd0 the saved selection */
    MEDLIST undo[2];            /* +0x76cb50 0x8c04ed0 the undo lists */
    int f76cb78[2];             /* +0x76cb78 0x8c04ef8 the tiles of the pages */
    HWND bccw;                  /* +0x76cb80 0x8c04f00 the buttons of the floater */
    HWND bcw;                   /* +0x76cb84 0x8c04f04 */
    HWND bfh;                   /* +0x76cb88 0x8c04f08 */
    HWND bfv;                   /* +0x76cb8c 0x8c04f0c */
    HWND brst;                  /* +0x76cb90 0x8c04f10 */
    HWND bfloater;              /* +0x76cb94 0x8c04f14 */
    HWND bload;                 /* +0x76cb98 0x8c04f18 */
    HWND bsave;                 /* +0x76cb9c 0x8c04f1c */
    HWND bclr;                  /* +0x76cba0 0x8c04f20 */
    HWND listbox[2];            /* +0x76cba4 0x8c04f24 */
    char tileinfo[2][64];       /* +0x76cbac 0x8c04f2c */
    char tilestrip[2][64];      /* +0x76cc2c 0x8c04fac */
    MEDIMAGE images[18];        /* +0x76ccac 0x8c0502c the images of the buttons */
    int f76cfc4;                /* +0x76cfc4 0x8c05344 */
    int f76cfc8;                /* +0x76cfc8 0x8c05348 */
    int f76cfcc;                /* +0x76cfcc 0x8c0534c */
    char unknown76cfd0[0x76d0d0 - 0x76cfd0];
    int f76d0d0;                /* +0x76d0d0 */
    int f76d0d4;                /* +0x76d0d4 */
    HWND f76d0d8;               /* +0x76d0d8 0x8c05458 */
    int f76d0dc;                /* +0x76d0dc */
    void *f76d0e0;              /* +0x76d0e0 the preferences */
    void *f76d0e4;              /* +0x76d0e4 */
    void *f76d0e8;              /* +0x76d0e8 */
} MED;


/* The globals of this file. */
MENUITEMINFO g_568068;      /* 0x568068 for the texts of the mouse menu */
MENUITEMINFO g_568298;      /* 0x568298 for the texts of the item menu */
MENUITEMINFO g_5682c8;      /* 0x5682c8 for the texts of the main menu */

/* The globals of other ranges (the main file of the editor). */
extern HMENU g_84983f0;     /* 0x84983f0 the main menu */
extern HMENU g_84983f4;     /* 0x84983f4 the mouse menu */
extern int g_8498320;       /* 0x8498320 */
extern int g_8498328;       /* 0x8498328 */
extern int g_8c05450;       /* 0x8c05450 */
extern int g_8498330;       /* 0x8498330 */
extern int g_849831c;       /* 0x849831c the view mode (0, 1, 2, 4) */
extern int g_849832c;       /* 0x849832c */
extern int g_8498338;       /* 0x8498338 the size of the grid (1/256 m) */
extern HWND g_8498424;      /* 0x8498424 the window of the grid size */
extern MED g_8498380;       /* 0x8498380 the state of the editor */
extern HINSTANCE g_8498398; /* 0x8498398 the instance */
extern HWND g_84983a0;      /* 0x84983a0 the main window */
extern int g_8c04ef8[2];    /* 0x8c04ef8 */
extern int g_8bf0a04;       /* 0x8bf0a04 */
extern int g_8c09838;       /* 0x8c09838 */
extern int g_8c09820;       /* 0x8c09820 */
extern int g_8c09c40;       /* 0x8c09c40 */
extern int g_8c09c44;       /* 0x8c09c44 */
extern int g_8c09c48;       /* 0x8c09c48 */
extern int g_8c09c4c;       /* 0x8c09c4c */
extern int g_8c09c50;       /* 0x8c09c50 */
extern int g_8498300;       /* 0x8498300 flags */
extern int g_8498340;       /* 0x8498340 */
extern int g_8bf09f0[2];    /* 0x8bf09f0 the page was changed */
extern int g_8c09894;       /* 0x8c09894 */
extern HWND g_84983e0;      /* 0x84983e0 */
extern HWND g_84983d8;      /* 0x84983d8 the window of the map */
extern int g_8c0984c;       /* 0x8c0984c */
extern int g_8c09850;       /* 0x8c09850 */
extern int g_8c09854;       /* 0x8c09854 */
extern int g_8c09858;       /* 0x8c09858 */
extern int g_8c0985c;       /* 0x8c0985c */
extern int g_8c09860;       /* 0x8c09860 */
extern MEDMODEL *g_8c082c0;
extern int g_8498334;       /* 0x8498334 */
extern int g_8c09884;       /* 0x8c09884 */
extern int g_8c09888;       /* 0x8c09888 */
extern float g_8c09c10;     /* 0x8c09c10 the zoom */ /* 0x8c082c0 the model table */

/* The functions of other ranges. */
char *med_444c60(const char *section, const char *key);    // 0x444c60 the text of a key
BOOL CALLBACK med_414830(HWND, UINT, WPARAM, LPARAM);      // 0x414830 a dialog procedure
BOOL CALLBACK med_409280(HWND, UINT, WPARAM, LPARAM);      // 0x409280 a dialog procedure
BOOL CALLBACK med_40e110(HWND, UINT, WPARAM, LPARAM);      // 0x40e110 the NUMERICMC dialog procedure
int med_414820(void);                                      // 0x414820
void med_43d690(MEDPAGE *pg);                              // 0x43d690
void med_417100(MEDPAGE *pg);                              // 0x417100
void med_436680(MEDPAGE *pg);                              // 0x436680 clears a page
void med_43e0f0(MEDPAGE *dst, MEDPAGE *src, int a, int b, int c, int d, int e); // 0x43e0f0 copies the selection
int med_424f90(MEDPAGE *pg, int x, int y);                // 0x424f90 the height of the ground
void med_43f090(MEDPAGE *dst, int *item, int dx, int dy, int dz, int e); // 0x43f090 adds a copy of an item
void med_43d3d0(MEDPAGE *pg);                              // 0x43d3d0 deletes the selected items
BOOL CALLBACK med_401f70(HWND, UINT, WPARAM, LPARAM);      // 0x401f70 the STATUSDIALOG procedure
int med_4439b0(const char *name, int *info);               // 0x4439b0 loads a model
void med_444f70(char *name, const char *ext);              // 0x444f70 sets the extension
void med_420bc0(MEDIMAGE *img);                            // 0x420bc0 clears an image
int med_420800(MEDIMAGE *img, const char *name);           // 0x420800 loads an image
void med_41fe50(MEDIMAGE *img);                            // 0x41fe50 frees an image
void med_4309d0(MEDIMAGE *img, int a, int b, int c, int w, int h); // 0x4309d0 (e08)
int med_419820(MEDPAGE *pg, int i);                        // 0x419820 the item is visible
void med_43d280(MEDPAGE *pg, int i);                       // 0x43d280 selects an item
void med_444600(MEDLIST *l);                               // 0x444600 sl_Init
int med_444620(MEDLIST *l);                                // 0x444620 sl_Count
void *med_444630(MEDLIST *l);                              // 0x444630 sl_Head (the data)
void *med_444650(MEDLIST *l);                              // 0x444650 sl_Tail (the data)
void med_4446f0(MEDLIST *l, void *data);                   // 0x4446f0 sl_AddTail
void *med_444740(MEDLIST *l);                              // 0x444740 sl_RemoveHead
void *med_4447c0(MEDLIST *l);                              // 0x4447c0 sl_RemoveTail
void *med_444800(MEDLIST *l);                              // 0x444800 sl_First
void *med_444840(MEDLIST *l);                              // 0x444840 sl_Current
int *med_425730(int a, int b);                             // 0x425730 the position of a tile
void med_448c70(void *a);                                  // 0x448c70
void med_43d240(MEDPAGE *pg);                              // 0x43d240 clears the selection
extern HWND g_8bf0520;      /* 0x8bf0520 */
extern int g_8bf0524;       /* 0x8bf0524 */
void med_42df30(MED *med, int dx, int dy, int dz, int ground, int snap);
void med_42e200(MED *med);
void *med_444670(MEDLIST *l);                              // 0x444670 sl_RemoveHead (the data)
void *med_444860(MEDLIST *l);                              // 0x444860 sl_Next
void med_42d8b0(MED *med, int a, int b, int c);            // 0x42d8b0 (e07) rotates the selection
void med_42f8d0(MED *med, int a, int b, int c, int d, int e, int f, int g); // 0x42f8d0 (e07)
void med_4256e0(int tiles, int id, int x, int y, unsigned char c, unsigned short d); // 0x4256e0 moves a tile
void med_42ee60(MED *med);                                 // 0x42ee60 (e07)
void med_42f1f0(MED *med, MEDLIST *items);                 // 0x42f1f0 (e07)
int med_4255f0(int tiles, int type, int x, int y, char c, int d); // 0x4255f0 adds a tile
void *med_444820(MEDLIST *l);                              // 0x444820 sl_Last
void med_4448c0(MEDLIST *l, void *data);                   // 0x4448c0 sl_SetCurrent
void med_4448e0(MEDLIST *l);                               // 0x4448e0 sl_Mark
void med_4448f0(MEDLIST *l);                               // 0x4448f0 sl_ToMark
void med_425680(int a, int b);                             // 0x425680 removes a tile
void med_444780(MEDLIST *l, void *data);
void med_43d350(MEDPAGE *pg, int i);                       // 0x43d350 selects an item
int med_48fd40(const char *name);                          // 0x48fd40 the file exists
typedef int (*MEDTOKFN)(void *tok);
void med_444ff0(const char *name, MEDTOKFN fn, int key);   // 0x444ff0 reads a token file
int med_423a70(int id);                                    // 0x423a70 the model of an id
int med_43ce10(MEDPAGE *pg, int a, int b, int c, int d);   // 0x43ce10 adds an item
int med_42fd00(void *tok);
int med_4250e0(const char *name);                          // 0x4250e0 loads the tiles
void med_4301b0(MED *med, const char *name);
void med_425270(int tiles, const char *name);
void med_425420(int tiles);
void med_4843f0(void);                                     // 0x4843f0
void med_484250(void *a, int b);                           // 0x484250
extern char g_8498220[];    /* 0x8498220 */
void med_420bd0(void);                                     // 0x420bd0
extern int g_5fe730;        /* 0x5fe730 */
extern HINSTANCE g_5fe740;  /* 0x5fe740 */
void med_48f320(void);                                     // 0x48f320
void med_48f400(void);                                     // 0x48f400
void med_48f440(void);                                     // 0x48f440
void med_48f9e0(void);                                     // 0x48f9e0
void med_4903a0(void);                                     // 0x4903a0
extern int g_8c0a274;       /* 0x8c0a274 */
extern int g_568060;        /* 0x568060 the letter of the CD drive (from assets.cd) */
extern char g_8c09700[];    /* 0x8c09700 the name of the PFF file of the mod */
extern char g_4aaa08[8][16];/* 0x4aaa08 the names of the PFF files ("exp4.pff") */
void *med_4904b0(const char *name);                        // 0x4904b0 opens a PFF file
void med_490380(int i, void *pff);                         // 0x490380 sets a PFF file
void *med_48f1f0(const char *name);                        // 0x48f1f0 loads a text file
void med_444c50(void *text);                               // 0x444c50 sets the text file
extern void *g_8beb8b8;     /* 0x8beb8b8 medtext.bin */
extern void *g_8beb8bc;     /* 0x8beb8bc gametext.bin */
extern void *g_8beb8c8;     /* 0x8beb8c8 meditems.bin */
void med_42a290(HINSTANCE hinst, char *cmdline);           // 0x42a290 (e07) makes the main window
void med_43b210(MEDPAGE *pg, const char *name);            // 0x43b210 loads a mission
void *med_444310(void);                                    // 0x444310 makes a string list
int med_444450(void *prefs, const char *name);             // 0x444450 loads the preferences
void med_430a80(MED *med);                                 // 0x430a80 (e08) uses the preferences
void *med_444cb0(void);                                    // 0x444cb0
void med_443ee0(void);                                     // 0x443ee0
void med_436680(MEDPAGE *pg);                              // 0x436680 clears a page
extern float g_8498304;     /* 0x8498304 */
extern float g_8498308;     /* 0x8498308 */
extern float g_849830c;     /* 0x849830c */
extern int g_8498310;       /* 0x8498310 */
extern int g_8498314;       /* 0x8498314 */
extern int g_8498318;       /* 0x8498318 */
extern MEDIMAGE g_849834c;  /* 0x849834c */
extern char g_568094[];     /* 0x568094 the title of the main window */
extern HWND g_5fe73c;       /* 0x5fe73c the main window (for the PFF code) */
extern int g_84983d4;       /* 0x84983d4 */
extern HWND g_84983e4;      /* 0x84983e4 */
extern HMENU g_84983f8;     /* 0x84983f8 the item menu */
extern char g_8c05454[];    /* 0x8c05454 */
extern HBITMAP g_8498488;   /* 0x8498488 the DIB of the map */
extern void *g_849848c;     /* 0x849848c the bits of the DIB */
extern BITMAPINFO g_8498490;/* 0x8498490 */
extern char g_8bec4fc[];    /* 0x8bec4fc */
extern char g_84988b8[];    /* 0x84988b8 */
LRESULT CALLBACK med_4266e0(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp); // 0x4266e0 the window procedure
HWND med_41f890(int x, int y, int w, int h);              // 0x41f890 makes the map window
HWND med_41f700(int x, int y, int w, int h);              // 0x41f700
HWND med_41f7d0(int x, int y, int w, int h);              // 0x41f7d0 makes the 3D view
HWND __stdcall med_CreateFloater(RECT rc);
void med_421e70(void *a);                                  // 0x421e70
void med_44f7d0(void *a, void *b, HINSTANCE hinst, HWND parent, int x, int y, int w, int h); // 0x44f7d0
void med_443910(int a);                                    // 0x443910
int med_423900(const char *name, int key);                 // 0x423900 loads items.def
void med_423b00(void *text);                               // 0x423b00
void med_444940(void *a, void *b);                         // 0x444940
void med_444a10(void *a);                                  // 0x444a10
void med_423b90(int key);                                  // 0x423b90
int med_43eb50(MEDPAGE *pg, int x, int y);                 // 0x43eb50 the height of the ground
void med_425070(void *tile);                               // 0x425070 turns a tile
void med_424fe0(void *tile);                               // 0x424fe0 turns a tile
void med_425000(void *tile);                               // 0x425000 turns a tile
void med_424ff0(void *tile);                               // 0x424ff0 turns a tile                                // 0x425420 frees the tiles
void med_430f10(MED *med);                                 // 0x430f10 (e08)
void med_444360(void *prefs, const char *name);            // 0x444360 saves the preferences
void med_444350(void *p);                                  // 0x444350 frees a string list
void med_4905f0(void *pff);                                // 0x4905f0 closes a PFF file
extern void *g_5fe6e0[9];   /* 0x5fe6e0 the open PFF files */
/* A tile of a tile set (med_425730). */
typedef struct MEDTILE {
    int x;                      /* +0x00 */
    int y;                      /* +0x04 */
    unsigned char type;         /* +0x08 */
    unsigned char f9;           /* +0x09 */
    unsigned short fa;          /* +0x0a */
} MEDTILE;
void med_41bda0(HWND hwnd);                                // 0x41bda0 sets up the file dialog
int med_41be60(HWND hwnd, char *file, char *title);        // 0x41be60 the open file dialog
void med_425470(int tiles);                                // 0x425470 clears the tiles
void med_425990(int tiles, const char *name);              // 0x425990 loads a .til file
extern char g_567e60[];     /* 0x567e60 the filter of the file dialog */
extern char g_8c098a0[256]; /* 0x8c098a0 the file name of the file dialog */
extern char g_8c099a0[];    /* 0x8c099a0 the title of the file dialog */
extern char *g_8c09aac;     /* 0x8c09aac the filter of the file dialog */              // 0x425270 reloads the tiles               // 0x4301b0 (e07)
int med_42fe80(void *tok);                                 // 0x42fe80 (e07)
int med_43e4d0(MEDPAGE *pg);                               // 0x43e4d0 a new item id                   // 0x444780 sl_AddHead
void *med_444890(MEDLIST *l);                              // 0x444890 sl_Prev
void med_42faa0(MED *med, MEDLIST *vals);                  // 0x42faa0 (e07)
void med_42f040(MED *med, int a, int b, MEDLIST *items, void *head); // 0x42f040 (e07)                                 // 0x42e200 (e07)
void med_42b0c0(void);                                     // 0x42b0c0 (e07)

// 0x42a9c0
void med_CheckMenus(void)
{
    UINT f;

    f = g_8498320 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0xa3, f);
    CheckMenuItem(g_84983f4, 0xa3, f);
    f = g_8498328 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0x9c53, f);
    CheckMenuItem(g_84983f4, 0x9c53, f);
    f = g_8c05450 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0xf2, f);
    CheckMenuItem(g_84983f4, 0xf2, f);
    CheckMenuItem(g_84983f0, 0x91, g_8498330 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(g_84983f0, 0x65, g_849831c == 0 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(g_84983f0, 0x66, g_849831c == 1 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(g_84983f0, 0x67, g_849831c == 2 ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(g_84983f0, 0x69, g_849831c == 4 ? MF_CHECKED : MF_UNCHECKED);
    f = g_849832c == 0 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0xda, f);
    CheckMenuItem(g_84983f4, 0xda, f);
    f = g_849832c == 1 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0xdb, f);
    CheckMenuItem(g_84983f4, 0xdb, f);
    f = g_849832c == 2 ? MF_CHECKED : MF_UNCHECKED;
    CheckMenuItem(g_84983f0, 0x9c4a, f);
    CheckMenuItem(g_84983f4, 0x9c4a, f);
}

// 0x42ab70
void med_ShowGridSize(void)
{
    char buf[80];

    if (g_8498338 >= 256)
        sprintf(buf, med_444c60("Med Window Text", "DF_GRID_SIZE_M"), g_8498338 >> 8);
    else
        sprintf(buf, med_444c60("Med Window Text", "DF_GRID_SIZE_CM"), g_8498338 * 0.390625);
    SetWindowTextA(g_8498424, buf);
}

// 0x42abf0
// near: esi and edi are exchanged (the count and the index); names and the
// form of the count (also the count in a local) did not change it.
void med_42abf0(void)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int i;

    if (pg->nsel == 0)
        return;
    if (&g_8498380 && g_8c04ef8[g_849833c] && g_8bf0a04) {
        for (i = 0; i < pg->nsel; i++) {
            if (pg->items[pg->sel[i]].type == 0x65 && pg->items[pg->sel[i]].f0 >= 3) {
                DialogBoxParamA(g_8498398, MAKEINTRESOURCE(0x1792), g_84983a0, med_414830, 0);
                return;
            }
        }
    } else {
        DialogBoxParamA(g_8498398, MAKEINTRESOURCE(0x66), g_84983a0, med_409280, 0);
        CheckDlgButton(g_84983a0, 0x404, med_414820());
        med_43d690(&g_38a25a0[g_849833c]);
        med_42b0c0();
    }
    med_417100(&g_38a25a0[g_849833c]);
}

// 0x42ad10
void med_42ad10(void)
{
    if (g_38a25a0[g_849833c].nsel == 0)
        return;
    if (g_8c09838)
        return;
    if (g_8c09820)
        return;
    DialogBoxParamA(g_8498398, "NUMERICMC", g_84983a0, med_40e110, 0);
    if (g_8c09c50)
        return;
    if (g_8c09c40) {
        med_42df30(&g_8498380, g_8c09c44, g_8c09c48, g_8c09c4c, g_8498300 & 0x800000, 0);
        return;
    }
    med_436680(&g_1f506c0);
    med_43e0f0(&g_1f506c0, &g_38a25a0[g_849833c], 0, 0, 0, 0, 0);
    med_43e0f0(&g_38a25a0[g_849833c], &g_1f506c0, g_8c09c44, g_8c09c48, g_8c09c4c, g_8498340, 0);
}

// 0x42ae20
void med_Cut(void)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int x0, y0;
    int x, y, z;
    int i;

    med_436680(&g_5fe7e0);
    if (pg->nsel == 0)
        return;
    g_8bf09f0[g_849833c] = 1;
    x0 = pg->items[pg->sel[pg->nsel - 1]].x;
    y0 = pg->items[pg->sel[pg->nsel - 1]].y;
    for (i = 0; i < pg->nsel; i++) {
        x = pg->items[pg->sel[i]].x;
        y = pg->items[pg->sel[i]].y;
        if (g_8498300 & 0x800000) {
            g_8c09894 = 1;
            z = med_424f90(pg, x, y);
        } else {
            z = g_8c09894 = 0;
        }
        med_43f090(&g_5fe7e0, &pg->items[pg->sel[i]].f0, -x0, -y0, z, 0);
    }
    med_43d3d0(pg);
    InvalidateRect(g_84983e0, NULL, TRUE);
    InvalidateRect(g_84983d8, NULL, TRUE);
}

// 0x42af50
void med_Copy(void)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int x0, y0;
    int x, y, z;
    int i;

    med_436680(&g_5fe7e0);
    if (pg->nsel == 0)
        return;
    x0 = pg->items[pg->sel[pg->nsel - 1]].x;
    y0 = pg->items[pg->sel[pg->nsel - 1]].y;
    for (i = 0; i < pg->nsel; i++) {
        x = pg->items[pg->sel[i]].x;
        y = pg->items[pg->sel[i]].y;
        if (g_8498300 & 0x800000) {
            g_8c09894 = 1;
            z = med_424f90(pg, x, y);
        } else {
            z = g_8c09894 = 0;
        }
        med_43f090(&g_5fe7e0, &pg->items[pg->sel[i]].f0, -x0, -y0, z, 0);
    }
}

// 0x42b040
// near: retail stores g_8bf09f0[page] before the six zero stores, ours after
// them (in each place of the statement in the source; also with the six
// stores as one chained assignment in each order, as an array, and with
// g_8498380.changed[page] for the flag).
void med_Paste(void)
{
    if (g_5fe7e0.nsel == 0)
        return;
    if (g_8c09838 == 0x10)
        g_8c09838 = 0;
    else if (g_8c09838 != 0)
        return;
    if (g_8c09820 != 0)
        return;
    g_8bf09f0[g_849833c] = 1;
    g_8c0984c = 0;
    g_8c09850 = 0;
    g_8c09854 = 0;
    g_8c09858 = 0;
    g_8c0985c = 0;
    g_8c09860 = 0;
    g_8c09838 = 0xb;
    InvalidateRect(g_84983d8, NULL, FALSE);
}

// 0x42b0c0
void med_LoadModels(void)
{
    char buf[120];
    int info;
    HWND dlg = NULL;
    int p;
    int i;

    for (p = 0; p < 2; p++) {
        for (i = 0; i < g_38a25a0[p].nitems; i++) {
            MEDMODEL *m = &g_8c082c0[g_38a25a0[p].items[i].model];
            if (m->f9c == 0 && m->name[0] && m->f28 != 3) {
                if (!dlg) {
                    dlg = CreateDialogParamA(g_8498398, med_444c60("Dialog Message", "STATUSDIALOG"), g_84983a0, med_401f70, 0);
                    SetDlgItemTextA(dlg, 0xe74, med_444c60("Dialog Message", "LOADINGMODELS"));
                }
                sprintf(buf, med_444c60("Dialog Message", "LOADING..."), g_8c082c0[g_38a25a0[p].items[i].model].name);
                SetDlgItemTextA(dlg, 0xe74, buf);
                g_8c082c0[g_38a25a0[p].items[i].model].f9c = med_4439b0(g_8c082c0[g_38a25a0[p].items[i].model].name, &info);
            }
        }
    }
    if (dlg)
        DestroyWindow(dlg);
}

// 0x42b250
void med_SetMainMenuTexts(HMENU menu)
{
    HMENU file, edit, view, tools, page, info;

    g_5682c8.cbSize = sizeof(MENUITEMINFO);
    g_5682c8.fMask = MIIM_TYPE;
    g_5682c8.fType = MFT_STRING;
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0, TRUE, &g_5682c8);
    file = GetSubMenu(menu, 0);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_CLEAR");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0x86, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_OPEN");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0x87, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_SAVEAS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0x88, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_EXPORT");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0xcf, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_SAVEANDEXPORT");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0x9c5b, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "FILE_EXIT");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(file, 0x89, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 1, TRUE, &g_5682c8);
    edit = GetSubMenu(menu, 1);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_UNDO");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c4e, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_REDO");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c4f, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_CUT");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xa0, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_COPY");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x6b, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_PASTE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xa1, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_DELETE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xa2, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_INSERTMODE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xa3, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_BRIEFING");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c47, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_GENERALINFO");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xb9, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_SELECTSSN");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c56, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_GROUPS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xe1, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_AREATRIGGERS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c44, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_WAYPOINTS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xdf, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_EVENTS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xe0, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_LAYERNAMES");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0xe7, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_REPLACE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(edit, 0x9c59, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "VIEW");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 2, TRUE, &g_5682c8);
    view = GetSubMenu(menu, 2);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "VIEW_BYLAYER");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c4a, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "VIEW_BYTYPE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0xda, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "VIEW_BYSIDE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0xdb, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "VIEW_SELECTBLINK");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c4d, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_SELECTSSN");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c56, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "TOOLS");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 3, TRUE, &g_5682c8);
    tools = GetSubMenu(menu, 3);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "TOOLS_TILER");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0xf2, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "TOOLS_BLINK");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c4b, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "EDIT_SORTOBJ");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(tools, 0x9c57, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "PAGE");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 4, TRUE, &g_5682c8);
    page = GetSubMenu(menu, 4);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "PAGE_1");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(page, 0xa5, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "PAGE_2");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(page, 0xa6, FALSE, &g_5682c8);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "INFO");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(menu, 5, TRUE, &g_5682c8);
    info = GetSubMenu(menu, 5);
    g_5682c8.dwTypeData = med_444c60("Menu Text", "INFO_ABOUTDFMED");
    g_5682c8.cch = strlen(g_5682c8.dwTypeData);
    SetMenuItemInfoA(info, 0x9c46, FALSE, &g_5682c8);
}

// 0x42bb20
void med_SetMouseMenuTexts(HMENU menu)
{
    g_568068.cbSize = sizeof(MENUITEMINFO);
    g_568068.fMask = MIIM_TYPE;
    g_568068.fType = MFT_STRING;
    g_568068.dwTypeData = med_444c60("Menu Text", "EDIT_INSERTMODE");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xa3, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "EDIT_DEPTHPIXELMODE");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c53, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "TOOLS_TILER");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xf2, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "EDIT_PASTE");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xa1, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "MOUSE_UNHIDEALL");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xba, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "VIEW_BYLAYER");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c4a, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "VIEW_BYTYPE");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xda, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "VIEW_BYSIDE");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0xdb, FALSE, &g_568068);
    g_568068.dwTypeData = med_444c60("Menu Text", "MOUSE_EXITPROGRAM");
    g_568068.cch = strlen(g_568068.dwTypeData);
    SetMenuItemInfoA(menu, 0x89, FALSE, &g_568068);
}

// 0x42bd40
void med_SetItemMenuTexts(HMENU menu)
{
    g_568298.cbSize = sizeof(MENUITEMINFO);
    g_568298.fMask = MIIM_TYPE;
    g_568298.fType = MFT_STRING;
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_ITEM_ATTRIBUTES");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xaa, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_CUT");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xa0, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_COPY");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0x6b, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_PASTE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xa1, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_MOVE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xb8, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "GROUP_ROTATE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c48, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_SNAPTOGRIDLINE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0x9c41, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_HIDESELECTED");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xbb, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_HIDEUNSELECTED");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xbc, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_UNHIDEALL");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xba, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_SELECTTYPE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xe2, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_SELECTTHISGROUP");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xec, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_SELECTTHISBLINKGROUP");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xed, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_SELECTTHISWAYLIST");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xee, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "MOUSE_DESELECTTHISGROUP");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xef, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_DELETE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xa2, FALSE, &g_568298);
    g_568298.dwTypeData = med_444c60("Menu Text", "EDIT_DELETE");
    g_568298.cch = strlen(g_568298.dwTypeData);
    SetMenuItemInfoA(menu, 0xa2, FALSE, &g_568298);
}

// 0x42c120
void med_LoadButtonImage(char *name, int a, int b, int c)
{
    MEDIMAGE img;
    char buf[256];
    int h = 200;

    strcpy(buf, name);
    med_444f70(buf, "pcx");
    med_420bc0(&img);
    med_420800(&img, buf);
    if (img.w) {
        if (img.w >= img.h)
            h = (int)(img.h * 200.0f / img.w);
        else
            h = (int)(200.0f / img.w * img.h);
    }
    med_4309d0(&img, a, b, c, 200, h);
    med_41fe50(&img);
}

// 0x42d320
void med_SelectThisGroup(void)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int a = pg->items[pg->sel[pg->nsel - 1]].group1;
    int b = pg->items[pg->sel[pg->nsel - 1]].group2;
    int i;

    if (a == 0 && b == 0)
        return;
    for (i = 0; i < pg->nitems; i++) {
        if (a && med_419820(pg, i) && (pg->items[i].group1 == a || pg->items[i].group2 == a))
            med_43d280(pg, i);
        if (b && med_419820(pg, i) && (pg->items[i].group1 == b || pg->items[i].group2 == b))
            med_43d280(pg, i);
    }
}

// 0x42d400
// near: the order of the two differences (sx + step - x and x - sx) and
// of the stores at the end of the loop. Tried: x += dx, the two
// differences in locals, the compare reversed, dx set before the if.
void med_SnapToGrid(MED *med)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int g = g_8498338 >> 8;
    int i;

    if (!g)
        return;
    if (pg->nsel == 0)
        return;
    med->changed[g_849833c] = 1;
    for (i = 0; i < pg->nsel; i++) {
        MEDITEM *it = &pg->items[pg->sel[i]];
        int x = it->x;
        int sx = ((x / g) & 0xffff0000) * g;
        int sy = ((it->y / g) & 0xffff0000) * g;
        int dx, dy;

        if (x - sx < sx + (g << 16) - x)
            dx = sx - x;
        else
            dx = sx + (g << 16) - x;
        if (it->y - sy < sy + (g << 16) - it->y)
            dy = sy - it->y;
        else
            dy = sy + (g << 16) - it->y;
        it->x = x + dx;
        it->y = it->y + dy;
    }
}

// 0x42d530
void med_ClearUndo(MED *med)
{
    void *head = med_444630(&med->undo[g_849833c]);
    MEDUNDO *u;
    int i;
    int undo, redo;

    med_444800(&med->undo[g_849833c]);
    while (med_444840(&med->undo[g_849833c]) != med_444650(&med->undo[g_849833c])) {
        u = med_4447c0(&med->undo[g_849833c]);
        if ((int)med_444630(&u->vals) == 1) {
            for (i = 0; i < med_444620(&u->items); i++)
                free(med_444740(head));
        }
        free(u);
    }
    redo = 0;
    undo = 0;
    if (med_444620(&med->undo[g_849833c]) == 0) {
        redo = 1;
        undo = redo;
    }
    if (med_444840(&med->undo[g_849833c]) == med_444650(&med->undo[g_849833c]))
        redo = 1;
    if (med_444840(&med->undo[g_849833c]) == med_444630(&med->undo[g_849833c]))
        undo = 1;
    EnableMenuItem(med->menu, 0x9c4e, undo);
    EnableMenuItem(med->menu, 0x9c4f, redo);
}

// 0x42d6f0
void med_SaveUndoRotate(MED *med, int a, int b)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    void *head;
    MEDUNDO *u;
    int i;

    if (pg->nsel == 0)
        return;
    head = med_444630(&med->undo[g_849833c]);
    while (med_444840(&med->undo[g_849833c]) != med_444650(&med->undo[g_849833c])) {
        u = med_4447c0(&med->undo[g_849833c]);
        if ((int)med_444630(&u->vals) == 1) {
            for (i = 0; i < med_444620(&u->items); i++)
                free(med_444740(head));
        }
        free(u);
    }
    u = malloc(sizeof(MEDUNDO));
    med_444600(&u->vals);
    med_4446f0(&u->vals, (void *)3);
    med_4446f0(&u->vals, (void *)a);
    med_4446f0(&u->vals, (void *)b);
    med_4446f0(&u->vals, (void *)med->changed[g_849833c]);
    med_444600(&u->items);
    for (i = 0; i < pg->nsel; i++)
        med_4446f0(&u->items, (void *)(pg->sel[i] + 1));
    med_4446f0(&med->undo[g_849833c], u);
    med_42e200(med);
}

// 0x42dd40
void med_SaveUndoMove(MED *med, int a, int b, int c, int d, int e)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    void *head;
    MEDUNDO *u;
    int i;

    if (pg->nsel == 0)
        return;
    head = med_444630(&med->undo[g_849833c]);
    while (med_444840(&med->undo[g_849833c]) != med_444650(&med->undo[g_849833c])) {
        u = med_4447c0(&med->undo[g_849833c]);
        if ((int)med_444630(&u->vals) == 1) {
            for (i = 0; i < med_444620(&u->items); i++)
                free(med_444740(head));
        }
        free(u);
    }
    u = malloc(sizeof(MEDUNDO));
    med_444600(&u->vals);
    med_4446f0(&u->vals, (void *)2);
    med_4446f0(&u->vals, (void *)a);
    med_4446f0(&u->vals, (void *)b);
    med_4446f0(&u->vals, (void *)c);
    med_4446f0(&u->vals, (void *)d);
    med_4446f0(&u->vals, (void *)e);
    med_4446f0(&u->vals, (void *)med->changed[g_849833c]);
    med_444600(&u->items);
    for (i = 0; i < pg->nsel; i++)
        med_4446f0(&u->items, (void *)(pg->sel[i] + 1));
    med_4446f0(&med->undo[g_849833c], u);
    med_42e200(med);
}

// 0x42df30
void med_42df30(MED *med, int dx, int dy, int dz, int ground, int snap)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int step;
    int i;

    if (pg->nsel == 0)
        return;
    step = 1;
    if (snap)
        step = 0x10;
    med->changed[g_849833c] = 1;
    for (i = 0; i < pg->nsel; i++) {
        MEDITEM *it = &pg->items[pg->sel[i]];
        if (ground)
            it->z += med_424f90(pg, it->x, it->y);
        it->z += dz;
        if (it->type == 0x65 && it->f0 >= 3) {
            int *p;
            if (dx > 0)
                it->x += 0xffff;
            if (dy > 0)
                it->y += 0xffff;
            it->x = (it->x + step * dx) & 0xffff0000;
            it->y = (it->y + step * dy) & 0xffff0000;
            p = med_425730(med->f76cb78[g_849833c], it->f108);
            p[0] = it->x;
            p[1] = it->y;
        } else {
            it->x += dx;
            it->y += dy;
        }
        if (ground)
            it->z -= med_424f90(pg, it->x, it->y);
    }
    if (!SendMessageA(g_8bf0520, 0x132f, 0, 0))
        InvalidateRect(g_84983e0, NULL, TRUE);
    InvalidateRect(g_84983d8, NULL, FALSE);
    med_448c70(&g_8bf0524);
}

// 0x42e100
void med_SaveSelection(MED *med, MEDPAGE *pg, int keep)
{
    int best = -1;
    int i;

    med->nsaved = 0;
    if (pg->nsel == 0)
        return;
    for (i = 0; i < pg->nsel; i++) {
        if (pg->items[pg->sel[i]].type != 0x65) {
            med->saved[i] = pg->sel[i];
            med->nsaved++;
        }
        if (keep == pg->sel[i])
            best = keep;
    }
    if (best < 0)
        best = pg->sel[pg->nsel - 1];
    med_43d240(pg);
    med_43d280(pg, best);
}

// 0x42e1a0
void med_RestoreSelection(MED *med, MEDPAGE *pg)
{
    int i;

    med_43d240(pg);
    if (med->nsaved == 0)
        return;
    for (i = 0; i < med->nsaved; i++)
        med_43d280(pg, med->saved[i]);
    med->nsaved = 0;
}

// 0x42e200
// near: case 4: the stack slots of the seven values (a..g) differ.
void med_Redo(MED *med)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    MEDPAGE *cp;
    MEDUNDO *u;
    int k;
    int i;
    int a, b, c, d, e, f, g;
    int undo, redo;

    if (med_444840(&med->undo[g_849833c]) == med_444650(&med->undo[g_849833c]))
        return;
    u = med_444860(&med->undo[g_849833c]);
    med_444800(&u->vals);
    med_444800(&u->items);
    cp = &g_38a25a0[g_849833c];
    med->nundosel = 0;
    if (cp->nsel) {
        for (i = 0; i < cp->nsel; i++) {
            med->undosel[i] = cp->sel[i];
            med->nundosel++;
        }
        med_43d240(cp);
    }
    for (k = (int)med_444800(&u->items); k; k = (int)med_444860(&u->items))
        med_43d280(pg, k - 1);
    switch ((int)med_444670(&u->vals)) {
    case 2:
        a = (int)med_444670(&u->vals);
        b = (int)med_444670(&u->vals);
        c = (int)med_444670(&u->vals);
        d = (int)med_444670(&u->vals);
        e = (int)med_444670(&u->vals);
        med_42df30(med, a, b, c, d, e);
        pg = &g_38a25a0[g_849833c];
        med_43d240(pg);
        if (med->nundosel) {
            for (i = 0; i < med->nundosel; i++)
                med_43d280(pg, med->undosel[i]);
            med->nundosel = 0;
        }
        break;
    case 3:
        a = (int)med_444670(&u->vals);
        b = (int)med_444670(&u->vals);
        med_42d8b0(med, a, b, 0);
        pg = &g_38a25a0[g_849833c];
        med_43d240(pg);
        if (med->nundosel) {
            for (i = 0; i < med->nundosel; i++)
                med_43d280(pg, med->undosel[i]);
            med->nundosel = 0;
        }
        break;
    case 4:
        a = (int)med_444670(&u->vals);
        b = (int)med_444670(&u->vals);
        c = (int)med_444670(&u->vals);
        d = (int)med_444670(&u->vals);
        e = (int)med_444670(&u->vals);
        f = (int)med_444670(&u->vals);
        g = (int)med_444670(&u->vals);
        for (i = 0; i < pg->nsel * 5; i++)
            med_444670(&u->vals);
        med_42f8d0(med, a, b, c, d, e, f, g);
        pg = &g_38a25a0[g_849833c];
        med_43d240(pg);
        if (med->nundosel) {
            for (i = 0; i < med->nundosel; i++)
                med_43d280(pg, med->undosel[i]);
            med->nundosel = 0;
        }
        break;
    case 1:
        med_444670(&u->vals);
        med_444670(&u->vals);
        med_42ee60(med);
        med_42f1f0(med, &u->items);
        break;
    }
    med_444670(&u->vals);
    redo = 0;
    undo = 0;
    if (med_444620(&med->undo[g_849833c]) == 0) {
        redo = 1;
        undo = redo;
    }
    if (med_444840(&med->undo[g_849833c]) == med_444650(&med->undo[g_849833c]))
        redo = 1;
    if (med_444840(&med->undo[g_849833c]) == med_444630(&med->undo[g_849833c]))
        undo = 1;
    EnableMenuItem(med->menu, 0x9c4e, undo);
    EnableMenuItem(med->menu, 0x9c4f, redo);
}

// 0x42e640
void med_Undo(MED *med)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    MEDPAGE *cp;
    MEDUNDO *u;
    void *head;
    int k;
    int i;
    int a, b, c, d, e;
    int undo, redo;

    if (med_444840(&med->undo[g_849833c]) == med_444630(&med->undo[g_849833c]))
        return;
    head = med_444630(&med->undo[g_849833c]);
    u = med_444840(&med->undo[g_849833c]);
    med_444890(&med->undo[g_849833c]);
    med_444800(&u->vals);
    med_444800(&u->items);
    cp = &g_38a25a0[g_849833c];
    med->nundosel = 0;
    if (cp->nsel) {
        for (i = 0; i < cp->nsel; i++) {
            med->undosel[i] = cp->sel[i];
            med->nundosel++;
        }
        med_43d240(cp);
    }
    for (k = (int)med_444800(&u->items); k; k = (int)med_444860(&u->items))
        med_43d280(pg, k - 1);
    switch ((int)med_444670(&u->vals)) {
    case 2:
        a = (int)med_444670(&u->vals);
        b = (int)med_444670(&u->vals);
        c = (int)med_444670(&u->vals);
        d = (int)med_444670(&u->vals);
        e = (int)med_444670(&u->vals);
        med_42df30(med, -a, -b, -c, d, e);
        pg = &g_38a25a0[g_849833c];
        med_43d240(pg);
        if (med->nundosel) {
            for (i = 0; i < med->nundosel; i++)
                med_43d280(pg, med->undosel[i]);
            med->nundosel = 0;
        }
        break;
    case 3:
        a = (int)med_444670(&u->vals);
        b = (int)med_444670(&u->vals);
        med_42d8b0(med, -a, b, 1);
        pg = &g_38a25a0[g_849833c];
        med_43d240(pg);
        if (med->nundosel) {
            for (i = 0; i < med->nundosel; i++)
                med_43d280(pg, med->undosel[i]);
            med->nundosel = 0;
        }
        break;
    case 4:
        med_444670(&u->vals);
        med_444670(&u->vals);
        med_444670(&u->vals);
        med_444670(&u->vals);
        med_444670(&u->vals);
        med_444670(&u->vals);
        med_444670(&u->vals);
        med_42faa0(med, &u->vals);
        pg = &g_38a25a0[g_849833c];
        med_43d240(pg);
        if (med->nundosel) {
            for (i = 0; i < med->nundosel; i++)
                med_43d280(pg, med->undosel[i]);
            med->nundosel = 0;
        }
        break;
    case 1:
        a = (int)med_444670(&u->vals);
        b = (int)med_444670(&u->vals);
        med_42f040(med, a, b, &u->items, head);
        pg = &g_38a25a0[g_849833c];
        med_43d240(pg);
        if (med->nundosel) {
            for (i = 0; i < med->nundosel; i++)
                med_43d280(pg, med->undosel[i]);
            med->nundosel = 0;
        }
        break;
    }
    med->changed[g_849833c] = (int)med_444670(&u->vals);
    redo = 0;
    undo = 0;
    if (med_444620(&med->undo[g_849833c]) == 0) {
        redo = 1;
        undo = redo;
    }
    if (med_444840(&med->undo[g_849833c]) == med_444650(&med->undo[g_849833c]))
        redo = 1;
    if (med_444840(&med->undo[g_849833c]) == med_444630(&med->undo[g_849833c]))
        undo = 1;
    EnableMenuItem(med->menu, 0x9c4e, undo);
    EnableMenuItem(med->menu, 0x9c4f, redo);
}

// 0x42eab0
void med_Update3DView(MED *med, int force)
{
    LRESULT r = SendMessageA(med->list, 0x132f, 0, 0);

    if (force || !r)
        InvalidateRect(med->view3d, NULL, TRUE);
}

// 0x42eaf0
void med_StartMove(void)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    MEDITEM *it;
    int x, y;

    if (pg->nsel == 0)
        return;
    if (g_8c09838 == 0x10)
        g_8c09838 = 0;
    else if (g_8c09838 != 0)
        return;
    if (g_8c09820 != 0)
        return;
    g_8c09838 = 9;
    it = &pg->items[pg->sel[pg->nsel - 1]];
    y = it->y;
    x = it->x;
    if (g_8498334) {
        g_8c09888 = g_8c09884 = 0;
    }
    g_8c0984c = x - (int)((g_8c09884 << 8) / g_8c09c10);
    g_8c09850 = (int)((g_8c09888 << 8) / g_8c09c10) + y;
    g_8c09854 = 0;
    g_8c09858 = 0;
    g_8c0985c = 0;
    g_8c09860 = 0;
    InvalidateRect(g_84983d8, NULL, FALSE);
}

// 0x42ec00
void med_SaveUndoDelete(MED *med)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    MEDLIST *head;
    MEDLIST *pool;
    MEDUNDO *u;
    MEDITEM *c;
    int i;

    if (pg->nsel == 0)
        return;
    head = med_444630(&med->undo[g_849833c]);
    while (med_444840(&med->undo[g_849833c]) != med_444650(&med->undo[g_849833c])) {
        u = med_4447c0(&med->undo[g_849833c]);
        if ((int)med_444630(&u->vals) == 1) {
            for (i = 0; i < med_444620(&u->items); i++)
                free(med_444740(head));
        }
        free(u);
    }
    pool = med_444630(&med->undo[g_849833c]);
    u = malloc(sizeof(MEDUNDO));
    med_444600(&u->vals);
    med_4446f0(&u->vals, (void *)1);
    med_4446f0(&u->vals, (void *)med_444620(pool));
    med_4446f0(&u->vals, (void *)pg->nsel);
    med_4446f0(&u->vals, (void *)med->changed[g_849833c]);
    med_444600(&u->items);
    for (i = 0; i < pg->nsel; i++)
        med_4446f0(&u->items, (void *)(pg->sel[i] + 1));
    for (i = 0; i < pg->nsel; i++) {
        c = malloc(sizeof(MEDITEM));
        *c = pg->items[pg->sel[i]];
        med_444780(pool, c);
    }
    med_4446f0(&med->undo[g_849833c], u);
    med_42e200(med);
}

// 0x42ee60
void med_DeleteSelected(MED *med)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    MEDITEM tmp;
    int idx;
    int i, k;

    if (pg->nsel == 0)
        return;
    med->changed[g_849833c] = 1;
    for (i = 0; i < pg->nsel; i++) {
        idx = pg->sel[i];
        tmp = pg->items[idx];
        for (k = idx; k < pg->nitems - 1; k++)
            pg->items[k] = pg->items[k + 1];
        pg->nitems--;
        for (k = i + 1; k < pg->nsel; k++) {
            if (pg->sel[k] > idx)
                pg->sel[k]--;
        }
        if (tmp.type == 0x65) {
            if (tmp.f0 >= 3)
                med_425680(med->f76cb78[g_849833c], tmp.f108);
            for (k = 0; k < pg->nitems; k++) {
                if (pg->items[k].type == 0x65 && pg->items[k].f0 >= 3 && pg->items[k].f108 >= tmp.f108)
                    pg->items[k].f108--;
            }
        }
    }
    med_43d240(pg);
    SendMessageA(g_8bf0520, 0x132f, 0, 0);
    InvalidateRect(g_84983e0, NULL, TRUE);
    InvalidateRect(g_84983d8, NULL, FALSE);
    med_448c70(&g_8bf0524);
}

// 0x42f040
void med_UndoDelete(MED *med, int back, int n, MEDLIST *items, MEDLIST *pool)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int idx;
    int k;

    med_444820(pool);
    for (k = back; k > 0; k--)
        med_444890(pool);
    while (n > 0) {
        idx = (int)med_444670(items) - 1;
        for (k = pg->nitems; k >= idx; k--)
            pg->items[k + 1] = pg->items[k];
        pg->nitems++;
        pg->items[idx] = *(MEDITEM *)med_444840(pool);
        med_444890(pool);
        if (pg->items[idx].type == 0x65 && pg->items[idx].f0 >= 3) {
            pg->items[idx].y &= 0xffff0000;
            pg->items[idx].x &= 0xffff0000;
            pg->items[idx].f108 = med_4255f0(med->f76cb78[g_849833c], pg->items[idx].f0 - 3, pg->items[idx].x, pg->items[idx].y,
                (char)pg->items[idx].f104, (unsigned short)pg->items[idx].fe0);
        }
        n--;
    }
    SendMessageA(g_8bf0520, 0x132f, 0, 0);
    InvalidateRect(g_84983e0, NULL, TRUE);
    InvalidateRect(g_84983d8, NULL, FALSE);
    med_448c70(&g_8bf0524);
}

// 0x42f1f0
void med_FixUndoIndices(MED *med, MEDLIST *items)
{
    MEDUNDO *u;
    MEDLIST *l;
    int k, v;

    med_4448e0(&med->undo[g_849833c]);
    for (k = (int)med_444800(items); k; k = (int)med_444860(items)) {
        med_444800(&med->undo[g_849833c]);
        for (u = med_444860(&med->undo[g_849833c]); u; u = med_444860(&med->undo[g_849833c])) {
            if ((int)med_444630(&u->vals) == 1) {
                l = &u->items;
                if (items == l)
                    break;
                for (v = (int)med_444800(l); v; v = (int)med_444860(l)) {
                    if (k < v)
                        med_4448c0(l, (void *)(v - 1));
                }
            }
        }
    }
    med_4448f0(&med->undo[g_849833c]);
}

// 0x42f2f0
// near: the order of the stores into the new item (x, the 10s, the zeros).
int med_AddItem(MED *med, int type, int x, int y, int z)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    MEDLIST *head;
    MEDUNDO *u;
    MEDITEM *it;
    int i;
    int undo, redo;

    if (pg->nitems >= 0x1fa0)
        return 0;
    g_8498380.changed[g_849833c] = 1;
    head = med_444630(&g_8498380.undo[g_849833c]);
    med_444800(&g_8498380.undo[g_849833c]);
    while (med_444840(&g_8498380.undo[g_849833c]) != med_444650(&g_8498380.undo[g_849833c])) {
        u = med_4447c0(&g_8498380.undo[g_849833c]);
        if ((int)med_444630(&u->vals) == 1) {
            for (i = 0; i < med_444620(&u->items); i++)
                free(med_444740(head));
        }
        free(u);
    }
    redo = 0;
    undo = 0;
    if (med_444620(&g_8498380.undo[g_849833c]) == 0) {
        undo = 1;
        redo = undo;
    }
    if (med_444840(&g_8498380.undo[g_849833c]) == med_444650(&g_8498380.undo[g_849833c]))
        redo = 1;
    if (med_444840(&g_8498380.undo[g_849833c]) == med_444630(&g_8498380.undo[g_849833c]))
        undo = 1;
    EnableMenuItem(g_84983f0, 0x9c4e, undo);
    EnableMenuItem(g_84983f0, 0x9c4f, redo);
    it = &pg->items[pg->nitems];
    memset(it, 0, sizeof(MEDITEM));
    it->f0 = type;
    it->f4 = med_43e4d0(pg);
    it->f74 = 100;
    it->f78 = 100;
    it->f7c = 100;
    it->f80 = 100;
    it->f84 = 100;
    it->f8c = 100;
    it->y = y;
    it->f88 = 10;
    it->f70 = 10;
    it->z = z;
    it->model = 0;
    it->f60 = 0;
    it->type = 0x65;
    it->f5c = 15;
    it->f64 = 3;
    it->f68 = 5;
    it->f6c = 30;
    it->f54 = 180;
    it->f50 = 4;
    it->f24 = 1;
    it->x = x;
    it->fe0 = pg->f4c8;
    it->f104 = 0;
    it->f108 = 0;
    it->f10c = 0;
    it->f110 = 0;
    it->f114 = 0;
    it->f11c = 0;
    it->f118 = 0;
    it->f12c = 0;
    it->f128 = med->rulers[g_849833c][type].scale;
    return pg->nitems++;
}

// 0x42f620
void med_SaveUndoTransform(MED *med, int a, int b, int c, int d, int e, int f, int g)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    void *head;
    MEDUNDO *u;
    int i;

    if (pg->nsel == 0)
        return;
    head = med_444630(&med->undo[g_849833c]);
    while (med_444840(&med->undo[g_849833c]) != med_444650(&med->undo[g_849833c])) {
        u = med_4447c0(&med->undo[g_849833c]);
        if ((int)med_444630(&u->vals) == 1) {
            for (i = 0; i < med_444620(&u->items); i++)
                free(med_444740(head));
        }
        free(u);
    }
    u = malloc(sizeof(MEDUNDO));
    med_444600(&u->vals);
    med_4446f0(&u->vals, (void *)4);
    med_4446f0(&u->vals, (void *)a);
    med_4446f0(&u->vals, (void *)b);
    med_4446f0(&u->vals, (void *)c);
    med_4446f0(&u->vals, (void *)d);
    med_4446f0(&u->vals, (void *)e);
    med_4446f0(&u->vals, (void *)f);
    med_4446f0(&u->vals, (void *)g);
    for (i = 0; i < pg->nsel; i++) {
        med_4446f0(&u->vals, (void *)pg->items[pg->sel[i]].x);
        med_4446f0(&u->vals, (void *)pg->items[pg->sel[i]].y);
        med_4446f0(&u->vals, (void *)pg->items[pg->sel[i]].z);
        med_4446f0(&u->vals, (void *)pg->items[pg->sel[i]].f18);
        med_4446f0(&u->vals, (void *)pg->items[pg->sel[i]].f1c);
    }
    med_4446f0(&u->vals, (void *)med->changed[g_849833c]);
    med_444600(&u->items);
    for (i = 0; i < pg->nsel; i++)
        med_4446f0(&u->items, (void *)(pg->sel[i] + 1));
    med_4446f0(&med->undo[g_849833c], u);
    med_42e200(med);
}

// 0x42f8d0
void med_SetSelected(MED *med, int x, int y, int z, int f18, int f1c, int flags, int ground)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    MEDITEM *it;
    int i;

    if (pg->nsel == 0)
        return;
    med->changed[g_849833c] = 1;
    for (i = 0; i < pg->nsel; i++) {
        it = &pg->items[pg->sel[i]];
        if (flags & 2)
            it->x = x;
        if (flags & 4)
            it->y = y;
        if (flags & 8)
            it->z = z;
        if (flags & 0x10)
            it->f18 = f18;
        if (flags & 0x20)
            it->f1c = f1c;
        if (ground && (flags & 8))
            it->z -= med_424f90(pg, it->x, it->y);
        if (it->type == 0x65 && it->f0 >= 3) {
            it->y &= 0xffff0000;
            it->x &= 0xffff0000;
            med_4256e0(med->f76cb78[g_849833c], it->f108, it->x, it->y,
                (unsigned char)it->f104, (unsigned short)it->fe0);
        }
    }
    if (!SendMessageA(g_8bf0520, 0x132f, 0, 0))
        InvalidateRect(g_84983e0, NULL, TRUE);
    InvalidateRect(g_84983d8, NULL, FALSE);
    med_448c70(&g_8bf0524);
}

// 0x42faa0
void med_UndoTransform(MED *med, MEDLIST *vals)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    MEDITEM *it;
    int x, y, z, f18, f1c;
    int i;

    if (pg->nsel == 0)
        return;
    med->changed[g_849833c] = 1;
    for (i = 0; i < pg->nsel; i++) {
        it = &pg->items[pg->sel[i]];
        x = (int)med_444670(vals);
        y = (int)med_444670(vals);
        z = (int)med_444670(vals);
        f18 = (int)med_444670(vals);
        f1c = (int)med_444670(vals);
        it->x = x;
        it->y = y;
        it->z = z;
        it->f18 = f18;
        it->f1c = f1c;
    }
    if (!SendMessageA(g_8bf0520, 0x132f, 0, 0))
        InvalidateRect(g_84983e0, NULL, TRUE);
    InvalidateRect(g_84983d8, NULL, FALSE);
    med_448c70(&g_8bf0524);
}

// 0x42fbc0
void med_AddTile(MED *med, int type)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int id;
    int n;

    if (!med || !med->f76cb78[g_849833c])
        return;
    id = med_4255f0(med->f76cb78[g_849833c], type, 0, 0, 0, 0);
    if (id < 0)
        return;
    n = med_AddItem(med, type + 3, 0, 0, 0);
    pg->items[n].f108 = id;
    med_436680(&g_6b46340);
    med_43f090(&g_6b46340, &pg->items[n].f0, 0, 0, 0, 0);
    med_43d240(pg);
    med_43d350(pg, n);
    med_43d3d0(pg);
    g_8c09838 = 0x11;
    InvalidateRect(g_84983d8, NULL, FALSE);
}

// 0x42fc90
void med_LoadStx(MED *med, char *name, int a, int b, int c)
{
    if (!med || !name || !*name)
        return;
    med_444f70(name, "stx");
    if (!med_48fd40(name))
        return;
    med->f76cfc4 = a;
    med->f76cfc8 = b;
    med->f76cfcc = c;
    med_444ff0(name, med_42fd00, 0x2a5a8ead);
}

// 0x42fd00
int med_42fd00(void *tok)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    int n;
    int k;

    if (!tok)
        return 1;
    n = med_423a70(atoi(((char **)tok)[1]) - 100000);
    if (n > 0) {
        k = med_43ce10(pg, g_8c082c0[n].f20, g_8498380.f76cfc4, g_8498380.f76cfc8, g_8498380.f76cfcc);
        pg->items[k].f118 = 0x80000000;
    }
    return 0;
}

// 0x42fd90
void med_LoadTrn(MED *med, char *name)
{
    TCITEM tci;
    char buf[256];

    if (!med || !name || !*name)
        return;
    strcpy(buf, name);
    med_444f70(buf, "trn");
    tci.mask = TCIF_TEXT;
    tci.iImage = -1;
    tci.pszText = "Tiler";
    SendMessageA(med->list, TCM_SETITEM, 2, (LPARAM)&tci);
    if (med_48fd40(buf))
        med_444ff0(buf, med_42fe80, 0);
    if (!SendMessageA(med->list, 0x132f, 0, 0))
        InvalidateRect(med->view3d, NULL, TRUE);
}

// 0x42fe80 (the list splits it at 0x43005d and 0x43006c; it ends at 0x4301b0)
// near: the registers (retail keeps the page in ebx, ours in ebp).
int med_42fe80(void *t)
{
    char **tok = t;
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    TCITEM tci;
    char buf[256];
    int i;

    if (!tok)
        return 1;
    if (!_stricmp(tok[1], "polytrn_tilestrip")) {
        if (g_8498380.f76cb78[g_849833c]) {
            if (!_stricmp(tok[2], g_8498380.tilestrip[g_849833c]))
                return 0;
            if (pg->tilestrip[0])
                return 0;
        }
        strcpy(g_8498380.tilestrip[g_849833c], tok[2]);
        if (pg->tilestrip[0])
            strcpy(g_8498380.tilestrip[g_849833c], pg->tilestrip);
        med_444f70(g_8498380.tilestrip[g_849833c], "tga");
        if (g_8498380.f76cb78[g_849833c]) {
            med_4301b0(&g_8498380, g_8498380.tilestrip[g_849833c]);
            return 0;
        }
        g_8498380.nrulers[g_849833c] = 3;
        g_8498380.f76cb78[g_849833c] = med_4250e0(g_8498380.tilestrip[g_849833c]);
        if (!g_8498380.f76cb78[g_849833c])
            return 0;
        tci.mask = TCIF_TEXT;
        tci.iImage = -1;
        tci.pszText = "Tiler";
        SendMessageA(g_8bf0520, TCM_SETITEM, 2, (LPARAM)&tci);
        SendMessageA(g_8498380.listbox[g_849833c], LB_RESETCONTENT, 0, 0);
        for (i = 0; i < *(int *)g_8498380.f76cb78[g_849833c]; i++) {
            sprintf(buf, "%.2d :Char Tile (type %.2d)", i + 4, i + 1);
            strcpy(g_8498380.rulers[g_849833c][g_8498380.nrulers[g_849833c]].name, buf);
            g_8498380.rulers[g_849833c][g_8498380.nrulers[g_849833c]].scale = i;
            g_8498380.nrulers[g_849833c]++;
            SendMessageA(g_8498380.listbox[g_849833c], LB_ADDSTRING, 0, i);
        }
        if (!g_8498380.tileinfo[g_849833c][0] || !&g_8498380 || !g_8498380.f758680)
            strcpy(g_8498380.tileinfo[g_849833c], pg->fa0);
        InvalidateRect(g_8498380.f76d0d8, NULL, TRUE);
    } else if (!_stricmp(tok[1], "polytrn_tilesinfo")) {
        strcpy(g_8498380.tileinfo[g_849833c], tok[2]);
    }
    return 0;
}

// 0x4301b0
// near: the registers of the page and of med (retail reloads med at the end).
void med_ReloadTiles(MED *med, const char *name)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    TCITEM tci;
    char buf[256];
    int i;

    if (!med || !name || !*name)
        return;
    strcpy(g_8498380.tilestrip[g_849833c], pg->tilestrip);
    med_444f70(g_8498380.tilestrip[g_849833c], "tga");
    if (!med->f76cb78[g_849833c])
        g_8498380.f76cb78[g_849833c] = med_4250e0(g_8498380.tilestrip[g_849833c]);
    else
        med_425270(g_8498380.f76cb78[g_849833c], g_8498380.tilestrip[g_849833c]);
    if (med->f76cb78[g_849833c]) {
        g_8498380.nrulers[g_849833c] = 3;
        tci.mask = TCIF_TEXT;
        tci.iImage = -1;
        tci.pszText = "Tiler";
        SendMessageA(g_8bf0520, TCM_SETITEM, 2, (LPARAM)&tci);
        SendMessageA(g_8498380.listbox[g_849833c], LB_RESETCONTENT, 0, 0);
        for (i = 0; i < *(int *)g_8498380.f76cb78[g_849833c]; i++) {
            sprintf(buf, "%.2d :Char Tile (type %.2d)", i + 4, i + 1);
            strcpy(g_8498380.rulers[g_849833c][g_8498380.nrulers[g_849833c]].name, buf);
            g_8498380.rulers[g_849833c][g_8498380.nrulers[g_849833c]].scale = i;
            g_8498380.nrulers[g_849833c]++;
            SendMessageA(g_8498380.listbox[g_849833c], LB_ADDSTRING, 0, i);
        }
        if (!g_8498380.tileinfo[g_849833c][0] || !&g_8498380 || !g_8498380.f758680)
            strcpy(g_8498380.tileinfo[g_849833c], pg->fa0);
        InvalidateRect(g_8498380.f76d0d8, NULL, TRUE);
    }
    SendMessageA(med->list, 0x132f, 0, 0);
    InvalidateRect(med->view3d, NULL, TRUE);
}

// 0x430450
// near: ours spills the page pointer (retail keeps it in ebp); about 35 bytes more.
void med_LoadTil(MED *med)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    MEDTILE *t;
    int ext;
    int n;
    int i;

    sprintf(g_567e60, "%s%c%s%c%c", med_444c60("File I/O", "TILER_FILTER_DES"), 0,
        med_444c60("File I/O", "TILER_FILTER_EXT"), 0, 0);
    med_41bda0(med->hwnd);
    g_8c09aac = g_567e60;
    strcpy(g_8c098a0, med->tileinfo[g_849833c]);
    med_444f70(g_8c098a0, "til");
    g_8c099a0[0] = 0;
    for (;;) {
        if (!med_41be60(med->hwnd, g_8c098a0, g_8c099a0))
            return;
        ext = 0;
        if (!strchr(g_8c099a0, '.'))
            ext = 4;
        if (strlen(g_8c099a0) + ext < 0x20)
            break;
        MessageBoxA(med->hwnd, med_444c60("Dialog Message", "ERROR_NAMETOOLONG"),
            med_444c60("Dialog Message", "ERROR"), 0);
    }
    med_43d240(pg);
    for (i = 0; i < pg->nitems; i++) {
        if (pg->items[i].type == 0x65 && pg->items[i].f0 >= 3)
            med_43d280(pg, i);
    }
    med_43d3d0(pg);
    med_425470(g_8498380.f76cb78[g_849833c]);
    strcpy(med->tileinfo[g_849833c], g_8c098a0);
    med_425990(med->f76cb78[g_849833c], g_8498380.tileinfo[g_849833c]);
    for (i = 0; i < ((int *)med->f76cb78[g_849833c])[1]; i++) {
        t = (MEDTILE *)med_425730(med->f76cb78[g_849833c], i);
        t->y &= 0xffff0000;
        t->x &= 0xffff0000;
        n = med_AddItem(med, t->type + 3, t->x, t->y, 0);
        pg->items[n].f108 = i;
        pg->items[n].f104 = t->f9;
        pg->items[n].f128 = t->type;
        pg->items[n].x = t->x;
        pg->items[n].y = t->y;
        pg->items[n].fe0 = t->fa;
    }
}

// 0x42d110
void med_Shutdown(MED *med)
{
    MEDLIST *pool;
    void **p;

    if (med->f108)
        DeleteObject(med->f108);
    pool = med_444740(&med->undo[0]);
    while (med_444620(pool))
        free(med_444740(pool));
    while (med_444620(&med->undo[0]))
        free(med_444740(&med->undo[0]));
    pool = med_444740(&med->undo[1]);
    while (med_444620(pool))
        free(med_444740(pool));
    while (med_444620(&med->undo[1]))
        free(med_444740(&med->undo[1]));
    med_425420(med->f76cb78[0]);
    med_425420(med->f76cb78[1]);
    med_41fe50(&med->images[0]);
    med_41fe50(&med->images[1]);
    med_41fe50(&med->images[2]);
    med_41fe50(&med->images[3]);
    med_41fe50(&med->images[4]);
    med_41fe50(&med->images[5]);
    med_41fe50(&med->images[8]);
    med_41fe50(&med->images[9]);
    med_41fe50(&med->images[6]);
    med_41fe50(&med->images[7]);
    med_41fe50(&med->images[12]);
    med_41fe50(&med->images[13]);
    med_41fe50(&med->images[14]);
    med_41fe50(&med->images[15]);
    med_41fe50(&med->images[16]);
    med_41fe50(&med->images[17]);
    med_430f10(med);
    med_444360(med->f76d0e0, "prefs.med");
    med_444350(med->f76d0e0);
    med_444350(med->f76d0e4);
    med_444350(med->f76d0e8);
    for (p = g_5fe6e0; p < g_5fe6e0 + 9; p++) {
        if (*p) {
            med_4905f0(*p);
            *p = 0;
        }
    }
}

// 0x42d8b0
// near: the same size; the order of the first instructions (fcos and the
// page address) and of two loads at the turn of f18 differ.
void med_RotateGroup(MED *med, int angle, int ground, int neg)
{
    MEDPAGE *pg = &g_38a25a0[g_849833c];
    MEDITEM *it;
    MEDTILE *t;
    double r;
    double c, s;
    double fdx, fdy;
    __int64 sx, sy, tx, ty;
    __int64 dx, dy;
    int ntiles;
    int rot;
    int n;
    int i;
    int x, y;

    r = -(angle * 0.017453292519943295);
    c = cos(r);
    s = sin(r);
    ntiles = 0;
    if (pg->nsel == 0)
        return;
    rot = angle;
    if (neg)
        rot = -angle;
    med->changed[g_849833c] = 1;
    n = pg->nsel;
    sy = 0;
    sx = 0;
    ty = 0;
    tx = 0;
    for (i = 0; i < n; i++) {
        it = &pg->items[pg->sel[i]];
        if (it->type == 0x65 && it->f0 >= 3) {
            ntiles++;
            tx += it->x;
            ty += it->y;
        } else {
            sx += it->x;
            sy += it->y;
        }
    }
    if (n - ntiles) {
        sx /= n - ntiles;
        sy /= n - ntiles;
    }
    if (ntiles) {
        tx /= ntiles;
        ty /= ntiles;
    }
    for (i = 0; i < n; i++) {
        it = &pg->items[pg->sel[i]];
        if (it->type == 0x65 && it->f0 >= 3) {
            x = it->x - (int)tx;
            y = it->y - (int)ty;
            if (ground)
                it->z += med_43eb50(pg, it->x, it->y);
            t = (MEDTILE *)med_425730(med->f76cb78[g_849833c], it->f108);
            if (rot > 0) {
                if (rot < 90) {
                    med_425070(t);
                    it->x = (int)tx + y;
                    it->y = (int)ty - x;
                } else {
                    med_424fe0(t);
                    it->x = (int)tx - x;
                }
            } else if (rot < 0) {
                if (rot > -90) {
                    med_425000(t);
                    it->x = (int)tx - y;
                    it->y = (int)ty + x;
                } else {
                    med_424ff0(t);
                    it->y = (int)ty - y;
                }
            }
            if (ground)
                it->z -= med_43eb50(pg, it->x, it->y);
            it->x &= 0xffff0000;
            it->y &= 0xffff0000;
            t->x = it->x;
            t->y = it->y;
            it->f104 = t->f9;
        } else {
            dx = it->x - sx;
            dy = it->y - sy;
            fdx = dx * (1.0 / 65536.0);
            fdy = dy * (1.0 / 65536.0);
            if (ground)
                it->z += med_43eb50(pg, it->x, it->y);
            it->x = (int)sx - (int)((fdx * c - fdy * s) * -65536.0);
            it->y = (int)sy - (int)((fdx * s + fdy * c) * -65536.0);
            it->f18 = (it->f18 + angle) % 360;
            if (ground)
                it->z -= med_43eb50(pg, it->x, it->y);
        }
        n = pg->nsel;
    }
    if (!SendMessageA(g_8bf0520, 0x132f, 0, 0))
        InvalidateRect(g_84983e0, NULL, TRUE);
    InvalidateRect(g_84983d8, NULL, FALSE);
    med_448c70(&g_8bf0524);
}

/* Makes the buttons and lists of the floater and the tab control. For each
   button with an image "up", the button is an owner-draw button. */
// 0x42c220 (the list splits it at 0x42c8dc, 0x42c94a, 0x42c987 and 0x42c9b6)
HWND __stdcall med_CreateFloater(RECT rc)
{
    INITCOMMONCONTROLSEX icc;
    TCITEM tci;
    HWND tab;
    int w = g_8498380.unit;
    int h = g_8498380.unith;
    int x = w + 6;
    int y = h * 27 + (h >> 1) + 0x15;
    int bh;
    int style;
    int x2, x3;

    med_420bc0(&g_8498380.images[0]);
    med_420bc0(&g_8498380.images[1]);
    if (!med_420800(&g_8498380.images[0], "back_up.pcx")) {
        if (med_420800(&g_8498380.images[1], "back_dn.pcx"))
            med_420800(&g_8498380.images[1], "back_up.pcx");
    }

    med_420bc0(&g_8498380.images[2]);
    med_420bc0(&g_8498380.images[3]);
    style = 0;
    if (!med_420800(&g_8498380.images[2], "ccw_up.pcx")) {
        style = BS_OWNERDRAW;
        if (med_420800(&g_8498380.images[3], "ccw_dn.pcx"))
            med_420800(&g_8498380.images[3], "ccw_up.pcx");
    }
    bh = h * 7 / 4 - h / 2;
    g_8498380.bccw = CreateWindowExA(0, "button", "CCW", style | 0x4c000000, x, y, w * 4, bh,
        g_84983a0, (HMENU)0x8000, g_8498398, NULL);

    med_420bc0(&g_8498380.images[4]);
    med_420bc0(&g_8498380.images[5]);
    style = 0;
    if (!med_420800(&g_8498380.images[4], "cw_up.pcx")) {
        style = BS_OWNERDRAW;
        if (med_420800(&g_8498380.images[5], "cw_dn.pcx"))
            med_420800(&g_8498380.images[5], "cw_up.pcx");
    }
    g_8498380.bcw = CreateWindowExA(0, "button", "CW", style | 0x4c000000, w * 9 / 2 + x - 1, y, w * 4, bh,
        g_84983a0, (HMENU)0x8001, g_8498398, NULL);

    med_420bc0(&g_8498380.images[8]);
    med_420bc0(&g_8498380.images[9]);
    style = 0;
    if (!med_420800(&g_8498380.images[8], "fh_up.pcx")) {
        style = BS_OWNERDRAW;
        if (med_420800(&g_8498380.images[9], "fh_dn.pcx"))
            med_420800(&g_8498380.images[9], "fh_up.pcx");
    }
    x2 = w * 9 + x - 1;
    g_8498380.bfh = CreateWindowExA(0, "button", "FH", style | 0x4c000000, x2, y, w * 4, bh,
        g_84983a0, (HMENU)0x8002, g_8498398, NULL);

    med_420bc0(&g_8498380.images[6]);
    med_420bc0(&g_8498380.images[7]);
    style = 0;
    if (!med_420800(&g_8498380.images[6], "fv_up.pcx")) {
        style = BS_OWNERDRAW;
        if (med_420800(&g_8498380.images[7], "fv_dn.pcx"))
            med_420800(&g_8498380.images[7], "fv_up.pcx");
    }
    g_8498380.bfv = CreateWindowExA(0, "button", "FV", style | 0x4c000000, w * 27 / 2 + x - 2, y, w * 4, bh,
        g_84983a0, (HMENU)0x8003, g_8498398, NULL);

    med_420bc0(&g_8498380.images[10]);
    med_420bc0(&g_8498380.images[11]);
    style = 0;
    if (!med_420800(&g_8498380.images[10], "rst_up.pcx")) {
        style = BS_OWNERDRAW;
        if (med_420800(&g_8498380.images[11], "rst_dn.pcx"))
            med_420800(&g_8498380.images[11], "rst_up.pcx");
    }
    x3 = w * 18 + x - 2;
    g_8498380.brst = CreateWindowExA(0, "button", "RST", style | 0x4c000000, x3, y, w * 4, bh,
        g_84983a0, (HMENU)0x8004, g_8498398, NULL);

    med_420bc0(&g_8498380.images[12]);
    med_420bc0(&g_8498380.images[13]);
    style = 0;
    if (!med_420800(&g_8498380.images[12], "sldop_up.pcx")) {
        style = BS_OWNERDRAW;
        if (med_420800(&g_8498380.images[13], "sldop_dn.pcx"))
            med_420800(&g_8498380.images[13], "sldop_up.pcx");
    }
    g_8498380.bfloater = CreateWindowExA(0, "button", "Floater", style | 0x4c000000, w * 15 + x - 2,
        y - h * 6 / 2 + 1, w * 9, bh, g_84983a0, (HMENU)0x8005, g_8498398, NULL);

    g_8498380.bsave = CreateWindowExA(0, "button", med_444c60("Med Selection", "SAVE"), 0x4c000000,
        x, y - h * 3 / 2, w * 9 - 5, bh, g_84983a0, (HMENU)0x8007, g_8498398, NULL);
    g_8498380.bload = CreateWindowExA(0, "button", med_444c60("Med Selection", "LOAD"), 0x4c000000,
        x2, y - h * 3 / 2, w * 9 - 5, bh, g_84983a0, (HMENU)0x8008, g_8498398, NULL);
    g_8498380.bclr = CreateWindowExA(0, "button", med_444c60("Med Selection", "CLR"), 0x4c000000,
        x3, y - h * 3 / 2, w * 4, bh, g_84983a0, (HMENU)0x8009, g_8498398, NULL);

    g_8498380.listbox[0] = CreateWindowExA(0, "listbox", "", 0x44200011, x - 1, h * 3 / 2 + y, w * 24, 1000,
        g_84983a0, (HMENU)0x800c, g_8498398, NULL);
    SendMessageA(g_8498380.listbox[0], LB_SETITEMHEIGHT, 0, 0x44);
    g_8498380.listbox[1] = CreateWindowExA(0, "listbox", "", 0x44200011, x - 1, h * 3 / 2 + y, w * 24, 1000,
        g_84983a0, (HMENU)0x800d, g_8498398, NULL);
    SendMessageA(g_8498380.listbox[1], LB_SETITEMHEIGHT, 0, 0x44);

    icc.dwICC = ICC_BAR_CLASSES | ICC_TAB_CLASSES;
    icc.dwSize = sizeof(icc);
    InitCommonControlsEx(&icc);
    tab = CreateWindowExA(0, "SysTabControl32", "", 0x50000000, 0, 0, rc.right - rc.left, rc.bottom - rc.top,
        g_84983a0, NULL, g_8498398, NULL);
    if (!tab)
        return tab;
    MoveWindow(tab, rc.left, rc.top, rc.right, rc.bottom, TRUE);
    SendMessageA(tab, 0x1331, 0, 1);
    tci.mask = TCIF_TEXT;
    tci.iImage = -1;
    tci.pszText = med_444c60("Med Selection", "INFO");
    if (SendMessageA(tab, TCM_INSERTITEM, 0, (LPARAM)&tci) == -1) {
        DestroyWindow(tab);
        return NULL;
    }
    tci.pszText = med_444c60("Med Selection", "THUMBNAIL");
    if (SendMessageA(tab, TCM_INSERTITEM, 1, (LPARAM)&tci) == -1) {
        DestroyWindow(tab);
        return NULL;
    }
    tci.pszText = "Tiler";
    if (SendMessageA(tab, TCM_INSERTITEM, 2, (LPARAM)&tci) == -1) {
        DestroyWindow(tab);
        return NULL;
    }
    return tab;
}

// 0x42c9d0
void med_Init(MED *med, HINSTANCE hinst, HINSTANCE prev, char *cmdline, int show, char *name, int a7, int a8)
{
    char buf[256];
    char path[256];
    MEDLIST *l;
    FILE *f;
    void **pff;
    char *n;
    int i;

    med_4843f0();
    med_484250(g_8498220, 3);
    med->f76d0d0 = 0;
    med->f108 = 0;
    med->tilestrip[0][0] = 0;
    med->tilestrip[1][0] = 0;
    med->tileinfo[0][0] = 0;
    med->tileinfo[1][0] = 0;
    med->nrulers[0] = 0;
    med->nrulers[1] = 0;
    med->changed[0] = 0;
    med->changed[1] = 0;
    med->nundosel = 0;
    med->nsaved = 0;
    med->f758678 = 0;
    med->f75867c = 0;
    med->f758680 = 1;
    l = malloc(sizeof(MEDLIST));
    med_444600(l);
    med_444600(&med->undo[0]);
    med_4446f0(&med->undo[0], l);
    l = malloc(sizeof(MEDLIST));
    med_444600(l);
    med_444600(&med->undo[1]);
    med_4446f0(&med->undo[1], l);
    med->f758684 = 0;
    g_8498380.hinst = hinst;
    g_8498380.cmdline = cmdline;
    med_420bd0();
    g_5fe730 = 0x2800000;
    g_5fe740 = hinst;
    med_48f320();
    med_48f400();
    med_48f440();
    med_48f9e0();
    med_4903a0();
    g_8c0a274 = 1;
    g_568060 = 0;
    f = fopen("assets.cd", "rb");
    if (f) {
        fread(&g_568060, 2, 1, f);
        fclose(f);
    }
    strcpy(path, (char *)&g_568060);
    memset(g_5fe6e0, 0, sizeof(g_5fe6e0));
    if (g_8c09700[0]) {
        g_5fe6e0[0] = med_4904b0(g_8c09700);
        if (g_5fe6e0[0])
            med_490380(0, g_5fe6e0[0]);
    }
    i = 1;
    for (pff = &g_5fe6e0[1], n = g_4aaa08[0]; n < g_4aaa08[8]; n += 16, pff++) {
        *pff = med_4904b0(n);
        if (!*pff) {
            sprintf(buf, "%s\\%s", path, n);
            *pff = med_4904b0(buf);
        }
        if (*pff)
            med_490380(i, *pff);
        i++;
    }
    g_8beb8b8 = med_48f1f0("medtext.bin");
    if (!g_8beb8b8)
        MessageBoxA(g_84983a0, "Warning: Unable to load file med bin file", NULL, 0);
    else
        med_444c50(g_8beb8b8);
    g_8beb8bc = med_48f1f0("gametext.bin");
    if (!g_8beb8bc)
        MessageBoxA(g_84983a0, "Warning: Unable to load file game bin file", NULL, 0);
    g_8beb8c8 = med_48f1f0("meditems.bin");
    if (!g_8beb8c8) {
        MessageBoxA(g_84983a0, "Warning: Unable to load file items list bin file", NULL, 0);
        return;
    }
    strcpy(med->rulers[0][med->nrulers[0]].name, med_444c60("Med Selection", "1RULER"));
    med->rulers[0][med->nrulers[0]].scale = 0x10000;
    med->nrulers[0]++;
    strcpy(med->rulers[0][med->nrulers[0]].name, med_444c60("Med Selection", "2RULER"));
    med->rulers[0][med->nrulers[0]].scale = 0xa0000;
    med->nrulers[0]++;
    strcpy(med->rulers[0][med->nrulers[0]].name, med_444c60("Med Selection", "3RULER"));
    med->rulers[0][med->nrulers[0]].scale = 0x640000;
    med->nrulers[0]++;
    strcpy(med->rulers[1][med->nrulers[1]].name, med_444c60("Med Selection", "1RULER"));
    med->rulers[1][med->nrulers[1]].scale = 0x10000;
    med->nrulers[1]++;
    strcpy(med->rulers[1][med->nrulers[1]].name, med_444c60("Med Selection", "2RULER"));
    med->rulers[1][med->nrulers[1]].scale = 0xa0000;
    med->nrulers[1]++;
    strcpy(med->rulers[1][med->nrulers[1]].name, med_444c60("Med Selection", "3RULER"));
    med->rulers[1][med->nrulers[1]].scale = 0x640000;
    med->nrulers[1]++;
    med_42a290(hinst, cmdline);
    if (name && *name) {
        med_43b210(&g_38a25a0[g_849833c], name);
    } else {
        strcpy(path, cmdline);
        _strlwr(path);
        while (path[0]) {
            for (i = 0; i < (int)strlen(path); i++) {
                if (path[i] == "/"[0])
                    break;
            }
            if (i != 0)
                strcpy(path, &path[i]);
            strcpy(path, &path[1]);
            if (!strncmp(path, "mission", 7)) {
                if (path[0]) {
                    strcpy(path, &path[8]);
                    strtok(path, " ");
                    strtok(path, ".");
                    strcat(path, ".mis");
                    med_43b210(&g_38a25a0[g_849833c], path);
                }
                break;
            }
        }
    }
    g_8c09894 = 0;
    med->f76d0e0 = med_444310();
    if (med_444450(med->f76d0e0, "prefs.med"))
        med_430a80(med);
    med->f76d0e4 = med_444cb0();
    med->f76d0e8 = med_444cb0();
    med_443ee0();
    UpdateWindow(med->hwnd);
    if (!SendMessageA(med->list, 0x132f, 0, 0))
        InvalidateRect(med->view3d, NULL, TRUE);
    InvalidateRect(med->hwnd, NULL, TRUE);
}

/* The surface of the map for med_444940. */
typedef struct MEDSURF {
    int w;
    int h;
    int pitch;
    void *bits;
    void *f10;
} MEDSURF;

// 0x42a290 (the list splits it at 0x42a840)
// near: the same code; the registers and the order of some loads differ
// (retail stores 0 in fname with an immediate value, `movb $0`, and keeps 0
// in esi; fname[0] = 0 as a statement, {0}, {'\0'} and fname[2] give other
// code).
void med_CreateMainWindow(HINSTANCE hinst, char *cmdline)
{
    WNDCLASSEX wc;
    MEDSURF surf;
    RECT r;
    RECT rc2;
    RECT rc;
    char fname[1] = "";
    HDC hdc;
    int w, h;

    med_436680(&g_38a25a0[0]);
    g_849833c = 1;
    med_436680(&g_38a25a0[1]);
    g_849833c = 0;
    g_8498318 = 0;
    g_8498314 = 0;
    g_8498310 = 0;
    g_8498300 = 0;
    g_8498304 = -2.0f;
    g_8498308 = 0.5f;
    g_849830c = 0.001f;
    g_849831c = 0;
    g_8498320 = 0;
    g_8498328 = 0;
    g_8498330 = 1;
    g_8498334 = 1;
    g_8498338 = 0x20;
    med_420bc0(&g_849834c);
    strcpy(g_8498380.classname, "MissEd");
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = med_4266e0;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_8498398;
    wc.hIcon = LoadIconA(hinst, MAKEINTRESOURCE(0x1779));
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = GetStockObject(LTGRAY_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = g_8498380.classname;
    wc.hIconSm = LoadIconA(hinst, MAKEINTRESOURCE(0x1779));
    RegisterClassExA(&wc);
    g_84983f0 = LoadMenuA(hinst, "MenuMainWindow");
    med_SetMainMenuTexts(g_84983f0);
    DeleteMenu(g_84983f0, 0x9c45, MF_BYCOMMAND);
    DeleteMenu(g_84983f0, GetMenuItemCount(g_84983f0) - 1, MF_BYPOSITION);
    DeleteMenu(g_84983f0, 0xe8, MF_BYCOMMAND);
    DeleteMenu(g_84983f0, 0x9c53, MF_BYCOMMAND);
    DeleteMenu(g_84983f0, 0x9c4d, MF_BYCOMMAND);
    DeleteMenu(g_84983f0, 0x9c52, MF_BYCOMMAND);
    DeleteMenu(g_84983f0, 0x9c54, MF_BYCOMMAND);
    DeleteMenu(g_84983f0, 0x9c50, MF_BYCOMMAND);
    DeleteMenu(g_84983f0, 0x9c51, MF_BYCOMMAND);
    DeleteMenu(g_84983f0, 0x7b, MF_BYCOMMAND);
    DeleteMenu(g_84983f0, 0x9c45, MF_BYCOMMAND);
    DeleteMenu(g_84983f0, 0x9c4b, MF_BYCOMMAND);
    g_84983a0 = CreateWindowExA(0, g_8498380.classname, "Mission Editor", 0x11cf0000, CW_USEDEFAULT,
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, NULL, g_84983f0, hinst, NULL);
    if (fname) {
        if (fname[0])
            sprintf(g_568094, med_444c60("Dialog Message", "DFMED_TITLE_PLUS_FNAME"),
                med_444c60("Dialog Message", "CONSUMER"), "2.06b", fname);
        else
            sprintf(g_568094, med_444c60("Dialog Message", "DFMED_TITLE"),
                med_444c60("Dialog Message", "CONSUMER"), "2.06b");
    }
    SendMessageA(g_84983a0, WM_SETTEXT, 0, (LPARAM)g_568094);
    g_5fe73c = g_84983a0;
    g_84983d4 = 1;
    ShowWindow(g_84983a0, SW_MAXIMIZE);
    GetClientRect(g_84983a0, &rc);
    g_84983d8 = med_41f890(g_8498380.unit * 27, g_8498380.unith * 3 - 15, rc.right - g_8498380.unit,
        rc.bottom - g_8498380.unith / 2 - 15);
    g_84983e4 = med_41f700(g_8498380.unit * 27, g_8498380.unith / 2, g_8498380.unit * 60,
        g_8498380.unith / 8 + g_8498380.unith * 2);
    r.left = g_8498380.unit;
    r.top = g_8498380.unith * 24;
    r.right = g_8498380.unit * 26 - 6;
    r.bottom = rc.bottom - g_8498380.unith / 2 - 1;
    g_8bf0520 = med_CreateFloater(r);
    med_421e70(g_8c05454);
    GetWindowRect(g_8498380.listbox[0], &rc2);
    MoveWindow(g_8498380.listbox[0], rc2.left, rc2.top - g_8498380.unith * 5 / 2 - 1, rc2.right - rc2.left - 1,
        g_8498380.unith * 5 / 2 - rc2.top + r.bottom, FALSE);
    GetWindowRect(g_8498380.listbox[1], &rc2);
    MoveWindow(g_8498380.listbox[1], rc2.left, rc2.top - g_8498380.unith * 5 / 2 - 1, rc2.right - rc2.left - 1,
        g_8498380.unith * 5 / 2 - rc2.top + r.bottom, FALSE);
    g_84983e0 = med_41f7d0(r.left + 2, r.top + 25, r.right + 5, r.bottom + 4);
    SetForegroundWindow(g_84983e0);
    SetFocus(g_84983a0);
    SetTimer(g_84983a0, 1, 600000, NULL);
    g_84983f4 = LoadMenuA(hinst, "MouseMenu");
    g_84983f4 = GetSubMenu(g_84983f4, 0);
    med_SetMouseMenuTexts(g_84983f4);
    g_84983f8 = LoadMenuA(hinst, "MouseMenuItem");
    g_84983f8 = GetSubMenu(g_84983f8, 0);
    med_SetItemMenuTexts(g_84983f8);
    DeleteMenu(g_84983f8, 0x7d, MF_BYCOMMAND);
    DeleteMenu(g_84983f8, 0x9c53, MF_BYCOMMAND);
    med_CheckMenus();
    med_44f7d0(&g_8bf0524, g_8498220, g_8498398, g_84983a0, g_8498380.unit * 27 - 4, g_8498380.unith * 3,
        rc.right - g_8498380.unit * 28 + 1, rc.bottom - g_8498380.unith * 3 - g_8498380.unith / 2);
    GetClientRect(g_84983d8, &rc);
    w = (rc.right - rc.left + 16) & 0xfffff0;
    h = rc.bottom - rc.top;
    g_8498490.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    g_8498490.bmiHeader.biWidth = w;
    g_8498490.bmiHeader.biHeight = -h;
    g_8498490.bmiHeader.biPlanes = 1;
    g_8498490.bmiHeader.biBitCount = 32;
    g_8498490.bmiHeader.biCompression = BI_RGB;
    g_8498490.bmiHeader.biSizeImage = 0;
    g_8498490.bmiHeader.biXPelsPerMeter = 1000;
    g_8498490.bmiHeader.biYPelsPerMeter = 1000;
    g_8498490.bmiHeader.biClrUsed = 0;
    g_8498490.bmiHeader.biClrImportant = 0;
    hdc = GetDC(g_84983a0);
    g_8498488 = CreateDIBSection(hdc, &g_8498490, DIB_RGB_COLORS, &g_849848c, NULL, 0);
    ReleaseDC(g_84983a0, hdc);
    if (!g_8498488)
        MessageBoxA(g_84983a0, med_444c60("Dialog Message", "CANT_CREATE_DIB"), NULL, 0);
    med_443910(0);
    if (!med_423900("items.def", 0x2a5a8ead))
        MessageBoxA(g_84983a0, med_444c60("Dialog Message", "CANT_LOAD_ITEMS_DEF"), NULL, 0);
    else
        med_423b00(g_8beb8c8);
    surf.w = w;
    surf.h = h;
    surf.pitch = w * 4;
    surf.bits = g_849848c;
    surf.f10 = g_84988b8;
    med_444940(g_8bec4fc, &surf);
    med_444a10(g_8bec4fc);
    med_423b90(0x2a5a8ead);
}

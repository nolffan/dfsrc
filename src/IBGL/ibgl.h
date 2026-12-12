/* ibgl.h -- IBGL.dll: the game list plug-in of the in-game browser */
#ifndef IBGL_H
#define IBGL_H

#ifdef __cplusplus
extern "C" {
#endif
#include "xn.h"
#include "buf.h"
#include "gl.h"
#ifdef __cplusplus
}
#endif

/* the message of ibdll_MsgHandler (docs/IBGL.md) */
#define IBDLL_GETVERSION 1      /* a: int *version */
#define IBDLL_SETPAGE    2      /* a: the page, b: its length */
#define IBDLL_COMMAND    3      /* a: the URL, b: its length, c, d */
#define IBDLL_GETPAGE    4      /* a, b (out): the page and its length */

typedef struct IBDLLMSG {
    int type;
    int a;
    int b;
    int c;
    int d;
} IBDLLMSG;

class IBGl;
struct IBList;
struct IBGlGameEntry;
struct IBGlPlayerEntry;

/* a link in a list (IBList): obj is the object that holds the link */
struct IBLink {
    void *obj;                  /* 0x00 */
    IBList *list;               /* 0x04 */
    IBLink *prev;               /* 0x08 */
    IBLink *next;               /* 0x0c */

    void Init(void *o) { obj = o; list = NULL; prev = NULL; next = NULL; }
    void *Next() { return next != NULL ? next->obj : NULL; }
    void Attach(IBList *l);
    void Detach();
    void Remove();
};

struct IBList {
    void *obj;                  /* 0x00 */
    IBLink *head;               /* 0x04 */
    IBLink *tail;               /* 0x08 */
    int count;                  /* 0x0c */

    void Init(void *o) { obj = o; head = NULL; tail = NULL; count = 0; }
    void *First() { return head != NULL ? head->obj : NULL; }
};

/* IBLink::Detach, written in line */
inline void IBLink::Remove()
{
    IBList *l = list;

    if (l == NULL)
        return;
    if (prev != NULL)
        prev->next = next;
    else
        l->head = next;
    if (next != NULL)
        next->prev = prev;
    else
        l->tail = prev;
    l->count--;
    prev = NULL;
    next = NULL;
    list = NULL;
}

/* one argument of a link: name=value */
struct IBGlArg {
    IBLink link;                /* 0x000 */
    char name[0x200];           /* 0x010 */
    char value[0x200];          /* 0x210 */
    char text[0x200];           /* 0x410 */
};

/* the link of a column: a URL and its arguments */
struct IBGlLink {
    IBGl *gl;                   /* 0x000 */
    IBList args;                /* 0x004: IBGlArg */
    char url[0x200];            /* 0x014 */

    void Init(IBGl *g) { gl = g; args.Init(this); url[0] = 0; }
    void SetUrl(const char *s);
    void FreeArgs();
    void GetUrl(char *out, int size, IBGlPlayerEntry *p, IBGlGameEntry *g);
};

/* one column of the game list or the player list */
struct IBGlField {
    IBGl *gl;                   /* 0x000 */
    IBLink link;                /* 0x004 */
    int index;                  /* 0x014 */
    int align;                  /* 0x018 */
    int width;                  /* 0x01c */
    char label[0x200];          /* 0x020 */
    char data[0x200];           /* 0x220 */
    IBGlLink link2;             /* 0x420 */

    int SetWidth(int w);
    int SetLabel(const char *s);
    int SetData(const char *s);
};

struct IBGlPlayerField : IBGlField {
    char text[0x200];           /* 0x634 */
};

/* a block of text for a message page (MSGBLOCK) */
struct IBGlMsgData {
    IBLink link;                /* 0x00 */
    int type;                   /* 0x10: -1..3 */
    char *name;                 /* 0x14 */
    char *text;                 /* 0x18 */
};

/* a text substitution */
struct IBGlSubst {
    IBGl *gl;                   /* 0x000 */
    IBLink link;                /* 0x004 */
    char name[0x200];           /* 0x014 */
    char value1[0x200];         /* 0x214 */
    char value2[0x200];         /* 0x414 */
};

/* one game of the list */
struct IBGlGameEntry {
    IBGl *gl;                   /* 0x00 */
    IBGlGameEntry *prev;        /* 0x04 */
    IBGlGameEntry *next;        /* 0x08 */
    int index;                  /* 0x0c */
    GLROW *row;                 /* 0x10 */
    char **values;              /* 0x14: one 0x200 string for each column */

    void Update();
};

/* one player of the list */
struct IBGlPlayerEntry {
    IBGl *gl;                   /* 0x00 */
    IBGlPlayerEntry *prev;      /* 0x04 */
    IBGlPlayerEntry *next;      /* 0x08 */
    int index;                  /* 0x0c */
    IBGlGameEntry *game;        /* 0x10 */
    GLPLAYER *player;           /* 0x14 */
    GLROW *row;                 /* 0x18 */
    char **values;              /* 0x1c */

    void Update();
};

/* the ping of the servers (ICMP echo) */
class IBGlPing {
public:
    int PercentDone();
    void Update();
};

IBGlPing *IBGlPing_Create(int resendTime, int numResendsMax,
                          int numMsBetweenSends, int sleepQuantum);
void IBGlPing_Destroy(IBGlPing **ping);
void IBGlPing_Add(IBGlPing *ping, unsigned long addr);

/* the settings in ibgl.ini */
struct IBGlIni {
    long pingMode;              /* 0x00 */
    long pingModeVersion;       /* 0x04 */
    long gameListMax;           /* 0x08 */
    long gameListMaxVersion;    /* 0x0c */
    long playerListMax;         /* 0x10 */
    long playerListMaxVersion;  /* 0x14 */
    long pingResendTime;        /* 0x18 */
    long pingNumResendsMax;     /* 0x1c */
    long pingNumMsBetweenSends; /* 0x20 */
    long pingSleepQuantum;      /* 0x24 */

    void Init();
    void Load();
    void Save();
};

/* the labels (LABEL_*) */
#define IBGL_NLABELS 48
struct IBGlLabels {
    char text[IBGL_NLABELS][0x200];

    void Init();
};

/* a list on the page: the game list or the player list */
struct IBGlView {
    int start;                  /* 0x00: the first entry on the page */
    int perPage;                /* 0x04 */
    int unk08;                  /* 0x08 */
    int sortCol;                /* 0x0c */
    int sortCol2;               /* 0x10 */
    int sortDir;                /* 0x14 */
    int refresh;                /* 0x18: the NAVBAR_* items */
    int reload;                 /* 0x1c */
    int ping;                   /* 0x20 */
    int top;                    /* 0x24 */
    int prev;                   /* 0x28 */
    int pageWindow;             /* 0x2c */
    int pageWindowSize;         /* 0x30 */
    int next;                   /* 0x34 */
    int bottom;                 /* 0x38 */
    int showNumber;             /* 0x3c: show the row numbers */
    char pattern[0x200];        /* 0x40 */
};

/* the game list object (0x6c30 bytes) */
class IBGl {
public:
    XNHTTP *http;               /* 0x000 */
    BUF tmpl;                   /* 0x004: the page from IBrowse */
    BUF tmpl2;                  /* 0x028: the page with the markers */
    BUF msg;                    /* 0x04c */
    BUF page;                   /* 0x070 */
    char *listData;             /* 0x094 */
    int listSize;               /* 0x098 */
    GL *gl;                     /* 0x09c */
    IBGlPing *ping;             /* 0x0a0 */
    int pingDone;               /* 0x0a4 */
    char unkA8[0x20];           /* 0x0a8 */
    char listUrl[0x200];        /* 0x0c8 */
    unsigned long stateTime;    /* 0x2c8 */
    int state;                  /* 0x2cc */
    int unk2D0;                 /* 0x2d0 */
    int unk2D4;                 /* 0x2d4 */
    int filter;                 /* 0x2d8 */
    int unk2DC;                 /* 0x2dc */
    char error[0x400];          /* 0x2e0 */
    int errorCode;              /* 0x6e0 */
    IBList substs;              /* 0x6e4: IBGlSubst */
    IBList gameFields;          /* 0x6f4: IBGlField */
    IBGlGameEntry *gameHead;    /* 0x704 */
    IBGlGameEntry *gameTail;    /* 0x708 */
    int gameCount;              /* 0x70c */
    IBList playerFields;        /* 0x710: IBGlPlayerField */
    IBGlPlayerEntry *playerHead;/* 0x720 */
    IBGlPlayerEntry *playerTail;/* 0x724 */
    int playerCount;            /* 0x728 */
    IBList msgBlocks;           /* 0x72c */
    int showPingPercent;        /* 0x73c: SHOWPINGPERCENTDONE */
    int showCancelPing;         /* 0x740 */
    int calcPixPing;            /* 0x744: CALCULATEPIXPING */
    int pixPingValue1;          /* 0x748: PIXPINGVALUE1 */
    int pixPingValue2;          /* 0x74c: PIXPINGVALUE2 */
    int pixPingMakeGrey;        /* 0x750: PIXPINGMAKEGREY */
    int partEnabled[5];         /* 0x754: INFOBAR, NAVBAR, ... _ENABLED */
    int partOrder[5];           /* 0x768: the *_ORDER keys */
    int orderMin;               /* 0x77c */
    int orderMax;               /* 0x780 */
    IBGlView games;             /* 0x784 */
    IBGlView players;           /* 0x9c4 */
    IBGlLabels labels;          /* 0xc04 */
    int unk6C04;                /* 0x6c04 */
    IBGlIni ini;                /* 0x6c08 */

    void CalcOrderRange();
    void Reset();
    int MakeTemplate();
    void AddTotals(char *s);
    void NavBar(char *s, IBGlView *v, int total);
    void PageBar(char *s, IBGlView *v, int total);
    void LastUpdated(char *s);
    void ClearMarkers(BUF *b);
    void ErrorPage(BUF *b);
    void LoadingPage(BUF *b);
    void PingPage(BUF *b);
    int StartPing();
    int Expand(IBGlPlayerEntry *p, IBGlGameEntry *g, int subst, char *buf);
    void SortGames(int col, int col2, int desc);
    void GamesTable(char *s);
    void PlayersTable(char *s);
    void SortPlayers(int col, int col2, int desc);
};

/* the object that the DLL keeps (0x10020d84) */
class IBGlDll {
public:
    IBGl *gl;

    int GetVersion(int *version);
    int SetPage(const char *html, int len);
    int Command(const char *url, unsigned int len, int c, int d);
    int GetPage(char **html, int *len);
};

IBGlDll *IBGlDll_Create(void);
void IBGlDll_Destroy(IBGlDll **dll);

#endif

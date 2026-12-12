/* xn.h -- NovaLogic's xn library, as IBGL.dll links it: strings, memory
 * pools, mutexes, threads, files, the date, TCP sockets, HTTP and cookies.
 * The names are ours; the library's own names are only known where its
 * log strings give them (xnmem_Allocate, xnmem_Free, xntcp_Create,
 * xnhttp_GetAsset). */
#ifndef XN_H
#define XN_H

#ifdef __cplusplus
extern "C" {
#endif

/* ---- xnstr.c ---------------------------------------------------------- */
void xnstr_Copy(char *dst, const char *src, int size);
int xnstr_Cat(char *dst, const char *src, int size);
int xnstr_SameNoCase(const char *a, const char *b);
int xnstr_MatchNoCase(const char *s, const char *prefix, const char **rest);
int xnstr_EndsWith(const char *s, const char *suffix);
int xnstr_EndsWithNoCase(const char *s, const char *suffix);
int xnstr_SplitArgs(const char *src, char *buf, char **argv);
int xnstr_GetLine(const char *src, const char **next, char *dst, int size);
char *xnstr_FindNoCase(const char *s, const char *sub);
char *xnstr_FindLastNoCase(const char *s, const char *sub);
int xnstr_Replace(char *str, const char *find, const char *repl);
int xnstr_ReplaceNoCase(char *str, const char *find, const char *repl);
char *xnstr_FormatNumber(char *buf, int size, int n);
int xnstr_Unquote(char *s);

/* ---- xnmem.c: memory pools -------------------------------------------- */
#define XNMEM_TRACK     1       /* keep a list of the blocks */
#define XNMEM_LOCK      2       /* the list has a mutex */
#define XNMEM_LOG       4       /* log each allocation to _XNMEM.TXT */

#define XNMEM_ZERO      1       /* xnmem_Allocate: clear the block */

typedef struct XNMEMBLOCK XNMEMBLOCK;
typedef struct XNMEMPOOL {
    char *name;                 /* 0x00 */
    int flags;                  /* 0x04: XNMEM_* */
    struct XNMEMPOOL *self;     /* 0x08 */
    void *mutex;                /* 0x0c */
    int allocs;                 /* 0x10: allocations so far */
    int unused14;               /* 0x14 */
    XNMEMBLOCK *first;          /* 0x18 */
    XNMEMBLOCK *last;           /* 0x1c */
    int count;                  /* 0x20: blocks */
    int bytes;                  /* 0x24 */
    int maxbytes;               /* 0x28: the most bytes at one time */
} XNMEMPOOL;                    /* the name follows */

struct XNMEMBLOCK {
    XNMEMPOOL *pool;            /* 0x00 */
    XNMEMBLOCK *prev;           /* 0x04 */
    XNMEMBLOCK *next;           /* 0x08 */
    XNMEMBLOCK *self;           /* 0x0c */
    int size;                   /* 0x10 */
    int number;                 /* 0x14: the pool's allocation number */
    char *desc;                 /* 0x18 */
    int id;                     /* 0x1c */
};                              /* the data (and then the description) follow */

XNMEMPOOL *xnmem_Create(const char *name, int flags);
void xnmem_Destroy(XNMEMPOOL *pool);
void xnmem_FreeAll(XNMEMPOOL *pool);
void *xnmem_Allocate(XNMEMPOOL *pool, int size, int flags, const char *desc);
void xnmem_Free(void *p);
int xnmem_SetString(XNMEMPOOL *pool, char **pstr, const char *desc, const char *s);
void xnmem_Copy(void *dst, const void *src, int n);
void xnmem_Reverse(char *s, int n);

/* ---- xnet.c: the library's globals ------------------------------------ */
typedef struct XNET {
    void *mutex;
    XNMEMPOOL *pool;
} XNET;

typedef struct XNTABLE {
    int key;
    const char *value;
} XNTABLE;

extern XNET *g_xnet;
extern char g_xnEmpty[4];
int xnet_Init(void);
void xnet_Shutdown(void);
XNTABLE *xnet_Lookup(XNTABLE *table, int key);
void xnet_Idle(void);

/* ---- xnsock.c: Winsock ----------------------------------------------- */
extern int g_xnWinsock;
extern char g_xnError[256];
int xntcp_Startup(void);
void xntcp_Cleanup(void);
void xntcp_SetError(void);
unsigned long xntcp_Resolve(const char *name, int lookup);

/* ---- xndir.c ---------------------------------------------------------- */
int xndir_Exists(const char *name);
int xndir_Create(const char *path);
int xndir_GetParent(const char *path, char *out, int size);

/* ---- xntcp.c ---------------------------------------------------------- */
typedef struct XNTCPOPT {
    int type;                   /* 1: the option word; 0 ends the list */
    int value;
} XNTCPOPT;

typedef struct XNTCP {
    unsigned int sock;          /* 0x00: SOCKET */
    int option;                 /* 0x04 */
    int connected;              /* 0x08 */
    unsigned long addr;         /* 0x0c */
    int port;                   /* 0x10 */
} XNTCP;

XNTCP *xntcp_Create(XNTCPOPT *opts);
void xntcp_Destroy(XNTCP *t);
int xntcp_Connect(XNTCP *t, unsigned long addr, int port);
int xntcp_Disconnect(XNTCP *t);
int xntcp_Send(XNTCP *t, const char *buf, int len);
int xntcp_Recv(XNTCP *t, char *buf, int *len);

/* ---- xnmutex.c -------------------------------------------------------- */
void *xnmutex_Create(void);
void xnmutex_Destroy(void *mutex);
void xnmutex_Lock(void *mutex);
void xnmutex_Unlock(void *mutex);

/* ---- xnfile.c --------------------------------------------------------- */
#define XNFILE_MEMORY   1       /* a buffer in memory, no file */
#define XNFILE_CREATE   2       /* create the file if it is not there */
#define XNFILE_READ     4
#define XNFILE_WRITE    8
#define XNFILE_SHARE    0x10    /* deny none (else deny write) */
#define XNFILE_DELETE   0x20    /* delete the file first */

#define XNF_OPEN        1
#define XNF_MEMORY      2
#define XNF_EOF         4

typedef struct XNFILE {
    XNMEMPOOL *pool;            /* 0x00 */
    int handle;                 /* 0x04: HFILE */
    int flags;                  /* 0x08: XNF_* */
    int size;                   /* 0x0c */
    int pos;                    /* 0x10 */
    char *buf;                  /* 0x14: XNF_MEMORY */
    int alloc;                  /* 0x18: the size of buf */
    int grow;                   /* 0x1c */
} XNFILE;

extern const char *xnfile_szNewLine;
extern const char *xnfile_szEOL;
int xnfile_Delete(const char *name);
int xnfile_Exists(const char *name);
int xnfile_AppendLine(const char *name, const char *text);
XNFILE *xnfile_Open(XNMEMPOOL *pool, const char *name, int flags, int grow);
int xnfile_Close(XNFILE *f);
int xnfile_Read(XNFILE *f, void *buf, int n);
int xnfile_Write(XNFILE *f, const void *buf, int n);
int xnfile_WriteLine(XNFILE *f, const char *s);
char *xnfile_Load(XNMEMPOOL *pool, const char *name, int *size);
int xnfile_Save(const char *name, const void *buf, int n);
int xnfile_SetBufferSize(XNFILE *f, int size);

/* ---- xndate.c --------------------------------------------------------- */
typedef struct XNDATE {
    int month;                  /* 1..12 */
    int day;
    int year;
    int hour;                   /* 0..23 */
    int minute;
    int second;
    int wday;                   /* 0 (Sunday)..6, else not known */
} XNDATE;

void xndate_Now(char *buf);
void xndate_Format(char *buf, const XNDATE *d);

#ifdef __cplusplus
}
#endif


/* ---- xnlog.c ---------------------------------------------------------- */
#define XNLOG_ON 1
typedef struct XNLOG {
    const char *file;           /* 0x00 */
    int flags;                  /* 0x04: XNLOG_ON */
    void *mutex;                /* 0x08 */
} XNLOG;
void xnlog_Write(XNLOG *log, const char *text);

/* ---- xncookie.c ------------------------------------------------------- */
typedef struct XNCOOKIE XNCOOKIE;
typedef struct XNCOOKIEJAR {
    void *mutex;                /* 0x00 */
    XNCOOKIE *first;            /* 0x04 */
    XNCOOKIE *last;             /* 0x08 */
    int count;                  /* 0x0c */
} XNCOOKIEJAR;
struct XNCOOKIE {
    XNCOOKIEJAR *jar;           /* 0x00 */
    XNCOOKIE *prev;             /* 0x04 */
    XNCOOKIE *next;             /* 0x08 */
    char *name;                 /* 0x0c */
    char *value;                /* 0x10: the two strings follow (0x14) */
};
int xncookie_Set(XNCOOKIEJAR *jar, const char *name, const char *value);
XNCOOKIE *xncookie_Add(XNCOOKIEJAR *jar, const char *name, const char *value);
XNCOOKIE *xncookie_Find(XNCOOKIEJAR *jar, const char *name);
void xncookie_Remove(XNCOOKIE *c);

/* ---- xnthread.c ------------------------------------------------------- */
typedef struct XNTASK XNTASK;
typedef struct XNTHREAD {
    int unused0;                /* 0x00 */
    int unused4;                /* 0x04 */
    unsigned int sleep;         /* 0x08: ms between two calls of the tasks */
    char running;               /* 0x0c */
    char stop;                  /* 0x0d */
    void *mutex;                /* 0x10 */
    XNTASK *first;              /* 0x14 */
    XNTASK *last;               /* 0x18 */
    int count;                  /* 0x1c */
} XNTHREAD;
struct XNTASK {
    XNTHREAD *thread;           /* 0x00 */
    XNTASK *prev;               /* 0x04 */
    XNTASK *next;               /* 0x08 */
    int (*func)(void *);        /* 0x0c: <= 0 stops the thread */
    void *arg;                  /* 0x10 */
};
XNTHREAD *xnthread_Create(int sleep);
void xnthread_Destroy(XNTHREAD *t);
int xnthread_Run(XNTHREAD *t, int run);
XNTASK *xnthread_AddTask(XNTHREAD *t, int (*func)(void *), void *arg);
void xnthread_Sleep(unsigned int ms);


/* ---- xnhttp.c --------------------------------------------------------- */
#define XNHTTP_GET  1
#define XNHTTP_POST 2

/* the options of xnhttp_Create and xnhttp_SetOption */
#define XNHTTP_URL   3
#define XNHTTP_SITE  4
#define XNHTTP_FILE  5
#define XNHTTP_PARAM 6

/* the events that xnhttp_Poll gives to the callback */
#define XNHTTP_EV_MESSAGE  1
#define XNHTTP_EV_PROGRESS 2
#define XNHTTP_EV_DONE     4
#define XNHTTP_EV_HEADER   8

typedef struct XNHTTP XNHTTP;
/* event: 1 start, 2 message, 3 data so far, 4 header, 5 done, 6 canceled,
 * 7 error */
typedef void (*XNHTTPCALLBACK)(XNHTTP *h, int event, const void *data,
                               int len);

typedef struct XNHTTPOPT {
    int type;                   /* 0 ends the list */
    int value;
} XNHTTPOPT;

typedef struct XNHTTPPARAM XNHTTPPARAM;
struct XNHTTPPARAM {
    XNHTTP *http;               /* 0x00 */
    XNHTTPPARAM *prev;          /* 0x04 */
    XNHTTPPARAM *next;          /* 0x08 */
    char *name;                 /* 0x0c */
    char *value;                /* 0x10 */
};

typedef struct XNHTTPHEADER {
    int flags;                  /* 0x00: 1 when the status line is read */
    float version;              /* 0x04: "HTTP/1.0" gives 1.0 */
    int status;                 /* 0x08: for example 200 */
    char *statusText;           /* 0x0c: the rest of the status line */
    char *date;                 /* 0x10: Date: */
    char *server;               /* 0x14: Server: */
    float mimeVersion;          /* 0x18: MIME-Version: */
    char *location;             /* 0x1c: Content-Location: or Location: */
    char *lastModified;         /* 0x20: Last-Modified: */
    char *expires;              /* 0x24: Expires: */
    char *link;                 /* 0x28: Link: */
    char *etag;                 /* 0x2c: ETag: (without the quotes) */
    int acceptRanges;           /* 0x30: Accept-Ranges: bytes */
    char *cacheControl;         /* 0x34: Cache-Control: */
    char *transferEncoding;     /* 0x38: Transfer-Encoding: */
    int contentLength;          /* 0x3c: Content-Length: */
    char *connection;           /* 0x40: Connection: */
    char *keepAlive;            /* 0x44: Keep-Alive: */
    char *contentType;          /* 0x48: Content-Type: */
    int type;                   /* 0x4c: 1 text/html, 2 image/gif */
} XNHTTPHEADER;

struct XNHTTP {
    void *mutex;                /* 0x000 */
    int unused4;                /* 0x004 */
    int unused8;                /* 0x008 */
    XNTHREAD *thread;           /* 0x00c */
    short unused10;             /* 0x010 */
    char events;                /* 0x012: XNHTTP_EV_* */
    unsigned char error;        /* 0x013 */
    int opt1;                   /* 0x014 */
    int method;                 /* 0x018: XNHTTP_GET, XNHTTP_POST */
    char *url;                  /* 0x01c */
    char *site;                 /* 0x020 */
    char *file;                 /* 0x024 */
    char *param;                /* 0x028 */
    XNHTTPPARAM *params;        /* 0x02c: the parameters of a POST */
    XNHTTPPARAM *paramsLast;    /* 0x030 */
    int paramCount;             /* 0x034 */
    XNHTTPCALLBACK callback;    /* 0x038 */
    XNTCP *tcp;                 /* 0x03c */
    int state;                  /* 0x040: -1 failed, 5 done */
    unsigned long start;        /* 0x044: GetTickCount() at the start */
    unsigned long elapsed;      /* 0x048: the ms that the get took */
    char *buffer;               /* 0x04c */
    int bufferSize;             /* 0x050 */
    int length;                 /* 0x054 */
    char *header;               /* 0x058 */
    int headerLength;           /* 0x05c */
    int headerDone;             /* 0x060 */
    XNHTTPHEADER hd;            /* 0x064 */
    char message[512];          /* 0x0b4 */
    XNCOOKIEJAR *cookies;       /* 0x2b4 */
    XNLOG *log;                 /* 0x2b8: option 8 */
    unsigned long cacheCount;   /* 0x2bc: the number of the last cache file */
    int cache;                  /* 0x2c0: option 9: keep a copy in cache\ */
};

int xnhttp_ParseUrl(const char *url, char *site, char *file, char *param);
int xnhttp_BuildRequest(XNHTTP *h, char *out, int size);
int xnhttp_Send(XNHTTP *h, const char *req);
int xnhttp_Receive(XNHTTP *h, char *buf, int size);
void xnhttp_GetAsset(XNHTTP *h, char *buf, int size);
void xnhttp_SetMessage(XNHTTP *h, const char *text);
void xnhttp_SetProgress(XNHTTP *h);
void xnhttp_SetHeaderDone(XNHTTP *h);
void xnhttp_SetDone(XNHTTP *h);
int xnhttp_Get(XNHTTP *h, const char *url, int method);
void xnhttp_Cancel(XNHTTP *h);
int xnhttp_Task(void *arg);
int xnhttp_SplitHeader(XNHTTP *h);
void xnhttp_ParseHeader(XNHTTP *h);
void xnhttp_ClearHeader(XNHTTPHEADER *hd);
void xnhttp_Poll(XNHTTP *h);
XNHTTP *xnhttp_Create(XNHTTPOPT *opts);
void xnhttp_Destroy(XNHTTP *h);
int xnhttp_SetOption(XNHTTP *h, int type, const void *value);
int xnhttp_SetBuffer(XNHTTP *h, int size);
int xnhttp_SetHeader(XNHTTP *h, const char *text, int len);
int xnhttp_Run(XNHTTP *h, int run);
void xnhttp_RemoveParam(XNHTTPPARAM *p);
void xnhttp_ClearParams(XNHTTP *h);

#endif

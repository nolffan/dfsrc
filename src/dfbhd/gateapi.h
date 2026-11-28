/* gateapi.h -- the in-game browser interface of dfbhd.exe ("GATEAPI",
   0x5b8cd0..0x5baaf0, one C object). Reconstructed for dfsrc.
   Include <winsock2.h> or <windows.h> first. */

#ifndef GATEAPI_H
#define GATEAPI_H

#ifdef __cplusplus
extern "C" {
#endif

/* The options of gate_SockOpen: pairs (option, value), then 0. */
#define GATEOPT_PORT        1
#define GATEOPT_SNDBUF      2
#define GATEOPT_RCVBUF      3
#define GATEOPT_BROADCAST   4
#define GATEOPT_SEARCH      5
#define GATEOPT_USER        6

/* A UDP socket; its two buffers follow it. */
typedef struct GATESOCK {
    int unused0;                /* 0x00 */
    int unused4;                /* 0x04 */
    SOCKET s;                   /* 0x08 */
    int port;                   /* 0x0c: the local port */
    char *sendbuf;              /* 0x10 */
    int sendsize;               /* 0x14 */
    char *recvbuf;              /* 0x18 */
    int recvsize;               /* 0x1c */
    int user;                   /* 0x20: GATEOPT_USER */
} GATESOCK;                     /* 0x24 */

/* A request to a server: its thread sends the text and waits for the
   reply. The host and the text follow it. */
typedef struct GATEREQ {
    struct GATEREQ *next;       /* 0x00 */
    struct GATEREQ *prev;       /* 0x04 */
    char *host;                 /* 0x08 */
    int port;                   /* 0x0c */
    char *text;                 /* 0x10 */
    unsigned long interval;     /* 0x14: ms between the sends */
    unsigned long timeout;      /* 0x18: ms */
    GATESOCK *sock;             /* 0x1c */
    HANDLE mutex;               /* 0x20 */
    int running;                /* 0x24 */
    int stop;                   /* 0x28 */
    int state;                  /* 0x2c: 1 waits, 0 replied, -1 time-out */
    char *reply;                /* 0x30 */
    int replylen;               /* 0x34: with the 0 */
    char buf[0x10000];          /* 0x38 */
} GATEREQ;                      /* 0x10038 */

/* A name of an error code (as DPLAYERROR of the network library). */
typedef struct GATEERROR {
    long code;
    char *name;
} GATEERROR;

int gate_ReadLine(char *s, char **next, char *line, int size);  /* 0x5b8cd0 */
int gate_Tokenize(char *s, char *buf, char **argv);             /* 0x5b8d60 */
int gate_StrEqual(const char *a, const char *b);                /* 0x5b8e40 */
int gate_CharConst(char *s, int *value, int *len);              /* 0x5b8ea0 */
int gate_HexConst(char *s, int *value, int *len);               /* 0x5b8ee0 */
int gate_OctConst(char *s, int *value, int *len);               /* 0x5b90d0 */
int gate_BinConst(char *s, int *value, int *len);               /* 0x5b9270 */
int gate_DecConst(char *s, int *value, int *len);               /* 0x5b93b0 */
int gate_Constant(char *s, int *value, int *len);               /* 0x5b94b0 */
int gate_ReadNumber(char *s, int *value, char **end);           /* 0x5b9540 */
int gate_ReadAddress(char *s, unsigned long *addr, char **end); /* 0x5b95b0 */
int gate_Init(void);                                            /* 0x5b96b0 */
void gate_Shutdown(void);                                       /* 0x5b96d0 */
void gate_Thread(void *arg);                                    /* 0x5b96f0 */
GATEREQ *gate_Open(char *host, int port, char *text, int interval, int timeout,
    int localport);                                             /* 0x5b9870 */
void gate_Close(GATEREQ *req);                                  /* 0x5b9b60 */
int gate_Start(GATEREQ *req);                                   /* 0x5b9c00 */
int gate_Stop(GATEREQ *req);                                    /* 0x5b9c80 */
int gate_Status(GATEREQ *req);                                  /* 0x5b9ce0 */
int gate_IsRunning(GATEREQ *req);                               /* 0x5b9d10 */
int gate_HasReply(GATEREQ *req);                                /* 0x5b9d20 */
char *gate_GetReply(GATEREQ *req, int *len);                    /* 0x5b9d40 */
void gate_FreeReply(char *p);                                   /* 0x5b9dd0 */
int gate_GetVar(char *reply, char *name, int type, void *out, int size); /* 0x5b9de0 */
void gate_SockError(void);                                      /* 0x5b9fa0 */
int gate_Pack(unsigned char *src, int len, unsigned char *dst, int *size); /* 0x5ba000 */
int gate_Unpack(unsigned char *p, int n, unsigned char *dst, int *size);   /* 0x5ba0c0 */
int gate_Startup(void);                                         /* 0x5ba290 */
void gate_Cleanup(void);                                        /* 0x5ba2d0 */
GATESOCK *gate_SockOpen(int *opts);                             /* 0x5ba2f0 */
void gate_SockClose(GATESOCK *sock);                            /* 0x5ba5a0 */
int gate_SendTo(GATESOCK *sock, unsigned long addr, int port, char *buf, int len); /* 0x5ba5c0 */
int gate_RecvFrom(GATESOCK *sock, unsigned long *addr, int *port, char *buf,
    int *len);                                                  /* 0x5ba670 */
unsigned long gate_Resolve(char *host);                         /* 0x5ba720 */
void gate_Encode(char *buf, int len, char *key);                /* 0x5ba750 */
void gate_Decode(char *buf, int len, char *key);                /* 0x5ba7f0 */
void gate_Reverse(char *buf, int len);                          /* 0x5ba890 */
void gate_AddRamp(char *buf, int len, unsigned char a, unsigned char b); /* 0x5ba8c0 */
void gate_SubRamp(char *buf, int len, unsigned char a, unsigned char b); /* 0x5ba900 */
void gate_AddKey(char *buf, int len, char *key);                /* 0x5ba940 */
void gate_SubKey(char *buf, int len, char *key);                /* 0x5ba990 */
void gate_AddRandom(char *buf, int len);                        /* 0x5ba9e0 */
void gate_SubRandom(char *buf, int len);                        /* 0x5baa20 */
int gate_KeyHash(char *key);                                    /* 0x5baa60 */
HANDLE gate_MutexCreate(void);                                  /* 0x5baaa0 */
void gate_MutexClose(HANDLE h);                                 /* 0x5baab0 */
void gate_Lock(HANDLE h);                                       /* 0x5baac0 */
void gate_Unlock(HANDLE h);                                     /* 0x5baae0 */

#ifdef __cplusplus
}
#endif

#endif

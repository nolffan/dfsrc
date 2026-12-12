/* ibgl.h -- IBGL.dll: the game list plug-in of the in-game browser */
#ifndef IBGL_H
#define IBGL_H

#ifdef __cplusplus
extern "C" {
#endif
#include "xn.h"
#include "buf.h"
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

/* the object that the DLL keeps (0x10020d84): only the game list */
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

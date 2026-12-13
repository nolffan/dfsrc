/* xnet.c -- NovaLogic's xn library: its start and its end, and the
 * globals that the other modules share. */
#include <stdlib.h>
#include <string.h>
#include "xn.h"

XNET *g_xnet;
char g_xnEmpty[4];

static XNET s_xnet;

/* 0x1000d980: makes the library's mutex and memory pool, and starts
 * Winsock */
int xnet_Init(void)
{
    void *mutex;
    XNMEMPOOL *pool;

    if (g_xnet != NULL)
        return 0;
    mutex = xnmutex_Create();
    if (mutex == NULL)
        return -1;
    pool = xnmem_Create("XNet", XNMEM_TRACK | XNMEM_LOCK);
    if (pool == NULL) {
        xnmutex_Destroy(mutex);
        return -1;
    }
    if (xntcp_Startup() < 0) {
        xnmem_Destroy(pool);
        xnmutex_Destroy(mutex);
        return -1;
    }
    g_xnet = &s_xnet;
    memset(g_xnet, 0, sizeof(*g_xnet));
    g_xnet->mutex = mutex;
    g_xnet->pool = pool;
    return 0;
}

/* 0x1000da10 */
void xnet_Shutdown(void)
{
    if (g_xnet == NULL)
        return;
    xntcp_Cleanup();
    xnmem_Destroy(g_xnet->pool);
    g_xnet->pool = NULL;
    xnmutex_Destroy(g_xnet->mutex);
    g_xnet->mutex = NULL;
    g_xnet = NULL;
}

/* 0x1000da60: the entry of key in a table that ends with a NULL value */
XNTABLE *xnet_Lookup(XNTABLE *table, int key)
{
    if (table == NULL || table->value == NULL)
        return NULL;
    for (; table->value != NULL; table++)
        if (table->key == key)
            return table;
    return NULL;
}

/* 0x1000da90: retail is "nop; ret". An empty body gives only "ret";
 * an __asm nop gives retail's code (a probe of cl 8799 /O2). The
 * original body is not known: possibly a macro that expands to __asm
 * nop, or a hook point. */
void xnet_Idle(void)
{
    __asm nop
}

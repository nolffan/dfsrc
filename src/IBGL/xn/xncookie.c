/* xncookie.c -- NovaLogic's xn library: the cookies of an HTTP client */
#include <string.h>
#include "xn.h"

/* 0x10011330: sets a cookie (a NULL value removes it) */
int xncookie_Set(XNCOOKIEJAR *jar, const char *name, const char *value)
{
    XNCOOKIE *c;

    if (jar == NULL)
        return -1;
    if (name == NULL)
        return -1;
    c = xncookie_Find(jar, name);
    if (c != NULL)
        xncookie_Remove(c);
    if (value == NULL)
        return 0;
    return xncookie_Add(jar, name, value) != NULL ? 0 : -1;
}

/* 0x10011390 */
XNCOOKIE *xncookie_Add(XNCOOKIEJAR *jar, const char *name, const char *value)
{
    XNCOOKIE *c;
    int n;

    if (g_xnet == NULL)
        return NULL;
    if (jar == NULL)
        return NULL;
    if (name == NULL)
        return NULL;
    if (value == NULL)
        return NULL;
    n = strlen(name);
    c = (XNCOOKIE *)xnmem_Allocate(g_xnet->pool,
            sizeof(XNCOOKIE) + n + strlen(value) + 2, XNMEM_ZERO, "_XNCOOKIE");
    if (c == NULL)
        return NULL;
    c->name = (char *)(c + 1);
    c->value = c->name + strlen(name) + 1;
    xnmutex_Lock(jar->mutex);
    c->jar = jar;
    c->prev = jar->last;
    c->next = NULL;
    if (c->prev != NULL)
        c->prev->next = c;
    else
        jar->first = c;
    if (c->next != NULL)
        c->next->prev = c;
    else
        jar->last = c;
    jar->count++;
    strcpy(c->name, name);
    strcpy(c->value, value);
    xnmutex_Unlock(jar->mutex);
    return c;
}

/* 0x100114d0 */
XNCOOKIE *xncookie_Find(XNCOOKIEJAR *jar, const char *name)
{
    XNCOOKIE *c;

    if (jar != NULL && name != NULL) {
        xnmutex_Lock(jar->mutex);
        for (c = jar->first; c != NULL; c = c->next) {
            if (xnstr_SameNoCase(c->name, name)) {
                xnmutex_Unlock(jar->mutex);
                return c;
            }
        }
        xnmutex_Unlock(jar->mutex);
    }
    return NULL;
}

/* 0x10011530 */
void xncookie_Remove(XNCOOKIE *c)
{
    XNCOOKIEJAR *jar;

    if (c == NULL)
        return;
    jar = c->jar;
    xnmutex_Lock(jar->mutex);
    if (c->prev != NULL)
        c->prev->next = c->next;
    else
        jar->first = c->next;
    if (c->next != NULL)
        c->next->prev = c->prev;
    else
        jar->last = c->prev;
    jar->count--;
    xnmutex_Unlock(jar->mutex);
    xnmem_Free(c);
}

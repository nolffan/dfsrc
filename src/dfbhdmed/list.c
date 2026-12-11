/* list.c -- a list of pointers of the mission editor: a doubly linked
 * list with a current node and a marked node.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x444600..0x4448fe). */

#include <stdlib.h>

/* A node of a list (0x0c bytes). */
typedef struct LISTNODE {
    struct LISTNODE *next;                      /* +0x00 */
    struct LISTNODE *prev;                      /* +0x04 */
    void *data;                                 /* +0x08 */
} LISTNODE;

/* A list (0x14 bytes). */
typedef struct LIST {
    LISTNODE *first;                            /* +0x00 */
    LISTNODE *last;                             /* +0x04 */
    LISTNODE *cur;                              /* +0x08 */
    LISTNODE *mark;                             /* +0x0c */
    int count;                                  /* +0x10 */
} LIST;

void list_Append(LIST *l, void *data);
void *list_PopFirst(LIST *l);

/* 0x444600: makes the list empty (it does not free the nodes). */
void list_Init(LIST *l)
{
    l->first = 0;
    l->last = 0;
    l->cur = 0;
    l->mark = 0;
    l->count = 0;
}

/* 0x444620 */
int list_Count(LIST *l)
{
    return l->count;
}

/* 0x444630: the data of the first node, or 0. */
void *list_First(LIST *l)
{
    return l->first ? l->first->data : 0;
}

/* 0x444650: the data of the last node, or 0. */
void *list_Last(LIST *l)
{
    return l->last ? l->last->data : 0;
}

/* 0x444670: moves the data of the first node to the end of the list and
 * gives it. Retail bug: an empty list gets a node with the data 0. */
void *list_Rotate(LIST *l)
{
    void *data;

    data = list_PopFirst(l);
    list_Append(l, data);
    return data;
}

/* 0x4446f0: adds the data at the end of the list. */
void list_Append(LIST *l, void *data)
{
    LISTNODE *n;

    n = (LISTNODE *)malloc(sizeof(LISTNODE));
    n->data = data;
    n->next = 0;
    n->prev = 0;
    if (l->last) {
        n->prev = l->last;
        l->last->next = n;
        l->last = n;
    } else {
        l->first = n;
        l->last = n;
    }
    l->count++;
}

/* 0x444740: removes the first node and gives its data (0 if the list is
 * empty). */
void *list_PopFirst(LIST *l)
{
    LISTNODE *n;
    LISTNODE *next;
    void *data;

    n = l->first;
    if (n) {
        next = n->next;
        data = n->data;
        l->first = next;
        if (n == l->last)
            l->last = 0;
        else
            next->prev = 0;
        l->count--;
        free(n);
        return data;
    }
    return 0;
}

/* 0x444780: adds the data at the start of the list. */
void list_Prepend(LIST *l, void *data)
{
    LISTNODE *n;

    n = (LISTNODE *)malloc(sizeof(LISTNODE));
    n->data = data;
    n->next = l->first;
    n->prev = 0;
    if (l->first) {
        l->first->prev = n;
        l->first = n;
    } else {
        l->last = n;
        l->first = n;
    }
    l->count++;
}

/* 0x4447c0: removes the last node and gives its data (0 if the list is
 * empty). */
void *list_PopLast(LIST *l)
{
    LISTNODE *n;
    LISTNODE *prev;
    void *data;

    n = l->last;
    if (n) {
        prev = n->prev;
        data = n->data;
        l->last = prev;
        if (n == l->first)
            l->first = 0;
        else
            prev->next = 0;
        l->count--;
        free(n);
        return data;
    }
    return 0;
}

/* 0x444800: the first node becomes the current node; gives its data. */
void *list_GetFirst(LIST *l)
{
    l->cur = l->first;
    return l->cur ? l->cur->data : 0;
}

/* 0x444820: the last node becomes the current node; gives its data. */
void *list_GetLast(LIST *l)
{
    l->cur = l->last;
    return l->cur ? l->cur->data : 0;
}

/* 0x444840: the data of the current node (the first node if there is no
 * current node). */
void *list_GetCur(LIST *l)
{
    if (!l->cur)
        l->cur = l->first;
    return l->cur ? l->cur->data : 0;
}

/* 0x444860: the next node becomes the current node (after the end: the
 * first node); gives its data. */
void *list_GetNext(LIST *l)
{
    if (l->cur)
        l->cur = l->cur->next;
    else
        l->cur = l->first;
    return l->cur ? l->cur->data : 0;
}

/* 0x444890: the previous node becomes the current node (before the
 * start: the last node); gives its data. */
void *list_GetPrev(LIST *l)
{
    if (l->cur)
        l->cur = l->cur->prev;
    else
        l->cur = l->last;
    return l->cur ? l->cur->data : 0;
}

/* 0x4448c0: changes the data of the current node. */
void list_SetCur(LIST *l, void *data)
{
    if (l->cur)
        l->cur->data = data;
}

/* 0x4448e0: marks the current node. */
void list_Mark(LIST *l)
{
    if (l->cur)
        l->mark = l->cur;
}

/* 0x4448f0: the marked node becomes the current node. */
void list_Restore(LIST *l)
{
    if (l->mark)
        l->cur = l->mark;
}

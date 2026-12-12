/* buf.c -- a growing text buffer (the "BUF memory buffer" blocks) */
#include <string.h>
#include "xn.h"
#include "buf.h"

/* 0x10001000 */
void BUF_Init(BUF *b, int grow, const char *name)
{
    if (b == NULL)
        return;
    if (grow < 1)
        grow = 1;
    b->grow = grow;
    b->data = NULL;
    b->alloc = 0;
    b->len = 0;
    b->pos = 0;
    xnstr_Copy(b->name, name ? name : "UNNAMED", sizeof(b->name));
}

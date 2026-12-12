/* buf.h -- a growing text buffer */
#ifndef BUF_H
#define BUF_H

typedef struct BUF {
    char *data;                 /* 0x00 */
    int alloc;                  /* 0x04 */
    int len;                    /* 0x08 */
    int pos;                    /* 0x0c */
    int grow;                   /* 0x10 */
    char name[16];              /* 0x14 */
} BUF;

void BUF_Init(BUF *b, int grow, const char *name);

#endif

/* buf.h -- a growing text buffer */
#ifndef BUF_H
#define BUF_H

typedef struct BUF {
    char *data;                 /* 0x00 */
    int alloc;                  /* 0x04: the size of data, without the NUL */
    int len;                    /* 0x08: the length of the text */
    int pos;                    /* 0x0c: where BUF_Write writes */
    int grow;                   /* 0x10 */
    char name[16];              /* 0x14 */
} BUF;

extern const char *BUF_szNewLine;

void BUF_Init(BUF *b, int grow, const char *name);
void BUF_Truncate(BUF *b, int len);
int BUF_SetSize(BUF *b, int size);
int BUF_ReplaceNoCase(BUF *b, const char *find, const char *repl);
char *BUF_FindNoCase(const char *s, const char *sub);
void BUF_Reset(BUF *b);
int BUF_Write(BUF *b, const void *src, int n);
int BUF_WriteString(BUF *b, const char *s);
int BUF_WriteLine(BUF *b, const char *s);

/* crypt.c: the cipher of the game list files */
void GL_Encrypt(char *buf, int n, const char *key);
void GL_Decrypt(char *buf, int n, const char *key);

#endif

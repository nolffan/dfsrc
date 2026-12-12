/* crypt.c -- the cipher of the game list file: a key, a ramp and a
 * 16-bit linear congruential sequence */
#include <string.h>
#include "buf.h"

int GL_cryptMul = 0x4b05731;            /* 0x1001f044 */
unsigned int GL_cryptSeed;              /* 0x10020d80 */

/* 0x10001560 */
void GL_Reverse(char *buf, int n)
{
    char *e;
    char c;
    int i;

    if (buf == NULL || n < 1)
        return;
    e = buf + n - 1;
    for (i = n >> 1; i > 0; i--) {
        c = *buf;
        *buf++ = *e;
        *e-- = c;
    }
}

/* 0x10001590 */
void GL_AddRamp(char *buf, int n, char a, char b)
{
    int i;

    if (buf == NULL || n < 1)
        return;
    for (i = 0; i < n; i++) {
        buf[i] += (char)i + a;
        a += b;
    }
}

/* 0x100015d0 */
void GL_SubRamp(char *buf, int n, char a, char b)
{
    int i;

    if (buf == NULL || n < 1)
        return;
    for (i = 0; i < n; i++) {
        buf[i] -= (char)i + a;
        a += b;
    }
}

/* 0x10001610 */
void GL_AddKey(char *buf, int n, const char *key)
{
    int len, i;

    if (buf == NULL || n < 1)
        return;
    len = strlen(key);
    if (len <= 0)
        return;
    for (i = 0; i < n; i++)
        buf[i] += key[i % len];
}

/* 0x10001660 */
void GL_SubKey(char *buf, int n, const char *key)
{
    int len, i;

    if (buf == NULL || n < 1)
        return;
    len = strlen(key);
    if (len <= 0)
        return;
    for (i = 0; i < n; i++)
        buf[i] -= key[i % len];
}

/* 0x100016b0 */
void GL_AddRand(char *buf, int n)
{
    if (buf == NULL || n < 1)
        return;
    for (; n > 0; n--) {
        GL_cryptSeed = (GL_cryptMul * GL_cryptSeed + 1) & 0xffff;
        *buf++ += (char)GL_cryptSeed;
    }
}

/* 0x100016f0 */
void GL_SubRand(char *buf, int n)
{
    if (buf == NULL || n < 1)
        return;
    for (; n > 0; n--) {
        GL_cryptSeed = (GL_cryptMul * GL_cryptSeed + 1) & 0xffff;
        *buf++ -= (char)GL_cryptSeed;
    }
}

/* 0x10001730 */
int GL_KeyHash(const char *key)
{
    int len, sum, i;

    if (key == NULL)
        return 0xcb4;
    len = strlen(key);
    sum = 0;
    for (i = 0; i < len; i++)
        sum += key[i] * key[i] + i;
    return sum + 50 + len;
}

/* 0x10001780 */
void GL_Encrypt(char *buf, int n, const char *key)
{
    unsigned int seed;
    char a, b;
    int odd;

    if (buf == NULL)
        return;
    if (n < 1)
        return;
    seed = (GL_KeyHash(key) * GL_cryptMul + 1) & 0xffff;
    a = (char)seed;
    seed = (GL_cryptMul * seed + 1) & 0xffff;
    b = (char)seed;
    GL_cryptSeed = (GL_cryptMul * seed + 1) & 0xffff;
    odd = GL_cryptSeed & 1;
    GL_AddKey(buf, n, key);
    if (odd)
        GL_Reverse(buf, n);
    GL_AddRamp(buf, n, a, b);
    GL_AddRand(buf, n);
}

/* 0x10001820 */
void GL_Decrypt(char *buf, int n, const char *key)
{
    unsigned int seed;
    char a, b;
    int odd;

    if (buf == NULL)
        return;
    if (n < 1)
        return;
    seed = (GL_KeyHash(key) * GL_cryptMul + 1) & 0xffff;
    a = (char)seed;
    seed = (GL_cryptMul * seed + 1) & 0xffff;
    b = (char)seed;
    GL_cryptSeed = (GL_cryptMul * seed + 1) & 0xffff;
    odd = GL_cryptSeed & 1;
    GL_SubRand(buf, n);
    GL_SubRamp(buf, n, a, b);
    if (odd)
        GL_Reverse(buf, n);
    GL_SubKey(buf, n, key);
}

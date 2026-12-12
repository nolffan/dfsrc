/* ibcrypt.cpp -- IBrowse.dll: the encryption of the form fields that a
 * page marks with EPASK (docs/IBROWSE.md): a scramble of the text with a
 * key text, then a small RSA (each byte + 2 to the power e, modulo n, with
 * 64-bit numbers), then hexadecimal digits 'A'..'P'.
 * 0x10016670..0x10016e73 in the retail DLL.
 */
#include "ibrowse.h"

/* 0x10016670 */
void ibc_Reverse(unsigned char *buf, int len)
{
    if (!buf || len < 1)
        return;
    unsigned char *end = buf + len - 1;
    for (int i = len >> 1; i > 0; i--)
    {
        unsigned char c = *buf;
        *buf = *end;
        buf++;
        *end = c;
        end--;
    }
}

/* 0x100166a0 */
void ibc_AddRamp(unsigned char *buf, int len, unsigned char start, unsigned char step)
{
    if (!buf || len < 1)
        return;
    for (int i = 0; i < len; i++)
    {
        buf[i] += (unsigned char)i + start;
        start += step;
    }
}

/* 0x100166e0 */
void ibc_AddKey(unsigned char *buf, int len, const char *key)
{
    if (!buf || len < 1)
        return;
    int klen = strlen(key);
    if (klen <= 0)
        return;
    for (int i = 0; i < len; i++)
        buf[i] += key[i % klen];
}

/* 0x10016730: a 16-bit linear congruential sequence: state[0] the value,
 * state[1] the multiplier, state[2] a count */
void ibc_AddLcg(unsigned char *buf, int len, int *state)
{
    if (!buf || len < 1 || !state)
        return;
    for (int i = len; i > 0; i--)
    {
        state[0] = (state[0] * state[1] + 1) & 0xffff;
        state[2]++;
        *buf++ += (unsigned char)state[0];
    }
}

/* 0x10016770 */
int ibc_Hash(const char *key)
{
    if (!key)
        return 0xcb4;
    int len = strlen(key);
    int sum = 0;
    for (int i = 0; i < len; i++)
        sum += key[i] * key[i] + i;
    return sum + len + 0x32;
}

/* 0x100167c0: base to the power exp, modulo mod (a square for each bit
 * from the start each time: slow, but the numbers are small) */
__int64 ibc_PowMod(__int64 base, __int64 exp, __int64 mod)
{
    __int64 result = 1;
    unsigned __int64 e = exp;
    __int64 bit = 0;

    while (e)
    {
        if (e & 1)
        {
            __int64 t = base;
            for (__int64 j = bit; j > 0; j--)
                t = t * t % mod;
            result = result * t % mod;
        }
        e >>= 1;
        bit++;
    }
    return result;
}

/* 0x100168c0: the bytes as two letters each ('A' + the low four bits,
 * then 'A' + the high four bits), in place */
int ibc_ToText(unsigned char *buf, int len, int size)
{
    if (len < 0)
        len = 0;
    if (!buf)
        return -1;
    if (size < len * 2 + 1)
        return -1;
    if (len < 1)
    {
        *buf = 0;
        return 0;
    }
    unsigned char *src = buf + len - 1;
    unsigned char *dst = buf + len * 2;
    *dst-- = 0;
    for (int i = len; i > 0; i--)
    {
        *dst-- = (*src >> 4) + 'A';
        *dst-- = (*src & 0xf) + 'A';
        src--;
    }
    return 0;
}

class CIbRsa
{
public:
    __int64 m_mod;
    __int64 m_exp;

    CIbRsa();
    int Encrypt(const unsigned char *in, int len, unsigned *out, int outsize, int *outlen);
    int ParseKey(const char *text, __int64 *exp, __int64 *mod, char *key, int keysize);
    int EncryptText(int exp, int mod, const char *key, const char *text, char *out, int outsize);
    int EncryptWithKey(const char *text, const char *keytext, char *out, int outsize);
};

/* 0x10016930 */
int CIbRsa::Encrypt(const unsigned char *in, int len, unsigned *out, int outsize, int *outlen)
{
    if (!in)
        return -1;
    if (len < 0)
        return -1;
    if (!out)
        return -1;
    if (len == 0)
    {
        if (outlen)
            *outlen = 0;
        return 0;
    }
    if (outsize < len * 4)
        return -1;
    if (m_mod <= 0x102)
        return -1;
    if (m_mod > 0xffffffff)
        return -1;
    if (m_exp <= 0)
        return -1;
    for (int i = 0; i < len; i++)
    {
        __int64 v = in[i] + 2;
        if (v < 0)
            return -1;
        __int64 r = ibc_PowMod(v, m_exp, m_mod);
        if (r > 0xffffffff)
            return -1;
        *out++ = (unsigned)r;
    }
    if (outlen)
        *outlen = len * 4;
    return 0;
}

/* 0x10016a30: "<e>:<n>:<key text>" */
int CIbRsa::ParseKey(const char *text, __int64 *exp, __int64 *mod, char *key, int keysize)
{
    char buf[0x200];
    char *p;
    int n;

    if (!text)
        return -1;
    if (!exp)
        return -1;
    if (!mod)
        return -1;
    if (!key)
        return -1;
    if (keysize < 1)
        return -1;
    p = buf;
    for (n = 0; *text && *text != ':'; n++)
    {
        if (n >= 0x200)
            return -1;
        *p++ = *text++;
    }
    *p = 0;
    if (!*text)
        return -1;
    text++;
    __int64 e = _atoi64(buf);
    p = buf;
    for (n = 0; *text && *text != ':'; n++)
    {
        if (n >= 0x200)
            return -1;
        *p++ = *text++;
    }
    *p = 0;
    if (!*text)
        return -1;
    text++;
    __int64 m = _atoi64(buf);
    for (n = 0; *text; n++)
    {
        if (n >= keysize)
            return -1;
        *key++ = *text++;
    }
    *key = 0;
    *exp = e;
    *mod = m;
    return 0;
}

/* 0x10016ba0 */
CIbRsa::CIbRsa()
{
    m_mod = 0;
    m_exp = 0;
}

/* 0x10016bb0 */
void ibc_Scramble(unsigned char *buf, int len, const char *key)
{
    int state[3];

    if (!buf || len < 1)
        return;
    int h = ibc_Hash(key);
    h = (h * 0x5731 + 1) & 0xffff;
    unsigned char start = (unsigned char)h;
    h = (h * 0x5731 + 1) & 0xffff;
    unsigned char step = (unsigned char)h;
    h = (h * 0x5731 + 1) & 0xffff;
    state[0] = h;
    state[1] = 0x4b05731;
    state[2] = 3;
    ibc_AddKey(buf, len, key);
    if (h & 1)
        ibc_Reverse(buf, len);
    ibc_AddRamp(buf, len, start, step);
    ibc_AddLcg(buf, len, state);
}

/* 0x10016c60 */
int CIbRsa::EncryptText(int exp, int mod, const char *key, const char *text, char *out, int outsize)
{
    char buf[0x8000];
    int outlen;

    if (!exp)
        return -1;
    if (!mod)
        return -1;
    if (!key)
        key = "";
    if (!text)
        return -1;
    if (!out)
        return -1;
    if (outsize < 1)
        return -1;
    int len = strlen(text);
    if (len > 0x8000)
        return -1;
    strcpy(buf, text);
    if (*key)
        ibc_Scramble((unsigned char *)buf, strlen(buf), key);
    m_exp = exp;
    m_mod = mod;
    if (Encrypt((unsigned char *)buf, len, (unsigned *)out, outsize, &outlen) < 0)
        return -1;
    if (*key)
        ibc_Scramble((unsigned char *)out, outlen, key);
    return ibc_ToText((unsigned char *)out, outlen, outsize) >= 0 ? 0 : -1;
}

/* 0x10016dc0 */
int CIbRsa::EncryptWithKey(const char *text, const char *keytext, char *out, int outsize)
{
    __int64 exp, mod;
    char key[0x800];

    if (!text)
        return -1;
    if (!keytext)
        return -1;
    if (!out)
        return -1;
    if (outsize < 1)
        return -1;
    if (ParseKey(keytext, &exp, &mod, key, 0x800) < 0)
        return -1;
    return EncryptText((int)exp, (int)mod, key, text, out, outsize) >= 0 ? 0 : -1;
}

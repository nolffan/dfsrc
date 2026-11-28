// tokfile.cpp -- the error log (_errlog.txt), the file name extensions,
// the CRC-32 of a block, the hexadecimal numbers, the tokenizer of the
// script lines and the parsers of the token files (a plain text file, or
// a coded file that starts with "SCR\1").
// Reconstructed for dfsrc from dfbhd.exe (0x4c5e90..0x4c6620). The name
// of the file is ours; HasExtension (0x4c5e90) is put here for its subject
// (the boundary with links.cpp is not proven).

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "tokfile.h"

extern "C" {
int FileExists2(char *name);                                 // 0x564200
int FileSize(char *name);                                    // 0x5646d0
void *MemAllocEx2(int size, int align, int flags);           // 0x5638f0
void LoadFile(char *name, void *data);                       // 0x564b30
void MemFree(void *p);                                       // 0x563a20
void Unknown4af9b0(void);

int HasExtension(char *name, char *ext);
void Error(char *message);
void Unknown4c5f80(void);
void SetExtension(char *name, char *ext);
unsigned int Crc32(char *p, int n);
unsigned int Crc32More(char *p, int n, unsigned int crc);
int HexValue(char *s);
int ParseFile(char *file, PARSEFN fn, int magic);
int ParseTextFile(char *file, PARSEFN fn);
TOKENS Tokenize(char *line);
}

extern int g_ErrorLog;                                       // 0xa04980
extern unsigned int g_CrcTable[256];                         // 0x641e90
extern char g_NoText[];                                      // 0x71e014
extern TOKENS g_Tokens;                                      // 0xa03510
extern char g_TokenLine[1001];                               // 0xa0458c

// 0x4c5e90: has name the extension ext (with its dot)? Two names of 0
// are equal.
int HasExtension(char *name, char *ext)
{
    if (!name) {
        if (!ext)
            return 1;
    } else if (ext) {
        while (*name && *name != '.')
            name++;
        return !_stricmp(ext, name);
    }
    return 0;
}

// 0x4c5ee0: writes a message and the time to _errlog.txt.
void Error(char *message)
{
    SYSTEMTIME t;
    FILE *f;

    if (!g_ErrorLog)
        return;
    f = fopen("_errlog.txt", "a");
    if (!f)
        return;
    fprintf(f, message);
    GetLocalTime(&t);
    fprintf(f, " - %i/%i/%i, %i:%02i:%02i\n", t.wMonth, t.wDay, t.wYear, t.wHour, t.wMinute,
            t.wSecond);
    fclose(f);
}

// 0x4c5f80
void Unknown4c5f80(void)
{
    if (g_ErrorLog)
        Unknown4af9b0();
}

// 0x4c5f90: gives a file name the extension ext (it replaces the text
// after the first dot).
void SetExtension(char *name, char *ext)
{
    int n;
    int e;
    int i;
    int j;

    n = strlen(name);
    e = strlen(ext);
    for (i = 0; i < n; i++)
        if (name[i] == '.') {
            for (j = 0; j < e; j++)
                name[i + 1 + j] = ext[j];
            name[i + 1 + j] = 0;
            return;
        }
    name[n++] = '.';
    for (j = 0; j < e; j++)
        name[n + j] = ext[j];
    name[n + j] = 0;
}

// near: retail masks the index with 0xff again (2 instructions more).
// 0x4c6010: the CRC-32 of a block (n > 0).
unsigned int Crc32(char *p, int n)
{
    unsigned int crc;

    crc = 0xffffffff;
    do
        crc = crc << 8 ^ g_CrcTable[(crc >> 24 ^ (unsigned char)*p++) & 0xff];
    while (--n);
    return crc;
}

// near: as Crc32.
// 0x4c6050: the CRC-32 of a block that continues crc.
unsigned int Crc32More(char *p, int n, unsigned int crc)
{
    do
        crc = crc << 8 ^ g_CrcTable[(crc >> 24 ^ (unsigned char)*p++) & 0xff];
    while (--n);
    return crc;
}

// 0x4c6090: the value of a hexadecimal number ("0x" is optional); 0 for
// a bad number.
// Retail bug: it takes the length of s before it tests s for 0.
int HexValue(char *s)
{
    int len;
    int i;
    int j;
    int n;
    int value;
    int mul;
    int d;
    char *start;

    len = strlen(s);
    i = 0;
    if (!s)
        return 0;
    while (s[i] == ' ')
        i++;
    if (i >= len - 1)
        return 0;
    if (s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X'))
        i += 2;
    start = &s[i];
    for (j = i; s[j] != ' ' && s[j]; j++)
        ;
    n = j - i;
    if (n <= 0)
        return 0;
    value = 0;
    mul = 1;
    for (n--; n >= 0; n--) {
        switch (start[n]) {
        case '0':
            d = 0;
            break;
        case '1':
            d = 1;
            break;
        case '2':
            d = 2;
            break;
        case '3':
            d = 3;
            break;
        case '4':
            d = 4;
            break;
        case '5':
            d = 5;
            break;
        case '6':
            d = 6;
            break;
        case '7':
            d = 7;
            break;
        case '8':
            d = 8;
            break;
        case '9':
            d = 9;
            break;
        case 'A':
        case 'a':
            d = 10;
            break;
        case 'B':
        case 'b':
            d = 11;
            break;
        case 'C':
        case 'c':
            d = 12;
            break;
        case 'D':
        case 'd':
            d = 13;
            break;
        case 'E':
        case 'e':
            d = 14;
            break;
        case 'F':
        case 'f':
            d = 15;
            break;
        default:
            return 0;
        }
        value += d * mul;
        mul <<= 4;
    }
    return value;
}

// Decodes a coded token file: the bytes in the other order, then each
// byte XOR a key that changes with each byte.
inline void DecodeData(char *data, int count, int key)
{
    if (data && count) {
        __asm {
            mov ecx, count
            sar ecx, 1
            mov esi, data
            mov edi, data
            add edi, count
            sub edi, 1
        swap:
            mov al, [esi]
            mov bl, [edi]
            mov [esi], bl
            mov [edi], al
            inc esi
            dec edi
            dec ecx
            jnz swap
            mov esi, data
            mov ecx, count
            mov edi, key
        code:
            mov eax, edi
            rol eax, 11
            add eax, edi
            rol eax, 4
            xor eax, 1
            mov edi, eax
            mov bl, [esi]
            xor bl, al
            mov [esi], bl
            inc esi
            dec ecx
            jnz code
        }
    }
}

// near: retail enters the line loop by a jump to its test, and its
// TOKENS copy is one copy less (see aipath.cpp's loops).
// 0x4c6230: parses a token file line by line (fn gets each line, then 0
// at the end); a file that starts with "SCR\1" is decoded with magic.
// Returns 1 when the file is missing, 2 without memory, else the first
// result of fn that is not 0.
int ParseFile(char *file, PARSEFN fn, int magic)
{
    char *data;
    int size;
    char *p;
    char *q;
    char *end;
    int r;
    int line;

    if (!FileExists2(file))
        return 1;
    size = FileSize(file);
    if (size == -1)
        return 1;
    data = (char *)MemAllocEx2(size, 0x10, 0);
    if (!data)
        return 2;
    LoadFile(file, data);
    if (magic && data[0] == 'S' && data[1] == 'C' && data[2] == 'R' && data[3] == 1) {
        DecodeData(data + 4, size - 4, magic);
        p = data + 4;
    } else
        p = data;
    end = data + size;
    r = 0;
    line = 1;
    while (p < end) {
        q = p;
        for (;;) {
            if (q[0] == '\r' && q[1] == '\n')
                break;
            if (q >= end) {
                q--;
                break;
            }
            q++;
        }
        *q = 0;
        TOKENS tokens = Tokenize(p);

        p = q + 2;
        if (tokens.count && tokens.token[0][0] != '/')
            r = fn(&tokens, line);
        line++;
        if (r) {
            MemFree(data);
            return r;
        }
    }
    r = fn(0, line);
    MemFree(data);
    return r;
}

// near: one TOKENS copy more than retail.
// 0x4c63f0: parses a text file line by line.
// Retail bug: a line without an end of line (the last line, or a line
// of more than 1023 characters) makes strchr give 0, and the parser
// writes to address 0.
int ParseTextFile(char *file, PARSEFN fn)
{
    char buffer[1024];
    FILE *f;
    int r;
    int line;

    r = 0;
    line = 1;
    f = fopen(file, "r");
    if (!f)
        return 1;
    while (fgets(buffer, 0x400, f)) {
        *strchr(buffer, '\n') = 0;
        TOKENS tokens = Tokenize(buffer);

        if (tokens.count && tokens.token[0][0] != '/')
            r = fn(&tokens, line);
        line++;
        if (r) {
            fclose(f);
            return r;
        }
    }
    r = fn(0, line);
    fclose(f);
    return r;
}

// near: registers (quote and start in the other registers).
// 0x4c64e0: splits a line into its tokens (separated by spaces, commas
// and tabs; a quoted text is one token; "//" and ";" start a comment).
TOKENS Tokenize(char *line)
{
    int i;
    int n;
    int start;
    int quote;
    char *p;

    i = 0;
    g_Tokens.count = i;
    g_Tokens.token[0] = g_NoText;
    g_Tokens.token[1] = g_NoText;
    g_Tokens.token[2] = g_NoText;
    if (line) {
        for (; line[i] == ' ' || line[i] == '\t'; i++)
            ;
        line += i;
        n = strlen(line);
        if (n) {
            if (n > 1000)
                n = 1000;
            for (i = 0; i < n; i++)
                g_TokenLine[i] = line[i];
            g_TokenLine[i] = 0;
            quote = 0;
            start = 1;
            for (i = 0; i < n; i++) {
                p = &g_TokenLine[i];
                if (*p == '/' && !quote && p[1] == *p)
                    break;
                if (*p == ';' && !quote)
                    break;
                if ((*p == ' ' || *p == ',' || *p == '\t') && !quote) {
                    *p = 0;
                    start = 1;
                } else if (*p == '"' && !quote) {
                    quote = 1;
                    start = quote;
                    *p = 0;
                } else if (*p == '"' && quote) {
                    quote = 0;
                    start = 1;
                    *p = 0;
                } else {
                    if (start)
                        g_Tokens.token[g_Tokens.count++] = p;
                    start = 0;
                }
                if (g_Tokens.count >= 30)
                    break;
            }
        }
    }
    return g_Tokens;
}

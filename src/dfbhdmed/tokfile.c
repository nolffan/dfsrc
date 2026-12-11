/* tokfile.c -- the editor's copy of the game's tokfile.cpp: the error log
 * (errorlog.txt), the file name extensions, the tokenizer of the script
 * lines and the parsers of the token files (a plain text file, or a coded
 * file that starts with "SCR\1").
 * Reconstructed for dfsrc from dfbhdmed.exe (0x444ed0..0x4453cc). The
 * editor does not link the other functions of the game's file.
 */

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "../dfbhd/nlib.h"

/* A parsed script line: the keyword and its arguments (0x7c bytes; the
 * tokenizer gives at most 30 tokens). As the game's tokfile.h. */
typedef struct TOKENS {
    int count;
    char *token[30];
} TOKENS;

/* The function that a parser calls for each line (tokens 0 at the end
 * of the file); not 0 stops the parse. */
typedef int (*PARSEFN)(TOKENS *tokens, int line);

extern char g_4bd950[];                                     /* 0x4bd950, an empty string */

TOKENS Tokenize(char *line);

TOKENS g_Tokens;                                            /* 0x5c0ee8 */
char g_TokenLine[1001];                                     /* 0x5c0f68 */
int g_ErrorLog;                                             /* 0x5c1354, not 0: write errorlog.txt (no code sets it) */

/* 0x444ed0: writes a message and the time to errorlog.txt. */
void Error(char *message)
{
    SYSTEMTIME t;
    FILE *f;

    if (!g_ErrorLog)
        return;
    f = fopen("errorlog.txt", "a");
    if (!f)
        return;
    fprintf(f, message);
    GetLocalTime(&t);
    fprintf(f, " - %i/%i/%i, %i:%02i:%02i\n", t.wMonth, t.wDay, t.wYear, t.wHour, t.wMinute,
            t.wSecond);
    fclose(f);
}

/* 0x444f70: gives a file name the extension ext (it replaces the text
 * after the first dot). */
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

/* Decodes a coded token file: the bytes in the other order, then each
 * byte XOR a key that changes with each byte. */
__inline void DecodeData(char *data, int count, int key)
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

/* Tokenize as the caller sees it: the result goes through the hidden
 * pointer and comes back in eax. */
typedef TOKENS *(*TOKENIZEFN)(TOKENS *out, char *line);

/* 0x444ff0: parses a token file line by line (fn gets each line, then 0
 * at the end); a file that starts with "SCR\1" is decoded with magic.
 * Returns 1 when the file is missing, 2 without memory, else the first
 * result of fn that is not 0. */
int ParseFile(char *file, PARSEFN fn, int magic)
{
    char *data;
    int size;
    char *p;
    char *q;
    char *end;
    int r;
    int line;
    TOKENS tokens;
    TOKENS tmp;

    if (!file_ExistsEx(file))
        return 1;
    size = file_FileSizeEx(file);
    if (size == -1)
        return 1;
    data = (char *)fmem_Alloc(size, 0x10, 0);
    if (!data)
        return 2;
    file_RawLoaderEx(file, data);
    if (magic && data[0] == 'S' && data[1] == 'C' && data[2] == 'R' && data[3] == 1) {
        DecodeData(data + 4, size - 4, magic);
        p = data + 4;
    } else
        p = data;
    r = 0;
    line = 1;
    end = data + size;
    while (!r) {
        q = p;
        if (p >= end) {
            r = fn(0, line);
            break;
        }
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
        tokens = *((TOKENIZEFN)Tokenize)(&tmp, p);
        p = q + 2;
        if (tokens.count && tokens.token[0][0] != '/')
            r = fn(&tokens, line);
        line++;
    }
    fmem_Free(data);
    return r;
}

/* 0x4451b0: parses a text file line by line. A line without an end of
 * line (the last line, or a line of more than 699 characters) is not
 * parsed. */
int ParseTextFile(char *file, PARSEFN fn)
{
    char buffer[708];               /* fgets reads 700 */
    FILE *f;
    char *p;
    int r;
    int line;
    TOKENS tokens;
    TOKENS tmp;

    r = 0;
    line = 1;
    f = fopen(file, "r");
    if (!f)
        return 1;
    while (!r) {
        if (!fgets(buffer, 700, f)) {
            r = fn(0, line);
            break;
        }
        p = strchr(buffer, '\n');
        if (p) {
            *p = 0;
            tokens = *((TOKENIZEFN)Tokenize)(&tmp, buffer);
            if (tokens.count && tokens.token[0][0] != '/')
                r = fn(&tokens, line);
        }
        line++;
    }
    fclose(f);
    return r;
}

/* 0x4452a0: splits a line into its tokens (separated by spaces, commas
 * and tabs; a quoted text is one token; ";" starts a comment). */
TOKENS Tokenize(char *line)
{
    int i;
    int n;
    int start;
    int quote;
    char *p;

    g_Tokens.count = 0;
    g_Tokens.token[0] = g_4bd950;
    g_Tokens.token[1] = g_4bd950;
    g_Tokens.token[2] = g_4bd950;
    i = 0;
    if (!line)
        return g_Tokens;
    while (line[i] == ' ' || line[i] == '\t')
        i++;
    line += i;
    n = strlen(line);
    if (!n)
        return g_Tokens;
    if (n > 1000)
        n = 1000;
    for (i = 0; i < n && line[i] != ';'; i++)
        g_TokenLine[i] = line[i];
    n = i;
    g_TokenLine[i] = 0;
    quote = 0;
    start = 1;
    for (i = 0; i <= n; i++) {
        p = &g_TokenLine[i];
        if ((g_TokenLine[i] == ';' || g_TokenLine[i] == ' ' || g_TokenLine[i] == ',' ||
             g_TokenLine[i] == '\t') && !quote) {
            *p = 0;
            start = 1;
        } else if (g_TokenLine[i] == '"' && !quote) {
            quote = 1;
            start = quote;
            *p = 0;
        } else if (g_TokenLine[i] == '"') {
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
    return g_Tokens;
}

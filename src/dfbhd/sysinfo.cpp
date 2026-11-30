// sysinfo.cpp -- the system report: the processor, the memory, the map
// file of the program (%s.map: the functions and data and their
// addresses) for the dump of a crash, the coded files.
// Reconstructed for dfsrc from dfbhd.exe (0x4c6620..0x4c7bf0). The name
// of the file is ours. Todo: the processor report 0x4c6620 (cpuid) and the
// crash dump 0x4c7190. 0x4c7b20 is the import thunk of GetTickCount (from
// kernel32.lib, not from this file).

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "game.h"
#include "tokfile.h"

// The compare function of SortKeys: below 0 when a comes before b.
typedef int (*SORTFN)(void *a, void *b, void *ctx);

extern "C" {
void Decode(char *p, int n, unsigned int key);
int HexNumber(char *s);
void UpdateMemoryStatus(void);
int PageFileUsed(void);
int MapSymbolLine(TOKENS *t);
int MapNameLine(TOKENS *t);
void SortRange(char *keys, char *data, char *tmp, int w, int dw, int lo, int hi, SORTFN cmp,
               void *ctx);
int SortKeys(char *keys, char *data, int n, int w, int dw, SORTFN cmp, void *ctx);
char *Substitute(char *text, char **args, int n);
void DebuggerPresent(void);
char *GuidText(GUID *guid);
int VideoCardChanged(void);
}

// The character tests of the single-thread <ctype.h> (the retail code has
// them inline, also in this /MT build).
extern "C" int __mb_cur_max;                                 // 0x65ee6c
extern "C" unsigned short *_pctype;                          // 0x65ec60
#define ISDIGIT(c) (__mb_cur_max > 1 ? _isctype(c, _DIGIT) : _pctype[c] & _DIGIT)
#define ISUPPER(c) (__mb_cur_max > 1 ? _isctype(c, _UPPER) : _pctype[c] & _UPPER)

extern int g_MapCount;                                       // 0x641e7c
extern int g_MapCounting;                                    // 0x641e80
extern int g_MapInSymbol;                                    // 0x641e84
extern unsigned int g_MinAvailPhys;                          // 0x641e88
extern unsigned int g_MinAvailPageFile;                      // 0x641e8c
extern char g_SubstText[];                                  // 0xa0358c
extern VIDEOSEL g_VideoSel;                                  // 0xa341d0
extern VIDEOCARD g_VideoCards[];                             // 0xa04998
extern int g_VideoCard;                                      // 0x95b84c
extern char g_GuidText[];                                    // 0xa04f10
extern MAPSYMBOL *g_MapSymbols;                              // 0xa04978
extern int g_NumMapSymbols;                                  // 0xa0497c
extern unsigned int g_MaxAvailPhys;                          // 0xa0498c
extern unsigned int g_MaxAvailPageFile;                      // 0xa04990

// 0x4c6dc0: decodes the n bytes at p: their order is turned around, then
// each byte is XORed with a key that changes with each byte.
void Decode(char *p, int n, unsigned int key)
{
    if (p && n) {
        __asm {
            mov ecx, n
            sar ecx, 1
            mov esi, p
            mov edi, p
            add edi, n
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
            mov esi, p
            mov ecx, n
            mov edi, key
        next:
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
            jnz next
        }
    }
}

// near: retail reads *s again for each test, and pushes ebx after the
// first test.
// 0x4c6e20: the value of a hexadecimal number (no "0x"); it stops at the
// first character that is not a hexadecimal digit.
int HexNumber(char *s)
{
    int v;

    v = 0;
    if (!*s)
        return 0;
    do {
        if (!ISDIGIT(*s) && (*s < 'A' || *s > 'F') && (*s < 'a' || *s > 'f'))
            break;
        if (ISDIGIT(*s))
            v = (v - 3 + 0x10000000) * 16 + *s;
        else if (ISUPPER(*s))
            v = v * 16 + *s - 'A' + 10;
        else
            v = v * 16 + *s - 'a' + 10;
    } while (*++s);
    return v;
}

// 0x4c6f20: keeps the largest and the smallest free memory and page file.
void UpdateMemoryStatus(void)
{
    MEMORYSTATUS m;

    memset(&m, 0, sizeof(m));
    m.dwLength = sizeof(m);
    GlobalMemoryStatus(&m);
    if (m.dwAvailPhys > g_MaxAvailPhys)
        g_MaxAvailPhys = m.dwAvailPhys;
    if (m.dwAvailPhys < g_MinAvailPhys)
        g_MinAvailPhys = m.dwAvailPhys;
    if (m.dwAvailPageFile > g_MaxAvailPageFile)
        g_MaxAvailPageFile = m.dwAvailPageFile;
    if (m.dwAvailPageFile < g_MinAvailPageFile)
        g_MinAvailPageFile = m.dwAvailPageFile;
}

// 0x4c6f90: how much of the page file the game used at most.
int PageFileUsed(void)
{
    return g_MaxAvailPageFile - g_MinAvailPageFile;
}

// near: retail pushes the saved registers late (shrink-wrapping).
// 0x4c6fa0: the parser of the second pass of the map file: the address
// of the current symbol, then its size (to the last "ret" before the next
// symbol).
int MapSymbolLine(TOKENS *t)
{
    MAPSYMBOL *sym;
    char *p;
    char *q;
    char *start;

    if (!t)
        return 0;
    if (g_MapCount) {
        sym = &g_MapSymbols[g_NumMapSymbols];
        if (!sym->addr || !sym->size) {
            if (!g_MapInSymbol) {
                if (!strcmp(sym->name, t->token[1])) {
                    g_MapSymbols[g_NumMapSymbols].addr = (char *)HexNumber(t->token[2]);
                    g_MapInSymbol = 1;
                    return 0;
                }
            } else {
                p = (char *)HexNumber(t->token[2]);
                start = g_MapSymbols[g_NumMapSymbols].addr;
                if (start != p) {
                    if (p) {
                        q = p - 1;
                        if (q) {
                            while (*q != (char)0xc3)
                                q--;
                            p = q;
                        }
                    }
                    g_MapSymbols[g_NumMapSymbols].size = p - start;
                    g_MapInSymbol = 0;
                }
            }
        }
    }
    return 0;
}

// 0x4c70d0: the parser of the first pass of the map file: it counts the
// symbols ("function" and "data"), then copies their names.
int MapNameLine(TOKENS *t)
{
    if (t) {
        if (g_MapCounting) {
            if (!_stricmp(t->token[0], "function") || !_stricmp(t->token[0], "data"))
                g_MapCount++;
            return 0;
        }
        if (_stricmp(t->token[0], "function") && _stricmp(t->token[0], "data"))
            return 0;
        strcpy(g_MapSymbols[g_NumMapSymbols].name, t->token[1]);
        g_NumMapSymbols++;
    }
    return 0;
}

// near: retail keeps i and j in the slots of the parameters, and copies
// lo and hi; the multiplications are in the other order.
// 0x4c7760: sorts the entries lo..hi (w bytes each) of keys, and the
// entries of data (dw bytes each, if data is not 0) in the same order; tmp
// holds one entry (a quicksort with the first entry as its pivot).
void SortRange(char *keys, char *data, char *tmp, int w, int dw, int lo, int hi, SORTFN cmp,
               void *ctx)
{
    int i;
    int j;

    i = lo;
    j = hi;
    if (i < j)
    while (j > i) {
        while (j > i && cmp(keys + i * w, keys + j * w, ctx) < 0)
            j--;
        if (j <= i)
            break;
        memcpy(tmp, keys + j * w, w);
        memcpy(keys + j * w, keys + i * w, w);
        memcpy(keys + i * w, tmp, w);
        if (data) {
            memcpy(tmp, data + j * dw, dw);
            memcpy(data + j * dw, data + i * dw, dw);
            memcpy(data + i * dw, tmp, dw);
        }
        i++;
        while (j > i && cmp(keys + j * w, keys + i * w, ctx) > 0)
            i++;
        if (j <= i)
            break;
        memcpy(tmp, keys + j * w, w);
        memcpy(keys + j * w, keys + i * w, w);
        memcpy(keys + i * w, tmp, w);
        if (data) {
            memcpy(tmp, data + j * dw, dw);
            memcpy(data + j * dw, data + i * dw, dw);
            memcpy(data + i * dw, tmp, dw);
        }
        j--;
    }
    if (lo < i - 1)
        SortRange(keys, data, tmp, w, dw, lo, i - 1, cmp, ctx);
    if (i + 1 < hi)
        SortRange(keys, data, tmp, w, dw, i + 1, hi, cmp, ctx);
}

// 0x4c79f0: sorts the n entries of keys (and of data); 0 when an entry is
// larger than 64 bytes.
int SortKeys(char *keys, char *data, int n, int w, int dw, SORTFN cmp, void *ctx)
{
    char tmp[64];

    if (w > 64 || dw > 64)
        return 0;
    SortRange(keys, data, tmp, w, dw, 0, n - 1, cmp, ctx);
    return 1;
}

// 0x4c7a40: text with "$A".."$Z" replaced by the n strings of args (in a
// static buffer).
char *Substitute(char *text, char **args, int n)
{
    int len;
    int i;

    g_SubstText[0] = 0;
    if (!strlen(text))
        return g_SubstText;
    len = 0;
    while (*text) {
        if (*text == '$') {
            if (text[1] >= 'A' && text[1] <= 'Z' && (i = text[1] - 'A') < n) {
                strcpy(&g_SubstText[len], args[i]);
                len += strlen(args[i]);
            }
            text += 2;
        } else {
            g_SubstText[len] = *text;
            text++;
            len++;
        }
    }
    g_SubstText[len] = 0;
    return g_SubstText;
}

// 0x4c7b00: looks for IsDebuggerPresent (the result is not used).
void DebuggerPresent(void)
{
    HMODULE h;

    h = LoadLibrary("kernel32.dll");
    GetProcAddress(h, "IsDebuggerPresent");
}

// 0x4c7b20: the time in milliseconds (GetTickCount).
extern "C" unsigned int SysTicks(void)
{
    return GetTickCount();
}

// 0x4c7b30: the text of a GUID (in a static buffer).
char *GuidText(GUID *guid)
{
    sprintf(g_GuidText, "%08X-%04X-%04X-%02X%02X%02X%02X%02X%02X%02X%02X", guid->Data1,
            guid->Data2, guid->Data3, guid->Data4[0], guid->Data4[1], guid->Data4[2],
            guid->Data4[3], guid->Data4[4], guid->Data4[5], guid->Data4[6], guid->Data4[7]);
    return g_GuidText;
}

// 0x4c7b90: is the video card or its driver not the one of the last
// video test?
int VideoCardChanged(void)
{
    if (!_strnicmp(g_VideoSel.name, g_VideoCards[g_VideoCard].name, 31)
        && !_stricmp(g_VideoSel.driver, g_VideoCards[g_VideoCard].driver))
        return 0;
    return 1;
}

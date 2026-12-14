// sysinfo.cpp -- the system report: the processor, the memory, the map
// file of the program (%s.map: the functions and data and their
// addresses) for the dump of a crash, the coded files.
// Reconstructed for dfsrc from dfbhd.exe (0x4c6620..0x4c7bf0). The name
// of the file is ours. 0x4c7b20 is the import thunk of GetTickCount (from
// kernel32.lib, not from this file).

#include "dfint.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "game.h"
#include "tokfile.h"
#include "startup.h"

// The compare function of SortKeys: below 0 when a comes before b.
typedef int (*SORTFN)(void *a, void *b, void *ctx);

extern "C" {
void Decode(char *p, int n, unsigned int key);
DFINT HexNumber(char *s);
void UpdateMemoryStatus(void);
int PageFileUsed(void);
int MapSymbolLine(TOKENS *t, int line);
int MapNameLine(TOKENS *t, int line);
void MakeMapDump(char *name, unsigned int time);
// tokfile.cpp's Tokenize (0x4c64e0) returns its TOKENS by value: the C
// call gives the place of the result and gets it back. Retail has one
// copy of the result less than a call by value gives.
#ifdef DFSRC_LINUX
// (Linux: a function that returns a structure takes its hidden pointer off
// the stack itself; a call through this declaration would leave the stack 4
// bytes off. TOKENIZE calls it as it is.)
TOKENS Tokenize(char *line);
#define TOKENIZE(out, line) (*(out) = Tokenize(line), (out))
#else
TOKENS *Tokenize(TOKENS *out, char *line);
#define TOKENIZE(out, line) Tokenize(out, line)
#endif
int file_ExistsEx(char *name);                               // 0x564200 (nlib.h)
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

extern char g_SubstText[];                                  // 0xa0358c (tokfile.cpp's .bss)
extern int g_VideoCard;                                      // 0x95b84c
extern char g_GuidText[];                                    // 0xa04f10 (vidtest.cpp's .bss)

int g_MapCount = -1;                                         // 0x641e7c
int g_MapCounting = 1;                                       // 0x641e80
int g_MapInSymbol = 1;                                       // 0x641e84
unsigned int g_MinAvailPhys = 0x80000000;                    // 0x641e88
unsigned int g_MinAvailPageFile = 0x80000000;                // 0x641e8c

MAPSYMBOL *g_MapSymbols;                                     // 0xa04978
int g_NumMapSymbols;                                         // 0xa0497c
unsigned int g_MaxAvailPhys;                                 // 0xa0498c
unsigned int g_MaxAvailPageFile;                             // 0xa04990
VIDEOCARD g_VideoCards[3];                                   // 0xa04998, to g_VideoText 0xa04d10

// The sizes of the caches of a descriptor byte of cpuid 2 in the four
// bytes of r.
inline void CacheDescriptors(CPUSYSINFO *info, unsigned int r)
{
    int i;

    if (r & 0x80000000)
        return;
    for (i = 0; i < 32; i += 8) {
        switch ((r >> i) & 0xff) {
        case 0x06:
            info->l1data = 8;
            break;
        case 0x08:
            info->l1data = 16;
            break;
        case 0x0a:
            info->l1code = 8;
            break;
        case 0x0c:
            info->l1code = 16;
            break;
        case 0x40:
            info->l2 = 0;
            break;
        case 0x41:
            info->l2 = 128;
            break;
        case 0x42:
            info->l2 = 256;
            break;
        case 0x43:
            info->l2 = 512;
            break;
        case 0x44:
            info->l2 = 1024;
            break;
        case 0x45:
            info->l2 = 2048;
            break;
        }
    }
}

// 0x4c6620: the processor (cpuid: Intel and AMD), the memory and the
// version of Windows. A retail bug: for the size of the second cache of
// an AMD processor, it compares the signature of cpuid 0x80000001 (not the
// highest function of cpuid 0x80000000) with 6.
// The stack slots of the locals that the __asm blocks use follow their
// lifetimes, not their declarations or names: the pointer for the first
// block (dst), the highest function (max) and the counter of the
// descriptors (n, in a for loop) are three locals. The stores are in the
// order of the fields (amd3dnow before simd; the major version first).
void GetSysInfo(CPUSYSINFO *info)
{
    unsigned int a;
    unsigned int d;
    unsigned int c;
    int n, dst, max;
    unsigned int b;
    OSVERSIONINFO vi;
    SYSTEM_INFO si;
    MEMORYSTATUS ms;

    dst = (DFINT)info;
    memset(info, 0, sizeof(*info));
#ifdef DFSRC_NOASM
    {
        unsigned int r[4];

        dfsrc_cpuid(0, r);
        a = r[0];
        memcpy((char *)info, &r[1], 4);
        memcpy((char *)info + 4, &r[3], 4);
        memcpy((char *)info + 8, &r[2], 4);
    }
#else
    __asm {
        pushad
        mov edi, dst
        mov eax, 0
        cpuid
        mov a, eax
        mov [edi], ebx
        mov [edi+8], ecx
        mov [edi+4], edx
        popad
    }
#endif
    max = a;
    if (!strcmp(info->vendor, "GenuineIntel")) {

#ifdef DFSRC_NOASM
        {
            unsigned int r[4];

            dfsrc_cpuid(1, r);
            a = r[0];
            d = r[3];
        }
#else
        __asm {
            pushad
            mov eax, 1
            cpuid
            mov a, eax
            mov d, edx
            popad
        }
#endif
        info->type = (a >> 12) & 3;
        info->family = (a >> 8) & 0xf;
        info->model = (a >> 4) & 0xf;
        info->stepping = a & 0xf;
        info->mmx = (d >> 23) & 1;
        info->amd3dnow = 0;
        info->simd = (d >> 25) & 1;
        info->unknown4c = (d >> 18) & 1;
        if ((unsigned int)max >= 2) {
            info->cache = 1;
#ifdef DFSRC_NOASM
            {
                unsigned int r[4];

                dfsrc_cpuid(2, r);
                a = r[0];
                b = r[1];
                c = r[2];
                d = r[3];
            }
#else
            __asm {
                pushad
                mov eax, 2
                cpuid
                mov a, eax
                mov b, ebx
                mov c, ecx
                mov d, edx
                popad
            }
#endif
            for (n = a & 0xff; n > 0; n--) {
#ifdef DFSRC_NOASM
                {
                    unsigned int r[4];

                    dfsrc_cpuid(2, r);
                    a = r[0];
                    b = r[1];
                    c = r[2];
                    d = r[3];
                }
#else
                __asm {
                    pushad
                    mov eax, 2
                    cpuid
                    mov a, eax
                    mov b, ebx
                    mov c, ecx
                    mov d, edx
                    popad
                }
#endif
                a &= 0xffffff00;
                CacheDescriptors(info, a);
                CacheDescriptors(info, b);
                CacheDescriptors(info, c);
                CacheDescriptors(info, d);
            }
        }
    } else if (!strcmp(info->vendor, "AuthenticAMD")) {
#ifdef DFSRC_NOASM
        {
            unsigned int r[4];

            dfsrc_cpuid(1, r);
            a = r[0];
            d = r[3];
        }
#else
        __asm {
            pushad
            mov eax, 1
            cpuid
            mov a, eax
            mov d, edx
            popad
        }
#endif
        info->type = (a >> 12) & 3;
        info->family = (a >> 8) & 0xf;
        info->model = (a >> 4) & 0xf;
        info->stepping = a & 0xf;
        info->mmx = (d >> 23) & 1;
        info->simd = (d >> 25) & 1;
        info->unknown4c = (d >> 18) & 1;
#ifdef DFSRC_NOASM
        {
            unsigned int r[4];

            dfsrc_cpuid(0x80000001, r);
            d = r[3];
        }
#else
        __asm {
            pushad
            mov eax, 0x80000001
            cpuid
            mov d, edx
            popad
        }
#endif
        info->amd3dnow = d >> 31;
        info->cache = 1;
#ifdef DFSRC_NOASM
        {
            unsigned int r[4];

            dfsrc_cpuid(0x80000005, r);
            c = r[2];
            d = r[3];
        }
#else
        __asm {
            pushad
            mov eax, 0x80000005
            cpuid
            mov c, ecx
            mov d, edx
            popad
        }
#endif
        info->l1code = c >> 24;
        info->l1data = d >> 24;
#ifdef DFSRC_NOASM
        {
            unsigned int r[4];

            c = 0;
            dfsrc_cpuid(0x80000001, r);
            if ((int)(r[0] & 0xffff) >= 6) {
                dfsrc_cpuid(0x80000006, r);
                c = r[2];
            }
        }
#else
        __asm {
            pushad
            mov c, 0
            mov eax, 0x80000001
            cpuid
            and eax, 0xffff
            cmp eax, 6
            jl nol2
            mov eax, 0x80000006
            cpuid
            mov c, ecx
        nol2:
            popad
        }
#endif
        info->l2 = c >> 16;
    }
    memset(&si, 0, sizeof(si));
    GetSystemInfo(&si);
    info->numcpus = si.dwNumberOfProcessors;
    memset(&ms, 0, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatus(&ms);
    info->physmem = ms.dwTotalPhys;
    info->physfree = ms.dwAvailPhys;
    info->pagemem = ms.dwTotalPageFile;
    info->pagefree = ms.dwAvailPageFile;
    memset(&vi, 0, sizeof(vi));
    vi.dwOSVersionInfoSize = sizeof(vi);
    GetVersionEx(&vi);
    info->major = vi.dwMajorVersion;
    info->minor = vi.dwMinorVersion;
    info->unknown80 = vi.dwBuildNumber;
    info->os = vi.dwPlatformId;
    strcpy(info->csd, vi.szCSDVersion);
}

// 0x4c6dc0: decodes the n bytes at p: their order is turned around, then
// each byte is XORed with a key that changes with each byte.
void Decode(char *p, int n, unsigned int key)
{
    if (p && n) {
#ifdef DFSRC_NOASM
        {
            char *a = p, *b = p + n - 1;
            unsigned int k = key;
            int i;

            for (i = 0; i < n >> 1; i++, a++, b--) {
                char t = *a;
                *a = *b;
                *b = t;
            }
            for (i = 0; i < n; i++) {
                k = dfsrc_rol(dfsrc_rol(k, 11) + k, 4) ^ 1;
                p[i] ^= (char)k;
            }
        }
#else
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
#endif
    }
}

// 0x4c6e20: the value of a hexadecimal number (no "0x"); it stops at the
// first character that is not a hexadecimal digit. The tests of the loop
// read the character through a short: retail reads *s again for the first
// ISDIGIT (as grm.cpp CountLines).
// The value is unsigned: retail adds 0x0ffffffd before the shift for the
// digit ('0' * -1 / 16 as an unsigned number). The exit from the loop is a
// `return v`, not a `break`: then VC6 pushes ebx (the constant 1 of the
// ctype tests) at the entry, as retail does.
DFINT HexNumber(char *s)
{
    unsigned int v;

    v = 0;
    if (!(*(short *)s & 0xff))
        return 0;
    do {
        if (!ISDIGIT(*s) && (*s < 'A' || *s > 'F') && (*s < 'a' || *s > 'f'))
            return v;
        if (ISDIGIT(*s))
            v = v * 16 + *s - '0';
        else if (ISUPPER(*s))
            v = v * 16 + *s - 'A' + 10;
        else
            v = v * 16 + *s - 'a' + 10;
    } while (*(short *)++s & 0xff);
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

#pragma auto_inline(off)
// Identical: the body after the test of t is an inline function (VC6 then
// saves esi after the test: shrink-wrapping), and each access to the
// current symbol is an index into the array (a MAPSYMBOL pointer gives
// another address computation).
// 0x4c6fa0: the parser of the second pass of the map file: the address
// of the current symbol, then its size (to the last "ret" before the next
// symbol).
static inline int MapSymbolBody(TOKENS *t)
{
    char *p;
    char *q;
    char *start;

    if (g_MapCount) {
        if (!g_MapSymbols[g_NumMapSymbols].addr ||
            !g_MapSymbols[g_NumMapSymbols].size) {
            if (!g_MapInSymbol) {
                if (!strcmp(g_MapSymbols[g_NumMapSymbols].name, t->token[1])) {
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

int MapSymbolLine(TOKENS *t, int line)
{
    if (!t)
        return 0;
    return MapSymbolBody(t);
}

// 0x4c70d0: the parser of the first pass of the map file: it counts the
// symbols ("function" and "data"), then copies their names.
int MapNameLine(TOKENS *t, int line)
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
#pragma auto_inline(on)

// The first pass of the map file (as MapNameLine, which retail inlines
// here).
inline void CountMapName(TOKENS *t)
{
    if (t) {
        if (g_MapCounting) {
            if (!_stricmp(t->token[0], "function") || !_stricmp(t->token[0], "data"))
                g_MapCount++;
        } else if (!_stricmp(t->token[0], "function") || !_stricmp(t->token[0], "data")) {
            strcpy(g_MapSymbols[g_NumMapSymbols].name, t->token[1]);
            g_NumMapSymbols++;
        }
    }
}

// 0x4c7190: the dump file "%X.dmp" (time) of the program name: the
// symbols of name.cht (their names), their addresses and sizes from
// name.map, then the time, the count, the symbols and their bytes.
// near: retail pops the arguments of the three sprintf calls at once, and
// the registers differ.
void MakeMapDump(char *name, unsigned int time)
{
    FILE *f;
    int r;
    int line;
    int n;
    struct {
        unsigned int time;
        int count;
    } head;
    char buf[0x400];
    TOKENS tmp;
    TOKENS t;
    char dmp[32];
    char map[32];
    char cht[32];

    if (!name || !*name)
        return;
    sprintf(map, "%s.map", name);
    sprintf(cht, "%s.cht", name);
    sprintf(dmp, "%X.dmp", time);
    if (!file_ExistsEx(map) || !file_ExistsEx(cht))
        return;
    g_MapCount = 0;
    g_MapCounting = 1;
    g_MapSymbols = 0;
    f = fopen(cht, "r");
    if (f) {
        while (fgets(buf, 0x400, f)) {
            *strchr(buf, '\n') = 0;
            t = *TOKENIZE(&tmp, buf);
            if (t.count && t.token[0][0] != '/')
                CountMapName(&t);
        }
        fclose(f);
    }
    if (!g_MapCount) {
        g_MapSymbols = 0;
        return;
    }
    g_MapSymbols = (MAPSYMBOL *)malloc(g_MapCount * sizeof(MAPSYMBOL));
    if (!g_MapSymbols)
        return;
    memset(g_MapSymbols, 0, g_MapCount * sizeof(MAPSYMBOL));
    g_MapCounting = 0;
    g_NumMapSymbols = 0;
    r = 0;
    line = 1;
    f = fopen(cht, "r");
    if (f) {
        do {
            if (!fgets(buf, 0x400, f))
                break;
            *strchr(buf, '\n') = 0;
            t = *TOKENIZE(&tmp, buf);
            if (t.count && t.token[0][0] != '/')
                r = MapNameLine(&t, line);
            line++;
        } while (!r);
        fclose(f);
    }
    n = 0;
    for (g_NumMapSymbols = 0; g_NumMapSymbols < g_MapCount; g_NumMapSymbols++) {
        g_MapInSymbol = 0;
        r = 0;
        line = 1;
        f = fopen(map, "r");
        if (f) {
            do {
                if (!fgets(buf, 0x400, f)) {
                    MapSymbolLine(0, line);
                    break;
                }
                *strchr(buf, '\n') = 0;
                t = *TOKENIZE(&tmp, buf);
                if (t.count && t.token[0][0] != '/')
                    r = MapSymbolLine(&t, line);
                line++;
            } while (!r);
            fclose(f);
        }
        if (g_MapSymbols[g_NumMapSymbols].addr)
            n++;
    }
    f = fopen(dmp, "wb");
    if (f) {
        head.time = time;
        head.count = n;
        fwrite(&head, 8, 1, f);
        for (g_NumMapSymbols = 0; g_NumMapSymbols < g_MapCount; g_NumMapSymbols++)
            if (g_MapSymbols[g_NumMapSymbols].addr)
                fwrite(&g_MapSymbols[g_NumMapSymbols], sizeof(MAPSYMBOL), 1, f);
        for (g_NumMapSymbols = 0; g_NumMapSymbols < g_MapCount; g_NumMapSymbols++)
            if (g_MapSymbols[g_NumMapSymbols].addr) {
                g_MapSymbols[g_NumMapSymbols].unknown108[0] = ftell(f);
                fwrite(g_MapSymbols[g_NumMapSymbols].addr, g_MapSymbols[g_NumMapSymbols].size, 1, f);
            }
        fseek(f, 8, SEEK_SET);
        for (g_NumMapSymbols = 0; g_NumMapSymbols < g_MapCount; g_NumMapSymbols++)
            if (g_MapSymbols[g_NumMapSymbols].addr)
                fwrite(&g_MapSymbols[g_NumMapSymbols], sizeof(MAPSYMBOL), 1, f);
        fclose(f);
    }
    if (g_MapSymbols) {
        free(g_MapSymbols);
        g_MapSymbols = 0;
    }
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

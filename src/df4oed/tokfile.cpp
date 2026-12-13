// tokfile.cpp -- the error log (_errlog.txt), the file name extensions,
// the CRC-32 of a block, the hexadecimal numbers, the tokenizer of the
// script lines and the parsers of the token files (a plain text file, or
// a coded file that starts with "SCR\1").
// Reconstructed for dfsrc from dfbhd.exe (0x4c5e90..0x4c6620). The name
// of the file is ours; HasExtension (0x4c5e90) is put here for its subject
// (the boundary with links.cpp is not proven).
// df4oed.exe: the game's file (src/dfbhd/tokfile.cpp), of which the object
// editor links the functions below (/OPT:REF), at its own addresses.

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "tokfile.h"
#include "nlib.h"

extern "C" {
int file_FileSizeEx(char *name);                                    // 0x5646d0
int file_RawLoaderEx(char *name, void *data);                        // 0x564b30 (nlib.h)
void WritePuntLog(void);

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

extern char g_NoText[];                                      // 0x71e014

// 0x641e90: the CRC-32 table of Crc32 (the polynomial 0x04c11db7, high bit
// first).
unsigned int g_641e90[256] = {                              // 0x641e90
    0x00000000, 0x04c11db7, 0x09823b6e, 0x0d4326d9, 0x130476dc, 0x17c56b6b,
    0x1a864db2, 0x1e475005, 0x2608edb8, 0x22c9f00f, 0x2f8ad6d6, 0x2b4bcb61,
    0x350c9b64, 0x31cd86d3, 0x3c8ea00a, 0x384fbdbd, 0x4c11db70, 0x48d0c6c7,
    0x4593e01e, 0x4152fda9, 0x5f15adac, 0x5bd4b01b, 0x569796c2, 0x52568b75,
    0x6a1936c8, 0x6ed82b7f, 0x639b0da6, 0x675a1011, 0x791d4014, 0x7ddc5da3,
    0x709f7b7a, 0x745e66cd, 0x9823b6e0, 0x9ce2ab57, 0x91a18d8e, 0x95609039,
    0x8b27c03c, 0x8fe6dd8b, 0x82a5fb52, 0x8664e6e5, 0xbe2b5b58, 0xbaea46ef,
    0xb7a96036, 0xb3687d81, 0xad2f2d84, 0xa9ee3033, 0xa4ad16ea, 0xa06c0b5d,
    0xd4326d90, 0xd0f37027, 0xddb056fe, 0xd9714b49, 0xc7361b4c, 0xc3f706fb,
    0xceb42022, 0xca753d95, 0xf23a8028, 0xf6fb9d9f, 0xfbb8bb46, 0xff79a6f1,
    0xe13ef6f4, 0xe5ffeb43, 0xe8bccd9a, 0xec7dd02d, 0x34867077, 0x30476dc0,
    0x3d044b19, 0x39c556ae, 0x278206ab, 0x23431b1c, 0x2e003dc5, 0x2ac12072,
    0x128e9dcf, 0x164f8078, 0x1b0ca6a1, 0x1fcdbb16, 0x018aeb13, 0x054bf6a4,
    0x0808d07d, 0x0cc9cdca, 0x7897ab07, 0x7c56b6b0, 0x71159069, 0x75d48dde,
    0x6b93dddb, 0x6f52c06c, 0x6211e6b5, 0x66d0fb02, 0x5e9f46bf, 0x5a5e5b08,
    0x571d7dd1, 0x53dc6066, 0x4d9b3063, 0x495a2dd4, 0x44190b0d, 0x40d816ba,
    0xaca5c697, 0xa864db20, 0xa527fdf9, 0xa1e6e04e, 0xbfa1b04b, 0xbb60adfc,
    0xb6238b25, 0xb2e29692, 0x8aad2b2f, 0x8e6c3698, 0x832f1041, 0x87ee0df6,
    0x99a95df3, 0x9d684044, 0x902b669d, 0x94ea7b2a, 0xe0b41de7, 0xe4750050,
    0xe9362689, 0xedf73b3e, 0xf3b06b3b, 0xf771768c, 0xfa325055, 0xfef34de2,
    0xc6bcf05f, 0xc27dede8, 0xcf3ecb31, 0xcbffd686, 0xd5b88683, 0xd1799b34,
    0xdc3abded, 0xd8fba05a, 0x690ce0ee, 0x6dcdfd59, 0x608edb80, 0x644fc637,
    0x7a089632, 0x7ec98b85, 0x738aad5c, 0x774bb0eb, 0x4f040d56, 0x4bc510e1,
    0x46863638, 0x42472b8f, 0x5c007b8a, 0x58c1663d, 0x558240e4, 0x51435d53,
    0x251d3b9e, 0x21dc2629, 0x2c9f00f0, 0x285e1d47, 0x36194d42, 0x32d850f5,
    0x3f9b762c, 0x3b5a6b9b, 0x0315d626, 0x07d4cb91, 0x0a97ed48, 0x0e56f0ff,
    0x1011a0fa, 0x14d0bd4d, 0x19939b94, 0x1d528623, 0xf12f560e, 0xf5ee4bb9,
    0xf8ad6d60, 0xfc6c70d7, 0xe22b20d2, 0xe6ea3d65, 0xeba91bbc, 0xef68060b,
    0xd727bbb6, 0xd3e6a601, 0xdea580d8, 0xda649d6f, 0xc423cd6a, 0xc0e2d0dd,
    0xcda1f604, 0xc960ebb3, 0xbd3e8d7e, 0xb9ff90c9, 0xb4bcb610, 0xb07daba7,
    0xae3afba2, 0xaafbe615, 0xa7b8c0cc, 0xa379dd7b, 0x9b3660c6, 0x9ff77d71,
    0x92b45ba8, 0x9675461f, 0x8832161a, 0x8cf30bad, 0x81b02d74, 0x857130c3,
    0x5d8a9099, 0x594b8d2e, 0x5408abf7, 0x50c9b640, 0x4e8ee645, 0x4a4ffbf2,
    0x470cdd2b, 0x43cdc09c, 0x7b827d21, 0x7f436096, 0x7200464f, 0x76c15bf8,
    0x68860bfd, 0x6c47164a, 0x61043093, 0x65c52d24, 0x119b4be9, 0x155a565e,
    0x18197087, 0x1cd86d30, 0x029f3d35, 0x065e2082, 0x0b1d065b, 0x0fdc1bec,
    0x3793a651, 0x3352bbe6, 0x3e119d3f, 0x3ad08088, 0x2497d08d, 0x2056cd3a,
    0x2d15ebe3, 0x29d4f654, 0xc5a92679, 0xc1683bce, 0xcc2b1d17, 0xc8ea00a0,
    0xd6ad50a5, 0xd26c4d12, 0xdf2f6bcb, 0xdbee767c, 0xe3a1cbc1, 0xe760d676,
    0xea23f0af, 0xeee2ed18, 0xf0a5bd1d, 0xf464a0aa, 0xf9278673, 0xfde69bc4,
    0x89b8fd09, 0x8d79e0be, 0x803ac667, 0x84fbdbd0, 0x9abc8bd5, 0x9e7d9662,
    0x933eb0bb, 0x97ffad0c, 0xafb010b1, 0xab710d06, 0xa6322bdf, 0xa2f33668,
    0xbcb4666d, 0xb8757bda, 0xb5365d03, 0xb1f740b4
};

TOKENS g_Tokens;                                             // 0xa03510
char g_SubstText[0x1000];                                    // 0xa0358c, only sysinfo.cpp uses it
char g_TokenLine[1001];                                      // 0xa0458c
int g_ErrorLog;                                              // 0xa04980, not 0: write _errlog.txt (no code sets it)

// 0x43fd50
// dfbhd.exe 0x4c5f90: gives a file name the extension ext (it replaces the text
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

// 0x440210
// Decodes a coded token file: the bytes in the other order, then each
// byte XOR a key that changes with each byte. (Not inlined here: the
// game's version has `inline`.)
void DecodeData(char *data, int count, int key)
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

// Tokenize as the caller sees it: the result goes through the hidden
// pointer and comes back in eax.
typedef TOKENS *(*TOKENIZEFN)(TOKENS *out, char *line);

// 0x440270
// dfbhd.exe 0x4c6230: parses a token file line by line (fn gets each
// line, then 0 at the end); a file that starts with "SCR\1" is decoded
// with magic. Returns 1 when the file is missing, 2 without memory, else
// the first result of fn that is not 0. This version reads the file with
// file_OpenEx, file_ReadEx and file_CloseEx, and does not test the size.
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
    file_OpenEx(file);
    data = (char *)fmem_Alloc(size, 0x10, 0);
    if (!data)
        return 2;
    file_ReadEx(data, size);
    file_CloseEx();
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
        tokens = *((TOKENIZEFN)Tokenize)(&tmp, p);
        p = q + 2;
        if (tokens.count && tokens.token[0][0] != '/')
            r = fn(&tokens, line);
        line++;
        if (r) {
            fmem_Free(data);
            return r;
        }
    }
    r = fn(0, line);
    fmem_Free(data);
    return r;
}

// 0x4403f0
// near (229/254 bytes): retail keeps r in ebx and line in a frame slot
// (ours the reverse), does not rotate the loop, and has 8 more bytes of
// frame between buffer and the two TOKENS. A TOKENS local that is given
// the result (in place of "TOKENS tokens = Tokenize(...)") still makes two
// copies; the call through TOKENIZEFN makes one, as retail.
// dfbhd.exe 0x4c63f0: parses a text file line by line.
// Retail bug: a line without an end of line (the last line, or a line
// of more than 1023 characters) makes strchr give 0, and the parser
// writes to address 0.
int ParseTextFile(char *file, PARSEFN fn)
{
    char buffer[1024];
    FILE *f;
    int r;
    int line;
    TOKENS tokens;
    TOKENS tmp;

    r = 0;
    line = 1;
    f = fopen(file, "r");
    if (!f)
        return 1;
    while (fgets(buffer, 0x400, f)) {
        *strchr(buffer, '\n') = 0;
        tokens = *((TOKENIZEFN)Tokenize)(&tmp, buffer);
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

// 0x43fde0
// near: registers (quote and start in the other registers).
// dfbhd.exe 0x4c64e0: splits a line into its tokens (separated by spaces, commas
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
            start = 1;
            quote = 0;
            for (i = 0; i < n; i++) {
                p = &g_TokenLine[i];
                if (g_TokenLine[i] == '/' && !quote && g_TokenLine[i + 1] == g_TokenLine[i])
                    break;
                if (g_TokenLine[i] == ';' && !quote)
                    break;
                if ((g_TokenLine[i] == ' ' || g_TokenLine[i] == ',' || g_TokenLine[i] == '\t') && !quote) {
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
        }
    }
    return g_Tokens;
}

// The processor, the memory and the system (0x104 bytes), as the game's
// startup.h.
struct CPUSYSINFO {
    char vendor[0x30];                          // +0x00
    int type;                                   // +0x30
    int family;                                 // +0x34
    int model;                                  // +0x38
    int stepping;                               // +0x3c
    int mmx;                                    // +0x40
    int amd3dnow;                               // +0x44
    int simd;                                   // +0x48
    int unknown4c;
    int cache;                                  // +0x50, 0: unknown
    DWORD l1code;                               // +0x54
    DWORD l1data;                               // +0x58
    DWORD l2;                                   // +0x5c
    int numcpus;                                // +0x60
    unsigned int physmem;                       // +0x64
    unsigned int physfree;                      // +0x68
    unsigned int pagemem;                       // +0x6c
    unsigned int pagefree;                      // +0x70
    int os;                                     // +0x74, 1 Windows, 2 NT
    int major;                                  // +0x78
    int minor;                                  // +0x7c
    int unknown80;
    char csd[0x80];                             // +0x84
};
void CacheDesc(DWORD r, DWORD *data, DWORD *code, DWORD *l2); // 0x483770 (gsysinfo.cpp)

// 0x43fef0
// dfbhd.exe 0x4c6620 (sysinfo.cpp): the processor (cpuid: Intel and AMD),
// the memory and the version of Windows. In the editor, the sizes of the
// caches of the descriptors of cpuid 2 come from GLib2's CacheDesc; the
// game has them inline. Retail bug (as in the game): for the size of the
// second cache of an AMD processor, it compares the signature of cpuid
// 0x80000001 (not the highest function of cpuid 0x80000000) with 6.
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

    dst = (int)info;
    memset(info, 0, sizeof(*info));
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
    max = a;
    if (!strcmp(info->vendor, "GenuineIntel")) {
        __asm {
            pushad
            mov eax, 1
            cpuid
            mov a, eax
            mov d, edx
            popad
        }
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
            for (n = a & 0xff; n > 0; n--) {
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
                a &= 0xffffff00;
                CacheDesc(a, &info->l1code, &info->l1data, &info->l2);
                CacheDesc(b, &info->l1code, &info->l1data, &info->l2);
                CacheDesc(c, &info->l1code, &info->l1data, &info->l2);
                CacheDesc(d, &info->l1code, &info->l1data, &info->l2);
            }
        }
    } else if (!strcmp(info->vendor, "AuthenticAMD")) {
        __asm {
            pushad
            mov eax, 1
            cpuid
            mov a, eax
            mov d, edx
            popad
        }
        info->type = (a >> 12) & 3;
        info->family = (a >> 8) & 0xf;
        info->model = (a >> 4) & 0xf;
        info->stepping = a & 0xf;
        info->mmx = (d >> 23) & 1;
        info->simd = (d >> 25) & 1;
        info->unknown4c = (d >> 18) & 1;
        __asm {
            pushad
            mov eax, 0x80000001
            cpuid
            mov d, edx
            popad
        }
        info->amd3dnow = d >> 31;
        info->cache = 1;
        __asm {
            pushad
            mov eax, 0x80000005
            cpuid
            mov c, ecx
            mov d, edx
            popad
        }
        info->l1code = c >> 24;
        info->l1data = d >> 24;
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

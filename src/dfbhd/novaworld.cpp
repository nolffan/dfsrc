// novaworld.cpp -- NovaWorld: the coded blocks of the NovaWorld messages
// (the key of a text, a generator of 16-bit numbers, the order of the
// bytes reversed), the CRC of a block, the lists of names with values
// (novaworld.net, gt.ssc), the lines and the words of a text.
// Reconstructed for dfsrc from dfbhd.exe (0x485120..0x4865a0). The name of
// the file is ours.

#include <windows.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "gateapi.h"
#include "dfsrc_net.h"

extern "C" {
void ReverseBytes(char *p, int n);
void SubtractKey(char *p, int n, char *key);
unsigned int NwCrc(char *p, int n);
int HexLetters(unsigned char *text, unsigned char *out, int size);
NAMEVALUE *NameValueAdd(NAMELIST *list, char *name, char *value);
void NameValueRemove(NAMEVALUE **pnode);
NAMEVALUE *NameValueFind(NAMELIST *list, char *name);
int ReadTextLine(char *text, char **next, char *line, int size);
int SplitWords(char *text, char *out, char **words);
NAMELIST *NameListNew2(void);
void NameListFree(NAMELIST **plist);
OBJECT *FindRound(int id);                                   // 0x4941a0 (glass.cpp)
void MsgRoundData(char *msg, short len);
void ServerRoundData(char *pl, char *msg, int len);
int DecodeBlock(char *text, char *out, int size, int *len, char *key); // 0x4851d0
void LoadNwConfig(void);
int NwGateLogin(void);
void Error(char *message);                                   // 0x4c5ee0
int BuildRoundData(OBJECT *o, char *msg, int size, int n, int *len);
int BuildCarriedData(OBJECT *o, char *msg, int size, int n, int *len);
int WriteObjState(OBJECT *o, char *msg, int size, int n, int *len);
void MsgObjState(char *msg, int len);
int FindObjDef(int id);                                      // 0x466cc0
int BuildShort(char *buf, int size, int what);             // 0x423170 (clientmsg.cpp)
void NetSend(int type, int a, int to, void *data, int len);  // 0x4238a0 (clientmsg.cpp)
void NwDecode(char *p, int n, char *key);
int file_SetDiskFirst(int on);                               // 0x563fa0
int file_ExistsEx(char *name);                               // 0x564200
int file_FileSizeEx(char *name);                             // 0x5646d0
int file_RawLoadBlockEx(char *name, void *buf, int offset, int size); // 0x564d60
void StrCopy(char *dst, char *src, int size);                // 0x446ed0
extern "C" struct FILESTATE g_File;                          // 0xf65680 (file.c)
#define g_FileSource (*(int *)((char *)&g_File + 0x14))      // 0xf65694, g_File.diskFirst
}

// The message that the client sends (client.h's MSGBUF).
struct MSGBUF {
    char data[0x400];
    int len;
};
extern MSGBUF g_Msg;                                       // 0x71e0b8
extern PLAYERSTATE g_PlayerState;                            // 0x96c290

// The reply of the NovaWorld gate (0x194 bytes).
struct NWGATE {
    char unknown00[0x20];
    char cus[0x20];                             // +0x20, "CUS"
    char pvt[0x20];                             // +0x40, "PVT"
    char unknown60[0x100 - 0x60];
    char key[0x20];                             // +0x100, pvt with a host password, else cus
    unsigned long postaddr;                     // +0x120, "POSTIPADDRESS"
    int postport;                               // +0x124, "POSTIPPORT"
    char unknown128[0x14c - 0x128];
    char metaddr[0x20];                         // +0x14c, "METIPADDRESS"
    int metport;                                // +0x16c, "METIPPORT"
    char metlabel[0x20];                        // +0x170, "METLABEL"
    unsigned long addr;                         // +0x190, the address of metaddr
};
#ifdef DFSRC_MODERN
// One structure, as in retail: serverlog.cpp's g_StatusLobby .. g_StatusAddr
// are its fields (dfsrc_net.h).
NWGATE g_NwGate;                                             // 0x9ddb10
extern "C" char *DfsrcNwGate(void)
{
    return (char *)&g_NwGate;
}
#else
extern NWGATE g_NwGate;                                      // 0x9ddb10 (not defined yet)
#endif
struct OPTIONS;
extern "C++" OPTIONS g_Options;
#define g_HostPassword ((char *)((char *)&g_Options + 0x1e8)) // g_Options+0x1e8; 0xa343a0

extern "C" int g_MultiPlayer;                                    // 0x95bafc (main.cpp; pilot.h: C linkage)

// The data of a round that a message gives to the function of its
// definition (OBJDEF+0x13c; 0x20 bytes).
struct ROUNDDATA {
    char *data;                                 // +0x00
    int len;                                    // +0x04
    char *end;                                  // +0x08
    char *cur;                                  // +0x0c
    OBJECT *round;                              // +0x10
    int kind;                                   // +0x14, 2
    int n;                                      // +0x18
    int unknown1c;                              // +0x1c
};

extern int g_9f2194;                                         // 0x9f2194
extern int g_Replay;                                         // 0x9f2190
extern OBJECT *g_Objects;                                    // 0x715900
extern struct AMMODEF *g_AmmoDefs;                           // 0x683ee8
extern "C" char g_NoText[];                                  // 0x71e014 (dcb.cpp)
// The table of the CRC (the polynomial 0x04c11db7, the high bit first).
unsigned int g_NwCrcTable[256] = {                           // 0x63c618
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
    0xbcb4666d, 0xb8757bda, 0xb5365d03, 0xb1f740b4,
};

char g_NwServer[0x40] = "novaworld.net";                     // 0x63c090
int g_NwPort = 7597;                                         // 0x63c0d0
char g_NwKey[0x20] = "bhd:cus6spike";                        // 0x63c0d4

int g_NwTimeout = 2000;                                      // 0x63c0f4
int g_NwTimeout2 = 20000;                                    // 0x63c0f8
// The table of the CRC of the coded blocks (the same as g_NwCrcTable).
unsigned int g_BlockCrcTable[256] = {                        // 0x63c0fc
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
    0xbcb4666d, 0xb8757bda, 0xb5365d03, 0xb1f740b4,
};

int g_NwLocalPort;                                           // 0x9651d4
char g_NwCfgServer[0x40];                                    // 0x9651d8
int g_NwCfgPort;                                             // 0x965218
char g_NwCfgKey[0x20];                                       // 0x96521c

// 0x485120: the next number of the generator.
void NWRANDOM::Next(void)
{
    seed = (mult * seed + 1) & 0xffff;
    count++;
}

// 0x485140: the n bytes of p in the other order.
void ReverseBytes(char *p, int n)
{
    char *q;
    char c;

    if (p && n >= 1) {
        q = p + n - 1;
        for (n >>= 1; n > 0; n--) {
            c = *p;
            *p++ = *q;
            *q-- = c;
        }
    }
}

// 0x485180: subtract the text key from the n bytes of p, again and again.
void SubtractKey(char *p, int n, char *key)
{
    int len;
    int i;

    if (p && n >= 1) {
        len = strlen(key);
        if (len > 0) {
            for (i = 0; i < n; i++)
                p[i] -= key[i % len];
        }
    }
}

// The CRC of the n bytes of p as NwCrc, with the table of the blocks.
static unsigned int BlockCrc(char *p, int n)
{
    unsigned int crc;
    unsigned int i;

    crc = 0xffffffff;
    for (; n > 0; n--) {
        i = crc >> 24;
        i ^= (unsigned char)*p++;
        crc = (crc << 8) ^ g_BlockCrcTable[i & 0xff];
    }
    return crc;
}

static int KeySeed(char *key);
static void SubtractRandom(NWRANDOM *r, char *p, int n);

// 0x4851d0: decodes the coded block text (the printable characters: two
// letters 'A'..'P' for each byte, the low half first) into out (size
// bytes). Each part of key (the parts are separated by ':'; the last part
// first) decodes the block one time; then the last 4 bytes of the block
// are the CRC of the bytes before them, and they are removed. The length
// goes to *len. 0, or -1 if the block is not correct.
// near: retail does not inline NWRANDOM::Next in the loop of
// SubtractRandom, the second ReverseBytes and SubtractKey (the inline
// budget; dead locals in the callees and a helper did not change it); the
// registers of text.
int DecodeBlock(char *text, char *out, int size, int *len, char *key)
{
    int nkeys;
    int count;
    int half;
    int n;
    int i;
    int j;
    int flip;
    char *p;
    char *o;
    char *kp;
    char *kstart;
    unsigned int crc;
    char a;
    char b;
    char c;
    unsigned char ch;
    NWRANDOM r;
    char part[0x800];

    if (len)
        *len = 0;
    if (!text)
        return -1;
    if (!out)
        return -1;
    nkeys = 0;
    if (key) {
        nkeys = 1;
        for (p = key; *p; p++)
            if (*p == ':')
                nkeys++;
    }
    count = 0;
    for (p = text; *p; p++)
        if (isprint((unsigned char)*p))
            count++;
    half = count / 2;
    n = half - nkeys * 4;
    if (n < 0)
        return -1;
    if (size < n + nkeys * 4)
        return -1;
    o = out;
    i = 0;
    for (p = text; *p; p++) {
        if (isprint((unsigned char)*p)) {
            ch = *p;
            if (ch < 'A' || ch > 'P')
                return -1;
            if (!(i & 1))
                *o = ch - 'A';
            else {
                *o |= (ch - 'A') << 4;
                o++;
            }
            i++;
        }
    }
    if (i & 1)
        return -1;
    n = half;
    if (nkeys > 0) {
        kp = key + strlen(key) - 1;
        kstart = key - 1;
        while ((unsigned int)n >= 4) {
            j = 0;
            part[0] = 0;
            for (; kp != kstart && *kp != ':'; kp--)
                if (j < 0x7ff)
                    part[j++] = *kp;
            part[j] = 0;
            if (j > 1)
                ReverseBytes(part, j);
            if (n >= 1) {
                r.seed = KeySeed(part);
                r.mult = 0x4b05731;
                r.count = 0;
                r.Next();
                a = (char)r.seed;
                r.Next();
                b = (char)r.seed;
                r.Next();
                flip = r.seed & 1;
                SubtractRandom(&r, out, n);
                c = a;
                for (i = 0; i < n; i++) {
                    out[i] -= i + c;
                    c += b;
                }
                if (flip)
                    ReverseBytes(out, n);
                SubtractKey(out, n, part);
            }
            crc = *(unsigned int *)(out + n - 4);
            n -= 4;
            if (crc != BlockCrc(out, n))
                return -1;
            if (kp == kstart)
                goto done;
            kp--;
        }
        return -1;
    }
done:
    if (len)
        *len = n;
    return 0;
}

// 0x485520: the NovaWorld settings: the coded file gt.ssc (from the disk
// first) gives the key of the game (g_NwCfgKey) and sets g_MultiPlayer;
// then the server, the port and the key that are set replace the
// defaults.
void LoadNwConfig(void)
{
    int src;
    int n;
    int len;
    char out[0x800];
    char buf[0x2000];

#ifdef DFSRC_MODERN
    // network.cfg can give the NovaWorld gate (else the master server)
    DfsrcNetLoad(g_NwCfgServer, sizeof(g_NwCfgServer), &g_NwCfgPort);
#endif
    src = g_FileSource;
    g_MultiPlayer = 0;
    file_SetDiskFirst(1);
    if (file_ExistsEx("gt.ssc")) {
        n = file_FileSizeEx("gt.ssc");
        if (n <= 0x1fff) {
            file_RawLoadBlockEx("gt.ssc", buf, 0, n);
            buf[n] = 0;
            if (DecodeBlock(buf, out, 0x7ff, &len, "bhd:6:spike") < 0)
                __asm nop;
            else {
                out[len] = 0;
                StrCopy(g_NwCfgKey, out, 0x20);
                g_MultiPlayer = 1;
            }
        }
    }
    file_SetDiskFirst(src);
    if (g_NwCfgServer[0])
        StrCopy(g_NwServer, g_NwCfgServer, 0x40);
    if (g_NwCfgPort)
        g_NwPort = g_NwCfgPort;
    if (g_NwCfgKey[0])
        StrCopy(g_NwKey, g_NwCfgKey, 0x20);
}

// The address of the host name (a number "a.b.c.d" or a name), or 0.
inline unsigned long HostAddr(char *name)
{
    unsigned long a;
    struct hostent *h;

    if (!name)
        return 0;
    a = inet_addr(name);
    if (a == INADDR_NONE) {
        h = gethostbyname(name);
        if (h)
            a = *(unsigned long *)h->h_addr_list[0];
    }
    return a;
}

#ifndef DFSRC_LC
// 0x485640: asks the NovaWorld gate (g_NwServer, g_NwPort) with the key of
// the game and waits for the reply: the address and the port to post to,
// the key of the game list, and the address, the port and the label of
// the meeting server (g_NwGate). 0, or -1.
// near: retail loads the last two arguments of gate_Open before the
// memset, and keeps the reply in esi (registers).
int NwGateLogin(void)
{
    GATEREQ *req;
    char *reply;
    int st;
    char msg[0x80];

    memset(&g_NwGate, 0, sizeof(g_NwGate));
    req = gate_Open(g_NwServer, g_NwPort, g_NwKey, g_NwTimeout, g_NwTimeout2, g_NwLocalPort);
    if (!req) {
        strcpy(msg, "nwgate: ");
        strcat(msg, "bad param, or can't allocate memory, or can't create socket");
        Error(msg);
        return -1;
    }
    if (gate_Start(req) < 0) {
        strcpy(msg, "nwgate: ");
        strcat(msg, "bad param or can't launch thread");
        goto fail;
    }
    while ((st = gate_Status(req)) > 0)
        ;
    if (st < 0) {
        strcpy(msg, "nwgate: ");
        strcat(msg, "timeout!");
        goto fail;
    }
    reply = gate_GetReply(req, 0);
    if (!reply) {
        strcpy(msg, "nwgate: ");
        strcat(msg, "bad param, not received packet data, or can't allocate memory!");
        goto fail;
    }
    gate_Close(req);
    if (gate_GetVar(reply, "POSTIPADDRESS", 2, &g_NwGate.postaddr, 0) < 0) {
        gate_FreeReply(reply);
        return -1;
    }
    if (gate_GetVar(reply, "POSTIPPORT", 1, &g_NwGate.postport, 0) < 0) {
        gate_FreeReply(reply);
        return -1;
    }
    gate_GetVar(reply, "CUS", 0, g_NwGate.cus, 0x20);
    gate_GetVar(reply, "PVT", 0, g_NwGate.pvt, 0x20);
    if (strlen(g_HostPassword))
        strcpy(g_NwGate.key, g_NwGate.pvt);
    else
        strcpy(g_NwGate.key, g_NwGate.cus);
    if (!g_NwGate.key[0]) {
        gate_FreeReply(reply);
        return -1;
    }
    g_NwGate.metaddr[0] = 0;
    g_NwGate.metport = 0;
    g_NwGate.metlabel[0] = 0;
    g_NwGate.addr = 0;
    gate_GetVar(reply, "METIPADDRESS", 0, g_NwGate.metaddr, 0x20);
    gate_GetVar(reply, "METIPPORT", 1, &g_NwGate.metport, 0);
    gate_GetVar(reply, "METLABEL", 0, g_NwGate.metlabel, 0x20);
    if (g_NwGate.metaddr[0] && g_NwGate.metport && g_NwGate.metlabel[0])
        g_NwGate.addr = HostAddr(g_NwGate.metaddr);
    gate_FreeReply(reply);
    return 0;
fail:
    Error(msg);
    gate_Close(req);
    return -1;
}
#endif // DFSRC_LC: dfbhdlc.exe cannot host a game, and has no gateapi.c

// 0x485a40: the data of the round o for a message (the number of the
// object at +0, the kind of its definition at +2, n at +4, the data from
// +5, at most size bytes): the function of the definition (OBJDEF+0x13c)
// writes it. *len is the length of the message.
int BuildRoundData(OBJECT *o, char *msg, int size, int n, int *len)
{
    char *data;
    ROUNDDATA d;

    if (len)
        *len = 0;
    if (!g_Replay)
        return -1;
    if (!o->def)
        return -1;
    if (!FIELD(o->def, 0x13c, OBJFN))
        return -1;
    *(short *)msg = (short)OBJINDEX(o);
    *(short *)(msg + 2) = (short)o->def->kind;
    msg[4] = (char)n;
    data = msg + 5;
    memset(&d, 0, sizeof(d));
    d.data = data;
    d.len = size;
    d.round = o;
    d.end = data + size;
    d.cur = data;
    d.kind = 1;
    d.n = n;
    d.unknown1c = 0;
    if (((int (*)(ROUNDDATA *))FIELD(o->def, 0x13c, OBJFN))(&d) < 0)
        return -1;
    if (len)
        *len = d.cur - d.data + 5;
    return 0;
}

// 0x485b30: a message of a player (pl: an SVRPLAYER, server.h) with data
// for its own object (the number of the object at +0, a count at +4, the
// data from +5): the function of the definition (OBJDEF+0x13c) of the
// object.
// near: retail loads msg[4] before it adds the end of the data (the
// order of the stores of d, as MsgRoundData).
void ServerRoundData(char *pl, char *msg, int len)
{
    OBJECT *o;
    char *data;
    ROUNDDATA d;

    if (!(g_Replay && pl))
        return;
    data = msg + 5;
    int n = len - 5;

    o = &g_Objects[*(short *)msg];
    if (o == FIELD(pl, 0x18, OBJECT *) && o->def && FIELD(o->def, 0x13c, OBJFN)) {
        memset(&d, 0, sizeof(d));
        d.len = n;
        d.end = data + n;
        d.round = o;
        d.data = data;
        d.cur = data;
        d.kind = 4;
        d.n = msg[4];
        d.unknown1c = (int)pl;
        ((void (*)(ROUNDDATA *))FIELD(o->def, 0x13c, OBJFN))(&d);
    }
}

// 0x485be0: as BuildRoundData, for the object that o carries (+0x134):
// its number at +0, the short at o+0x48 at +2.
int BuildCarriedData(OBJECT *o, char *msg, int size, int n, int *len)
{
    char *data;
    ROUNDDATA d;

    if (len)
        *len = 0;
    if (!g_Replay)
        return -1;
    if (!o->def)
        return -1;
    if (!FIELD(o->def, 0x13c, OBJFN))
        return -1;
    *(short *)msg = (short)OBJINDEX(FIELD(o, 0x134, OBJECT *));
    *(short *)(msg + 2) = FIELD(o, 0x48, short);
    msg[4] = (char)n;
    data = msg + 5;
    memset(&d, 0, sizeof(d));
    d.data = data;
    d.len = size;
    d.round = o;
    d.end = data + size;
    d.cur = data;
    d.kind = 1;
    d.n = n;
    d.unknown1c = 0;
    if (((int (*)(ROUNDDATA *))FIELD(o->def, 0x13c, OBJFN))(&d) < 0)
        return -1;
    if (len)
        *len = d.cur - d.data + 5;
    return 0;
}

// 0x485cc0: as BuildRoundData, for the state of an object (kind 3; the
// client, 0x9f2194).
int WriteObjState(OBJECT *o, char *msg, int size, int n, int *len)
{
    char *data;
    ROUNDDATA d;

    if (len)
        *len = 0;
    if (!g_9f2194)
        return -1;
    if (!o->def)
        return -1;
    if (!FIELD(o->def, 0x13c, OBJFN))
        return -1;
    *(short *)msg = (short)OBJINDEX(o);
    *(short *)(msg + 2) = (short)o->def->kind;
    msg[4] = (char)n;
    data = msg + 5;
    memset(&d, 0, sizeof(d));
    d.data = data;
    d.len = size;
    d.round = o;
    d.end = data + size;
    d.cur = data;
    d.kind = 3;
    d.n = n;
    d.unknown1c = 0;
    if (((int (*)(ROUNDDATA *))FIELD(o->def, 0x13c, OBJFN))(&d) < 0)
        return -1;
    if (len)
        *len = d.cur - d.data + 5;
    return 0;
}

// 0x485db0: a message with the state of an object (its number at +0, the
// kind of its definition at +2, a count at +4, the data from +5): the
// function of the definition of the object, not for the player. When the
// object is not of that kind, the client asks the server for it again
// (message 0xd).
void MsgObjState(char *msg, int len)
{
    OBJECT *o;
    char *data;
    int n;
    int id;
    ROUNDDATA d;

    if (!g_9f2194)
        return;
    data = msg + 5;
    int size = len - 5;
    n = msg[4];
    o = &g_Objects[*(short *)msg];
    id = FindObjDef(*(short *)(msg + 2));
    if (o->def && o->used && o->def->kind == *(short *)(msg + 2)
        && o->used == id && FIELD(o->def, 0x13c, OBJFN)) {
        memset(&d, 0, sizeof(d));
        d.data = data;
        d.len = size;
        d.round = o;
        d.end = data + size;
        d.cur = data;
        d.kind = 2;
        d.n = n;
        d.unknown1c = 0;
        if (o != g_PlayerState.player)
            ((void (*)(ROUNDDATA *))FIELD(o->def, 0x13c, OBJFN))(&d);
        return;
    }
    g_Msg.len = BuildShort(g_Msg.data, 0x400, *(short *)msg);
    NetSend(0xd, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x485eb0: a message with data for a round (its number at +2, a count
// at +4, the data from +5): the function of the definition of the round.
// near: retail takes the address of d into eax before the stores, and
// computes the length in eax (registers). Tried without result: a pointer
// to d, the length in a local (as ServerRoundData), the store of
// unknown1c first. In wave 2: (short)len - 5 (no truncation) gives
// retail's registers, but retail truncates (add, then movsx); all forms
// that truncate ((short)(len + -5), a local l, an int len, (int)n) give
// the other registers.
void MsgRoundData(char *msg, short len)
{
    char n;
    char *data;
    OBJECT *r;
    ROUNDDATA d;

    if (g_9f2194) {
        n = msg[4];
        data = msg + 5;
        if (g_AmmoDefs) {
            r = FindRound(*(short *)(msg + 2));
            if (r && r->delay > 0 && r->def && FIELD(r->def, 0x13c, OBJFN)) {
                memset(&d, 0, sizeof(d));
                d.len = (short)(len - 5);
                d.end = data + d.len;
                d.round = r;
                d.data = data;
                d.cur = data;
                d.kind = 2;
                d.n = n;
                d.unknown1c = 0;
                ((void (*)(ROUNDDATA *))FIELD(r->def, 0x13c, OBJFN))(&d);
            }
        }
    }
}

// 0x485f60: the CRC of the n bytes of p (n at least 1; no final
// complement).
unsigned int NwCrc(char *p, int n)
{
    unsigned int crc;
    unsigned int i;

    crc = 0xffffffff;
    do {
        i = crc >> 24;
        i ^= (unsigned char)*p++;
        crc = (crc << 8) ^ g_NwCrcTable[i & 0xff];
    } while (--n);
    return crc;
}

// The unlink of node from list (a macro: it reads node again at each use).
#define NV_UNLINK(list, node) \
    if ((node)->prev) \
        (node)->prev->next = (node)->next; \
    else \
        (list)->head = (node)->next; \
    if ((node)->next) \
        (node)->next->prev = (node)->prev; \
    else \
        (list)->tail = (node)->prev; \
    (list)->count--;

// Reads the time stamp counter into *hi and *lo (the result is not used).
static void ReadTsc(unsigned int *hi, unsigned int *lo)
{
    unsigned int h;
    unsigned int l;

    if (!hi)
        hi = &h;
    if (!lo)
        lo = &l;
    __asm {
        push eax
        push edx
        push ecx
        rdtsc
        mov ecx, hi
        mov [ecx], edx
        mov ecx, lo
        mov [ecx], eax
        pop ecx
        pop edx
        pop eax
    }
}

// Subtracts the next numbers of r from the n bytes of p.
static void SubtractRandom(NWRANDOM *r, char *p, int n)
{
    if (r && p && n > 0) {
        for (; n; n--) {
            r->Next();
            *p++ -= (char)r->seed;
        }
    }
}

// The seed of the generator of the text key.
static int KeySeed(char *key)
{
    int len;
    int s;
    int i;

    if (!key)
        return 0xcb4;
    len = strlen(key);
    s = 0;
    for (i = 0; i < len; i++)
        s += key[i] * key[i] + i;
    return len + s + 0x32;
}

// 0x485fa0: decodes the n bytes of p with the text key: the numbers of a
// generator (its seed from the key), a step that grows, the order of the
// bytes reversed (one time in two), then the key.
// near: the registers of the loops (the sum of the key, the step).
// Retail bug: a key of 0 gives the seed 0xcb4, but SubtractKey then reads
// the key with strlen.
void NwDecode(char *p, int n, char *key)
{
    unsigned int t[2];
    int i;
    int flip;
    NWRANDOM r;

    ReadTsc(&t[0], &t[1]);
    GetTickCount();
    if (!p || n < 1)
        return;
    {
    char a;
    char b;
    char c;
    r.seed = KeySeed(key);
    r.mult = 22321;
    r.count = 0;
    r.Next();
    a = (char)r.seed;
    r.Next();
    b = (char)r.seed;
    r.Next();
    flip = r.seed & 1;
    SubtractRandom(&r, p, n);
    c = a;
    for (i = 0; i < n; i++)
    {
        p[i] -= i + c;
        c += b;
    }
    }
    if (flip)
        ReverseBytes(p, n);
    SubtractKey(p, n, key);
}

// 0x486150: the bytes of a text of letters 'A'..'P' (two for each byte,
// the low half first). The count of bytes, or -1.
int HexLetters(unsigned char *text, unsigned char *out, int size)
{
    int len;
    int n;
    int i;
    unsigned char c;

    len = strlen((char *)text);
    if (!(len & 1)) {
        n = len >> 1;
        if (size >= n) {
            unsigned char *d = out;
            for (i = n; i > 0; i--) {
                c = *text++;
                if (c < 'A' || c > 'P')
                    return -1;
                *d = c - 'A';
                c = *text++;
                if (c < 'A' || c > 'P')
                    return -1;
                *d |= (c - 'A') << 4;
                d++;
            }
            return n;
        }
    }
    return -1;
}

// 0x4861c0: a new node name = value at the end of list.
NAMEVALUE *NameValueAdd(NAMELIST *list, char *name, char *value)
{
    int size;
    NAMEVALUE *node;

    if (!list)
        return 0;
    if (!name)
        return 0;
    if (!*name)
        return 0;
    if (!value)
        value = g_NoText;
    size = strlen(name) + strlen(value) + sizeof(NAMEVALUE) + 2;
    node = (NAMEVALUE *)malloc(size);
    if (!node)
        return 0;
    memset(node, 0, size);
    node->name = (char *)(node + 1);
    node->value = node->name + strlen(name) + 1;
    strcpy(node->name, name);
    strcpy(node->value, value);
    node->list = list;
    node->prev = list->tail;
    node->next = 0;
    if (node->prev)
        node->prev->next = node;
    else
        list->head = node;
    if (node->next)
        node->next->prev = node;
    else
        list->tail = node;
    list->count++;
    return node;
}

// 0x4862e0: remove the node *pnode from its list and free it.
void NameValueRemove(NAMEVALUE **pnode)
{
    NAMELIST *list;

    if (*pnode) {
        list = (*pnode)->list;
        NV_UNLINK(list, *pnode);
        free(*pnode);
        *pnode = 0;
    }
}

// 1: the two names are equal (the case is ignored). An inline function:
// its parameters give the registers and the order of the two toupper
// calls of NameValueFind.
inline int NameSame(char *a, char *b)
{
    if (a) {
        for (; *a && *b; a++, b++) {
            if (toupper(*a) != toupper(*b))
                break;
        }
        if (!*a && !*b)
            return 1;
    }
    return 0;
}

// 0x486340: the node of list with this name (the case is ignored).
NAMEVALUE *NameValueFind(NAMELIST *list, char *name)
{
    NAMEVALUE *node;

    if (list && name) {
        node = list->head;
        while (node) {
            if (NameSame(node->name, name))
                return node;
            node = node->next;
            if (!node)
                break;
        }
    }
    return 0;
}



// 0x4863c0: the first line of text into line (at most size - 1
// characters); *next is the start of the next line. The count of the
// characters that were read (with the end of the line), -2 at the end of
// the text, -1 for bad arguments.
// The loop is `while (1)` with each test as a break: then VC6 does not
// rotate it, as in retail.
int ReadTextLine(char *text, char **next, char *line, int size)
{
    char *p;
    int n;
    char c;

    if (!text)
        return -1;
    if (!line)
        return -1;
    if (size < 1)
        return -1;
    p = text;
    if (!*p) {
        if (next)
            *next = text;
        return -2;
    }
    n = 0;
    while (1) {
        if (size <= 1)
            break;
        c = *p;
        if (!c)
            break;
        if (c == '\n') {
            n++;
            break;
        }
        if (c == '\r') {
            n++;
            if (p[1] == '\n')
                n++;
            break;
        }
        *line++ = c;
        p++;
        n++;
        size--;
    }
    *line = 0;
    if (next)
        *next = text + n;
    return n;
}

// 0x486450: the words of text (separated by white space; a text in quotes
// is one word) into out, with a pointer to each in words. The count of
// the words.
int SplitWords(char *text, char *out, char **words)
{
    int inword;
    int quote;
    int n;
    char c;

    inword = 0;
    if (!text)
        return 0;
    if (!out)
        return 0;
    if (!words)
        return 0;
    quote = 0;
    n = 0;
    if (*text) {
        do {
            if (!isspace(*text) || quote) {
                if (!inword) {
                    n++;
                    *words++ = out;
                    inword = 1;
                }
                c = *text;
                if (c == '"')
                    quote = !quote;
                else if (c == '\\')
                    *out++ = c;
                else
                    *out++ = c;
            } else if (inword) {
                *out++ = 0;
                inword = 0;
            }
        } while (*++text);
        if (inword)
            *out = 0;
    }
    return n;
}

// 0x486500: a new empty list.
NAMELIST *NameListNew2(void)
{
    NAMELIST *list;

    list = (NAMELIST *)malloc(sizeof(NAMELIST));
    if (!list)
        return 0;
    memset(list, 0, sizeof(NAMELIST));
    list->head = 0;
    list->tail = 0;
    list->count = 0;
    return list;
}

// 0x486530: free the list *plist and its nodes (NameValueRemove is
// inlined).
void NameListFree(NAMELIST **plist)
{
    NAMEVALUE *node;

    if (*plist) {
        node = (*plist)->head;
        while (node) {
            NameValueRemove(&node);
            node = (*plist)->head;
        }
        free(*plist);
        *plist = 0;
    }
}

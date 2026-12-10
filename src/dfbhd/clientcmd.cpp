// clientcmd.cpp -- the console commands of the network client: the
// commands that the server answers (WHOIS, the units, SERVER,
// GETPLAYERLIST), the ban list of a NovaWorld game and the debug switches.
// Reconstructed for dfsrc from dfbhd.exe (0x427100..0x427a30); the
// twenty-second object of the link. The name of the file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "client.h"

extern "C" {
int SplitArgs(char *text, char *buf, char **argv);           // 0x431b70
int SameWord(char *a, char *b);                              // 0x431c10
void Report(char *text, int color, int unknown);             // 0x462eb0
void StrCopy(char *dst, char *src, int size);                // 0x446ed0
int isspace(int c);                                          // 0x5c32ca
void *NameValueFind(void *list, char *pcid);                       // 0x486340
int NameValueAdd(void *list, char *pcid, char *name);              // 0x4861c0
void NameValueRemove(void **ban);                                  // 0x4862e0
int LoadGame(void);                                     // 0x43c370
int ClientCommand(char *cmd);
void SendUnknown30(void);
void Unknown427a10(void);
}

#define g_ClientDebugMsgs (g_ClientState.show)               // 0x71f19c
extern char g_7c7236;                                        // 0x7c7236
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_9f218c;                                         // 0x9f218c
extern int g_Replay;                                         // 0x9f2190
extern int g_DirtyLevel;                                     // 0x9f221c
extern int g_DirtyMode;                                      // 0x9f2220, 0: PRE, 1: POST
extern int g_ReportColor;                                    // 0x9f3660
extern int g_GameState;                                      // 0x9f3704
struct BANLIST;
// The ban list (serverini.cpp's list of names: only the method this file calls).
struct NAMELIST {
    int Save(char *file);                       // 0x4868e0 (serverini.cpp)
};
extern struct BANLIST *g_BanList;                                    // 0x9ed5d4
extern int g_7fab10;                                         // 0x7fab10

// Writes the text s (an empty text if s is 0) into the size bytes of buf.
inline int BuildText(char *buf, int size, char *s)
{
    char *p = buf;

    if (size > 0) {
        if (s)
            StrCopy(p, s, size);
        else
            *p = 0;
        p += strlen(p) + 1;
    }
    return p - buf;
}

// Sends the text of a command to the server.
inline void SendText(char *s)
{
    g_Msg.len = BuildText(g_Msg.data, 0x400, s);
    g_Net.Send(0x24, 1, -1, g_Msg.data, g_Msg.len);
}

// 0x427100: a command of the console. 0: not a command of the client.
// near: retail does not merge the tails of the sprintf calls of a
// literal text (ours jump to one copy); the rest is the same.
// Wave 6: retail merges only the tails of the calls with a number
// argument (0x427417: `push %edi; push $text; jmp`), each call with only
// a literal text has its full copy and its own return (0x4273b5). Tried:
// an inline function with its own buffer for the 8 literal lines (2119
// bytes; no merge of them, but the frame is 0xd00, retail's 0xb00, and
// the tails of the number calls are not merged then), the same inline
// function with the buffer as a parameter (2028 bytes, other merges).
// In retail each literal line has `lea text; push $literal; push reg`
// (0x4274a2), with other scratch registers in each block (eax, ecx, edx
// at 0x4274a2; edx, eax, ecx at 0x42760c): the tails are thus not equal.
// The calls with a number have `push n; push $format; lea text; push`
// and the same registers. Ours has `push $literal; lea; push` in the
// one copy that stays. Not tried: other types for the literal lines (a
// type difference of a store keeps equal blocks apart in hudmisc.cpp
// FlagColor), a local pointer to the buffer.
int ClientCommand(char *cmd)
{
    char *p = cmd;
    int argc;
    int n;
    PLAYER *pl;
    void *ban;
    char buf[0x800];
    char text[0x200];
    char *argv[0x40];

    if (!cmd)
        return 0;
    argc = SplitArgs(cmd, buf, argv);
    if (argc < 1)
        return 0;
    if (SameWord(argv[0], "WHOIS")) {
        SendText(cmd);
        return 1;
    }
    if (SameWord(argv[0], "CLIENTDEBUGMESSAGELIST")) {
        g_ClientDebugMsgs = g_ClientDebugMsgs == 0;
        if (g_ClientDebugMsgs)
            Report("CLIENTDEBUGMESSAGELIST:  Enabled", g_ReportColor, 0x3a2);
        else
            Report("CLIENTDEBUGMESSAGELIST:  Disabled", g_ReportColor, 0x3a2);
        return 1;
    }
    if (SameWord(argv[0], "UNITHELP") || SameWord(argv[0], "SHOWUNIT")
        || SameWord(argv[0], "SHOWUNITS") || SameWord(argv[0], "CREATEUNIT")
        || SameWord(argv[0], "JOINUNIT") || SameWord(argv[0], "LEAVEUNIT")
        || SameWord(argv[0], "GRANTUNITENTRY") || SameWord(argv[0], "DISBANUNIT")
        || SameWord(argv[0], "UNITCHAT")) {
        SendText(cmd);
        return 1;
    }
    if (SameWord(argv[0], "DIRTYUPSTREAM")) {
        if (argc < 2) {
            sprintf(text, "Usage:  DIRTYUPSTREAM [ PRE | POST | 0....5 ]");
            Report(text, g_ReportColor, 0x3a2);
            return 1;
        }
        if (SameWord(argv[1], "PRE")) {
            sprintf(text, "DIRTYUPSTREAM set to PRE mode");
            Report(text, g_ReportColor, 0x3a2);
            g_DirtyMode = 0;
            return 1;
        }
        if (SameWord(argv[1], "POST")) {
            sprintf(text, "DIRTYUPSTREAM set to POST mode");
            Report(text, g_ReportColor, 0x3a2);
            g_DirtyMode = 1;
            return 1;
        }
        g_DirtyLevel = atol(argv[1]);
        if (g_DirtyLevel < 0)
            g_DirtyLevel = 0;
        if (g_DirtyLevel > 5)
            g_DirtyLevel = 5;
        if (g_DirtyLevel)
            sprintf(text, "DIRTYUPSTREAM set to %ld", g_DirtyLevel);
        else
            sprintf(text, "DIRTYUPSTREAM turned off");
        Report(text, g_ReportColor, 0x3a2);
        return 1;
    }
    if (SameWord(argv[0], "BAN")) {
        if (g_Multiplayer && g_9f218c == 1) {
            if (g_Replay) {
                SendText(cmd);
                return 1;
            }
            if (argc < 2) {
                sprintf(text, "Usage:  BAN <player number>");
                Report(text, g_ReportColor, 0x3a2);
                return 1;
            }
            n = atol(argv[1]);
            pl = GetPlayer(g_PlayerList, n);
            if (pl && pl->used) {
                if (!*pl->text1c) {
                    sprintf(text, "Player #%ld's PCID is not known.", n);
                    Report(text, g_ReportColor, 0x3a2);
                    return 1;
                }
                if (NameValueFind(g_BanList, pl->text1c)) {
                    sprintf(text, "Player #%ld \"%s\" already in ban list.", n, pl->name);
                    Report(text, g_ReportColor, 0x3a2);
                    return 1;
                }
                if (NameValueAdd(g_BanList, pl->text1c, pl->name))
                    ((NAMELIST *)g_BanList)->Save("banlist.txt");
                sprintf(text, "Added player #%ld \"%s\" to ban list.", n, pl->name);
                Report(text, g_ReportColor, 0x3a2);
                return 1;
            }
            sprintf(text, "Player #%ld not found.", n);
            Report(text, g_ReportColor, 0x3a2);
            return 1;
        }
        sprintf(text, "BAN only works in novaworld multiplayer games.");
        Report(text, g_ReportColor, 0x3a2);
        return 1;
    }
    if (SameWord(argv[0], "UNBAN")) {
        if (g_Multiplayer && g_9f218c == 1) {
            if (g_Replay) {
                SendText(cmd);
                return 1;
            }
            if (argc < 2) {
                sprintf(text, "Usage:  UNBAN <player number>");
                Report(text, g_ReportColor, 0x3a2);
                return 1;
            }
            n = atol(argv[1]);
            pl = GetPlayer(g_PlayerList, n);
            if (!pl || !pl->used) {
                sprintf(text, "Player #%ld not found.", n);
                Report(text, g_ReportColor, 0x3a2);
                return 1;
            }
            if (!*pl->text1c) {
                sprintf(text, "Player #%ld's PCID is not known.", n);
                Report(text, g_ReportColor, 0x3a2);
                return 1;
            }
            ban = NameValueFind(g_BanList, pl->text1c);
            if (ban) {
                if (g_BanList) {
                    NameValueRemove(&ban);
                    ((NAMELIST *)g_BanList)->Save("banlist.txt");
                }
                sprintf(text, "Removed player #%ld \"%s\" from ban list.", n, pl->name);
                Report(text, g_ReportColor, 0x3a2);
                return 1;
            }
            sprintf(text, "Player #%ld \"%s\" is not in the ban list.", n, pl->name);
            Report(text, g_ReportColor, 0x3a2);
            return 1;
        }
        sprintf(text, "UNBAN only works in novaworld multiplayer games.");
        Report(text, g_ReportColor, 0x3a2);
        return 1;
    }
    if (SameWord(argv[0], "SERVER")) {
        while (isspace(*p) && *p)
            p++;
        while (!isspace(*p) && *p)
            p++;
        while (isspace(*p) && *p)
            p++;
        SendText(p);
        return 1;
    }
    if (SameWord(argv[0], "GETPLAYERLIST")) {
        g_7c7236 = 0;
        p = g_Msg.data;
        *p++ = 0;
        *p++ = 0x37;
        SendMsgEnd(0x22, p);
        SendEmptyMsg(0x23);
        return 1;
    }
    return 0;
}

// 0x4279e0
void SendUnknown30(void)
{
    g_Msg.len = 0;
    g_Net.Send(0x30, 1, 0x50, g_Msg.data, 0);
}

// 0x427a10
void Unknown427a10(void)
{
    if (!LoadGame())
        g_GameState = 4;
    g_7fab10 = 0;
}

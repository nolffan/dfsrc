// score.cpp -- the score of the game: the statistics of each player,
// the fields of the score file (score.ini, "// NovaLogic Score INI
// file"), the teams.
// Reconstructed for dfsrc from dfbhd.exe (0x4bf500..0x4c2780). The name
// of the file is ours.

#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <string.h>
#include "object.h"
#include "game.h"
#include "stats.h"

// A pair of the score (a team and its value).
struct SCOREPAIR {
    int team;
    int value;
};

// The score of the game from the server (0x12c bytes, g_Score at
// 0xa033c8).
struct CSCORE {
    int used;                                   // +0x00
    char name[32];                              // +0x04
    char mission[64];                           // +0x24
    int unknown64;                              // +0x64
    int unknown68;                              // +0x68
    int time;                                   // +0x6c
    int start;                                  // +0x70, GetTickCount
    int values[29];                             // +0x74
    int count;                                  // +0xe8
    SCOREPAIR pairs[8];                         // +0xec

    CSCORE() { memset(this, 0, sizeof(*this)); }
    ~CSCORE() { Reset(); }
    void Make(void);
    void AddPair(int team, int value)
    {
        if (value > 0 && count < 8) {
            int i = count++;

            pairs[i].team = team;
            pairs[i].value = value;
        }
    }
    void Reset(void);
    int Value(int i);
    int Time(void);
    SCOREPAIR *Pair(int i);
    int Build(char *buf, int size, int *len);
    void Read(char *data, int size);
};

// The statistics of a player (0x98 bytes).
struct PLAYERSTATS {
    int stat[0x25];                             // +0x00, by event 1..27
    int dirty;                                  // +0x94

    void Clear(void);
    int Get(int what, int def);
    int Event(int event, int value);
};

// A field of the score file (8 bytes).
struct SCOREFIELD {
    int id;
    char kind;
};

// The score of a game type (0x14c bytes, nine of them): the fields of
// its line of the score file and its values.
struct SCORETEAM {
    int unknown00;                              // +0x00
    char name[0x10];                            // +0x04, GAMETYPE
    int count;                                  // +0x14
    SCOREFIELD fields[24];                      // +0x18
    int values[29];                             // +0xd8

    int Save(char *name);
};

// A value of the score file ("VAR"; 0x0c bytes).
struct SCOREVAR {
    int index;                                  // in SCORETEAM.values
    char *name;
    int sniper;                                 // 1: the sniper skill values
};

extern "C" {
void StrCopy(char *dst, char *src, int size);                // 0x446ed0
int OpenLog(char *name, int *file, int mode);                // 0x432950 (netmsg.cpp)
void WriteLogLine(int file, char *text);                     // 0x4329d0 (netmsg.cpp)
void CloseLog(int file);                                     // 0x432a10 (netmsg.cpp)
IDNAME *FindIdName(IDNAME *list, int id);                    // 0x4bd0a0 (gameloop.cpp)
extern char g_NoText[];                                      // 0x71e014 (clientmsg.cpp)
SCOREFIELD *AddScoreField(SCORETEAM *line, int id, char kind);
SCORETEAM *ScoreTeam(SCORETEAM *score, int team);
SCORETEAM *LoadScoreFile(void);                              // 0x4c00d0
int ReadLine(char *src, char **next, char *dst, int size);
int LoadScore(void);
void FreeScore(void);
void GetScoreFields(void);
int ScoreValue(int unused, int i);
}

// The values of the score file (.data 0x641718).
SCOREVAR g_ScoreVars[29] = {
    { 0, "CAPTUREDFLAG", 0 },
    { 1, "SAVEDFLAG", 0 },
    { 2, "DESTROYEDTARGET", 0 },
    { 3, "DIED", 0 },
    { 4, "SUICIDE", 0 },
    { 5, "FRATRICIDE", 0 },
    { 6, "ENEMYKILL", 0 },
    { 7, "INTHEZONEBONUS", 0 },
    { 8, "ZONEQUANTUM", 0 },
    { 9, "SHOTFIRED", 0 },
    { 10, "MEDICSAVE", 0 },
    { 11, "REVIVE", 0 },
    { 12, "PSPATTEMPT", 0 },
    { 13, "PSPTAKEOVER", 0 },
    { 14, "FLAGCARRIERKILLBONUS", 0 },
    { 15, "DOUBLEKILLBONUS", 0 },
    { 16, "HEADSHOTKILLBONUS", 0 },
    { 17, "KNIFEKILLBONUS", 0 },
    { 18, "THEMINZONEKILLBONUS", 0 },
    { 19, "MEINZONEKILLBONUS", 0 },
    { 20, "THEMINMYZONEKILLBONUS", 0 },
    { 21, "MEINMYZONEKILLBONUS", 0 },
    { 22, "THEMINTHEIRZONEKILLBONUS", 0 },
    { 23, "MEINTHEIRZONEKILLBONUS", 0 },
    { 24, "SNIPERSKILLKILLBONUSMIN", 1 },
    { 25, "SNIPERSKILLKILLBONUSMAX", 1 },
    { 26, "SNIPERSKILLKILLDISTANCEMIN", 1 },
    { 27, "SNIPERSKILLKILLDISTANCEMAX", 1 },
    { 28, "SNIPERENEMYKILLBONUS", 0 },
};

// The fields of the score file (.data 0x641880; -1 ends it).
IDNAME g_ScoreFieldNames[32] = {
    { 0, "NONE" },
    { 1, "NUMSUICIDES" },
    { 2, "NUMFRIENDLYKILLS" },
    { 3, "NUMENEMYKILLS" },
    { 4, "NUMDEATHS" },
    { 5, "NUMSECONDSINZONE" },
    { 6, "NUMFLAGSCAPTURED" },
    { 7, "NUMFLAGSSAVED" },
    { 8, "NUMTARGETSDESTROYED" },
    { 9, "NUMSHOTSFIRED" },
    { 10, "NUMMEDICSAVES" },
    { 11, "NUMREVIVES" },
    { 12, "NUMPSPATTEMPTS" },
    { 13, "NUMPSPTAKEOVERS" },
    { 14, "NUMFLAGCARRIERKILLS" },
    { 15, "NUMDOUBLEKILLS" },
    { 16, "NUMHEADSHOTKILLS" },
    { 17, "NUMKNIFEKILLS" },
    { 18, "NUMTHEMINZONEKILLS" },
    { 19, "EXPERIENCEPOINTS" },
    { 20, "ITEMPOINTS" },
    { 21, "NUMSHOTSPERKILL" },
    { 22, "NUMMEINZONEKILLS" },
    { 23, "NUMTHEMINMYZONEKILLS" },
    { 24, "NUMMEINMYZONEKILLS" },
    { 25, "NUMTHEMINTHEIRZONEKILLS" },
    { 26, "NUMMEINTHEIRZONEKILLS" },
    { 27, "NUMSNIPERSKILLKILLS" },
    { 28, "NUMTHEMINFLAGZONEKILLS" },
    { 29, "NUMMEINFLAGZONEKILLS" },
    { 30, "NUMSNIPERENEMYKILLS" },
    { -1, 0 },
};

char *g_ScoreSep = "//---------------------------------------------------"; // 0x641980

extern "C" { CSCORE g_Score; }                                              // 0xa033c8
SCORETEAM *g_ScoreData;                                      // 0xa034f4

// The writes of a message (as client.h's): each value only if it fits
// before end; p moves past it.
inline void ScPutInt(char *&p, char *end, int v)
{
    p += sizeof(int);
    if (p < end)
        ((int *)p)[-1] = v;
}

inline void ScPutChar(char *&p, char *end, char c)
{
    if (++p < end)
        p[-1] = c;
}

inline void ScPutText(char *&p, char *end, char *s)
{
    int n = end - p;

    if (n > 0) {
        if (s)
            StrCopy(p, s, n);
        else
            *p = 0;
        p += strlen(p) + 1;
    }
}

extern int g_GameType;                                       // 0x9f21a4
struct SERVER;
extern SERVER *g_Server;                                     // 0x9ed600 (server.h)
extern int g_Multiplayer;                                    // 0x9f2188
extern int g_Replay;                                         // 0x9f2190
extern int g_9f21ac;                                         // 0x9f21ac (links.cpp)
extern int g_9f21b4;                                         // 0x9f21b4 (links.cpp)
extern int g_9f21b8;                                         // 0x9f21b8 (links.cpp)
extern int g_9ddca4;                                         // 0x9ddca4 (srvgame.cpp)
extern int g_9ddca8;                                         // 0x9ddca8 (srvgame.cpp)
extern int g_9ddcac;                                         // 0x9ddcac (srvgame.cpp)
extern int g_9ddcb0;                                         // 0x9ddcb0 (srvgame.cpp)
extern unsigned long g_9dda4c;                               // 0x9dda4c: the start of the game (GetTickCount)
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698 (trigger.h)
#define g_MissionFile ((char *)&g_MapHeader + 0x4)           // 0x71569c
struct OPTIONS;
extern OPTIONS g_Options;                                    // 0xa341b8 (menus.cpp)
#define g_OptGameName ((char *)&g_Options + 0x25f)           // 0xa34417, OPTIONS.game_name
#define g_OptMaxPlayers (*(int *)((char *)&g_Options + 0x2c8)) // 0xa34480, OPTIONS.maxplayers
#define g_ScoreFields ((SCOREFIELD *)g_GameStats.cols)       // 0x9f72f0 (stats.h)

// 0x4bf540
void PLAYERSTATS::Clear(void)
{
    memset(this, 0, sizeof(*this));
}

// 0x4bf550: a value of the statistics for the score.
int PLAYERSTATS::Get(int what, int def)
{
    switch (what) {
    case 2:
        return stat[26];
    case 0:
    case 1:
        return stat[2];
    case 3:
    case 4:
        return def;
    case 5:
    case 6:
        return stat[9];
    case 7:
    case 8:
    case 9:
        return stat[7];
    }
    return 0;
}

// near: VC6 merges the tails "dirty = 1; return 0" of the cases 25 and
// 26 with the next case (retail keeps them).
// 0x4bf5c0: counts an event (1..27) of the player; -1 for an unknown
// event.
int PLAYERSTATS::Event(int event, int value)
{
    int old;

    switch (event) {
    case 1:
        stat[0]++;
        dirty = 1;
        return 0;
    case 2:
        stat[1]++;
        dirty = 1;
        return 0;
    case 3:
        stat[2]++;
        dirty = 1;
        return 0;
    case 4:
        stat[3]++;
        dirty = 1;
        return 0;
    case 5:
        stat[4]++;
        stat[6] += value;
        dirty = 1;
        return 0;
    case 6:
        stat[7]++;
        dirty = 1;
        return 0;
    case 7:
        stat[8]++;
        dirty = 1;
        return 0;
    case 8:
        stat[9]++;
        dirty = 1;
        return 0;
    case 9:
        stat[10]++;
        dirty = 1;
        return 0;
    case 10:
        stat[11]++;
        dirty = 1;
        return 0;
    case 11:
        stat[12]++;
        dirty = 1;
        return 0;
    case 12:
        stat[13]++;
        dirty = 1;
        return 0;
    case 13:
        stat[14]++;
        dirty = 1;
        return 0;
    case 14:
        stat[15]++;
        dirty = 1;
        return 0;
    case 16:
        stat[17]++;
        dirty = 1;
        return 0;
    case 17:
        stat[18]++;
        dirty = 1;
        return 0;
    case 18:
        stat[19]++;
        dirty = 1;
        return 0;
    case 19:
        stat[20]++;
        dirty = 1;
        return 0;
    case 20:
        stat[21]++;
        dirty = 1;
        return 0;
    case 21:
        stat[22]++;
        dirty = 1;
        return 0;
    case 22:
        stat[23]++;
        dirty = 1;
        return 0;
    case 23:
        stat[24]++;
        dirty = 1;
        return 0;
    case 24:
        stat[25]++;
        dirty = 1;
        return 0;
    case 25:
        old = stat[26];
        stat[26] += value;
        if (stat[26] == old)
            return 0;
        dirty = 1;
        return 0;
    case 26:
        old = stat[27];
        stat[27] += value;
        if (stat[27] < 0)
            stat[27] = 0;
        if (stat[27] == old)
            return 0;
        dirty = 1;
        return 0;
    case 27:
        stat[28]++;
        dirty = 1;
        return 0;
    }
    return -1;
}

// 0x4bf870: adds a field to a line of the score file (at most 24).
SCOREFIELD *AddScoreField(SCORETEAM *line, int id, char kind)
{
    SCOREFIELD *f;

    if (!line)
        return 0;
    if (line->count >= 24)
        return 0;
    f = &line->fields[line->count];
    f->id = id;
    f->kind = kind;
    line->count++;
    return f;
}

// 0x4bf8a0: the score of a game type (0..8).
SCORETEAM *ScoreTeam(SCORETEAM *score, int team)
{
    if (!score)
        return 0;
    if (team < 0)
        return 0;
    if (team > 8)
        return 0;
    return &score[team];
}

// near: registers (retail keeps dst and size in their own registers).
// The value i (0..28) of the score file.
inline SCOREVAR *ScoreVar(int i)
{
    if (i < 0 || i > 28)
        return 0;
    return &g_ScoreVars[i];
}

// 0x4bfe20: writes the score file: the fields that it can have, then the
// fields and the values of each game type. -1 when the file cannot be
// opened.
// near: retail takes the name of the game type from the pointer to the
// fields (same size, one block).
int SCORETEAM::Save(char *name)
{
    int file;
    int i, j, k;
    IDNAME *n;
    SCOREVAR *v;
    SCORETEAM *t;
    SCOREFIELD *f;
    char text[0x200];

    if (!name)
        return -1;
    DeleteFileA(name);
    if (OpenLog(name, &file, 2) < 0)
        return -1;
    WriteLogLine(file, g_ScoreSep);
    WriteLogLine(file, "// NovaLogic Score INI file");
    WriteLogLine(file, g_ScoreSep);
    WriteLogLine(file, g_NoText);
    sprintf(text, "VERSION %ld", 20);
    WriteLogLine(file, text);
    sprintf(text, "VERSION2 %ld", 1);
    WriteLogLine(file, text);
    WriteLogLine(file, g_NoText);
    for (i = 0; i <= 30; i++)
        if (i && (n = FindIdName(g_ScoreFieldNames, i)) != 0) {
            sprintf(text, "// FIELD \"%s\"", n->name);
            WriteLogLine(file, text);
        }
    WriteLogLine(file, g_NoText);
    for (j = 0; j <= 8; j++) {
        t = ScoreTeam(this, j);
        if (!t)
            continue;
        f = t->fields;
        WriteLogLine(file, g_NoText);
        WriteLogLine(file, g_NoText);
        sprintf(text, "GAMETYPE \"%s\"", t->name);
        WriteLogLine(file, text);
        WriteLogLine(file, g_NoText);
        for (k = 0; k < t->count; k++, f++) {
            n = FindIdName(g_ScoreFieldNames, f->id);
            if (n) {
                sprintf(text, "FIELD \"%s\" %ld", n->name, (unsigned char)f->kind);
                WriteLogLine(file, text);
            }
        }
        WriteLogLine(file, g_NoText);
        for (i = 0; i <= 28; i++) {
            v = ScoreVar(i);
            if (v) {
                sprintf(text, "VAR \"%s\" %ld", v->name, t->values[v->index]);
                WriteLogLine(file, text);
            }
        }
    }
    CloseLog(file);
    return 0;
}

// 0x4c20a0: copies a line of text (to the end of the line, at most size
// - 1 characters) and gives the start of the next line; -2 at the end of
// the text, -1 for bad arguments.
int ReadLine(char *src, char **next, char *dst, int size)
{
    char *p;
    int n;
    char c;

    if (!src)
        return -1;
    if (!dst)
        return -1;
    if (size < 1)
        return -1;
    p = src;
    if (!*src) {
        if (next)
            *next = src;
        return -2;
    }
    for (n = 0; size > 1; n++, size--) {
        c = *p;
        if (!c || c == '\n')
            break;
        if (c == '\r') {
            if (p[1] == '\n')
                n++;
            break;
        }
        *dst++ = c;
        p++;
    }
    *dst = 0;
    if (next)
        *next = src + n + 1;
    return n;
}

// 0x4c2130: loads the score file; -1 when it cannot.
int LoadScore(void)
{
    FreeScore();
    g_ScoreData = LoadScoreFile();
    return (g_ScoreData != 0) - 1;
}

// 0x4c2170
void FreeScore(void)
{
    if (g_ScoreData) {
        free(g_ScoreData);
        g_ScoreData = 0;
    }
}

// 0x4c2190: the fields of the score of the game type.
void GetScoreFields(void)
{
    SCORETEAM *t;
    int i;

    g_GameStats.numcols = 0;
    t = ScoreTeam(g_ScoreData, g_GameType);
    if (!t)
        return;
    g_GameStats.numcols = t->count;
    for (i = 0; i < t->count; i++) {
        g_ScoreFields[i].id = t->fields[i].id;
        g_ScoreFields[i].kind = t->fields[i].kind;
    }
}

// 0x4c2200: the value i (0..28) of the score of the game type.
int ScoreValue(int unused, int i)
{
    SCORETEAM *t;

    if (i < 0)
        return 0;
    if (i > 28)
        return 0;
    t = ScoreTeam(g_ScoreData, g_GameType);
    if (!t)
        return 0;
    return t->values[i];
}

// 0x4c2250: the score of the game that ends (in a game that the server
// records): the name, the mission, the time, the values of the game type
// and the scores of the sides. The loop over the players of the server
// has no effect (a local that is not used).
// near: registers and the order of the loads (572 against 560 bytes).
void CSCORE::Make(void)
{
    volatile char used2;
    int i, n, v;
    char *p;
    SCORETEAM *t;

    memset(this, 0, sizeof(*this));
    used = 0;
    if (!g_Replay)
        return;
    if (g_Server) {
        n = *(int *)g_Server;
        p = *(char **)((char *)g_Server + 4);
        for (i = 0; i < n; i++)
            used2 = p[i * 0xaf33c + 0x68c4];
    }
    StrCopy(name, g_OptGameName, sizeof(name));
    StrCopy(mission, g_MissionFile, sizeof(mission));
    unknown64 = g_GameType;
    unknown68 = g_OptMaxPlayers;
    time = GetTickCount() - g_9dda4c;
    t = ScoreTeam(g_ScoreData, g_GameType);
    if (t)
        for (i = 0; i < 29; i++)
            values[i] = t->values[i];
    count = 0;
    switch (g_GameType) {
    case 0:
    case 1:
        count = 1;
        pairs[0].team = 1;
        pairs[0].value = g_9f21ac;
        break;
    case 3:
    case 4:
        count = 1;
        pairs[0].team = 2;
        pairs[0].value = g_9f21b8;
        break;
    case 5:
    case 6:
        AddPair(3, g_9ddcb0);
        AddPair(4, g_9ddcac);
        break;
    case 7:
        AddPair(7, g_9ddca8);
        AddPair(6, g_9ddca4);
        break;
    case 8:
    case 9:
        count = 1;
        pairs[0].team = 5;
        pairs[0].value = g_9f21ac;
        break;
    }
    if (g_Multiplayer) {
        v = g_9f21b4;
        if (v && count < 8) {
            i = count++;
            pairs[i].team = 8;
            pairs[i].value = v;
        }
    }
    start = GetTickCount();
    used = 1;
}

// 0x4c24b0
void CSCORE::Reset(void)
{
    memset(this, 0, sizeof(*this));
    used = 0;
}

// 0x4c24d0
int CSCORE::Value(int i)
{
    if (!used)
        return 0;
    if (i < 0)
        return 0;
    if (i > 28)
        return 0;
    return values[i];
}

// 0x4c2500: the time of the game.
int CSCORE::Time(void)
{
    if (!used)
        return 0;
    return GetTickCount() + (time - start);
}

// 0x4c2520
SCOREPAIR *CSCORE::Pair(int i)
{
    if (i < 0)
        return 0;
    if (i >= count)
        return 0;
    return &pairs[i];
}

// Copies the string at src into dst (when there is one); returns the
// next string.
inline char *ReadString(char *dst, char *src, int size)
{
    int n;

    n = strlen(src);
    if (dst)
        StrCopy(dst, src, size);
    return src + n + 1;
}

// 0x4c2550: the score as a message of the server (CSCORE::Read reads
// it); -1 when there is no score. *len is its length.
// Retail bug: it writes count + 1 pairs (i <= count); the reader reads
// count of them.
int CSCORE::Build(char *buf, int size, int *len)
{
    char *end;
    char *p;
    int i;

    if (!used)
        return -1;
    end = buf + size;
    p = buf;
    ScPutText(p, end, name);
    ScPutText(p, end, mission);
    ScPutChar(p, end, (char)unknown64);
    ScPutChar(p, end, (char)unknown68);
    ScPutInt(p, end, time);
    for (i = 0; i < 29; i++)
        ScPutInt(p, end, values[i]);
    ScPutChar(p, end, (char)count);
    for (i = 0; i <= count; i++) {
        ScPutChar(p, end, (char)pairs[i].team);
        ScPutInt(p, end, pairs[i].value);
    }
    if (len)
        *len = p - buf;
    return 0;
}

// near: the order of the pointer increments of the reads.
// 0x4c2680: reads the score from a message of the server.
void CSCORE::Read(char *data, int size)
{
    int i;
    int n;
    int team;
    int value;

    Reset();
    data = ReadString(name, data, sizeof(name));
    data = ReadString(mission, data, sizeof(mission));
    unknown64 = (unsigned char)*data++;
    unknown68 = (unsigned char)*data++;
    time = *(int *)data;
    data += 4;
    for (i = 0; i < 29; i++) {
        values[i] = *(int *)data;
        data += 4;
    }
    count = 0;
    n = (unsigned char)*data++;
    for (; n > 0; n--) {
        team = (unsigned char)*data++;
        value = *(int *)data;
        data += 4;
        if (count < 8 && team >= 0 && team <= 8) {
            pairs[count].team = team;
            pairs[count].value = value;
            count++;
        }
    }
    start = GetTickCount();
    used = 1;
}

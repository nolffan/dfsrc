// score.cpp -- the score of the game: the statistics of each player,
// the fields of the score file (score.ini, "// NovaLogic Score INI
// file"), the teams.
// Reconstructed for dfsrc from dfbhd.exe (0x4bf500..0x4c2780). The name
// of the file is ours.

#include <ctype.h>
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

    int Load(char *name);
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
int IsFile(char *name);                                      // 0x4328e0 (netmsg.cpp)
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
// near (576 of 576 bytes): case 25 compares with cmp %edx,%eax, retail
// cmp %eax,%edx. stat[26] != old gives retail's operands, but then VC6
// joins the tail of case 25 to the tail of case 26 (16 bytes less).
// Tried: == with break, a sum local, an else break, a dead ScoreTrace.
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
        if (old != stat[26]) {
            dirty = 1;
            return 0;
        }
        break;
    case 26:
        old = stat[27];
        stat[27] += value;
        if (stat[27] < 0)
            stat[27] = 0;
        if (stat[27] != old) {
            dirty = 1;
            return 0;
        }
        break;
    case 27:
        stat[28]++;
        dirty = 1;
        break;
    default:
        return -1;
    }
    return 0;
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

extern "C" {
int SplitWords(char *text, char *out, char **words);         // 0x486450 (novaworld.cpp)
int SameWord(char *a, char *b);                              // 0x431c10
IDNAME *FindNameId(IDNAME *list, char *name);                // 0x4bd0d0 (gameloop.cpp)
}

// Are a and b the same text (without case)?
inline int SameText(char *a, char *b)
{
    if (*a) {
        do {
            if (!*b)
                break;
            if (toupper(*b) != toupper(*a))
                break;
            b++;
        } while (*++a);
        if (*a)
            return 0;
    }
    return !*b;
}

// 0x4bf8d0: loads the score file name: its version (20), then the fields
// and the values of each game type (the sniper values only when VERSION2
// is 1; else the file is written again). An old file is written again
// with the defaults. It always returns -1.
// near: written from the disassembly, not compared in detail.
int SCORETEAM::Load(char *name)
{
    char *buf;
    char *p;
    SCORETEAM *team;
    SCORETEAM *t;
    SCOREVAR *v;
    IDNAME *f;
    int file;
    int size;
    int n;
    int i;
    int version, version2;
    int sniper;
    int first;
    int resave;
    char kind;
    char *words[64];
    char line[0x800];
    char out[0x1000];
    char msg[0x200];

    resave = 0;
    if (!name || OpenLog(name, &file, 1) < 0)
        return -1;
    size = _llseek(file, 0, 2);
    if (size == -1) {
        CloseLog(file);
        return size;
    }
    if (_llseek(file, 0, 0) < 0) {
        CloseLog(file);
        return -1;
    }
    buf = (char *)malloc(size + 1);
    if (!buf) {
        CloseLog(file);
        return -1;
    }
    memset(buf, 0, size + 1);
    n = _hread(file, buf, size);
    if (n == -1) {
        GetLastError();
        FormatMessage(0x1200, 0, GetLastError(), 0x400, msg, 0x200, 0);
        free(buf);
        CloseLog(file);
        return -1;
    }
    if (n != size) {
        free(buf);
        CloseLog(file);
        return -1;
    }
    CloseLog(file);
    p = buf;
    version = 0;
    version2 = 0;
    while (ReadLine(p, &p, line, 0x800) >= 0) {
        if (line[0] == '/' || line[1] == '/')
            continue;
        n = SplitWords(line, out, words);
        if (n <= 0 || n <= 1)
            continue;
        if (SameWord(words[0], "VERSION"))
            version = atol(words[1]);
        else if (SameWord(words[0], "VERSION2"))
            version2 = atol(words[1]);
    }
    if (version != 20) {
        free(buf);
        Save("score.ini");
        return -1;
    }
    sniper = version2 == 1;
    p = buf;
    team = 0;
    first = 0;
    while (ReadLine(p, &p, line, 0x800) >= 0) {
        if (line[0] == '/' || line[1] == '/')
            continue;
        n = SplitWords(line, out, words);
        if (n <= 0)
            continue;
        if (n > 1 && SameWord(words[0], "GAMETYPE")) {
            if (this && words[1]) {
                t = this;
                for (i = 9; i > 0; i--, t++)
                    if (t->name && SameText(words[1], t->name)) {
                        team = t;
                        first = 0;
                        goto next;
                    }
            }
            team = 0;
            first = 0;
            continue;
        }
        if (n <= 2)
            continue;
        if (SameWord(words[0], "FIELD")) {
            if (team && (f = FindNameId(g_ScoreFieldNames, words[1])) != 0) {
                if (!first) {
                    first = 1;
                    team->count = 0;
                }
                kind = (char)atol(words[2]);
                if (team->count < 24) {
                    team->fields[team->count].kind = kind;
                    team->fields[team->count].id = f->id;
                    team->count++;
                }
            }
        } else if (SameWord(words[0], "VAR") && team) {
            for (v = g_ScoreVars; v->name; v++)
                if (v->name && words[1] && SameText(v->name, words[1]))
                    break;
            if (v->name && v) {
                if (v->sniper && !sniper)
                    resave = 1;
                else
                    team->values[v->index] = atol(words[2]);
            }
        }
next:;
    }
    free(buf);
    if (resave)
        Save(name);
    return -1;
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
        {
            short fail = -1;
            return fail;
        }
    {
    DeleteFileA(name);
    if (OpenLog(name, &file, 2) < 0)
        {
            int fail2 = -1;
            return fail2;
        }
    {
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
        f = t->fields;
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
    }
}

// 0x4c00d0: the default score of the nine game types (DM, TDM, COOP,
// TKOTH, KOTH, SD, AD, CTF, FB): their fields and their values; then
// the score file score.ini (SCORETEAM::Load) changes them.
// near: written from the disassembly (VC6 stops the inlining of
// AddScoreField and ScoreTeam in CTF), not compared in detail.
SCORETEAM *LoadScoreFile(void)
{
    SCORETEAM *score;
    SCORETEAM *t;

    score = (SCORETEAM *)malloc(9 * sizeof(SCORETEAM));
    if (!score)
        return 0;
    memset(score, 0, 9 * sizeof(SCORETEAM));
    t = ScoreTeam(score, 0);
    if (t) {
        strcpy(t->name, "DM");
        t->count = 0;
        AddScoreField(t, 19, 1);
        AddScoreField(t, 3, 1);
        AddScoreField(t, 4, 1);
        AddScoreField(t, 1, 0);
        AddScoreField(t, 16, 0);
        AddScoreField(t, 17, 0);
        AddScoreField(t, 27, 0);
        AddScoreField(t, 21, 1);
        t->values[0] = 0;
        t->values[1] = 0;
        t->values[2] = 0;
        t->values[3] = -2;
        t->values[4] = -2;
        t->values[5] = 0;
        t->values[6] = 5;
        t->values[7] = 0;
        t->values[8] = 5;
        t->values[9] = 0;
        t->values[10] = 0;
        t->values[11] = 0;
        t->values[12] = 0;
        t->values[13] = 0;
        t->values[14] = 0;
        t->values[15] = 10;
        t->values[16] = 5;
        t->values[17] = 5;
        t->values[18] = 0;
        t->values[19] = 0;
        t->values[20] = 0;
        t->values[21] = 0;
        t->values[22] = 0;
        t->values[23] = 0;
        t->values[24] = 0;
        t->values[25] = 20;
        t->values[26] = 100;
        t->values[27] = 900;
        t->values[28] = 5;
    }
    t = ScoreTeam(score, 1);
    if (t) {
        strcpy(t->name, "TDM");
        t->count = 0;
        AddScoreField(t, 19, 1);
        AddScoreField(t, 3, 1);
        AddScoreField(t, 2, 0);
        AddScoreField(t, 4, 1);
        AddScoreField(t, 1, 0);
        AddScoreField(t, 10, 1);
        AddScoreField(t, 11, 0);
        AddScoreField(t, 12, 0);
        AddScoreField(t, 13, 1);
        AddScoreField(t, 16, 0);
        AddScoreField(t, 17, 0);
        AddScoreField(t, 27, 0);
        AddScoreField(t, 21, 1);
        t->values[0] = 0;
        t->values[1] = 0;
        t->values[2] = 0;
        t->values[3] = -2;
        t->values[4] = -2;
        t->values[5] = -20;
        t->values[6] = 5;
        t->values[7] = 0;
        t->values[8] = 5;
        t->values[9] = 0;
        t->values[10] = 10;
        t->values[11] = 10;
        t->values[12] = 0;
        t->values[13] = 15;
        t->values[14] = 0;
        t->values[15] = 10;
        t->values[16] = 5;
        t->values[17] = 5;
        t->values[18] = 0;
        t->values[19] = 0;
        t->values[20] = 0;
        t->values[21] = 0;
        t->values[22] = 0;
        t->values[23] = 0;
        t->values[24] = 0;
        t->values[25] = 20;
        t->values[26] = 100;
        t->values[27] = 900;
        t->values[28] = 5;
    }
    t = ScoreTeam(score, 2);
    if (t) {
        strcpy(t->name, "COOP");
        t->count = 0;
        AddScoreField(t, 19, 1);
        AddScoreField(t, 3, 1);
        AddScoreField(t, 4, 1);
        AddScoreField(t, 21, 1);
        t->values[0] = 0;
        t->values[1] = 0;
        t->values[2] = 0;
        t->values[3] = -2;
        t->values[4] = -2;
        t->values[5] = -20;
        t->values[6] = 5;
        t->values[7] = 0;
        t->values[8] = 5;
        t->values[9] = 0;
        t->values[10] = 0;
        t->values[11] = 0;
        t->values[12] = 0;
        t->values[13] = 15;
        t->values[14] = 0;
        t->values[15] = 10;
        t->values[16] = 5;
        t->values[17] = 5;
        t->values[18] = 0;
        t->values[19] = 0;
        t->values[20] = 0;
        t->values[21] = 0;
        t->values[22] = 0;
        t->values[23] = 0;
        t->values[24] = 0;
        t->values[25] = 20;
        t->values[26] = 100;
        t->values[27] = 900;
        t->values[28] = 5;
    }
    t = ScoreTeam(score, 3);
    if (t) {
        strcpy(t->name, "TKOTH");
        t->count = 0;
        AddScoreField(t, 19, 1);
        AddScoreField(t, 5, 1);
        AddScoreField(t, 22, 1);
        AddScoreField(t, 18, 1);
        AddScoreField(t, 3, 1);
        AddScoreField(t, 2, 0);
        AddScoreField(t, 4, 1);
        AddScoreField(t, 1, 0);
        AddScoreField(t, 10, 1);
        AddScoreField(t, 11, 0);
        AddScoreField(t, 12, 0);
        AddScoreField(t, 13, 1);
        AddScoreField(t, 16, 0);
        AddScoreField(t, 17, 0);
        AddScoreField(t, 27, 0);
        AddScoreField(t, 21, 1);
        t->values[0] = 0;
        t->values[1] = 0;
        t->values[2] = 0;
        t->values[3] = -2;
        t->values[4] = -2;
        t->values[5] = -20;
        t->values[6] = 0;
        t->values[7] = 3;
        t->values[8] = 5;
        t->values[9] = 0;
        t->values[10] = 10;
        t->values[11] = 10;
        t->values[12] = 0;
        t->values[13] = 15;
        t->values[14] = 0;
        t->values[15] = 10;
        t->values[16] = 5;
        t->values[17] = 5;
        t->values[18] = 5;
        t->values[19] = 5;
        t->values[20] = 0;
        t->values[21] = 0;
        t->values[22] = 0;
        t->values[23] = 0;
        t->values[24] = 0;
        t->values[25] = 20;
        t->values[26] = 100;
        t->values[27] = 900;
        t->values[28] = 5;
    }
    t = ScoreTeam(score, 4);
    if (t) {
        strcpy(t->name, "KOTH");
        t->count = 0;
        AddScoreField(t, 19, 1);
        AddScoreField(t, 5, 1);
        AddScoreField(t, 22, 1);
        AddScoreField(t, 18, 1);
        AddScoreField(t, 3, 1);
        AddScoreField(t, 4, 1);
        AddScoreField(t, 1, 0);
        AddScoreField(t, 16, 0);
        AddScoreField(t, 17, 0);
        AddScoreField(t, 27, 0);
        AddScoreField(t, 21, 1);
        t->values[0] = 0;
        t->values[1] = 0;
        t->values[2] = 0;
        t->values[3] = -2;
        t->values[4] = -2;
        t->values[5] = 0;
        t->values[6] = 0;
        t->values[7] = 3;
        t->values[8] = 5;
        t->values[9] = 0;
        t->values[10] = 0;
        t->values[11] = 0;
        t->values[12] = 0;
        t->values[13] = 0;
        t->values[14] = 0;
        t->values[15] = 10;
        t->values[16] = 5;
        t->values[17] = 5;
        t->values[18] = 5;
        t->values[19] = 5;
        t->values[20] = 0;
        t->values[21] = 0;
        t->values[22] = 0;
        t->values[23] = 0;
        t->values[24] = 0;
        t->values[25] = 20;
        t->values[26] = 100;
        t->values[27] = 900;
        t->values[28] = 5;
    }
    t = ScoreTeam(score, 5);
    if (t) {
        strcpy(t->name, "SD");
        t->count = 0;
        AddScoreField(t, 19, 1);
        AddScoreField(t, 8, 1);
        AddScoreField(t, 3, 1);
        AddScoreField(t, 2, 0);
        AddScoreField(t, 4, 1);
        AddScoreField(t, 23, 1);
        AddScoreField(t, 1, 0);
        AddScoreField(t, 10, 1);
        AddScoreField(t, 11, 0);
        AddScoreField(t, 12, 0);
        AddScoreField(t, 13, 1);
        AddScoreField(t, 16, 0);
        AddScoreField(t, 17, 0);
        AddScoreField(t, 27, 0);
        AddScoreField(t, 21, 1);
        t->values[0] = 0;
        t->values[1] = 0;
        t->values[2] = 50;
        t->values[3] = -2;
        t->values[4] = -2;
        t->values[5] = -20;
        t->values[6] = 5;
        t->values[7] = 0;
        t->values[8] = 5;
        t->values[9] = 0;
        t->values[10] = 10;
        t->values[11] = 10;
        t->values[12] = 0;
        t->values[13] = 15;
        t->values[14] = 0;
        t->values[15] = 10;
        t->values[16] = 5;
        t->values[17] = 5;
        t->values[18] = 0;
        t->values[19] = 0;
        t->values[20] = 10;
        t->values[21] = 0;
        t->values[22] = 0;
        t->values[23] = 0;
        t->values[24] = 0;
        t->values[25] = 20;
        t->values[26] = 100;
        t->values[27] = 900;
        t->values[28] = 5;
    }
    t = ScoreTeam(score, 6);
    if (t) {
        strcpy(t->name, "AD");
        t->count = 0;
        AddScoreField(t, 19, 1);
        AddScoreField(t, 8, 1);
        AddScoreField(t, 3, 1);
        AddScoreField(t, 2, 0);
        AddScoreField(t, 23, 1);
        AddScoreField(t, 4, 1);
        AddScoreField(t, 1, 0);
        AddScoreField(t, 10, 1);
        AddScoreField(t, 11, 0);
        AddScoreField(t, 12, 0);
        AddScoreField(t, 13, 1);
        AddScoreField(t, 16, 0);
        AddScoreField(t, 17, 0);
        AddScoreField(t, 27, 0);
        AddScoreField(t, 21, 1);
        t->values[0] = 0;
        t->values[1] = 0;
        t->values[2] = 50;
        t->values[3] = -2;
        t->values[4] = -2;
        t->values[5] = -20;
        t->values[6] = 5;
        t->values[7] = 0;
        t->values[8] = 5;
        t->values[9] = 0;
        t->values[10] = 10;
        t->values[11] = 10;
        t->values[12] = 0;
        t->values[13] = 15;
        t->values[14] = 0;
        t->values[15] = 10;
        t->values[16] = 5;
        t->values[17] = 5;
        t->values[18] = 0;
        t->values[19] = 0;
        t->values[20] = 10;
        t->values[21] = 0;
        t->values[22] = 0;
        t->values[23] = 0;
        t->values[24] = 0;
        t->values[25] = 20;
        t->values[26] = 100;
        t->values[27] = 900;
        t->values[28] = 5;
    }
    t = ScoreTeam(score, 7);
    if (t) {
        strcpy(t->name, "CTF");
        t->count = 0;
        AddScoreField(t, 19, 1);
        AddScoreField(t, 6, 1);
        AddScoreField(t, 7, 1);
        AddScoreField(t, 14, 1);
        AddScoreField(t, 3, 1);
        AddScoreField(t, 2, 0);
        AddScoreField(t, 4, 1);
        AddScoreField(t, 1, 0);
        AddScoreField(t, 10, 1);
        AddScoreField(t, 11, 0);
        AddScoreField(t, 12, 0);
        AddScoreField(t, 13, 0);
        AddScoreField(t, 16, 0);
        AddScoreField(t, 17, 0);
        AddScoreField(t, 27, 0);
        AddScoreField(t, 21, 1);
        t->values[0] = 40;
        t->values[1] = 20;
        t->values[2] = 0;
        t->values[3] = -2;
        t->values[4] = -2;
        t->values[5] = -20;
        t->values[6] = 5;
        t->values[7] = 0;
        t->values[8] = 5;
        t->values[9] = 0;
        t->values[10] = 10;
        t->values[11] = 10;
        t->values[12] = 0;
        t->values[13] = 15;
        t->values[14] = 5;
        t->values[15] = 10;
        t->values[16] = 5;
        t->values[17] = 5;
        t->values[18] = 0;
        t->values[19] = 0;
        t->values[20] = 0;
        t->values[21] = 0;
        t->values[22] = 0;
        t->values[23] = 0;
        t->values[24] = 0;
        t->values[25] = 20;
        t->values[26] = 100;
        t->values[27] = 900;
        t->values[28] = 5;
    }
    t = ScoreTeam(score, 8);
    if (t) {
        strcpy(t->name, "FB");
        t->count = 0;
        AddScoreField(t, 19, 1);
        AddScoreField(t, 6, 1);
        AddScoreField(t, 14, 1);
        AddScoreField(t, 29, 1);
        AddScoreField(t, 28, 1);
        AddScoreField(t, 3, 1);
        AddScoreField(t, 2, 0);
        AddScoreField(t, 4, 1);
        AddScoreField(t, 1, 0);
        AddScoreField(t, 10, 1);
        AddScoreField(t, 11, 0);
        AddScoreField(t, 12, 0);
        AddScoreField(t, 13, 0);
        AddScoreField(t, 16, 0);
        AddScoreField(t, 17, 0);
        AddScoreField(t, 27, 0);
        AddScoreField(t, 21, 1);
        t->values[0] = 40;
        t->values[1] = 0;
        t->values[2] = 0;
        t->values[3] = -2;
        t->values[4] = -2;
        t->values[5] = -20;
        t->values[6] = 5;
        t->values[7] = 0;
        t->values[8] = 5;
        t->values[9] = 0;
        t->values[10] = 10;
        t->values[11] = 10;
        t->values[12] = 0;
        t->values[13] = 15;
        t->values[14] = 15;
        t->values[15] = 10;
        t->values[16] = 5;
        t->values[17] = 5;
        t->values[18] = 10;
        t->values[19] = 10;
        t->values[20] = 0;
        t->values[21] = 0;
        t->values[22] = 0;
        t->values[23] = 0;
        t->values[24] = 0;
        t->values[25] = 20;
        t->values[26] = 100;
        t->values[27] = 900;
        t->values[28] = 5;
    }
    if (IsFile("score.ini"))
        score->Load("score.ini");
    else
        score->Save("score.ini");
    return score;
}

extern "C" {
char *FindPlayer(OBJECT *obj);                               // 0x4b1650 (server.cpp: SVRPLAYER *)
int BuildFlagsPlace(char *buf, int size, char a, char b, char c, int x, int z); // 0x49ed10
int ServerSend(int type, int flags, int retries, void *data, int len); // 0x49fcd0 (server.cpp)
int Distance(int adx, int ady, int adz);                     // 0x55e6a0
int ScoreEvent(int type, OBJECT *obj, int event, OBJECT *other);
}
// The teams of the server (srvgame.cpp: SVRTEAM, 0xe8 bytes each); this file
// reads their bytes.
struct SVRTEAM { char bytes[0xe8]; };
extern SVRTEAM g_Teams[70];                                  // 0x9e06b8 (srvgame.cpp)
#define g_TeamBytes ((char *)g_Teams)
struct SVRPLAYER;
extern SVRPLAYER *g_SendPlayer;                              // 0x9e479c (server.cpp)
extern int g_SendFlags;                                      // 0x9e4798 (server.cpp)
struct SCOREMSG {
    char data[0x400];
    int len;                                    // +0x400
};
struct MSGBUF;
extern MSGBUF g_ServerMsg;                                   // 0x9e47b0 (server.cpp)
#define g_ScoreMsg (*(SCOREMSG *)&g_ServerMsg)                 // as this file sees it
#ifndef FIELD
#define FIELD(p, offset, type) (*(type *)((char *)(p) + (offset)))
#endif
extern OBJECT *g_Objects;                                    // 0x715900
#ifndef OBJINDEX
#define OBJINDEX(o) (((unsigned int)(o) - (unsigned int)g_Objects) / sizeof(OBJECT))
#endif
// The statistics of a player of the server and of a team.
#define PLAYERSTATSOF(p) ((PLAYERSTATS *)((p) + 0xada8c))
#define TEAMSTATSOF(t) ((PLAYERSTATS *)((t) + 0x44))
#define PLAYERFLAGS(p) (*(unsigned char *)((p) + 0x68d0))

// The event e of the statistics s, and its points v.
inline void ScoreStat(PLAYERSTATS *s, int e, int v)
{
    s->Event(e, 0);
    s->Event(0x19, v);
}

// 0x4c14a0: the score of an event (1..13) of obj (with other: the victim
// of a kill, 11) in the game type type: the statistics of the player of
// obj and of its team (not in the types 0, 4 and 9) get the event and
// the points of the score file. -1 for a bad type or event.
// near: written from the Ghidra draft, not compared in detail.
int ScoreEvent(int type, OBJECT *obj, int event, OBJECT *other)
{
    SCORETEAM *t;
    char *p;
    char *po;
    char *team;
    char *oteam;
    int v;
    int lo, hi, dlo, dhi;
    int d;
    int vehicle;

    if (!g_ScoreData || type < 0 || type > 8 || !(t = &g_ScoreData[type]))
        return -1;
    p = 0;
    team = 0;
    if (obj) {
        if (type && type != 4 && type != 9)
            team = &g_TeamBytes[obj->side * 0xe8];
        if (obj->flags & 1)
            p = FindPlayer(obj);
    }
    po = 0;
    oteam = 0;
    if (other) {
        if (type && type != 4 && type != 9)
            oteam = &g_TeamBytes[other->side * 0xe8];
        if (other->flags & 1)
            po = FindPlayer(other);
    }
    switch (event) {
    case 1:
        if (p)
            ScoreStat(PLAYERSTATSOF(p), 6, t->values[0]);
        if (other) {
            v = FIELD(other->def, 0x30, int);
            if (v == 0xffb)
                team = &g_TeamBytes[2 * 0xe8];
            else if (v == 0xffd)
                team = &g_TeamBytes[1 * 0xe8];
            else if (v != 0xfff)
                return 0;
            if (team) {
                ScoreStat(TEAMSTATSOF(team), 6, t->values[0]);
                return 0;
            }
        }
        break;
    case 2:
        if (p)
            ScoreStat(PLAYERSTATSOF(p), 7, t->values[1]);
        if (team) {
            ScoreStat(TEAMSTATSOF(team), 7, t->values[1]);
            return 0;
        }
        break;
    case 3:
        if (p)
            ScoreStat(PLAYERSTATSOF(p), 8, t->values[2]);
        if (team) {
            ScoreStat(TEAMSTATSOF(team), 8, t->values[2]);
            return 0;
        }
        break;
    case 4:
        if (p)
            ScoreStat(PLAYERSTATSOF(p), 9, t->values[9]);
        if (team) {
            ScoreStat(TEAMSTATSOF(team), 9, t->values[9]);
            return 0;
        }
        break;
    case 5:
        if (p)
            ScoreStat(PLAYERSTATSOF(p), 10, t->values[10]);
        if (team) {
            ScoreStat(TEAMSTATSOF(team), 10, t->values[10]);
            return 0;
        }
        break;
    case 6:
        if (p)
            ScoreStat(PLAYERSTATSOF(p), 11, t->values[11]);
        if (team) {
            ScoreStat(TEAMSTATSOF(team), 11, t->values[11]);
            return 0;
        }
        break;
    case 7:
        if (p)
            ScoreStat(PLAYERSTATSOF(p), 12, t->values[12]);
        if (team) {
            ScoreStat(TEAMSTATSOF(team), 12, t->values[12]);
            return 0;
        }
        break;
    case 8:
        if (p)
            ScoreStat(PLAYERSTATSOF(p), 13, t->values[13]);
        if (team) {
            ScoreStat(TEAMSTATSOF(team), 13, t->values[13]);
            return 0;
        }
        break;
    case 9:
        if (other && other->def) {
            if (p)
                PLAYERSTATSOF(p)->Event(0x1a, FIELD(other->def, 0x164, short));
            if (team) {
                TEAMSTATSOF(team)->Event(0x1a, FIELD(other->def, 0x164, short));
                return 0;
            }
        }
        break;
    case 10:
        if (p)
            ScoreStat(PLAYERSTATSOF(p), 4, t->values[3]);
        if (team) {
            ScoreStat(TEAMSTATSOF(team), 4, t->values[3]);
            return 0;
        }
        break;
    case 11:
        if (!p || !obj || !other || !po)
            break;
        if (obj == other) {
            ScoreStat(PLAYERSTATSOF(p), 1, t->values[4]);
            if (team) {
                ScoreStat(TEAMSTATSOF(team), 1, t->values[4]);
                return 0;
            }
            break;
        }
        if (team && oteam && team == oteam) {
            ScoreStat(PLAYERSTATSOF(p), 2, t->values[5]);
            ScoreStat(TEAMSTATSOF(team), 2, t->values[5]);
            return 0;
        }
        vehicle = 0;
        if (other->holder && other->holder->def
            && ((v = FIELD(other->holder->def, 0x30, int)) == 0xffd || v == 0xffb || v == 0xfff))
            vehicle = 1;
        v = t->values[6];
        ScoreStat(PLAYERSTATSOF(p), 3, v);
        if (team)
            ScoreStat(TEAMSTATSOF(team), 3, v);
        if (vehicle) {
            v = t->values[14];
            ScoreStat(PLAYERSTATSOF(p), 0xe, v);
            if (team)
                ScoreStat(TEAMSTATSOF(team), 0xe, v);
        }
        if (other->flags & 0x10000000) {
            v = t->values[15];
            ScoreStat(PLAYERSTATSOF(p), 0xf, v);
            if (team)
                ScoreStat(TEAMSTATSOF(team), 0xf, v);
        }
        if (other->flags & 0x8000) {
            v = t->values[16];
            ScoreStat(PLAYERSTATSOF(p), 0x10, v);
            if (team)
                ScoreStat(TEAMSTATSOF(team), 0x10, v);
        }
        if (other->flags & 0x10000) {
            v = t->values[17];
            ScoreStat(PLAYERSTATSOF(p), 0x11, v);
            if (team)
                ScoreStat(TEAMSTATSOF(team), 0x11, v);
        }
        if (other->flags & 0x100) {
            lo = t->values[24];
            hi = t->values[25];
            if (hi < lo) {
                lo = t->values[25];
                hi = t->values[24];
            }
            dlo = t->values[26];
            dhi = t->values[27];
            if (dhi < dlo) {
                dlo = t->values[27];
                dhi = t->values[26];
            }
            d = Distance(abs(obj->pos.x - other->pos.x), abs(obj->pos.y - other->pos.y),
                         abs(obj->pos.z - other->pos.z)) >> 16;
            if (d > dlo) {
                if (d < dhi) {
                    if (dhi - dlo > 0)
                        lo = (d - dlo) * (hi - lo) / (dhi - dlo) + 1 + lo;
                } else
                    lo = hi;
            }
            ScoreStat(PLAYERSTATSOF(p), 0x12, lo);
            if (team)
                ScoreStat(TEAMSTATSOF(team), 0x12, lo);
            if (lo > 0 && g_Replay && g_Multiplayer) {
                g_SendPlayer = (SVRPLAYER *)p;
                g_SendFlags = 6;
                g_ScoreMsg.len = BuildFlagsPlace(g_ScoreMsg.data, 0x400, 0x2e, (char)OBJINDEX(obj), 0, lo << 16, 0);
                ServerSend(0x19, 1, -1, &g_ScoreMsg, g_ScoreMsg.len);
                g_SendPlayer = (SVRPLAYER *)p;
                g_SendFlags = 1;
                g_ScoreMsg.len = BuildFlagsPlace(g_ScoreMsg.data, 0x400, 0x2f, (char)OBJINDEX(obj), 0, lo << 16, 0);
                ServerSend(0x19, 1, -1, &g_ScoreMsg, g_ScoreMsg.len);
            }
        }
        if (FIELD(other, 0x244, int) == 7) {
            v = t->values[28];
            ScoreStat(PLAYERSTATSOF(p), 0x1b, v);
            if (team)
                ScoreStat(TEAMSTATSOF(team), 0x1b, v);
        }
        if (PLAYERFLAGS(po) & 1) {
            v = t->values[18];
            ScoreStat(PLAYERSTATSOF(p), 0x13, v);
            if (team)
                ScoreStat(TEAMSTATSOF(team), 0x13, v);
        }
        if (PLAYERFLAGS(p) & 1) {
            v = t->values[19];
            ScoreStat(PLAYERSTATSOF(p), 0x14, v);
            if (team)
                ScoreStat(TEAMSTATSOF(team), 0x14, v);
        }
        if (PLAYERFLAGS(p) > 1 && team && (PLAYERFLAGS(p) & (1 << obj->side))) {
            v = t->values[21];
            ScoreStat(PLAYERSTATSOF(p), 0x16, v);
            ScoreStat(TEAMSTATSOF(team), 0x16, v);
        }
        if (PLAYERFLAGS(po) > 1 && oteam && (PLAYERFLAGS(po) & (1 << other->side))) {
            v = t->values[22];
            ScoreStat(PLAYERSTATSOF(p), 0x17, v);
            if (team)
                ScoreStat(TEAMSTATSOF(team), 0x17, v);
        }
        if (PLAYERFLAGS(p) > 1 && team && oteam && (PLAYERFLAGS(p) & (1 << other->side))) {
            v = t->values[23];
            ScoreStat(PLAYERSTATSOF(p), 0x18, v);
            ScoreStat(TEAMSTATSOF(team), 0x18, v);
        }
        if (PLAYERFLAGS(po) > 1 && team && oteam && (PLAYERFLAGS(po) & (1 << obj->side))) {
            v = t->values[20];
            ScoreStat(PLAYERSTATSOF(p), 0x15, v);
            ScoreStat(TEAMSTATSOF(team), 0x15, v);
            return 0;
        }
        break;
    case 13:
        if (p) {
            PLAYERSTATSOF(p)->Event(5, t->values[8]);
            PLAYERSTATSOF(p)->Event(0x19, t->values[7]);
        }
        if (team) {
            TEAMSTATSOF(team)->Event(5, t->values[8]);
            TEAMSTATSOF(team)->Event(0x19, t->values[7]);
            return 0;
        }
        break;
    default:
        return -1;
    }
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
    n = 0;
    while (1) {
        if (size <= 1)
            break;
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
        n++;
        size--;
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
// near (560 of 560 bytes): the dead loop: retail reads the byte through
// a pointer 1 byte after it (lea 0x68c5; mov -1(%eax)). Tried: a
// structure of 0xaf33c bytes, *p++ with a step. The value v read first in
// the cases gives retail's shared store of pairs[0].value.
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
        v = g_9f21ac;
        count = 1;
        pairs[0].team = 1;
        pairs[0].value = v;
        break;
    case 3:
    case 4:
        v = g_9f21b8;
        count = 1;
        pairs[0].team = 2;
        pairs[0].value = v;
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
        v = g_9f21ac;
        count = 1;
        pairs[0].team = 5;
        pairs[0].value = v;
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
// The reads of a message (as MSGREAD, MSGREADU and MSGTRACE in client.h).
#define SCOREREAD(p, T) (*(T *)(((p) += sizeof(T)) - sizeof(T)))
#define SCOREREADU(p, T) (*(T *)((unsigned)((p) += sizeof(T)) - sizeof(T)))
void ScoreReadTrace(const void *p);
#define SCORETRACE(p) { int scoretrace = 0; if (scoretrace) ScoreReadTrace(p); }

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

// 0x4c2680: reads the score from a message of the server.
// near: one instruction. After the first string, retail computes the
// pointer as lea 1(%edi,%ebx) (base n, index data); ours as
// lea 1(%ebx,%edi). The second string is as in retail. Tried: the forms of
// the return of ReadString (n + src + 1, &src[n + 1], src + (n + 1),
// &src[n] + 1, src += n), an unsigned n, n with an initializer, a copy of
// data, &name[0], the two calls nested, a new pointer for the first
// result, the first call written out with seven forms of the sum. The
// message reads (SCOREREAD, SCOREREADU) and i =
// count++ give all the rest of retail's code.
void CSCORE::Read(char *data, int size)
{
    int i;
    int n;
    int team;
    int value;

    Reset();
    data = ReadString(name, data, sizeof(name));
    data = ReadString(mission, data, sizeof(mission));
    unknown64 = SCOREREAD(data, unsigned char);
    unknown68 = SCOREREAD(data, unsigned char);
    time = SCOREREAD(data, int);
    for (i = 0; i < 29; i++)
        values[i] = SCOREREADU(data, int);
    count = 0;
    n = SCOREREAD(data, unsigned char);
    for (; n > 0; n--) {
        team = SCOREREADU(data, unsigned char);
        value = SCOREREAD(data, int);
        if (count < 8 && team >= 0 && team <= 8) {
            i = count++;
            pairs[i].team = team;
            pairs[i].value = value;
        }
    }
    start = GetTickCount();
    used = 1;
}

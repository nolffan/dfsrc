// overlay.cpp -- the overlays of the game screen: the logs of text (the
// messages, the chat, the reports), the question of a text to the player,
// the chat of the player and its filter, the state of the commands.
// Reconstructed for dfsrc from dfbhd.exe (0x460550..0x464080).

#include <stdio.h>
#include <string.h>
#include "pilot.h"
#include "hud.h"

// client.h's message buffer (client.h and menu.h do not go together).
struct MSGBUF {
    char data[0x400];
    int len;                                    // +0x400
};

extern PLAYERSTATE g_PlayerState;                            // 0x96c290
extern MSGBUF g_Msg;                                         // 0x71e0b8 (clientmsg.cpp)

CHATLINE g_ChatHist[16];                                     // 0x8723b8
char g_AskHist[5][100];                                      // 0x879818, the last answers
ASK g_Ask;                                                   // 0x879a0c
unsigned int g_LastChat;                                     // 0x879b50

int g_872360;                                                // 0x872360
int g_872364;                                                // 0x872364
int g_ControlKeys;                                           // 0x87236c
int g_PlayerRec872368;                                       // 0x872368, the replay file has ended
short g_CmdAxes[8];                                          // 0x872384
unsigned char g_CmdFilter;                                   // 0x872398 (pilot.h: C linkage; farp.cpp, wingman.cpp)
CMDREC g_ReplayRec;                                          // 0x8723a4, the next command of the replay file
int g_HeldCmds[768];                                         // 0x8727f8 (pilot.h: C linkage)
int g_NumJoyCmds;                                            // 0x8737fc, after g_Cmds (pilot.h: C linkage)
FADELINE g_FadeLines1[4];                                    // 0x875f88 (hud.h; hudmisc.cpp)
FADELINE g_FadeLines2[4];                                    // 0x87738c
int g_ActiveCmds[768];                                        // 0x878c14, after g_Cmds2 (player.cpp)

int g_KeyFrame;                                              // 0x87a7bc, the frame of the last key times
// The keys of the overlays (OverlayKey).
int g_KeyOvr0;                                               // 0x872370, the question: yes
int g_KeyOvr1;                                               // 0x872374, the question: no
int g_KeyOvr2;                                               // 0x872378, continue
int g_KeyOvr3;                                               // 0x87237c, the marks of the score screen
int g_KeyOvr4;                                               // 0x872380

// gameloop.cpp, links.cpp, clientovr.cpp, neticon.cpp (C++ linkage)
extern int g_Unknown9f36a4;                                  // 0x9f36a4
extern int g_Unknown9f36d4;                                  // 0x9f36d4
extern int g_Unknown9f36cc;                                  // 0x9f36cc
extern int g_Unknown9f3700;                                  // 0x9f3700
extern int g_9f3710;                                         // 0x9f3710
extern int g_9f25a4;                                         // 0x9f25a4
extern int g_GameType;                                       // 0x9f21a4
extern int g_OverlayMode;                                    // 0x7c6568
extern int g_7c656c;                                         // 0x7c656c, the page of the list
extern int g_ShowHelp;                                       // 0x9f36b4
extern int g_Replay;                                         // 0x9f2190
extern int g_9f20f8;                                         // 0x9f20f8 (links.cpp)
extern int g_9f2100;                                         // 0x9f2100 (links.cpp)
extern int g_9f2108;                                         // 0x9f2108 (links.cpp: not defined yet)
extern int g_NumActiveCmds;                                  // 0x879bb8 (pilot.cpp)
extern char g_ChatMacros[10][0x28];                          // 0x9f22d8, the texts of the keys F1..F10 (not defined yet)
#define g_Unknown7c72bc (*(int *)((char *)&g_Clock + 0x04))  // 0x7c72bc
extern "C" int SaveGame(int slot, int unknown);                         // 0x43c170 (savegame.cpp)
#define g_Unknown7c72c0 (*(int *)((char *)&g_Clock + 0x08))  // 0x7c72c0

extern "C" {
void KeyCommands(int target);                                // 0x463570
int OverlayKey(int key);                                     // 0x4630e0
void SaveFileName(int slot, char *name, int n, char *out);   // 0x4721d0 (mission.cpp)
void RequestLoad(char *name);                                // 0x43c470 (savegame.cpp)
void Send13(short v);                                        // 0x423f00 (clientmsg.cpp)
void ScrollScores(int n);                                    // 0x51dc30 (scores.cpp)
void ToggleMarks(void);                                      // 0x51d360 (scores.cpp)
void Unknown51d380(void);                                    // 0x51d380
int NumMarks(void);                                          // 0x441bf0 (dlgitems.cpp)
int GetMark(int n);                                          // 0x441c00 (dlgitems.cpp)
void Toggle9dda38(void);                                     // 0x4ac940 (psp.cpp)
void BriefingPage(int d);                                    // 0x51b240 (scores.cpp)
void AskKey(char ch, int ev);                                // 0x4638e0
void MouseCommands(int target);                              // 0x45fdf0 (pilot.cpp)
void PlayerKeyEvent(int event, int arg);                     // 0x489b00 (player.cpp)
void ClipCursorToMenu(void);                                 // 0x4628b0
void DoCommand(int cmd, int a, int b, int c, int flag);      // 0x460550
}

// 0x461f90: the commands of the frame: those of the keys, the joystick and
// the mouse, then those that wait for this frame (and those of the replay
// file, which are written to the record file). near: retail clears the
// bits of g_ControlKeys through edi (a load, and, store) and keeps frame
// in edi and the zero in esi; ours uses `andl` on the global and the other
// registers. 0x872360..0x872394 are perhaps one structure.
void Unknown461f90(int frame)
{
    CMDREC rec;
    int a, b, c, flag;
    int cmd;
    int n, i;

    g_ControlKeys &= ~0x50;
    g_872360 = 0;
    g_872364 = 0;
    g_CmdAxes[0] = 0;
    g_CmdAxes[1] = 0;
    g_CmdAxes[2] = 0;
    g_CmdAxes[3] = 0;
    g_CmdAxes[5] = 0;
    g_CmdAxes[6] = 0;
    g_CmdAxes[7] = 0;
    KeyCommands(frame);
    if (!g_CmdReplay) {
        MouseCommands(frame);
        JoyCommands(frame);
    }
    if (key_ScrollLock())
        QueueCommand(0x98, frame, 0, 1, 1);
    if (!g_Ask.active)
        HeldKeyCommands(frame);
    for (; g_Cmds2.count; g_Cmds2.count--) {
        QueueCommand(g_Cmds2.cmds[0].cmd, frame, g_Cmds2.cmds[0].a, g_Cmds2.cmds[0].b, 0xffffeeee);
        for (i = 0; i < g_Cmds2.count - 1; i++)
            g_Cmds2.cmds[i] = g_Cmds2.cmds[i + 1];
    }
    for (;;) {
        n = 0;
        if (!frame) {
            n = g_Cmds.count;
        } else {
            for (i = 0; i < g_Cmds.count; i++) {
                if (g_Cmds.cmds[i].target > frame)
                    break;
                n++;
            }
        }
        if (!n)
            break;
        if (g_Cmds.count) {
            a = g_Cmds.cmds[0].a;
            cmd = g_Cmds.cmds[0].cmd;
            b = g_Cmds.cmds[0].b;
            flag = (unsigned)cmd >> 31;
            c = g_Cmds.cmds[0].c;
            cmd &= 0x7fffffff;
            for (i = 0; i < g_Cmds.count - 1; i++)
                g_Cmds.cmds[i] = g_Cmds.cmds[i + 1];
            g_Cmds.count--;
        }
        DoCommand(cmd, a, b, c, flag);
    }
    if (g_CmdReplay && !g_PlayerRec872368) {
        while (frame >= g_ReplayRec.target) {
            if (g_CmdRecord) {
                rec.cmd = cmd;
                rec.target = frame;
                rec.a = a;
                rec.b = b;
                rec.c = c;
                fwrite(&rec, sizeof(rec), 1, g_CmdRecord);
            }
            DoCommand(g_ReplayRec.cmd, g_ReplayRec.a, g_ReplayRec.b, g_ReplayRec.c, 0);
            if (!fread(&g_ReplayRec, sizeof(g_ReplayRec), 1, g_CmdReplay)) {
                g_PlayerRec872368 = 1;
                break;
            }
        }
    }
    if (g_PlayerState.player->def && *(void (**)(void))((char *)g_PlayerState.player->def + 0x14c))
        (*(void (**)(void))((char *)g_PlayerState.player->def + 0x14c))();
}

// 0x462230: forgets the keys and the commands that wait.
void ResetCommands(void)
{
    key_Flush();
    key_Clear();
    g_Cmds.count = 0;
    memset(&g_Cmds, 0, sizeof(g_Cmds));
    memset(&g_Cmds2, 0, sizeof(g_Cmds2));
    memset(g_CmdBuf, 0, sizeof(g_CmdBuf));
    if (g_f65504 && g_AppActive)
        mouse_Read();
}

// 0x462290
char *AskTitle(void)
{
    return g_Ask.active ? g_Ask.title : 0;
}

// 0x4622a0
char *AskAnswer(void)
{
    return g_Ask.active ? g_Ask.text : 0;
}

// 0x4622b0: asks the player a text of at most max (100) characters; fn
// gets it.
void AskText(char *title, char *text, ASKFN fn, int max)
{
    int i;

    if (fn && max > 0) {
        if (max > 100)
            max = 100;
        g_Ask.max = max;
        for (i = 0; i < 100; i++) {
            g_Ask.title[i] = 0;
            g_Ask.text[i] = 0;
        }
        if (title)
            strcpy(g_Ask.title, title);
        if (text)
            strcpy(g_Ask.text, text);
        g_Ask.fn = fn;
        g_Ask.active = 1;
    }
}

// 0x462360: starts the commands: the handler of the mouse, the axes, the
// logs and the queues; the lists of the commands that keys hold
// (g_HeldCmds), of the active commands and of the joystick commands, first
// those with a second key, then the others; the keys of the questions.
// near: in the loops of the active and joystick commands, retail loads the
// two operands of the `or` (`and`) in the other order (the induction pointer
// of the active commands is at key2).
void InitCommands(void)
{
    char *s;
    int i;

    g_CmdMode = 0;
    mouse_SetHandler((MOUSEHANDLER)PlayerKeyEvent);
    g_KeyFrame = g_Frame;
    g_AxisMask = 0xff000;
    if (!g_9f20f8)
        g_AxisMask = 0xfb000;
    if (!g_9f2100)
        g_AxisMask ^= 0x8000;
    ClipCursorToMenu();
    memset(g_TextLogs[0].lines, 0, sizeof(g_TextLogs[0].lines));
    g_TextLogs[0].count = 0;
    memset(g_TextLogs[1].lines, 0, sizeof(g_TextLogs[1].lines));
    g_TextLogs[1].count = 0;
    memset(g_TextLogs[2].lines, 0, sizeof(g_TextLogs[2].lines));
    g_TextLogs[2].count = 0;
    memset(g_TextLogs[3].lines, 0, sizeof(g_TextLogs[3].lines));
    g_TextLogs[3].count = 0;
    ResetCommands();
    g_LastChat = g_Time7c72c8;
    memset(g_HeldCmds, 0, sizeof(g_HeldCmds));
    memset(g_ActiveCmds, 0, sizeof(g_ActiveCmds));
    memset(g_JoyCmds, 0, 768 * sizeof(int));
    g_NumHeldCmds = 0;
    for (i = 0; i < 768; i++) {
        if (g_KeyCmdDefs[i].id && (g_KeyCmdDefs[i].flags & 4)
            && (g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].key4 | g_KeyCmdDefs[i].button2))
            g_HeldCmds[g_NumHeldCmds++] = i;
    }
    for (i = 0; i < 768; i++) {
        if (g_KeyCmdDefs[i].id && (g_KeyCmdDefs[i].flags & 4)
            && !(g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].key4 | g_KeyCmdDefs[i].button2))
            g_HeldCmds[g_NumHeldCmds++] = i;
    }
    g_NumActiveCmds = 0;
    for (i = 0; i < 768; i++) {
        if (g_KeyCmdDefs[i].id && (g_KeyCmdDefs[i].key2 | (g_KeyCmdDefs[i].flags & 0x300000))
            && (g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].key4))
            g_ActiveCmds[g_NumActiveCmds++] = i;
    }
    for (i = 0; i < 768; i++) {
        if (g_KeyCmdDefs[i].id && (g_KeyCmdDefs[i].key2 | (g_KeyCmdDefs[i].flags & 0x300000))
            && !(g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].key4))
            g_ActiveCmds[g_NumActiveCmds++] = i;
    }
    g_NumJoyCmds = 0;
    for (i = 0; i < 768; i++) {
        if (g_KeyCmdDefs[i].id && ((g_KeyCmdDefs[i].flags & g_AxisMask) | g_KeyCmdDefs[i].button)
            && (g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].button2)) {
            if (g_9f2108 || g_KeyCmdDefs[i].button < 0x81 || g_KeyCmdDefs[i].button > 0x84)
                g_JoyCmds[g_NumJoyCmds++] = i;
        }
    }
    for (i = 0; i < 768; i++) {
        if (g_KeyCmdDefs[i].id && ((g_KeyCmdDefs[i].flags & g_AxisMask) | g_KeyCmdDefs[i].button)
            && !(g_KeyCmdDefs[i].key3 | g_KeyCmdDefs[i].button2)) {
            if (g_9f2108 || g_KeyCmdDefs[i].button < 0x81 || g_KeyCmdDefs[i].button > 0x84)
                g_JoyCmds[g_NumJoyCmds++] = i;
        }
    }
    memset(g_ChatHist, 0, sizeof(g_ChatHist));
    g_KeyOvr0 = 'Y';
    g_KeyOvr1 = 'N';
    g_KeyOvr2 = 'R';
    g_KeyOvr3 = 'A';
    g_KeyOvr4 = 'S';
    s = MenuText("KeyPress", "STRKEYPRESS_YES");
    if (*s)
        g_KeyOvr0 = *s;
    s = MenuText("KeyPress", "STRKEYPRESS_NO");
    if (*s)
        g_KeyOvr1 = *s;
    s = MenuText("KeyPress", "STRKEYPRESS_RESTART");
    if (*s)
        g_KeyOvr2 = *s;
    s = MenuText("KeyPress", "STRKEYPRESS_ADVANCED");
    if (*s)
        g_KeyOvr3 = *s;
    s = MenuText("KeyPress", "STRKEYPRESS_SAVE");
    if (*s)
        g_KeyOvr4 = *s;
}

// 0x462790: puts each command of the keyboard at the index of its id.
void SortKeyCmds(void)
{
    KEYCMD tmp;
    int id;
    int i;
    int j;

    for (i = 0; i < 768; i++) {
        id = g_KeyCmdDefs[i].id;
        if (id < 0x300 && id != i) {
            for (j = 0; j < 768; j++) {
                if (g_KeyCmdDefs[j].id == i) {
                    tmp = g_KeyCmdDefs[i];
                    g_KeyCmdDefs[i] = g_KeyCmdDefs[j];
                    g_KeyCmdDefs[j] = tmp;
                    break;
                }
            }
        }
    }
}

// 0x462820
int Asking(void)
{
    return g_Ask.active;
}

// 0x462830: a key, a joystick button or a mouse button of the command i
// is down.
// near: retail tests the key in memory (cmpw) and loads it again.
int CmdActive(int i)
{
    int b;

    if (g_KeyCmdDefs[i].key) {
        if (g_KeyDown[g_KeyCmdDefs[i].key])
            return 1;
    }
    if (g_KeyCmdDefs[i].key2 & g_JoyButtons)
        return 1;
    b = g_KeyCmdDefs[i].button;
    return (g_JoyState.bits[(b - 1) >> 5] & (1 << ((b - 1) & 31))) != 0;
}

// 0x4628b0: keeps the cursor in the 640x480 menu.
void ClipCursorToMenu(void)
{
    RECT r;

    GetWindowRect(GetDesktopWindow(), &r);
    r.left = 0;
    r.top = 0;
    r.right = 639;
    r.bottom = 479;
    ClipCursor(&r);
}

// 0x4628f0: the chat of the player to the others (channel 2).
void ChatSend2(char *text)
{
    char buf[0x200];

    if (text && *text) {
        if (!ChatFilter(text)) {
            ShowText(text, g_ChatColor, 0x3a2);
            return;
        }
        sprintf(buf, "%s: %s", (char *)g_PlayerState.player + 0xc8, text);
        g_Msg.len = BuildCharText(g_Msg.data, 0x400, 2, buf);
        NetSend(11, 1, 0x50, g_Msg.data, g_Msg.len);
        g_LastChat = g_Time7c72c8;
    }
}

// 0x4629a0 (channel 5)
void ChatSend5(char *text)
{
    char buf[0x200];

    if (text && *text) {
        if (!ChatFilter(text)) {
            ShowText(text, g_TeamColor, 0x3a2);
            return;
        }
        if (!g_9f2194) {
            sprintf(buf, "%s: %s", (char *)g_PlayerState.player + 0xc8, text);
            g_Msg.len = BuildCharText(g_Msg.data, 0x400, 5, buf);
            NetSend(11, 1, 0x50, g_Msg.data, g_Msg.len);
            g_LastChat = g_Time7c72c8;
        }
    }
}

// 0x462a50 (channel 1)
void ChatSend1(char *text)
{
    char buf[0x200];

    if (text && *text) {
        if (!ChatFilter(text)) {
            ShowText(text, g_TeamColor, 0x3a2);
            return;
        }
        sprintf(buf, "%s: %s", (char *)g_PlayerState.player + 0xc8, text);
        g_Msg.len = BuildCharText(g_Msg.data, 0x400, 1, buf);
        NetSend(11, 1, 0x50, g_Msg.data, g_Msg.len);
        g_LastChat = g_Time7c72c8;
    }
}

// 0x462b00 (channel 7)
void ChatSend7(char *text)
{
    char buf[0x200];

    if (text && *text) {
        if (!ChatFilter(text)) {
            Report(text, g_ReportColor, 0x3a2);
            return;
        }
        sprintf(buf, "%s: %s", (char *)g_PlayerState.player + 0xc8, text);
        g_Msg.len = BuildCharText(g_Msg.data, 0x400, 7, buf);
        NetSend(11, 1, 0x50, g_Msg.data, g_Msg.len);
        g_LastChat = g_Time7c72c8;
    }
}

// 0x462bb0 (channel 4)
void ChatSend4(char *text)
{
    char buf[0x200];

    if (text && *text) {
        if (!ChatFilter(text)) {
            ShowText(text, g_TeamColor, 0x3a2);
            return;
        }
        if (!g_9f2194) {
            sprintf(buf, "%s: %s", (char *)g_PlayerState.player + 0xc8, text);
            g_Msg.len = BuildCharText(g_Msg.data, 0x400, 4, buf);
            NetSend(11, 1, 0x50, g_Msg.data, g_Msg.len);
            g_LastChat = g_Time7c72c8;
        }
    }
}

#include "gamefont.h"
extern GAMEFONT g_GameFonts[4];                              // 0x95b9b0 (main.cpp)
extern "C" {
int CountLines(GAMEFONT *font, char *text, int width, int indent); // 0x4f6fa0 (grm.cpp)
void GetScoreTab(int i, int *a, int *b);                     // 0x51de20
}

// 0x462cb0: a text in the log of the messages (log 0) and, broken into
// lines of the width of the score tab, in log 2; the new lines stay at
// least 0xba frames longer than the last one. near: registers (retail
// keeps time in ebx), and retail walks the lines of log 2 with an offset in
// the home slot of text.
void ShowText(char *text, int color, int time)
{
    LOGLINE *l;
    char *p, *dst;
    int x1, x2, y;
    int n, i, count;

    for (i = 39; i >= 1; i--)
        g_TextLogs[0].lines[i] = g_TextLogs[0].lines[i - 1];
    memset(&g_TextLogs[0].lines[0], 0, sizeof(LOGLINE));
    n = strlen(text);
    if (n >= 0x78)
        n = 0x77;
    for (i = 0; i < n; i++)
        g_TextLogs[0].lines[0].text[i] = text[i];
    g_TextLogs[0].lines[0].color = color;
    g_TextLogs[0].lines[0].time = time;
    GetScoreTab(2, &x2, &y);
    GetScoreTab(1, &x1, &y);
    x1 -= 4;
    count = CountLines(&g_GameFonts[1], text, x2 - x1, 0);
    for (i = 39 - count; i >= 0; i--)
        g_TextLogs[2].lines[i + count] = g_TextLogs[2].lines[i];
    memset(g_TextLogs[2].lines, 0, count * sizeof(LOGLINE));
    g_TextLogs[2].lines[0].time = time;
    if (time < g_TextLogs[2].lines[1].time + 0xba)
        g_TextLogs[2].lines[0].time = g_TextLogs[2].lines[1].time + 0xba;
    p = text;
    for (x1 = count; x1; x1--) {
        n = strlen(p) + 1;
        if (n >= 0x78)
            n = 0x77;
        l = &g_TextLogs[2].lines[x1 - 1];
        if (x1 == count) {
            dst = l->text;
        } else {
            strcpy(l->text, "  ");
            dst = l->text + strlen("  ");
        }
        for (i = 0; i < n; i++)
            dst[i] = *p++;
        l->color = color;
    }
}

// 0x462eb0: a report. In a single player game it goes to log 0 (as
// ShowText, in the colour 0xffffe080). Else it goes to log 1 and, broken
// into lines of the width of the score tabs 3 and 4, to log 3.
// near: as ShowText (retail keeps the text pointer and the line offset in
// the home slots of time and text).
void Report(char *text, int color, int time)
{
    LOGLINE *l;
    char *p, *dst;
    int x1, x2, y;
    int n, i, count, k;

    if (!g_Multiplayer) {
        ShowText(text, 0xffffe080, time);
        return;
    }
    if (!*text)
        return;
    for (i = 39; i >= 1; i--)
        g_TextLogs[1].lines[i] = g_TextLogs[1].lines[i - 1];
    memset(&g_TextLogs[1].lines[0], 0, sizeof(LOGLINE));
    n = strlen(text);
    if (n >= 0x78)
        n = 0x77;
    for (i = 0; i < n; i++)
        g_TextLogs[1].lines[0].text[i] = text[i];
    g_TextLogs[1].lines[0].color = color;
    g_TextLogs[1].lines[0].time = time;
    GetScoreTab(4, &x2, &y);
    GetScoreTab(3, &x1, &y);
    x1 -= 4;
    count = CountLines(&g_GameFonts[1], text, x2 - x1, 0);
    for (i = 39 - count; i >= 0; i--)
        g_TextLogs[3].lines[i + count] = g_TextLogs[3].lines[i];
    memset(g_TextLogs[3].lines, 0, count * sizeof(LOGLINE));
    g_TextLogs[3].lines[0].time = time;
    if (time < g_TextLogs[3].lines[1].time + 0xba)
        g_TextLogs[3].lines[0].time = g_TextLogs[3].lines[1].time + 0xba;
    p = text;
    for (k = count; k; k--) {
        n = strlen(p) + 1;
        if (n >= 0x78)
            n = 0x77;
        l = &g_TextLogs[3].lines[k - 1];
        if (k == count) {
            dst = l->text;
        } else {
            strcpy(l->text, "  ");
            dst = l->text + strlen("  ");
        }
        for (i = 0; i < n; i++)
            dst[i] = *p++;
        l->color = color;
    }
}

// 0x4630e0: the keys of the overlays: the question of a load (the keys
// 1..9 load a saved game), the choice of a number (Send13), the end of a
// mission, the pages of the lists, the marks, the help and the briefing.
// 1 when the key is used.
extern "C" int OverlayKey(int key)
{
    OBJECT *mark;
    int n;

    if (g_Unknown9f36a4) {
        if (key == g_KeyOvr0) {
            DoCommand(3, 0, 0, 0, 0);
            return 1;
        }
        if (key == g_KeyOvr1) {
            g_Unknown9f36a4 = 0;
            return 1;
        }
        if (key == g_KeyOvr2) {
            QueueCommand(13, 0, 0, 0, 0);
            return 1;
        }
        if (key >= '1' && key <= ':') {
            char name[0x104];

            SaveFileName(g_9f25a4, g_9f1f62, key - '0', name);
            RequestLoad(name);
            return 1;
        }
    } else if (g_Unknown9f36d4) {
        if (key == '1') {
            Send13(1);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '2') {
            Send13(2);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '3') {
            Send13(3);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '4') {
            Send13(4);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '5') {
            Send13(5);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '6') {
            Send13(6);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '7') {
            Send13(7);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '8') {
            Send13(8);
            g_Unknown9f36d4 = 0;
            return 1;
        }
        if (key == '9') {
            Send13(9);
            g_Unknown9f36d4 = 0;
            return 1;
        }
    } else if (g_9f3710) {
        if (g_Multiplayer && g_GameType != 2) {
            if (key == VK_PRIOR) {
                ScrollScores(-1);
                return 1;
            }
            if (key == VK_NEXT) {
                ScrollScores(1);
                return 1;
            }
            if (key == g_KeyOvr3)
                ToggleMarks();
            if (key == g_KeyOvr4)
                Unknown51d380();
        } else {
            if (key >= '1' && key <= ':') {
                char name[0x104];

                SaveFileName(g_9f25a4, g_9f1f62, key - '0', name);
                RequestLoad(name);
                return 1;
            }
            if (key == g_KeyOvr2) {
                g_Unknown7c72c0 = 0;
                QueueCommand(13, 0, 0, 0, 0);
                return 1;
            }
            if (key == VK_RETURN) {
                g_GameState = 1;
                return 1;
            }
            if (key == VK_ESCAPE)
                return 1;
        }
    } else if (g_Multiplayer) {
        if (g_OverlayMode == 1) {
            if (key == VK_PRIOR) {
                if (--g_7c656c < 0)
                    g_7c656c = 1;
                return 1;
            }
            if (key == VK_NEXT) {
                if (++g_7c656c > 1)
                    g_7c656c = 0;
                return 1;
            }
        }
        if (g_PlayerState.player->flags & 4) {
            if (key == VK_SPACE) {
                QueueCommand(13, 0, 0, 0, 0);
                return 1;
            }
            if (key >= 'A' && key <= 'Z') {
                n = key - 'A';
                if (n < NumMarks()) {
                    mark = (OBJECT *)GetMark(n);
                    if (mark && mark->side == g_PlayerState.player->side) {
                        QueueCommand(13, 0, n + 1, 0, 0);
                        return 1;
                    }
                }
            }
        }
        if (g_Unknown9f3700 && g_Replay && key == VK_RETURN) {
            Toggle9dda38();
            return 1;
        }
        if (!g_9f2194 && key == VK_RETURN) {
            Toggle9dda38();
            return 1;
        }
    }
    if (g_ShowHelp) {
        if (key == VK_PRIOR) {
            TurnHelpPage(0);
            return 1;
        }
        if (key == VK_NEXT) {
            TurnHelpPage(1);
            return 1;
        }
    } else if (g_Unknown9f36cc & 2) {
        if (key == VK_PRIOR) {
            BriefingPage(-1);
            return 1;
        }
        if (key == VK_NEXT) {
            BriefingPage(1);
            return 1;
        }
    }
    return 0;
}

// 0x463570: the commands of the keyboard and of the mouse buttons of the
// frame. First the times that the keys and the buttons are held (3 for
// each frame, at most 0xff and 0x1ff). Then the commands of the keys that
// are released (flag 0x800000). Then, for each key event: the answer of
// the question to the player, or the command of the key and a held second
// key (key3), else the command of the key alone (flag 0x100: only with
// control). Flag 1: not when the player crouches (OBJECT flag 4); flag
// 0x40: only then.
// Retail bug: the released keys read the flag 0x200 of the command of the
// key's index and the time of the command's index (docs/RETAIL_BUGS.md).
// near: retail keeps d in the frame and the bits in edi; the base of the
// pointer of the first search loop is +4 in retail, +8 in ours.
extern "C" void KeyCommands(int target)
{
    int ev;
    int k;
    int ask;
    int shift;
    int d;
    int i, j;
    unsigned int hi;
    unsigned int flags;
    int evflags;
    unsigned char type;
    unsigned int bits;
    int t;

    shift = g_PlayerState.player->flags & 4;
    if (g_KeyFrame != g_Frame) {
        d = (g_Frame - g_KeyFrame) * 3;
        for (i = 0; i < 255; i++) {
            if (g_KeyDown[i]) {
                t = g_KeyTime[i] + d;
                if (t > 0xff)
                    t = 0xff;
                g_KeyTime[i] = t;
            } else {
                g_KeyTime[i] = 0;
            }
        }
        for (i = 0; i < 5; i++) {
            bits = g_JoyState.bits[i];
            for (j = 0; j < 5; j++) {
                if (bits & (1 << j)) {
                    t = g_MouseCount[i][j] + d;
                    if (t > 0x1ff)
                        t = 0x1ff;
                    g_MouseCount[i][j] = t;
                } else {
                    g_MouseCount[i][j] = 0;
                }
            }
        }
        g_KeyFrame = g_Frame;
    }
    ask = g_Ask.active;
    for (i = 0; i < 512; i++) {
        if (((char *)g_CmdBuf)[i] && !g_KeyDown[i]) {
            for (j = 0; j < 768; j++) {
                if (g_KeyCmdDefs[j].key == i && (g_KeyCmdDefs[j].flags & 0x800000)) {
                    if (g_KeyDown[0x10] || (g_KeyCmdDefs[i].flags & 0x200))
                        hi = 0x80000000;
                    else
                        hi = 0;
                    if (!ask)
                        QueueCommand(g_KeyCmdDefs[j].id | hi, target, ask, g_KeyTime[j], ask);
                    ((char *)g_CmdBuf)[i] = 0;
                    break;
                }
            }
        }
    }
    while ((ev = key_Any()) != 0) {
        k = ev & 0xff;
        ((char *)g_CmdBuf)[k] = 1;
        if (!(((KEYEVENT *)&ev)->flags & 0x80))
            g_KeyTime[k] = 3;
        if (!g_Ask.active) {
            if (OverlayKey(k))
                goto next;
            for (j = 0; j < 768; j++) {
                flags = g_KeyCmdDefs[j].flags;
                if ((flags & 1) && shift)
                    continue;
                if ((flags & 0x40) && !shift)
                    continue;
                if (flags & 0x800000)
                    continue;
                if (g_CmdFilter && g_KeyCmdDefs[j].type != g_CmdFilter)
                    continue;
                type = g_KeyCmdDefs[j].type;
                if ((type == 8 || type == 12) && type != g_CmdFilter)
                    continue;
                if (g_KeyCmdDefs[j].key3 && !(flags & 4) && g_KeyDown[g_KeyCmdDefs[j].key3]
                    && g_KeyCmdDefs[j].key == k) {
                    QueueCommand(g_KeyCmdDefs[j].id, target, 0, g_KeyTime[k], 0);
                    goto next;
                }
            }
            evflags = *(int *)&((KEYEVENT *)&ev)->flags;
            for (j = 0; j < 768; j++) {
                flags = g_KeyCmdDefs[j].flags;
                if ((flags & 1) && shift)
                    continue;
                if ((flags & 0x40) && !shift)
                    continue;
                if (flags & 0x800000)
                    continue;
                if (g_CmdFilter && g_KeyCmdDefs[j].type != g_CmdFilter)
                    continue;
                type = g_KeyCmdDefs[j].type;
                if ((type == 8 || type == 12) && type != g_CmdFilter)
                    continue;
                if (!g_KeyCmdDefs[j].key3 && g_KeyCmdDefs[j].key == k && !(flags & 4)
                    && (!(flags & 0x100) || (evflags & 0x800))) {
                    if (g_KeyDown[0x10] || (g_KeyCmdDefs[j].flags & 0x200))
                        hi = 0x80000000;
                    else
                        hi = 0;
                    QueueCommand(g_KeyCmdDefs[j].id | hi, target, 0, g_KeyTime[k], 0);
                    break;
                }
            }
        } else {
            AskKey(((KEYEVENT *)&ev)->ch, ev);
        }
next:
        ;
    }
}

// 0x462c60: the lines of the logs stay one frame less.
void TickTextLogs(void)
{
    int i;

    for (i = 0; i < 40; i++) {
        if (g_TextLogs[0].lines[i].time)
            g_TextLogs[0].lines[i].time--;
        if (g_TextLogs[2].lines[i].time)
            g_TextLogs[2].lines[i].time--;
        if (g_TextLogs[1].lines[i].time)
            g_TextLogs[1].lines[i].time--;
        if (g_TextLogs[3].lines[i].time)
            g_TextLogs[3].lines[i].time--;
    }
}

// The end of a question.
#define ASKRESET() \
    g_Ask.active = 0; \
    g_Ask.fn = 0; \
    g_Ask.unknown04 = 0; \
    g_Ask.title[0] = 0; \
    g_Ask.text[0] = 0; \
    g_Ask.max = 100; \
    g_Ask.hist = -1

// 0x4638e0: a key of the question: a character, the backspace, the return
// (the answer goes to the function of the question, or is the name of a
// save in the mode 3, and to the history) or the escape; in the mode 1 the
// arrows give the last answers and F1..F10 the texts of the keys.
// near: retail has an epilogue of its own at more returns (28 bytes).
void AskKey(char ch, int ev)
{
    int n;
    int i;

    if (!g_Ask.active)
        return;
    if (g_Ask.active == 1) {
        n = strlen(g_Ask.text);
        switch (ch) {
        case 0:
            switch ((char)ev) {
            case 0x70:
                strcpy(g_Ask.text, g_ChatMacros[0]);
                return;
            case 0x71:
                strcpy(g_Ask.text, g_ChatMacros[1]);
                return;
            case 0x72:
                strcpy(g_Ask.text, g_ChatMacros[2]);
                return;
            case 0x73:
                strcpy(g_Ask.text, g_ChatMacros[3]);
                return;
            case 0x74:
                strcpy(g_Ask.text, g_ChatMacros[4]);
                return;
            case 0x75:
                strcpy(g_Ask.text, g_ChatMacros[5]);
                return;
            case 0x76:
                strcpy(g_Ask.text, g_ChatMacros[6]);
                return;
            case 0x77:
                strcpy(g_Ask.text, g_ChatMacros[7]);
                return;
            case 0x78:
                strcpy(g_Ask.text, g_ChatMacros[8]);
                return;
            case 0x79:
                strcpy(g_Ask.text, g_ChatMacros[9]);
                return;
            case 0x26:
                strcpy(g_Ask.text, g_Ask.last);
                return;
            case 0x28:
                if (++g_Ask.hist > 4)
                    g_Ask.hist = 0;
                strcpy(g_Ask.text, g_AskHist[g_Ask.hist]);
                return;
            }
            break;
        case 8:
            if (n)
                g_Ask.text[n - 1] = 0;
            break;
        case 13:
            g_Ask.active = 0;
            for (i = 0; i < 5; i++)
                if (!_stricmp(g_AskHist[i], g_Ask.text))
                    break;
            if (i >= 5) {
                for (i = 4; i > 0; i--)
                    strcpy(g_AskHist[i], g_AskHist[i - 1]);
                strcpy(g_AskHist[0], g_Ask.text);
            }
            strcpy(g_Ask.last, g_Ask.text);
            g_Ask.fn(g_Ask.text);
            ASKRESET();
            return;
        case 27:
            g_Ask.fn(0);
            ASKRESET();
            return;
        default:
            if (n < g_Ask.max) {
                g_Ask.text[n] = ch;
                g_Ask.text[n + 1] = 0;
                return;
            }
            break;
        }
    } else if (g_Ask.active == 2) {
    } else if (g_Ask.active == 3) {
        n = strlen(g_Ask.text);
        if (ch == 8) {
            if (n)
                g_Ask.text[n - 1] = 0;
        } else if (ch == 13) {
            g_Ask.active = 0;
            for (i = 0; i < 5; i++)
                if (!_stricmp(g_AskHist[i], g_Ask.text))
                    break;
            if (i >= 5) {
                for (i = 4; i > 0; i--)
                    strcpy(g_AskHist[i], g_AskHist[i - 1]);
                strcpy(g_AskHist[0], g_Ask.text);
            }
            strcpy(g_Ask.last, g_Ask.text);
            SaveGame(g_Ask.slot, (int)g_Ask.text);
            g_Ask.active = 0;
            g_Ask.fn = 0;
            g_Ask.unknown04 = 0;
            g_Unknown7c72c0 = 0;
            g_Unknown7c72bc = 0;
            g_Ask.title[0] = 0;
            g_Ask.text[0] = 0;
            g_Ask.max = 100;
            g_Ask.hist = -1;
        } else if (ch == 27) {
            g_Ask.fn(0);
            g_Ask.active = 0;
            g_Ask.fn = 0;
            g_Ask.unknown04 = 0;
            g_Unknown7c72c0 = 0;
            g_Unknown7c72bc = 0;
            g_Ask.title[0] = 0;
            g_Ask.text[0] = 0;
            g_Ask.max = 100;
            g_Ask.hist = -1;
        } else if (n < g_Ask.max) {
            g_Ask.text[n] = ch;
            g_Ask.text[n + 1] = 0;
        }
    }
}

// 0x463f50: a text that the player says: 0 if he said it in the last
// 0x500 ticks, else it goes to the history.
// Retail bug: the shift reads one entry after the end of the history
// (docs/RETAIL_BUGS.md).
int ChatFilter(char *text)
{
    unsigned int now;
    int i;
    int j;

    if (strlen(text) > 59)
        text[59] = 0;
    for (i = 0; i < 16; i++) {
        if (!strcmp(text, g_ChatHist[i].text)) {
            now = g_Time7c72c8;
            if (now - g_ChatHist[i].time > 0x500) {
                for (j = i; j < 16; j++)
                    g_ChatHist[j] = g_ChatHist[j + 1];
                g_ChatHist[15].time = now;
                strcpy(g_ChatHist[15].text, text);
                return 1;
            }
            return 0;
        }
    }
    for (j = 0; j < 16; j++)
        g_ChatHist[j] = g_ChatHist[j + 1];
    g_ChatHist[15].time = g_Time7c72c8;
    strcpy(g_ChatHist[15].text, text);
    return 1;
}

// 0x464060
void LoadPlayerRec(char *name)
{
    ReadPlayerRec(name);
}

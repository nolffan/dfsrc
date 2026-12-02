// overlay.cpp -- the overlays of the game screen: the logs of text (the
// messages, the chat, the reports), the question of a text to the player,
// the chat of the player and its filter, the state of the commands.
// Reconstructed for dfsrc from dfbhd.exe (0x460550..0x464080).

#include <stdio.h>
#include <string.h>
#include "pilot.h"

// client.h's message buffer (client.h and menu.h do not go together).
struct MSGBUF {
    char data[0x400];
    int len;                                    // +0x400
};

extern PLAYERSTATE g_PlayerState;                            // 0x96c290
extern MSGBUF g_Msg;                                         // 0x71e0b8 (clientmsg.cpp)

CHATLINE g_ChatHist[16];                                     // 0x8723b8
ASK g_Ask;                                                   // 0x879a0c
unsigned int g_LastChat;                                     // 0x879b50

int g_872360;                                                // 0x872360
int g_872364;                                                // 0x872364
int g_ControlKeys;                                           // 0x87236c
int g_PlayerRec872368;                                       // 0x872368, the replay file has ended
short g_CmdAxes[8];                                          // 0x872384
CMDREC g_ReplayRec;                                          // 0x8723a4, the next command of the replay file

extern "C" {
void Unknown463570(int target);                              // 0x463570
void Unknown45fdf0(int target);                              // 0x45fdf0 (pilot.cpp)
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
    Unknown463570(frame);
    if (!g_CmdReplay) {
        Unknown45fdf0(frame);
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
    return (g_MouseDown[(b - 1) >> 5] & (1 << ((b - 1) & 31))) != 0;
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
        if (!g_ReplayLevelOn) {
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
        if (!g_ReplayLevelOn) {
            sprintf(buf, "%s: %s", (char *)g_PlayerState.player + 0xc8, text);
            g_Msg.len = BuildCharText(g_Msg.data, 0x400, 4, buf);
            NetSend(11, 1, 0x50, g_Msg.data, g_Msg.len);
            g_LastChat = g_Time7c72c8;
        }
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

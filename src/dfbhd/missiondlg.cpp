// missiondlg.cpp -- the speech of a mission: the dialog file of the
// mission (%s.pwf, %s.lwf: "Mission Dialog"), the dialogs in the queue,
// and the radio speech.
// Reconstructed for dfsrc from dfbhd.exe (0x442460..0x443500).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dialog.h"
#include "sound.h"
#include "player.h"

// The part of a dialog that is said (0x7fab58, 0x24 bytes). The volume
// function of the dialogs (DialogVolume 0x4bd590, dbf.cpp) gets it as a
// DLGVOLUME and writes +0x18, +0x1c and +0x20: these are the arguments of
// the sound (g_RadioA, g_RadioCount, g_RadioB). Before, our source had
// the three as globals of their own and g_DlgSay of 0x18 bytes: the volume
// function wrote after g_DlgSay, and the speech of the missions played
// with the pitch 0: no sound (docs/TOUR.md, the second tour).
struct DLGSAY {
    char *text;                                 // +0x00, the text of the part
    void *sound;                                // +0x04
    char unknown08;                             // +0x08
    int unknown0c;                              // +0x0c
    int unknown10;                              // +0x10
    int unknown14;                              // +0x14
    int radioa;                                 // +0x18 (0x7fab70)
    unsigned int radiocount;                    // +0x1c (0x7fab74), the flags of the sound, then the volume
    int radiob;                                 // +0x20 (0x7fab78), 0x10000
};

DLGSAY g_DlgSay;                                             // 0x7fab58
#define g_RadioA (g_DlgSay.radioa)                           // 0x7fab70
#define g_RadioCount (g_DlgSay.radiocount)                   // 0x7fab74
#define g_RadioB (g_DlgSay.radiob)                           // 0x7fab78

// The radio speech (dialog.h).
void *g_RadioSound;                                          // 0x7fab7c
// The speech sounds that play (0x7fab80) and their names (0x7faf80).
void *g_SpeechSounds[256];                                   // 0x7fab80
char *g_SpeechNames[256];                                    // 0x7faf80
MISSIONDLG g_MissionDlg;                                     // 0x7fb380
unsigned int g_DialogNames;                                  // 0x7fb570
int g_NumSpeech;                                             // 0x7fb574
char *g_DialogNameList[256];                                 // 0x7fb578 (at most 0x100 names)

extern "C" void UpdateSpeech(void);                          // 0x442460

// 0x442460: removes the speech sounds that ended. The data of a sound of
// the bank of the mission is freed when no other sound plays it.
void UpdateSpeech(void)
{
    SNDENTRY *e;
    int i;
    int j;

    for (i = 0; i < g_NumSpeech; i++) {
        if (snd_Unknown56bb80(g_SpeechSounds[i]))
            continue;
        for (j = 0; j < g_NumSpeech; j++) {
            if (j != i && strcmp(g_SpeechNames[i], g_SpeechNames[j]) == 0)
                goto shared;
        }
        e = FindSound(g_SpeechNames[i], (SNDBANK *)g_MissionDlg.bank);
        if (e && e->loaded) {
            if (e->data)
                fmem_Free(e->data);
            e->data = 0;
            e->loaded = 0;
        }
shared:
        g_SpeechSounds[i] = g_SpeechSounds[g_NumSpeech - 1];
        g_SpeechNames[i] = g_SpeechNames[g_NumSpeech - 1];
        g_NumSpeech--;
        i--;
    }
}

extern "C" int LoadDialogs(char *name);                      // 0x4425a0

// 0x4425a0: loads the dialog file of a mission ("DLG0": the definitions,
// then the dialogs) and the sound bank of its speech (%s.lwf, else %s.pwf).
int LoadDialogs(char *name)
{
    int hdr[7];
    char entry[0x34];
    char buf[0x108];
    DLGNODE *node;
    DLGNODE *p;
    unsigned int i;

    memset(&g_MissionDlg, 0, sizeof(g_MissionDlg));
    if (!name || file_OpenEx(name) == -1)
        return 0;
    file_ReadEx(hdr, sizeof(hdr));
    if (hdr[0] == 0x30474c44) {
        g_MissionDlg.unknown08 = hdr[3];
        g_MissionDlg.unknown00 = hdr[5];
        g_MissionDlg.buffer = fmem_AllocNamed(hdr[3] * 32, 4, 0, "DlgMgr IDDEFS");
        if (g_MissionDlg.buffer) {
            file_SeekEx(hdr[4], 0);
            file_ReadEx(g_MissionDlg.buffer, g_MissionDlg.unknown08 * 32);
            file_SeekEx(hdr[6], 0);
            for (i = 0; i < (unsigned int)g_MissionDlg.unknown00; i++) {
                node = (DLGNODE *)fmem_AllocNamed(sizeof(DLGNODE), 4, 0, "_DLGPTR");
#ifdef DFSRC_MODERN
                if (!node) {    // the test before the use (RETAIL_BUGS.md)
                    file_CloseEx();
                    FreeDialogs();
                    return 0;
                }
#endif
                memset(node, 0, sizeof(DLGNODE));
                if (!g_MissionDlg.list) {
                    g_MissionDlg.list = node;
                } else {
                    for (p = g_MissionDlg.list; p->next; p = p->next)
                        ;
                    p->next = node;
                }
                if (!node) {
                    file_CloseEx();
                    FreeDialogs();
                    return 0;
                }
                file_ReadEx(entry, sizeof(entry));
                node->entry = (DLGENTRY *)fmem_AllocNamed(*(int *)(entry + 0x1c) * 0x44 + 0x34, 4, 0, "MEMORY DIALOG");
                if (!node->entry) {
                    file_CloseEx();
                    FreeDialogs();
                    return 0;
                }
                file_SeekEx(-0x34, 1);
                file_ReadEx(node->entry, *(int *)(entry + 0x1c) * 0x44 + 0x34);
            }
            file_CloseEx();
            name = strtok(name, ".");
            if (name) {
                sprintf(buf, "%s.lwf", name);
                if (!file_ExistsEx(buf))
                    sprintf(buf, "%s.pwf", name);
                LoadSoundBank(buf, g_MissionDlg.bank);
            }
            g_NumSpeech = 0;
            g_DialogNames = 0;
            return 1;
        }
    }
    file_CloseEx();
    return 0;
}

// 0x443330: tests that the dialog n ("dlg%.3d") is in the queue.
int DialogQueued(int n)
{
    char name[0x40];
    unsigned int i;

    sprintf(name, "dlg%.3d", n);
    for (i = 0; i < g_MissionDlg.queued; i++) {
        if (strcmp(g_MissionDlg.queue[i].entry->name, name) == 0)
            return 1;
    }
    return 0;
}

// 0x442890: frees the dialogs of the mission.
void FreeDialogs(void)
{
    DLGNODE *n;
    DLGNODE *next;

    memset(g_MissionDlg.queue, 0, sizeof(g_MissionDlg.queue));
    g_MissionDlg.queued = 0;
    g_DialogNames = 0;
    fmem_Free(g_MissionDlg.buffer);
    for (n = g_MissionDlg.list; n; n = next) {
        next = n->next;
        fmem_Free(n->entry);
        fmem_Free(n);
    }
    CloseSoundBank((struct SNDBANK *)g_MissionDlg.bank);
    memset(&g_MissionDlg, 0, sizeof(g_MissionDlg));
}

// Puts a dialog into the queue.
inline int QueueDialog(DLGENTRY *e)
{
    unsigned int i;

    g_DialogNameList[g_DialogNames++] = e->name;
    if (g_DialogNames == 0x100)
        g_DialogNames = 0xff;
    for (i = 0; i < 16; i++) {
        if (g_MissionDlg.queue[i].entry == 0) {
            g_MissionDlg.queue[i].entry = e;
            g_MissionDlg.queue[i].part = 0;
            g_MissionDlg.queue[i].time = 0;
            g_MissionDlg.queued++;
            return 1;
        }
    }
    return 0;
}

// 0x442900: puts the dialog with the name name into the queue.
int PlayNamedDialog(char *name)
{
    char buf[0x40];
    DLGNODE *n;
    DLGENTRY *e;

    if (g_PlayerState.player) {
        sprintf(buf, "%s", name);
        for (n = g_MissionDlg.list; n; n = n->next) {
            e = n->entry;
            if (strcmp(e->name, buf) == 0)
                return QueueDialog(e);
        }
    }
    for (n = g_MissionDlg.list; n; n = n->next) {
        e = n->entry;
        if (strcmp(e->name, name) == 0)
            return QueueDialog(e);
    }
    return 0;
}

// Removes the dialog i from the queue and moves the others up.
inline int Dequeue(unsigned int i)
{
    unsigned int j;

    g_MissionDlg.queued--;
    memset(&g_MissionDlg.queue[i], 0, sizeof(DLGQUEUED));
    for (j = 1; j < 16; j++) {
        if (g_MissionDlg.queue[j - 1].entry == 0) {
            g_MissionDlg.queue[j - 1] = g_MissionDlg.queue[j];
            memset(&g_MissionDlg.queue[j], 0, sizeof(DLGQUEUED));
        }
    }
    return 1;
}

// 0x442a90: removes the dialog with the name name from the queue (not
// inlined into UpdateDialogs).
#pragma auto_inline(off)
int StopNamedDialog(char *name)
{
    char buf[0x40];
    unsigned int i;

    sprintf(buf, "%s", name);
    for (i = 0; i < g_MissionDlg.queued; i++) {
        if (strcmp(g_MissionDlg.queue[i].entry->name, buf) == 0)
            return Dequeue(i);
    }
    for (i = 0; i < g_MissionDlg.queued; i++) {
        if (strcmp(g_MissionDlg.queue[i].entry->name, name) == 0)
            return Dequeue(i);
    }
    return 0;
}
#pragma auto_inline(on)

// 0x442c40
void SetDialogMax(int n)
{
    g_MissionDlg.max = n;
}

// 0x442c50
void SetDialogVolumeFn(int (*fn)(DLGVOLUME *))
{
    g_MissionDlg.volume = fn;
}

// 0x442c60
void SetDialogTextFn(void (*fn)(char *))
{
    g_MissionDlg.text = fn;
}

// 0x442c70: empties the queue.
void ClearDialogQueue(void)
{
    memset(g_MissionDlg.queue, 0, sizeof(g_MissionDlg.queue));
    g_MissionDlg.queued = 0;
    g_DialogNames = 0;
}

// 0x442c90: says the dialog with the name name.
void PlayerSay(int id, char *name, int unknown)
{
    DLGNODE *n;
    DLGENTRY *e;

    for (n = g_MissionDlg.list; n; n = n->next) {
        e = n->entry;
        if (strcmp(e->name, name) == 0) {
            SayDialog(id, e, unknown, (int *)&name);
            return;
        }
    }
}

extern TEXTRES *g_GameTexts;                                 // 0x95b8dc
extern int g_Unknowna033c0;                                  // 0xa033c0

// The number of parts of a dialog.
#define DLGPARTS(e) (*(unsigned int *)((char *)(e) + 0x1c))

extern "C" {
void UpdateDialogs(int pause);                               // 0x443140
void ServerText(char *text, int v);                          // 0x4a6cb0 (short in server.h)
void PlayDialogPart(DLGENTRY *e, int part, int *time);       // 0x442d00
void Report(char *text, int color, int time);                // 0x462eb0
}

// 0x442d00: says a part of a dialog: its sound (time: its length) and its
// text (the "Mission Dialog" texts by the name of the part, else by the
// number after its last '_').
// near: one lea has its base and index registers swapped (the end of the
// name: retail lea -1(s, len), ours lea -1(len, s)). Tried: strlen(s) + s,
// &s[strlen(s) - 1], s + (strlen(s) - 1), s - 1 + strlen(s), a len local,
// p--, p += strlen(p), (int) casts, s + strlen(p + 0x1c) - 1, s - 1 then
// p += strlen(s), &s[strlen(s)] - 1, an unsigned n in a block. SayDialog
// has the same difference.
void PlayDialogPart(DLGENTRY *e, int part, int *time)
{
    char buf[0x100];
    char *p;
    char *name;
    char *s;
    TEXTENTRY *t;
    unsigned int rate;

    p = (char *)e + 0x34 + part * 0x44;
    name = p + 4;
    g_DlgSay.sound = GetSound(name, (SNDBANK *)g_MissionDlg.bank);
    g_RadioCount = GetSoundFlags(name, (SNDBANK *)g_MissionDlg.bank);
    g_DlgSay.unknown08 = p[0x34];
    g_DlgSay.unknown0c = *(int *)(p + 0x38);
    g_DlgSay.unknown10 = *(int *)(p + 0x3c);
    g_DlgSay.unknown14 = *(int *)(p + 0x40);
    g_DlgSay.text = 0;
    if (!g_DlgSay.sound) {
        p[0x1b] = 0;
        sprintf(buf, "EX Cannot load audio: %s", name);
        Report(buf, 0xffff2222, 0x3a2);
        *time = 12;
    } else {
        rate = (((int *)g_DlgSay.sound)[2] >> 14) * 44100 >> 14;
        if (rate)
            *time = (((int *)g_DlgSay.sound)[1] * g_MissionDlg.max + rate) / rate * 2;
        else
            *time = 12;
    }
    if (g_GameTexts) {
        t = text_Find(g_GameTexts, "Mission Dialog", name);
        if (t) {
            g_DlgSay.text = t->text;
        } else {
            s = p + 0x1c;
            p = s + strlen(s) - 1;
            while (p[-1] != '_') {
                if (p < s)
                    goto said;
                p--;
            }
            if (p > s) {
                t = text_Entry(g_GameTexts, atol(p));
                if (t)
                    g_DlgSay.text = t->text;
            }
        }
    }
said:
    g_RadioSound = 0;
    if (g_MissionDlg.volume((DLGVOLUME *)&g_DlgSay)) {
        if (g_DlgSay.sound && !g_Unknowna033c0) {
            g_RadioSound = (void *)((int (*)(int, void *, int, int, int, int))snd_Unknown56bba0)(3, g_DlgSay.sound, g_RadioA, g_RadioCount, 0, g_RadioB);
            g_SpeechSounds[g_NumSpeech] = g_RadioSound;
            g_SpeechNames[g_NumSpeech] = name;
            g_NumSpeech++;
        }
        if (g_MissionDlg.text && g_DlgSay.text)
            g_MissionDlg.text(g_DlgSay.text);
    }
}

// 0x442f00: near: as 0x442d00 (the same `lea`). Says a part of a dialog
// with the sound of the speaker id ("%d%s"), else the common sound.
void SayDialog(int id, DLGENTRY *e, int part, int *time)
{
    char snd[0x80];
    char buf[0x100];
    char *p;
    char *name;
    char *s;
    TEXTENTRY *t;
    unsigned int rate;

    p = (char *)e + 0x34 + part * 0x44;
    name = p + 4;
    sprintf(snd, "%d%s", id, name);
    g_DlgSay.sound = GetSound(snd, (SNDBANK *)g_MissionDlg.bank);
    g_RadioCount = GetSoundFlags(snd, (SNDBANK *)g_MissionDlg.bank);
    if (!g_DlgSay.sound) {
        g_DlgSay.sound = GetSound(name, (SNDBANK *)g_MissionDlg.bank);
        g_RadioCount = GetSoundFlags(name, (SNDBANK *)g_MissionDlg.bank);
    }
    g_DlgSay.unknown08 = p[0x34];
    g_DlgSay.unknown0c = *(int *)(p + 0x38);
    g_DlgSay.unknown10 = *(int *)(p + 0x3c);
    g_DlgSay.unknown14 = *(int *)(p + 0x40);
    g_DlgSay.text = 0;
    if (!g_DlgSay.sound) {
        p[0x1b] = 0;
        sprintf(buf, "EX Cannot load audio: %s", name);
        Report(buf, 0xffff2222, 0x3a2);
        *time = 12;
    } else {
        rate = (((int *)g_DlgSay.sound)[2] >> 14) * 44100 >> 14;
        if (rate)
            *time = (((int *)g_DlgSay.sound)[1] * g_MissionDlg.max + rate) / rate * 2;
        else
            *time = 12;
    }
    if (g_GameTexts) {
        t = text_Find(g_GameTexts, "Mission Dialog", name);
        if (t) {
            g_DlgSay.text = t->text;
        } else {
            s = p + 0x1c;
            p = s + strlen(s) - 1;
            while (p[-1] != '_') {
                if (p < s)
                    goto said;
                p--;
            }
            if (p > s) {
                t = text_Entry(g_GameTexts, atol(p));
                if (t)
                    g_DlgSay.text = t->text;
            }
        }
    }
said:
    g_RadioSound = 0;
    if (g_MissionDlg.volume((DLGVOLUME *)&g_DlgSay)) {
        if (g_DlgSay.sound && !g_Unknowna033c0) {
            g_RadioSound = (void *)((int (*)(int, void *, int, int, int, int))snd_Unknown56bba0)(3, g_DlgSay.sound, g_RadioA, g_RadioCount, 0, g_RadioB);
            g_SpeechSounds[g_NumSpeech] = g_RadioSound;
            g_SpeechNames[g_NumSpeech] = name;
            g_NumSpeech++;
        }
        if (g_MissionDlg.text && g_DlgSay.text)
            g_MissionDlg.text(g_DlgSay.text);
    }
}

// 0x443140: the dialogs of the queue: the next part of each when the last
// sound ended and its pause is over; a dialog with no more parts leaves the
// queue.
#define Q g_MissionDlg.queue[i]
void UpdateDialogs(int pause)
{
    DLGENTRY *e;
    char *p;
    int time;
    unsigned int i;

    if (!g_MissionDlg.volume)
        return;
    if (g_Unknowna033c0)
        RadioSpeech(1);
    time = 0;
    for (i = 0; i < g_MissionDlg.queued; i++) {
        if (!(Q.time & 0x7fffffff)) {
            e = Q.entry;
            p = (char *)e + 0x34 + Q.part * 0x44;
            if (g_NumSpeech && !(Q.time & 0x80000000)
                && snd_Unknown56bb80(g_SpeechSounds[g_NumSpeech - 1]))
                continue;
            if (Q.paused && !(Q.time & 0x80000000) && Q.part < DLGPARTS(e)) {
                Q.time = (unsigned int)((unsigned char)p[0x35] * g_MissionDlg.max) / 10 + 0x80000000;
                if (Q.time & 0x7fffffff)
                    continue;
            }
            if (Q.part < DLGPARTS(e)) {
                PlayDialogPart(e, Q.part, &time);
                ServerText(e->name, Q.part);
            }
            if (Q.part < DLGPARTS(e)) {
                Q.part++;
                Q.time = time;
                Q.paused = 0;
            } else if (!(Q.time & 0x7fffffff)) {
                StopNamedDialog(e->name);
                i--;
            }
        } else if (Q.paused) {
            Q.time--;
        } else if (pause || g_Unknowna033c0) {
            Q.paused = 1;
        }
    }
    UpdateSpeech();
}
#undef Q

// 0x4433c0: tests that the dialog n ("dlg%.3d") was said and is not in
// the queue any more.
int DialogDone(int n)
{
    char name[0x40];
    unsigned int i;

    sprintf(name, "dlg%.3d", n);
    for (i = 0; i < g_DialogNames; i++) {
        if (strcmp(g_DialogNameList[i], name) == 0) {
            for (i = 0; i < g_MissionDlg.queued; i++) {
                if (strcmp(g_MissionDlg.queue[i].entry->name, name) == 0)
                    return 0;
            }
            return 1;
        }
    }
    return 0;
}

// 0x4434a0: plays the next part of the radio speech, or stops it.
void RadioSpeech(int on)
{
    if (g_RadioCount >= 1 && on) {
        // nlib.h declares the arguments as char (P12); they are int.
        ((int (*)(void *, int, int, int, int))snd_Unknown56bad0)(g_RadioSound, g_RadioA, g_RadioCount, 0, g_RadioB);
        g_RadioCount--;
        return;
    }
    snd_Unknown56ba40(g_RadioSound);
}

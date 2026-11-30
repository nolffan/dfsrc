// missiondlg.cpp -- the speech of a mission: the dialog file of the
// mission (%s.pwf, %s.lwf: "Mission Dialog"), the dialogs in the queue,
// and the radio speech.
// Reconstructed for dfsrc from dfbhd.exe (0x442460..0x443500).

#include <stdio.h>
#include <string.h>
#include "dialog.h"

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
            g_MissionDlg.queue[i].unknown04 = 0;
            g_MissionDlg.queue[i].unknown08 = 0;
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

    if (g_Player) {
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

// 0x442a90: removes the dialog with the name name from the queue.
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
            SayDialog(id, e, unknown, &name);
            return;
        }
    }
}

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

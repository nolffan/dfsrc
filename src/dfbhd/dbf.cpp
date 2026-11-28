// dbf.cpp -- the sounds of a mission: the sound banks, the dialog file
// (.dbf), the sound table, the position and velocity of the listener,
// the sounds of the dialogs.
// Reconstructed for dfsrc from dfbhd.exe (0x4bd560..0x4be1f0). The name
// of the file is ours (from the extension "dbf").

#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "game.h"

// A sound of the table of the game (0x24 bytes, .data 0x6403d8).
struct SOUNDNAME {
    char name[32];
    int *sound;
};

// A sound that a dialog plays (0x20 bytes).
struct DLGSOUND {
    int unknown00;                              // +0x00
    int sound;                                  // +0x04
    int unknown08;                              // +0x08
    int unknown0c;                              // +0x0c
    int channel;                                // +0x10
    int unknown14;                              // +0x14
    int volume;                                 // +0x18
    short unknown1c;                            // +0x1c
};

// The volume of a dialog sound (0x4bd590's argument).
struct DLGVOLUME {
    char unknown00[0x18];
    int unknown18;                              // +0x18
    unsigned int volume;                        // +0x1c
    int unknown20;                              // +0x20
};

// A loaded sound file of a mission (0x40 bytes).
struct MISSIONSOUND {
    char unknown00[0x30];
    void *data;                                 // +0x30
    int unknown34;                              // +0x34
    int flags;                                  // +0x38, 4: data is allocated
    int unknown3c;                              // +0x3c
};

// The position of the listener (0x14 bytes).
struct LISTENER {
    int x, y, z;
    int unknown0c;
    int unknown10;
};

// A channel of the dialog sounds (0x2c bytes, 511 of them at 0x9fbb10).
struct DLGCHANNEL {
    void *data;                                 // +0x00
    int sound;                                  // +0x04
    int pos[3];                                 // +0x08
    int vel[3];                                 // +0x14
    int volume;                                 // +0x20
    short unknown24;                            // +0x24
    short unknown26;                            // +0x26
    signed char channel;                        // +0x28
    char unknown29;                             // +0x29
    unsigned char part;                         // +0x2a
    char unknown2b;
};

// A sound file (its length at +0x48).
struct SOUNDDATA {
    char unknown00[0x24];
    unsigned int parts;                         // +0x24
    char unknown28[0x48 - 0x28];
    int length;                                 // +0x48
};

extern "C" {
int LoadSoundBank(char *name, char *bank);                   // 0x5626e0
void FreeSoundBank(char *bank);                              // 0x5627a0
int FindBankSound(char *name, char *bank);                   // 0x562a40
int FileExists2(char *name);                                 // 0x564200
void SetExtension(char *name, char *ext);                    // 0x4c5f90
void ShowMessage2(char *text, int a, int b);                 // 0x462cb0
void SetChannel(int channel, int on);                        // 0x44dbe0
void LoadDialogFile(char *name);                             // 0x4425a0
void SetDialogMax(int n);                                    // 0x442c40
void SetDialogVolumeFn(int (*fn)(DLGVOLUME *));              // 0x442c50
void SetDialogTextFn(void (*fn)(char *));                    // 0x442c60
void Unknown442c70(void);
void Unknown442460(void);
void Unknown442890(void);
void Unknown56ba30(void);
void StopSound(int sound);                                   // 0x56ba40
void MemFree(void *p);                                       // 0x563a20
void PlayDialog(DLGSOUND *sound);                            // 0x4bda00

void Unknown4bd570(void);
int DialogVolume(DLGVOLUME *v);
void DialogText(char *text);
void LoadMissionSounds(char *bank, char *bank2);
void Unknown4bd7a0(void);
void FreeMissionSounds(void);
void EndMissionSounds(void);
void EndMissionSounds2(void);
void MoveListener(LISTENER *pos);
void PlayDialogSound(int a, int sound, int c, int channel, int e, int volume, short g, int h);
void ClearDialogSound(int sound);
int SoundLength(SOUNDDATA *data);
}

// The initialiser of the sound state (0x4bd560) is empty.
struct SOUNDSTATE {
    SOUNDSTATE() {}
};

SOUNDSTATE g_SoundState;

extern int g_Unknowna02240;                                  // 0xa02240
extern int g_Unknowna01fe4;                                  // 0xa01fe4
extern int g_DialogVolume;                                   // 0x9f2138
extern int g_Unknown9fbacc;                                  // 0x9fbacc
extern int g_Unknowna01fe8;                                  // 0xa01fe8
extern int g_HaveBank;                                       // 0x9fbac4
extern int g_HaveBank2;                                      // 0x9fbac8
extern char g_SoundBank[];                                   // 0x9fb900
extern char g_SoundBank2[];                                  // 0x9fb9d0
extern char g_DialogName[];                                  // 0x7156ec
extern char g_Unknown9f1f62[];                               // 0x9f1f62
extern SOUNDNAME g_SoundNames[];                             // 0x6403d8
extern int g_NumSoundNames;                                  // 0x6416f8
extern int g_Unknown96c744[9];                               // 0x96c744
extern int g_Unknowna012e4[0x300];                           // 0xa012e4
extern int g_Sounds[6];                                      // 0x9fbaf8
extern MISSIONSOUND *g_MissionSounds;                        // 0x9fbad4
extern int g_NumMissionSounds;                               // 0x9fbad8
extern int g_Unknown9fbb10[0x15f5];                          // 0x9fbb10
extern DLGCHANNEL g_DialogChannels[511];                     // 0x9fbb10
extern int g_Frame;                                          // 0x9f374c
extern LISTENER g_Listener;                                  // 0x9fbaa0
extern int g_ListenerVel[3];                                 // 0x9fbab4

// 0x4bd570
void Unknown4bd570(void)
{
    g_Unknowna02240 = 0xff;
    g_Unknowna01fe4 = 0;
}

// 0x4bd590: gives a dialog sound the volume of the dialogs; 0 when the
// dialogs are off.
int DialogVolume(DLGVOLUME *v)
{
    if (!g_DialogVolume)
        return 0;
    v->unknown18 = 0;
    v->unknown20 = 0x10000;
    if (v->volume)
        v->volume = v->volume * g_DialogVolume >> 8;
    else
        v->volume = g_DialogVolume * 255 >> 8;
    return 1;
}

// 0x4bd5f0: shows the text of a dialog.
void DialogText(char *text)
{
    if (text && strlen(text))
        ShowMessage2(text, -1, 0x3a2);
}

// 0x4bd620: loads the sound banks and the dialog file of a mission and
// finds the sounds of the table.
void LoadMissionSounds(char *bank, char *bank2)
{
    char name[80];
    int i;

    g_Unknown9fbacc = 0x14a0000;
    g_Unknowna01fe8 = 0;
    g_HaveBank = LoadSoundBank(bank, g_SoundBank) != 0;
    if (FileExists2(bank2))
        g_HaveBank2 = LoadSoundBank(bank2, g_SoundBank2) != 0;
    else
        g_HaveBank2 = 0;
    for (i = 0; i < 6; i++)
        SetChannel(i + 4, 1);
    strcpy(name, g_DialogName[0] ? g_DialogName : g_Unknown9f1f62);
    SetExtension(name, "dbf");
    if (FileExists2(name)) {
        LoadDialogFile(name);
        SetDialogMax(0x3e);
        SetDialogVolumeFn(DialogVolume);
        SetDialogTextFn(DialogText);
    }
    for (i = 0; i < g_NumSoundNames; i++)
        *g_SoundNames[i].sound = FindBankSound(g_SoundNames[i].name, g_SoundBank2);
    for (i = 0; i < g_NumSoundNames; i++)
        if (!*g_SoundNames[i].sound)
            *g_SoundNames[i].sound = FindBankSound(g_SoundNames[i].name, g_SoundBank);
    memset(g_Unknown96c744, 0, sizeof(g_Unknown96c744));
    memset(g_Unknowna012e4, 0, sizeof(g_Unknowna012e4));
}

// 0x4bd7a0
void Unknown4bd7a0(void)
{
    Unknown56ba30();
    memset(g_Sounds, 0, sizeof(g_Sounds));
}

#pragma auto_inline(off)
// 0x4bd7c0: stops the sounds and frees the sound files of the mission.
void FreeMissionSounds(void)
{
    int i;

    for (i = 0; i < 6; i++)
        if (g_Sounds[i]) {
            StopSound(g_Sounds[i]);
            g_Sounds[i] = 0;
        }
    for (i = 0; i < g_NumMissionSounds; i++) {
        if (g_MissionSounds[i].flags & 4)
            MemFree(g_MissionSounds[i].data);
        g_MissionSounds[i].data = 0;
        g_MissionSounds[i].flags &= ~4;
    }
    memset(g_Unknown9fbb10, 0, sizeof(g_Unknown9fbb10));
}

#pragma auto_inline(on)

// 0x4bd850: the end of the sounds of a mission.
void EndMissionSounds(void)
{
    int i;

    Unknown442c70();
    Unknown56ba30();
    FreeMissionSounds();
    Unknown442460();
    for (i = 0; i < 6; i++)
        SetChannel(i + 4, 0);
    FreeSoundBank(g_SoundBank);
    FreeSoundBank(g_SoundBank2);
}

// 0x4bd8a0: the same, then 0x442890.
void EndMissionSounds2(void)
{
    int i;

    Unknown442c70();
    Unknown56ba30();
    FreeMissionSounds();
    Unknown442460();
    for (i = 0; i < 6; i++)
        SetChannel(i + 4, 0);
    FreeSoundBank(g_SoundBank);
    FreeSoundBank(g_SoundBank2);
    Unknown442890();
}

// 0x4bd8f0: moves the listener and computes its velocity over the frames
// (0 when it jumps).
void MoveListener(LISTENER *pos)
{
    int frames;
    int dx, dy, dz;

    frames = g_Frame;
    if (!frames)
        return;
    dx = g_Listener.x - pos->x;
    dy = g_Listener.y - pos->y;
    dz = g_Listener.z - pos->z;
    g_Listener.x = pos->x;
    g_Listener.y = pos->y;
    g_Listener.z = pos->z;
    g_Listener.unknown0c = pos->unknown0c;
    g_Listener.unknown10 = pos->unknown10;
    if (frames == 1) {
        g_ListenerVel[0] = dx;
        g_ListenerVel[1] = dy;
        g_ListenerVel[2] = dz;
    } else {
        g_ListenerVel[0] = dx / frames;
        g_ListenerVel[1] = dy / frames;
        g_ListenerVel[2] = dz / frames;
    }
    if (abs(g_ListenerVel[0]) > 0x19ce7) {
        g_ListenerVel[0] = 0;
        g_ListenerVel[1] = 0;
        g_ListenerVel[2] = 0;
    }
}

// 0x4bd9b0
void PlayDialogSound(int a, int sound, int c, int channel, int e, int volume, short g, int h)
{
    DLGSOUND s;

    if (!sound)
        return;
    s.unknown00 = a;
    s.sound = sound;
    s.unknown08 = c;
    s.channel = channel;
    s.unknown14 = e;
    s.volume = volume;
    s.unknown1c = g;
    s.unknown0c = h;
    PlayDialog(&s);
}

// 0x4bdbc0: frees the dialog channels that play a sound.
void ClearDialogSound(int sound)
{
    int i;
    DLGCHANNEL *c;

    for (i = 0, c = g_DialogChannels; i < 511; i++, c++)
        if (c->sound == sound)
            memset(c, 0, sizeof(DLGCHANNEL));
}

// 0x4be1d0: the length of a sound in 16.16 (its +0x48), 0 without one.
int SoundLength(SOUNDDATA *data)
{
    if (!data)
        return 0;
    return data->length << 16;
}

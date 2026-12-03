// dbf.cpp -- the sounds of a mission: the sound banks, the dialog file
// (.dbf), the sound table, the position and velocity of the listener,
// the sounds of the dialogs, the dialogs by number (dlg%03i), the sounds
// with a timeout, the sounds that start after a delay (the time that the
// sound takes to come to the listener), the radio queue of the player,
// the sounds at a position.
// Reconstructed for dfsrc from dfbhd.exe (0x4bd560..0x4bf500?): one
// object; ObjectAmbient (0x4beba0) inlines ClearDialogSound (0x4bdbc0).
// The name of the file is ours (from the extension "dbf").

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "object.h"
#include "game.h"
#include "nlib.h"
#include "menustack.h"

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

// A sound with a timeout (8 bytes, 32 of them at 0xa01ee4).
struct TIMEDSOUND {
    int sound;
    int time;
};

// A sound that starts after a delay (0x18 bytes, 128 of them at
// 0xa012e4).
struct DELAYSOUND {
    int flags;                                  // +0x00, 1: used, 2: a sound of the bank
    int delay;                                  // +0x04, in frames
    int sound;                                  // +0x08
    VECTOR pos;                                 // +0x0c
};

extern "C" {
int LoadSoundBank(char *name, char *bank);                   // 0x5626e0
void FreeSoundBank(char *bank);                              // 0x5627a0
int FindBankSound(char *name, char *bank);                   // 0x562a40
void SetExtension(char *name, char *ext);                    // 0x4c5f90
void ShowText(char *text, int a, int b);                 // 0x462cb0
void SetChannel(int channel, int on);                        // 0x44dbe0
void LoadDialogFile(char *name);                             // 0x4425a0
void SetDialogMax(int n);                                    // 0x442c40
void SetDialogVolumeFn(int (*fn)(DLGVOLUME *));              // 0x442c50
void SetDialogTextFn(void (*fn)(char *));                    // 0x442c60
void Unknown442c70(void);
void UpdateSpeech(void);
void Unknown442890(void);
void snd_Unknown56ba30(void);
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
extern int g_DialogVolume;                                   // 0x9f2138 (links.cpp)
extern int g_Unknown9fbacc;                                  // 0x9fbacc
extern int g_Unknowna01fe8;                                  // 0xa01fe8
extern int g_HaveBank;                                       // 0x9fbac4
extern int g_HaveBank2;                                      // 0x9fbac8
extern char g_SoundBank[];                                   // 0x9fb900
extern char g_SoundBank2[];                                  // 0x9fb9d0
// Fields of g_MapHeader (0x715698, a MAPHEADER of items.cpp: 0x268 bytes).
struct MAPHEADER;
extern "C" MAPHEADER g_MapHeader;                            // 0x715698
#define g_DialogName ((char *)&g_MapHeader + 0x54)           // 0x7156ec
extern char g_9f1f62[];                                      // 0x9f1f62 (links.cpp)
extern SOUNDNAME g_SoundNames[];                             // 0x6403d8
extern int g_NumSoundNames;                                  // 0x6416f8
extern int g_Unknown96c744[9];                               // 0x96c744
extern int g_Frame;                                          // 0x9f374c

// The .bss of the sounds (0x9fb900..0xa02250). The size of a block that
// no code reads to its end comes from the address of the next global.
char g_SoundBank[0xd0];                                      // 0x9fb900, a SNDBANK (sound.h)
char g_SoundBank2[0xd0];                                     // 0x9fb9d0, a SNDBANK
LISTENER g_Listener;                                         // 0x9fbaa0
int g_ListenerVel[3];                                        // 0x9fbab4
int g_HaveBank;                                              // 0x9fbac4
int g_HaveBank2;                                             // 0x9fbac8
int g_SoundSpeed;                                            // 0x9fbacc, 16.16
MISSIONSOUND *g_MissionSounds;                               // 0x9fbad4
int g_NumMissionSounds;                                      // 0x9fbad8
int g_Sounds[6];                                             // 0x9fbaf8
DLGCHANNEL g_DialogChannels[511];                            // 0x9fbb10
DELAYSOUND g_DelaySounds[128];                               // 0xa012e4
TIMEDSOUND g_TimedSounds[32];                                // 0xa01ee4
int g_SavedVolume;                                           // 0xa01fe4
int g_Unknowna01fe8;                                         // 0xa01fe8
int g_ArriveSound;                                           // 0xa0200c (farp.cpp)
int g_WingSound;                                             // 0xa02010 (wingman.cpp)
int g_RefuelSound;                                           // 0xa02018 (farp.cpp)
int g_HealSound;                                             // 0xa0201c (airweapons.cpp)
int g_RangeSound;                                            // 0xa02024 (waypoint.cpp)
void *g_a02080;                                              // 0xa02080, a sound (explode.cpp)
void *g_a02088;                                              // 0xa02088
void *g_a0208c;                                              // 0xa0208c
void *g_a0209c;                                              // 0xa0209c
void *g_a020a0;                                              // 0xa020a0
void *g_a020a4;                                              // 0xa020a4
void *g_a020ac;                                              // 0xa020ac
int g_Unknowna02124;                                         // 0xa02124, a sound (cinema.cpp)
int g_HitSound;                                              // 0xa02134 (savegame.cpp)
int g_RespawnEffect;                                         // 0xa02138 (dcb.cpp)
char *g_a0213c;                                              // 0xa0213c, a text (+4) (psp.cpp)
int g_TakeSound;                                             // 0xa021a0 (savegame.cpp)
int g_a021a8;                                                // 0xa021a8, a sound (powerup.cpp)
int g_a021c4;                                                // 0xa021c4 (clientutil.cpp)
int g_SoundOk;                                               // 0xa021c8 (clientmsg.cpp)
int g_SoundDenied;                                           // 0xa021cc
int g_EffectPengDive;                                        // 0xa021d4 (objtype.cpp)
int g_EffectPengSurface;                                     // 0xa021d8
int g_a021dc;                                                // 0xa021dc
void *g_a021e4;                                              // 0xa021e4, a sound (psp.cpp)
void *g_a021e8;                                              // 0xa021e8
int g_unka021f8;                                             // 0xa021f8 (objtype.cpp)
int g_SoundSetSgulDie;                                       // 0xa021fc
int g_SoundSetSgulCall;                                      // 0xa02200
int g_SoundSetPengDie;                                       // 0xa02204
int g_ClickSound;                                            // 0xa02208 (neticon.cpp)
int g_Unknowna0220c;                                         // 0xa0220c (gameloop.cpp)
int g_Unknowna02210;                                         // 0xa02210
int g_Bell0;                                                 // 0xa02218 (client.cpp)
int g_Bell1;                                                 // 0xa0221c
struct MEDTEXT *g_a02220;                                    // 0xa02220 (server.cpp)
int g_Unknowna02240;                                         // 0xa02240
int g_Unknowna02248;                                         // 0xa02248 (gameloop.cpp)
int g_Unknowna0224c;                                         // 0xa0224c

// 0x4bd570
void Unknown4bd570(void)
{
    g_Unknowna02240 = 0xff;
    g_SavedVolume = 0;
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
        ShowText(text, -1, 0x3a2);
}

// 0x4bd620: loads the sound banks and the dialog file of a mission and
// finds the sounds of the table.
void LoadMissionSounds(char *bank, char *bank2)
{
    char name[80];
    int i;

    g_SoundSpeed = 0x14a0000;
    g_Unknowna01fe8 = 0;
    g_HaveBank = LoadSoundBank(bank, g_SoundBank) != 0;
    if (file_ExistsEx(bank2))
        g_HaveBank2 = LoadSoundBank(bank2, g_SoundBank2) != 0;
    else
        g_HaveBank2 = 0;
    for (i = 0; i < 6; i++)
        SetChannel(i + 4, 1);
    strcpy(name, g_DialogName[0] ? g_DialogName : g_9f1f62);
    SetExtension(name, "dbf");
    if (file_ExistsEx(name)) {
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
    memset(g_DelaySounds, 0, sizeof(g_DelaySounds));
}

// 0x4bd7a0
void Unknown4bd7a0(void)
{
    snd_Unknown56ba30();
    memset(g_Sounds, 0, sizeof(g_Sounds));
}

#pragma auto_inline(off)
// 0x4bd7c0: stops the sounds and frees the sound files of the mission.
void FreeMissionSounds(void)
{
    int i;

    for (i = 0; i < 6; i++)
        if (g_Sounds[i]) {
            snd_Unknown56ba40((void *)g_Sounds[i]);
            g_Sounds[i] = 0;
        }
    for (i = 0; i < g_NumMissionSounds; i++) {
        if (g_MissionSounds[i].flags & 4)
            fmem_Free(g_MissionSounds[i].data);
        g_MissionSounds[i].data = 0;
        g_MissionSounds[i].flags &= ~4;
    }
    memset(g_DialogChannels, 0, sizeof(g_DialogChannels));
}

#pragma auto_inline(on)

// 0x4bd850: the end of the sounds of a mission.
void EndMissionSounds(void)
{
    int i;

    Unknown442c70();
    snd_Unknown56ba30();
    FreeMissionSounds();
    UpdateSpeech();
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
    snd_Unknown56ba30();
    FreeMissionSounds();
    UpdateSpeech();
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

#define RAD2ANGLE 683565275.57643158                // 2^31/pi

// A sound file (its range at +0x48).
struct SOUNDFILE {
    char unknown00[0x48];
    unsigned int range;                         // +0x48
};

// The parameters of a sound of the bank (0x1c bytes).
struct SOUNDPARAMS {
    int unknown00;                              // +0x00, 0x10000
    int pan;                                    // +0x04
    int volume;                                 // +0x08
    int unknown0c;                              // +0x0c
    int distance;                               // +0x10
    int unknown14;                              // +0x14
    int unknown18;                              // +0x18
};

extern "C" {
void PlayNamedDialog(char *name);                            // 0x442900
void PlayBankSound(int sound, SOUNDPARAMS *p, char *bank);   // 0x562cf0
void PlaySoundAt(int sound, VECTOR *pos, OBJECT *src, int volume);
int Distance(int dx, int dy, int dz);                       // 0x55e6a0
void Unknown4cac40(void);
void Unknown40f570(void);

void PlayDialogNumber(int n);
int AddTimedSound(int sound, int time);
void Unknown4be280(void);
void UpdateTimedSounds(void);
void UpdateDelayedSounds(void);
void PlayBankSoundEx(int sound, int distance, int pan);
void PlayMenuSound(int sound);
void QueueRadio(OBJECT *obj, int sound);
void PlayRadio(SOUNDFILE *sound, VECTOR *pos);
void PlaySound3(int sound, VECTOR *pos, OBJECT *src);
void AddDelayedSound(int sound, VECTOR *pos, int delay, int flags);
void PlaySoundDelayed(SOUNDFILE *sound, VECTOR *pos, OBJECT *src);
int LineBlocked(OBJECT *a, OBJECT *b, VECTOR *from, VECTOR *to, int dz, int c, int d); // 0x4c3fa0
void PlaySound2(int sound, VECTOR *pos);
void PlaySoundVolume(int sound, VECTOR *pos, int volume);
void ObjectAmbient(OBJECT *obj, int channel, int volume);
void MuteSounds(void);
void UnmuteSounds(void);
void ScaleUnknowna033a0(float scale);
void FixInterp(int *out, int x, int x0, int x1, int y0, int y1);
void Doppler(int *freq, VECTOR *pos, VECTOR *vel, VECTOR *lpos, VECTOR *lvel);
}

extern int g_9f2194;                                         // 0x9f2194 (links.cpp), the sounds are on
extern int g_SoundVolume;                                    // 0x9f213c (links.cpp)
extern OBJECT *g_Player;                                     // 0x96c290
// The radio queue of the player (0x96c73c).
struct RADIOQUEUE {
    int time;                                   // +0x00, the frame of the last message
    int count;                                  // +0x04
    int sounds[9];                              // +0x08
};

extern RADIOQUEUE g_Radio;                                   // 0x96c73c
#define g_ListenerYaw g_Listener.unknown0c
extern unsigned int g_Unknowna033a0;                         // 0xa033a0 (defined below)

// 0x4be1f0: plays the dialog number n.
void PlayDialogNumber(int n)
{
    char name[32];

    if (n) {
        sprintf(name, "dlg%03i", n);
        PlayNamedDialog(name);
    }
}

// 0x4be220: keeps a sound for time frames; 0 when it is already kept or
// when there is no free entry.
int AddTimedSound(int sound, int time)
{
    int i;
    int free;

    if (!sound)
        return 0;
    free = -1;
    for (i = 0; i < 32; i++) {
        if (g_TimedSounds[i].sound == sound)
            return 0;
        if (!g_TimedSounds[i].sound && free == -1)
            free = i;
    }
    if (free == -1)
        return 0;
    g_TimedSounds[free].sound = sound;
    g_TimedSounds[free].time = time;
    return 1;
}

// 0x4be280
void Unknown4be280(void)
{
    Unknown4cac40();
    Unknown40f570();
}

// 0x4be290
void UpdateTimedSounds(void)
{
    int i;

    for (i = 0; i < 32; i++)
        if (g_TimedSounds[i].sound && !--g_TimedSounds[i].time)
            g_TimedSounds[i].sound = 0;
}

// 0x4be2b0: plays the delayed sounds whose time came.
void UpdateDelayedSounds(void)
{
    int i;
    SOUNDPARAMS p;

    for (i = 0; i < 128; i++) {
        if (!(g_DelaySounds[i].flags & 1) || --g_DelaySounds[i].delay)
            continue;
        if (g_DelaySounds[i].flags & 2) {
            if (g_9f2194) {
                p.unknown00 = 0x10000;
                p.pan = 0;
                p.volume = g_SoundVolume;
                p.unknown0c = 0;
                p.distance = 0;
                p.unknown14 = 0;
                p.unknown18 = 0;
                PlayBankSound(g_DelaySounds[i].sound, &p, g_SoundBank);
            }
        } else
            PlaySoundAt(g_DelaySounds[i].sound, &g_DelaySounds[i].pos, 0, 0xff);
        memset(&g_DelaySounds[i], 0, sizeof(DELAYSOUND));
    }
}

// 0x4be350
void PlayBankSoundEx(int sound, int distance, int pan)
{
    SOUNDPARAMS p;

    p.unknown00 = 0x10000;
    p.pan = pan;
    p.volume = g_SoundVolume;
    p.unknown0c = 0;
    p.distance = distance;
    p.unknown14 = 0;
    p.unknown18 = 0;
    PlayBankSound(sound, &p, g_SoundBank);
}

// 0x4be3a0
void PlayMenuSound(int sound)
{
    SOUNDPARAMS p;

    if (g_9f2194) {
        p.unknown00 = 0x10000;
        p.pan = 0;
        p.volume = g_SoundVolume;
        p.unknown0c = 0;
        p.distance = 0;
        p.unknown14 = 0;
        p.unknown18 = 0;
        PlayBankSound(sound, &p, g_SoundBank);
    }
}

// 0x4be3f0: the radio messages of the player: plays one when the radio is
// quiet, else keeps it (at most 8); sound 0 plays the next one, -1 clears
// the queue.
void QueueRadio(OBJECT *obj, int sound)
{
    int t;
    int i;

    if (g_Player != obj)
        return;
    t = g_Frame - g_Radio.time;
    if (sound == -1) {
        g_Radio.time = 0;
        g_Radio.count = 0;
        return;
    }
    if (sound) {
        if (t > 0xba && !g_Radio.count) {
            PlayRadio((SOUNDFILE *)sound, &obj->pos);
            g_Radio.time = g_Frame;
            return;
        }
        if (g_Radio.count < 8) {
            g_Radio.sounds[g_Radio.count] = sound;
            g_Radio.count++;
        }
        return;
    }
    if (t > 0x7c && g_Radio.count) {
        if (g_9f2194)
            PlayRadio((SOUNDFILE *)g_Radio.sounds[0], &obj->pos);
        if (--g_Radio.count)
            for (i = 0; i <= g_Radio.count; i++)
                g_Radio.sounds[i] = g_Radio.sounds[i + 1];
        g_Radio.time = g_Frame;
    }
}

// 0x4be4d0: plays a radio sound with the pan of its direction from the
// listener.
void PlayRadio(SOUNDFILE *sound, VECTOR *pos)
{
    int dx, dy, dz;
    int ax, ay;
    unsigned int dist;
    int pan;
    SOUNDPARAMS p;

    if (!g_9f2194 || !sound)
        return;
    dx = pos->x - g_Listener.x;
    dy = pos->y - g_Listener.y;
    dz = pos->z - g_Listener.z;
    ay = abs(dy);
    ax = abs(dx);
    dist = Distance(ax, ay, abs(dz));
    if (dist >> 16 > sound->range)
        return;
    if (ax <= 0x4000 && ay <= 0x4000)
        pan = 0;
    else
        pan = (unsigned int)(0x800000 - (int)(atan2((double)dy, (double)dx) * -RAD2ANGLE)
                             - g_ListenerYaw) >> 24;
    memset(&p, 0, sizeof(p));
    p.unknown00 = 0x10000;
    p.volume = g_DialogVolume;
    p.pan = pan;
    p.unknown0c = 0;
    p.distance = dist;
    PlayBankSound((int)sound, &p, g_SoundBank);
}

// 0x4be5d0
void PlaySound3(int sound, VECTOR *pos, OBJECT *src)
{
    PlaySoundAt(sound, pos, src, 0xff);
}

// 0x4be5f0: keeps a sound to play after delay frames.
void AddDelayedSound(int sound, VECTOR *pos, int delay, int flags)
{
    int i;

    for (i = 0; i < 128; i++)
        if (!(g_DelaySounds[i].flags & 1)) {
            g_DelaySounds[i].flags = flags | 1;
            g_DelaySounds[i].sound = sound;
            g_DelaySounds[i].pos = *pos;
            g_DelaySounds[i].delay = delay;
            if (!delay)
                g_DelaySounds[i].delay = 1;
            return;
        }
}

// 0x4be660: plays a sound at a position; a far sound starts after the
// time that it takes to come to the listener.
void PlaySoundDelayed(SOUNDFILE *sound, VECTOR *pos, OBJECT *src)
{
    int dx, dy, dz;
    unsigned int dist;

    if (!g_9f2194 || !sound)
        return;
    dx = pos->x - g_Listener.x;
    dy = pos->y - g_Listener.y;
    dz = pos->z - g_Listener.z;
    dist = Distance(abs(dx), abs(dy), abs(dz)) >> 16;
    if (dist > sound->range)
        return;
    if (dist >= 30 && g_SoundSpeed) {
        AddDelayedSound((int)sound, pos, dist * 62 / (g_SoundSpeed >> 16) >> 2, 0);
        return;
    }
    PlaySoundAt((int)sound, pos, src, 0xff);
}

// near: registers (the sound and the volume are in other registers).
// 0x4be770: plays a sound at a position, with its distance (longer when
// the way from the listener is blocked) and its pan; src: the object
// that makes it.
void PlaySoundAt(int sound, VECTOR *pos, OBJECT *src, int volume)
{
    unsigned int range;
    OBJECT *player2;            // retail loads g_Player again for the second test
    int ay, ax, az;             // this order of the stack slots is retail's
    unsigned int dist;
    int heard;
    int dx;
    int pan;
    SOUNDPARAMS p;
    int dy;

    if (g_9f2194 && sound) {
        range = ((SOUNDFILE *)sound)->range << 16;
        dx = pos->x - g_Listener.x;
        ax = abs(dx);
        if ((unsigned int)ax > range)
            return;
        dy = pos->y - g_Listener.y;
        ay = abs(dy);
        if ((unsigned int)ay > range)
            return;
        az = abs(pos->z - g_Listener.z);
        if ((unsigned int)az > range)
            return;
        dist = Distance(ax, ay, az);
        if (dist > range)
            return;
        OBJECT *player = g_Player;
        heard = (LineBlocked(player, src, (VECTOR *)&g_Listener, pos, 0, 0, 0) ? 2 : 3);
        player2 = g_Player;
        heard += (LineBlocked(player2, src, (VECTOR *)&g_Listener, pos, -0x8000, 0, 0) ? 0 : 1);
        heard *= dist >> 1;
        if ((unsigned int)heard > range)
            return;
        if ((ax > 0x8000 || ay > 0x8000) && g_Player->attached != src && g_Player->carrier != src
            && g_Player != src)
            pan = (unsigned int)(0x800000 - (int)(atan2((double)dy, (double)dx) * -RAD2ANGLE)
                                 - g_ListenerYaw) >> 24;
        else
            pan = 0;
        memset(&p, 0, sizeof(p));
        p.unknown00 = 0x10000;
        p.volume = g_SoundVolume * volume >> 8;
        p.pan = pan;
        p.unknown0c = 0;
        p.distance = heard;
        PlayBankSound(sound, &p, g_SoundBank);
    }
}

// 0x4be910
void PlaySound2(int sound, VECTOR *pos)
{
    PlaySoundAt(sound, pos, 0, 0xff);
}

// 0x4be930
void PlaySoundVolume(int sound, VECTOR *pos, int volume)
{
    PlaySoundAt(sound, pos, 0, volume);
}

// 0x4be950: the value at x (16.16) of the line from (x0, y0) to (x1, y1),
// y0 before x0 and y1 after x1; nothing if x1 is not after x0.
void FixInterp(int *out, int x, int x0, int x1, int y0, int y1)
{
    float t;

    if (x0 >= x1)
        return;
    if (y1 >= y0) {
        if (x < x0)
            *out = y0;
        else if (x > x1)
            *out = y1;
        else {
            t = (((float)x - x0) / 65535.0f) / (((float)x1 - x0) / 65535.0f);
            *out = y0 - (int)(t * (((float)y1 - y0) / 65535.0f) * -65535.0f);
        }
    } else {
        if (x < x0)
            *out = y0;
        else if (x > x1)
            *out = y1;
        else {
            t = (((float)x - x0) / 65535.0f) / (((float)x1 - x0) / 65535.0f);
            *out = y0 - (int)(t * (((float)y0 - y1) / 65535.0f) * 65535.0f);
        }
    }
}

// 0x4bea30: the Doppler shift of the frequency *freq (16.16) of a sound
// at pos that moves by vel, for the listener at lpos that moves by lvel:
// half or double when the distance changes by half the speed of sound in
// a frame (a 62nd of a second) or more.
void Doppler(int *freq, VECTOR *pos, VECTOR *vel, VECTOR *lpos, VECTOR *lvel)
{
    double dx;
    double dy;
    double dz;
    double d;
    double c;
    double half;

    if (vel->x || vel->y || vel->z || lvel->x || lvel->y || lvel->z) {
        dx = ((double)pos->x - lpos->x) / 65535.0;
        dy = ((double)pos->y - lpos->y) / 65535.0;
        dz = ((double)pos->z - lpos->z) / 65535.0;
        d = sqrt(dx * dx + dy * dy + dz * dz);
        dx += ((double)vel->x - lvel->x) / 65535.0;
        dy += ((double)vel->y - lvel->y) / 65535.0;
        dz += ((double)vel->z - lvel->z) / 65535.0;
        d = d - sqrt(dx * dx + dy * dy + dz * dz);
        if (d != 0.0) {
            c = (g_SoundSpeed / 62.0) * (1.0 / 65535.0);
            half = c * 0.5;
            if (d >= half)
                *freq /= 2;
            else if (fabs(d) >= half)
                *freq *= 2;
            else
                *freq = (int)((c + d) / c * (*freq / 65535.0) * 65535.0);
        }
    }
}

// 0x4beba0: plays the ambient sound of an object that moves, or stops it.
void ObjectAmbient(OBJECT *obj, int channel, int volume)
{
    DLGSOUND s;

    if (obj->speed && obj->def->ambient) {
        s.sound = obj->def->ambient;
        s.unknown00 = (int)obj;
        s.unknown08 = (int)&obj->pos;
        s.channel = channel;
        s.unknown14 = 10;
        s.volume = volume;
        s.unknown1c = -1;
        s.unknown0c = 0;
        PlayDialog(&s);
    } else
        ClearDialogSound((int)obj);
}

// 0x4bec30: mutes the sounds (keeps their volume).
void MuteSounds(void)
{
    if (!g_SavedVolume) {
        g_SavedVolume = g_SoundVolume;
        g_SoundVolume = 0;
    }
}

// 0x4bec50
void UnmuteSounds(void)
{
    if (g_SavedVolume) {
        g_SoundVolume = g_SavedVolume;
        g_SavedVolume = 0;
    }
}

// 0x4bec70
void ScaleUnknowna033a0(float scale)
{
    g_Unknowna033a0 = (unsigned int)(g_Unknowna033a0 * scale);
}

MENUREC *g_CurMenu;                                          // 0xa02250
int g_a02254;                                                // 0xa02254
MENUSTACK g_Menus;                                           // 0xa02258
int g_a03390;                                                // 0xa03390
int g_a03394;                                                // 0xa03394
int g_Unknowna03398;                                         // 0xa03398 (gameloop.cpp)
unsigned int g_FrameCount;                                   // 0xa0339c (airweapons.cpp)
unsigned int g_Unknowna033a0;                                // 0xa033a0
int g_Unknowna033c0;                                         // 0xa033c0 (cinema.cpp, missiondlg.cpp)

extern "C" {
void SetGameMenu(MENUREC *rec);
MENUREC *MenuBack(char *name);
void key_Flush(void);                                        // 0x56a390
int TakeA03390(void);
void ScreenGoto(char *name);
void ScreenBack(char *name);
}

// 0x4bf120: the record rec of the menus goes on the top of their stack
// (at most 50; the last place is written again); it becomes 0xa02254.
// near: retail pushes the saved registers before the call of key_Flush
// (ours after the test of rec; also with SP4).
void SetGameMenu(MENUREC *rec)
{
    MENUREC *r;

    key_Flush();
    g_a02254 = (int)rec;
    if (!rec)
        return;
    if (g_Menus.top < 49)
        r = &g_Menus.rec[++g_Menus.top];
    else
        r = &g_Menus.rec[g_Menus.top];
    strcpy(r->name, rec->name);
    g_Menus.rec[g_Menus.top].unknown20 = rec->unknown20;
    g_Menus.rec[g_Menus.top].unknown24 = rec->unknown24;
    g_Menus.rec[g_Menus.top].unknown2c = rec->unknown2c;
    g_Menus.rec[g_Menus.top].unknown30 = rec->unknown30;
    strcpy(g_Menus.rec[g_Menus.top].next, rec->next);
}

// 0x4bf260: the menus go back to the screen name (to the last one
// without a name): the last record before it that is not the current
// one goes on the top again. Without one, the search starts again from
// the top of the stack; the result is the record of the top.
// near: our compiler copies the first step of each of the three loops
// before the loop (retail jumps back to the start of the loop body: the
// loop fact of the 8799 objects, docs/DFBHD.md).
MENUREC *MenuBack(char *name)
{
    int n;

    n = g_Menus.top;
    if (name) {
        g_Menus.top = 0;
        while (_stricmp(g_Menus.rec[g_Menus.top].next, name)) {
            if (g_Menus.top >= n)
                break;
            g_Menus.top++;
        }
        if (g_Menus.top > 0)
            do {
                g_Menus.top--;
                if (g_Menus.ptrs[g_Menus.top] != g_CurMenu)
                    break;
            } while (g_Menus.top >= 0);
        if (g_Menus.top < 0) {
            g_Menus.top = n;
            do {
                g_Menus.top--;
                if (g_Menus.ptrs[g_Menus.top] != g_CurMenu)
                    break;
            } while (g_Menus.top >= 0);
            if (g_Menus.top < 0)
                g_Menus.top = 0;
            else
                SetGameMenu(g_Menus.ptrs[g_Menus.top]);
        } else
            SetGameMenu(g_Menus.ptrs[g_Menus.top]);
    } else {
        g_Menus.top = n;
        do {
                g_Menus.top--;
                if (g_Menus.ptrs[g_Menus.top] != g_CurMenu)
                    break;
            } while (g_Menus.top >= 0);
        if (g_Menus.top < 0)
            g_Menus.top = 0;
        else
            SetGameMenu(g_Menus.ptrs[g_Menus.top]);
    }
    return g_Menus.ptrs[g_Menus.top];
}

// 0x4bf3c0: the value of 0xa03390; it is cleared.
int TakeA03390(void)
{
    int v = g_a03390;

    g_a03390 = 0;
    return v;
}

// 0x4bf3d0: the menus go to the screen name (from the current one).
void ScreenGoto(char *name)
{
    MENUREC rec;

    strcpy(rec.name, g_CurMenu->name);
    rec.unknown20 = g_CurMenu->unknown20;
    rec.unknown24 = g_CurMenu->unknown24;
    rec.unknown2c = g_CurMenu->unknown2c;
    rec.unknown30 = g_CurMenu->unknown30;
    strcpy(rec.next, name);
    screen_Close(g_Menus.rec[g_Menus.top].next);
    SetGameMenu(&rec);
    g_a02254 = 0;
    screen_Open(g_Menus.rec[g_Menus.top].next, 0);
    mnu_SoundNewScreen();
}

// 0x4bf4a0: the menus go back to the screen name.
void ScreenBack(char *name)
{
    screen_Close(g_Menus.rec[g_Menus.top].next);
    MenuBack(name);
    screen_Open(g_Menus.rec[g_Menus.top].next, g_a03394);
    mnu_SoundNewScreen();
}

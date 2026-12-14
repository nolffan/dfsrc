/* mixc.h -- the sound mixer of the modern build: mixc.c, a C version of
 * NovaLogic's assembly mixer (mixer.asm), with C calls in place of the
 * registers. docs/MODERN.md, "The sound mixer".
 *
 * The arguments have the names of the registers of the assembly entry
 * points: pitch (esi, 16.16), pan (cl), vol (ch), word (dx: dl the level
 * of the low band, dh the reverb send). A handle is
 * (sound & ~0x3f) + channel.
 */

#ifndef MIXC_H
#define MIXC_H
#include "dfint.h"

#ifdef DFSRC_MODERN

#ifdef __cplusplus
extern "C" {
#endif

void mixc_Init(void);                                   /* mix_Init */
void *mixc_Load(void *data, char *name);                /* mix_Load */
void mixc_StopAll(void);                                /* mix_605e75 */
int mixc_Check(DFINT handle, int *ch);                    /* mix_5e50ba */
void mixc_Stop(int ch);                                 /* mix_605e62 */
int mixc_PlayAny(void *snd, long pitch, int pan, int vol, int word);         /* mix_5e5047 */
int mixc_Play(void *snd, int ch, long pitch, int pan, int vol, int word);    /* mix_605d34 */
int mixc_PlayLoop(void *snd, int ch, long pitch, int pan, int vol, int word); /* mix_605de3 */
void mixc_Set(int ch, long pitch, int pan, int vol, int word);               /* mix_605e8e */
void mixc_SetMusicVolume(int v);                        /* mix_60534d */
int mixc_Count(const void *snd);                        /* mix_5e50a3 */
void mixc_Mono(const void *data, unsigned long count);  /* mix_Mono */
void mixc_Stereo(const void *data, unsigned long bytes, unsigned long shifts); /* mix_Stereo */
void mixc_Fill(short *out, int frames);                 /* mix_Fill */

/* dsound.c (SDL2): the output is paused while the game is not active */
void dsound_Suspend(void);

#ifdef __cplusplus
}
#endif

#endif /* DFSRC_MODERN */

#endif /* MIXC_H */

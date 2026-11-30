/* snddone.c -- the end of a played sound: the mixer calls back through
 * a thunk of _TEXT (it keeps the registers), the callback posts a message
 * to the window, and the window then frees the sound.
 * Reconstructed for dfsrc from dfbhd.exe (0x562500..0x5625a0). A C object,
 * /O2 /G6 without /Oy- and /Ob2: InitSoundDone is not inlined into
 * OpenSoundBank (sndtrig.c, /Ob2), thus it is another object, and the
 * debugger before it is not /G6.
 */

#include <windows.h>
#include "nlib.h"
#include "sound.h"

int g_SoundDoneSet = 0;                                            /* 0xe93700 */
void *g_SoundDoneThunk = SoundDoneThunk;                           /* 0x655a00 */

/* 0x562500: frees a sound that the mixer does not play any more. */
void SoundDone(SNDENTRY *e)
{
    if (e) {
        if (!((int (*)(void *))snd_Unknown56bb30)(e->data)) {
            if (e->done) {
                e->done(e->doneArg);
                e->done = 0;
            }
            e->loaded = 0;
            fmem_Free(e->data);
            e->data = 0;
        }
    }
}

/* 0x562550: the mixer calls this when a sound ends (through the thunk
 * 0x610000, which keeps the registers). */
void SoundDoneCallback(SNDENTRY *e)
{
    PostMessage(g_hWnd, WM_USER, (WPARAM)SoundDone, (LPARAM)e);
}

/* 0x562570 */
void InitSoundDone(void)
{
    if (!g_SoundDoneSet) {
        wav_Data(g_SoundDoneThunk);
        g_SoundDoneSet = 1;
    }
}


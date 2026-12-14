/* sndtrig.c -- the sound banks of the game (the SNDTRIG files: the sounds,
 * the triggers and the sound sets with their layers), the loaders of their
 * sounds (from the bank file, or from wave files for the '1FWL' banks),
 * and the precache and the play of the sound sets.
 * Reconstructed for dfsrc from dfbhd.exe (0x5625a0..0x5637f0). A C object,
 * /O2 /Ob2 /G6 without /Oy- (FindSound and FindSoundSet are inlined into
 * the functions after them).
 */

#include "dfint.h"
#include <windows.h>
#include <string.h>
#include "nlib.h"
#include "sound.h"

int g_SoundOption = 6;                                             /* 0x655a08 */
/* A sound of a set to play (PlayBankSound: one for each layer). */
typedef struct SETPLAY {
    int handle;                         /* +0x00 */
    void *data;                         /* +0x04 */
    int volume;                         /* +0x08 */
    unsigned int level;                 /* +0x0c */
    int pan;                            /* +0x10 */
    int params;                         /* +0x14 */
} SETPLAY;

SETPLAY g_SetPlay[8];                                              /* 0xf65880 */
unsigned int g_SetSeed = 0x2b0749c1;                               /* 0x655a04 */

/* r = a random number 0..n-1 (n < 256): the next value of g_SetSeed. */
#ifdef DFSRC_NOASM
/* (the C version: seed = rol(rol(seed, 11) + seed, 3); r = the low byte of
 * the seed times n, >> 8, in 32 bits) */
#define RANDOM(n, r) do { \
    unsigned int rnd_s = dfsrc_rol(dfsrc_rol((unsigned int)g_SetSeed, 11) + (unsigned int)g_SetSeed, 3); \
    g_SetSeed = rnd_s; \
    (r) = ((rnd_s & 0xff) * (unsigned int)(n)) >> 8; \
} while (0)

#else
#define RANDOM(n, r) \
    __asm mov eax, g_SetSeed \
    __asm rol eax, 11 \
    __asm add eax, g_SetSeed \
    __asm rol eax, 3 \
    __asm mov g_SetSeed, eax \
    __asm and eax, 0FFh \
    __asm imul eax, n \
    __asm shr eax, 8 \
    __asm mov r, eax
#endif

#if defined(DFSRC_NOASM) || defined(DFSRC_STACKREALIGN)
#include <stdint.h>
/* Attenuate and SoundVolume's C version: 0 when x >= y; else f = 0xffff -
 * (x << 16) / y, the level ((f * f) * level) >> 32 and the pan
 * (f * max) >> 15, each at most max; 0 when the level is 0. */
static __inline unsigned int dfsrc_attenuate(int x, int y, unsigned int level, unsigned int max)
{
    unsigned int f, lv, pn;

    if (x >= y)
        return 0;
    f = (unsigned int)(((uint64_t)((int64_t)x * 65536)) / (unsigned int)y) ^ 0xffff;
    lv = (unsigned int)(((uint64_t)(f * f) * level) >> 32);
    pn = (f * max) >> 15;
    if (lv >= max)
        lv = max;
    if (!lv)
        return 0;
    if (pn >= max)
        pn = max;
    return (lv << 8) | pn;
}
#endif

/* 0x5625a0: loads the header, the sounds, the triggers and the sets of a
 * bank (once). */
int OpenSoundBank(char *name, SNDBANK *bank, int heap)
{
    int size;

    if (!bank->loaded) {
        memset(bank, 0, sizeof(SNDBANK));
        if (file_OpenEx(name) == -1)
            return 0;
        bank->heap = heap;
        strcpy(bank->name, name);
        file_ReadEx(&size, 4);
        file_SeekEx(0, 0);
        file_ReadEx(bank, size);
        bank->loader = bank->type == BANK_FILES ? LoadFileSound : LoadBankSound;
        bank->sounds = fmem_AllocAlign(bank->numSounds * sizeof(SNDENTRY), 4, 0,
                                       "SNDTRIG DATA", bank->heap);
        file_ReadEx(bank->sounds, bank->numSounds * sizeof(SNDENTRY));
        bank->triggers = fmem_AllocAlign(bank->numTriggers * 12, 4, 0,
                                         "SNDTRIG TRIGGERS", bank->heap);
        file_ReadEx(bank->triggers, bank->numTriggers * 12);
        LoadSoundSets(bank);
        bank->loaded = 1;
        file_CloseEx();
        if (!g_SoundDoneSet)
            InitSoundDone();
    }
    return 1;
}

/* 0x5626e0 */
int LoadSoundBank(char *name, char *bank)
{
    return OpenSoundBank(name, (SNDBANK *)bank, -1);
}

/* 0x562700: frees all of a bank. */
void CloseSoundBank(SNDBANK *bank)
{
    SNDENTRY *e;
    unsigned int i;

    if (bank) {
        if (bank->sounds) {
            e = bank->sounds;
            for (i = 0; i < bank->numSounds; i++, e++) {
                if (e->data && e->loaded) {
                    fmem_Free(e->data);
                    e->data = 0;
                    e->loaded = 0;
                }
            }
            fmem_Free(bank->sounds);
            bank->sounds = 0;
        }
        if (bank->triggers) {
            fmem_Free(bank->triggers);
            bank->triggers = 0;
        }
        if (bank->sets)
            FreeSoundSets(bank);
        if (bank->type == BANK_FILES)
            fmem_Free(bank->names);
        memset(bank, 0, sizeof(SNDBANK));
    }
}

/* 0x5627a0: frees the loaded sounds of a bank. */
void FreeSoundBank(char *p)
{
    SNDBANK *bank = (SNDBANK *)p;
    SNDENTRY *e;
    unsigned int i;

    if (bank) {
        if (bank->sounds) {
            e = bank->sounds;
            for (i = 0; i < bank->numSounds; i++, e++) {
                if (e->data && e->loaded) {
                    fmem_Free(e->data);
                    e->data = 0;
                    e->loaded = 0;
                }
            }
        }
        if (bank->sets)
            UnloadSoundSets(bank);
    }
}

/* 0x562800 */
SNDENTRY *FindSound(char *name, SNDBANK *bank)
{
    SNDENTRY *e = bank->sounds;
    unsigned int i;

    for (i = 0; i < bank->numSounds; i++, e++) {
        if (!_stricmp(e->name, name)) {
            if (bank->type == BANK_FILES || e->size)
                return e;
            return 0;
        }
    }
    return 0;
}

/* 0x562850: loads a sound from the bank file. */
void LoadBankSound(SNDENTRY *e, SNDBANK *bank, int arg)
{
    void *data;
    void *snd;

    if (!e->loaded) {
        data = fmem_AllocNamed(e->size, 4, 0, "SNDTRIG SOUND");
        if (!data) {
            e->data = data;
            return;
        }
        file_OpenEx(bank->name);
        file_SeekEx(e->offset, 0);
        file_ReadEx(data, e->size);
        file_CloseEx();
        snd = wav_Make(data, bank->name);
        if (snd != data) {
            fmem_Free(data);
            data = snd;
        }
        e->loaded = 1;
        e->data = data;
        fmem_SetId(data, e->id);
    }
}

/* 0x5628e0: loads a sound from its wave file. */
void LoadFileSound(SNDENTRY *e, SNDBANK *bank, int arg)
{
    void *snd;

    if (!e->loaded) {
        snd = wav_Load((char *)e->id);
        if (snd) {
            e->loaded = 1;
            e->data = snd;
            return;
        }
        e->loaded = 0;
    }
}

/* 0x562910 */
void LoadSound(SNDENTRY *e, SNDBANK *bank, int arg)
{
    if (bank->loader)
        bank->loader(e, bank, arg);
}

/* 0x562930: the data of a sound (loaded if it is not). */
void *GetSound(char *name, SNDBANK *bank)
{
    SNDENTRY *e;

    if (!bank)
        return 0;
    e = FindSound(name, bank);
    if (!e)
        return 0;
    if (!e->loaded && bank->loader)
        bank->loader(e, bank, 0);
    fmem_SetId(e->data, bank->heap);
    return e->data;
}

/* 0x5629d0 */
int GetSoundFlags(char *name, SNDBANK *bank)
{
    SNDENTRY *e = FindSound(name, bank);

    if (!e)
        return -1;
    return e->flags;
}

/* 0x562a30 */
int SetSoundOption(int value)
{
    int old = g_SoundOption;

    g_SoundOption = value;
    return old;
}

/* 0x562a40 */
SNDSET *FindSoundSet(char *name, SNDBANK *bank)
{
    SNDSET *set = bank->sets;
    unsigned int i;

    for (i = 0; i < bank->numSets; i++, set++)
        if (!_stricmp(set->name, name))
            return set;
    return 0;
}

/* 0x562a90: picks a sound of the first layer of a set that g_SoundOption
 * selects; gives its volume (the pitch of the set times the volume of the
 * member, both with a random part), its parameters and its pan.
 * near: the order of the five stack slots (retail, from -4: layer, i, n,
 * pitch, r; ours: r, n, layer, pitch, i). The random number of the
 * shuffle shares the slot of pitch (thus it is pitch here). Not changed by
 * the order or the names of the declarations, nor by a second r for the
 * pitch and the volume. */
void *PickSetSound(SNDSET *set, int *volume, int *params, int *pan)
{
    SNDLAYER **layer;
    unsigned int i;
    SNDLAYER *l;
    unsigned short count;
    SNDMEMBER *m;
    SNDENTRY *e;
    void *data;
    int n;
    int r;
    int pitch;
    int range;
    int vol;

    if (!set)
        return 0;
    layer = set->layers;
    for (i = 0; i < set->count; i++, layer++) {
        l = *layer;
        count = l->count;
        if (!count)
            continue;
        if (!(l->flags & g_SoundOption & 6))
            continue;
        if ((set->flags & 1) && ((l->flags ^ g_SoundOption) & 0x20))
            continue;
        if (l->flags & 0x10) {
            m = l->members[l->current];
            if (++l->current >= count)
                l->current = 0;
        } else if (l->flags & 0x80) {
            if (!(l->flags & 0x100)) {
                n = count;
                RANDOM(n, pitch);
                l->start = pitch;
                m = l->members[l->start];
                l->flags |= 0x100;
            } else {
                m = l->members[l->current];
                if (++l->current >= count)
                    l->current = 0;
                if (l->current == l->start)
                    l->flags &= ~0x100;
            }
        } else {
            n = count;
            RANDOM(n, r);
            m = l->members[r];
        }
        e = m->entry;
        if (e) {
            if (!e->loaded) {
                data = wav_Load((char *)e->id);
                if (data) {
                    e->loaded = 1;
                    e->data = data;
                } else {
                    e->loaded = 0;
                }
            }
            data = e->data;
            range = set->pitchRange;
            RANDOM(range, r);
            pitch = set->pitch + r;
            range = m->volumeRange;
            RANDOM(range, r);
            vol = m->volume + r;
#ifdef DFSRC_NOASM
            *volume = (int)(unsigned int)(((int64_t)pitch * vol) >> 16);
#else
            __asm {
                push edx
                mov eax, pitch
                imul vol
                shrd eax, edx, 16
                mov edx, volume
                mov [edx], eax
                pop edx
            }
#endif
            *params = m->params;
            *pan = l->pan << 16;
            return data;
        }
    }
    return 0;
}

/* nlib.h declares the three middle arguments of snd_Unknown56ba70 as
 * char; this file gives them as int (retail pushes the whole values). */
typedef int (*SNDPLAYFN)(void *snd, int a, int b, int c, int d);

/* The attenuation of a member by a distance x of the range y (16.16):
 * the square of (1 - x / y) times the level, at most max, in bits 8..15,
 * and (1 - x / y) * max in bits 0..7; 0 out of the range. */
__inline unsigned int Attenuate(int x, int y, unsigned int level, unsigned int max)
{
#ifdef DFSRC_NOASM
    return dfsrc_attenuate(x, y, level, max);
#else
    __asm {
        push ecx
        push edx
        push ebx
        push esi
        mov eax, x
        mov ebx, y
        xor ecx, ecx
        cmp eax, ebx
        mov edx, x
        jge a_zero
        shl eax, 16
        sar edx, 16
        mov ecx, level
        div ebx
        mov esi, max
        xor eax, 0FFFFh
        mov ebx, eax
        mul eax
        mul ecx
        mov eax, ebx
        mov ebx, edx
        mul esi
        cmp ebx, esi
        jb a_vol
        mov ebx, esi
a_vol:  test ebx, ebx
        je a_zero
        shr eax, 15
        cmp eax, esi
        jb a_pan
        mov eax, esi
a_pan:  shl ebx, 8
        or eax, ebx
        jmp a_done
a_zero: xor eax, eax
a_done: pop esi
        pop ebx
        pop edx
        pop ecx
    }
#endif
}

/* 0x562cf0: plays a member of each layer of a set that g_SoundOption
 * selects, with the pitch of the set and the volume of the member (both
 * with a random part) and params: the speed (16.16, 0 is 1), a value for
 * the mixer, the volume, -, the distance (16.16). The distance lowers the
 * volume over the range of the layer and sets the pan over the range of
 * the pan. Returns the number of sounds.
 * near: the stack slots of m, p and t (retail -4, -8, -0xc; here t, m, p),
 * as PickSetSound. */
int PlayBankSound(SNDSET *set, int *params, SNDBANK *bank)
{
    SNDLAYER **layer;
    unsigned int i;
    SETPLAY *p;
    SNDLAYER *l;
    unsigned short count;
    SNDMEMBER *m;
    SNDENTRY *e;
    int r1;
    int r2;
    int r3;
    int r4;
    int pitch;
    int vol;
    int res;
    unsigned int a;
    int t;

    if (!set)
        return 0;
    memset(g_SetPlay, 0, sizeof(g_SetPlay));
    layer = set->layers;
    p = g_SetPlay;
    for (i = 0; i < set->count; i++, layer++) {
        l = *layer;
        count = l->count;
        if (!count)
            continue;
        if (!(l->flags & g_SoundOption & 6))
            continue;
        if ((set->flags & 1) && ((l->flags ^ g_SoundOption) & 0x20))
            continue;
        if (l->flags & 0x10) {
            m = l->members[l->current];
            if (++l->current >= count)
                l->current = 0;
        } else if (l->flags & 0x80) {
            if (!(l->flags & 0x100)) {
                t = count;
                RANDOM(t, r1);
                l->start = r1;
                m = l->members[l->start];
                l->flags |= 0x100;
            } else {
                m = l->members[l->current];
                if (++l->current >= count)
                    l->current = 0;
                if (l->current == l->start)
                    l->flags &= ~0x100;
            }
        } else {
            t = count;
            RANDOM(t, r2);
            m = l->members[r2];
        }
        e = m->entry;
        if (!e)
            continue;
        if (!e->loaded) {
            if (bank->loader)
                bank->loader(e, bank, 0);
            fmem_SetId(e->data, bank->heap);
        }
        p->data = e->data;
        if (l->flags & 1)
            p->params = params[1];
        else
            p->params = 0;
        t = set->pitchRange;
        RANDOM(t, r3);
        pitch = set->pitch + r3;
        t = m->volumeRange;
        RANDOM(t, r4);
        vol = m->volume + r4;
        t = params[0];
        if (!t)
            t = 0x10000;
#ifdef DFSRC_NOASM
        {
            int v = (int)(unsigned int)(((int64_t)pitch * vol) >> 16);

            res = (int)(unsigned int)(((int64_t)v * t) >> 16);
        }
#else
        __asm {
            push edx
            mov eax, pitch
            imul vol
            shr eax, 16
            shl edx, 16
            add eax, edx
            imul t
            shr eax, 16
            shl edx, 16
            add eax, edx
            mov res, eax
            pop edx
        }
#endif
        p->volume = res;
        t = (unsigned int)((params[2] + 1) * m->params) >> 8;
        if (l->falloff && ((unsigned int)params[4] >> 16) < l->falloff)
            t = Attenuate((l->falloff << 16) - params[4], l->falloff << 16, t, m->maxvol) >> 8;
        if (l->pan) {
            a = Attenuate(params[4], l->pan << 16, t, m->maxvol);
            p->pan = a & 0xff;
            p->level = a >> 8;
        } else {
            p->level = params[2];
            p->pan = 0;
        }
        p++;
    }
    for (i = 0, p = g_SetPlay; i < 8; i++, p++) {
        if (!p->data)
            break;
        if (p->level >= bank->minLevel)
            p->handle = ((SNDPLAYFN)snd_Unknown56ba70)(p->data, p->params, p->level, p->pan, p->volume);
    }
    return i;
}

/* 0x563140: loads the current member of each layer of a set. Each layer
 * loads its current member once for each of its members. */
int PrecacheSoundSet(SNDSET *set, SNDBANK *bank)
{
    SNDLAYER **layer;
    unsigned int i;
    unsigned int j;
    SNDLAYER *l;
    SNDENTRY *e;

    if (!set)
        return 0;
    memset(g_SetPlay, 0, sizeof(g_SetPlay));
    layer = set->layers;
    for (i = 0; i < set->count; i++, layer++) {
        l = *layer;
        if (l->count) {
            for (j = 0; j < l->count; j++) {
#ifdef DFSRC_MODERN
                e = l->members[j]->entry;   /* each member (RETAIL_BUGS.md) */
#else
                e = l->members[l->current]->entry;
#endif
                if (e && !e->loaded) {
                    if (bank->loader)
                        bank->loader(e, bank, 0);
                    fmem_SetId(e->data, bank->heap);
                }
            }
        }
    }
    return 1;
}

/* 0x563210 */
int PlaySoundSet(char *name, void *params, SNDBANK *bank)
{
    SNDSET *set;

    if (name && bank && bank->setOffset) {
        set = FindSoundSet(name, bank);
        if (set)
            return PlayBankSound(set, params, bank);
    }
    return 0;
}

/* 0x563280: loads the sets of a bank, their layers and their members (8
 * at most of each); the members of a layer with the flag 0x40 are
 * precached. A bank of files loads the names of its files. */
void LoadSoundSets(SNDBANK *bank)
{
    int size;
    SNDSET *set;
    SNDLAYER *l;
    SNDMEMBER *m;
    SNDENTRY *e;
    SNDENTRY *s;
    char *names;
    unsigned int i;
    unsigned int j;
    unsigned int k;

    if (!bank || !bank->setOffset)
        return;
    file_SeekEx(bank->setOffset, 0);
    file_ReadEx(&size, 4);
    file_SeekEx(bank->setOffset, 0);
    file_ReadEx(&bank->unknown24, size);
    bank->sets = fmem_AllocAlign(bank->numSets * sizeof(SNDSET), 4, 0, "SNDTRIG SETS", bank->heap);
    file_SeekEx(bank->setsOffset, 0);
    if (!bank->sets)
        return;
    file_ReadEx(bank->sets, bank->numSets * sizeof(SNDSET));
    set = bank->sets;
    for (i = 0; i < bank->numSets; i++, set++) {
        if (!set->count)
            continue;
        l = fmem_AllocAlign(set->count * sizeof(SNDLAYER), 4, 0, "SET LAYERS", bank->heap);
        if (!l)
            continue;
        for (j = 0; j < set->count; j++, l++) {
            if (j >= 8) {
                set->count = 8;
                break;
            }
            file_SeekEx((DFINT)set->layers[j], 0);
            file_ReadEx(l, sizeof(SNDLAYER));
            set->layers[j] = l;
            if (!l->count)
                continue;
            m = fmem_AllocAlign(l->count * sizeof(SNDMEMBER), 4, 0, "LAYER MEMBERS", bank->heap);
            if (!m)
                continue;
            for (k = 0; k < l->count; k++, m++) {
                if (k >= 8) {
                    l->count = 8;
                    break;
                }
                file_SeekEx((DFINT)l->members[k], 0);
                file_ReadEx(m, sizeof(SNDMEMBER));
                if ((unsigned int)m->entry >= bank->numSounds)
                    m->entry = 0;
                m->entry = &bank->sounds[(int)m->entry];
                l->members[k] = m;
                if (l->flags & 0x40) {
                    e = m->entry;
                    if (e && !e->loaded) {
                        s = FindSound(e->name, bank);
                        if (s)
                            s->precache = 1;
                    }
                }
            }
        }
    }
    if (bank->type == BANK_FILES) {
        k = bank->numSounds << 8;
        names = fmem_AllocAlign(k, 4, 0, "ENTRY_FNAMES", bank->heap);
        if (!names)
            return;
        file_SeekEx((DFINT)bank->names, 0);
        file_ReadEx(names, k);
        bank->names = names;
        e = bank->sounds;
        for (i = 0; i < bank->numSounds; i++, e++) {
            e->id = (DFINT)names;
            names += 0x100;
        }
    }
    e = bank->sounds;
    for (i = 0; i < bank->numSounds; i++, e++) {
        if (e->precache) {
            if (bank->loader)
                bank->loader(e, bank, 0);
            fmem_SetId(e->data, bank->heap);
        }
    }
}

/* 0x5635d0: frees the sets, their layers and their loaded sounds. */
void FreeSoundSets(SNDBANK *bank)
{
    SNDSET *set;
    SNDLAYER *l;
    SNDMEMBER *m;
    SNDENTRY *e;
    unsigned int i;
    unsigned int j;
    unsigned int k;

    if (bank && bank->sets) {
        set = bank->sets;
        for (i = 0; i < bank->numSets; i++, set++) {
            if (set->count) {
                for (j = 0; j < set->count; j++) {
                    l = set->layers[j];
                    m = l->members[0];
                    for (k = 0; k < l->count; k++, m++) {
                        e = m->entry;
                        if (e->loaded) {
                            fmem_Free(e->data);
                            e->loaded = 0;
                        }
                    }
                    fmem_Free(l->members[0]);
                }
                fmem_Free(set->layers[0]);
            }
        }
        fmem_Free(bank->sets);
        bank->sets = 0;
    }
}

/* 0x5636c0: frees the loaded sounds of the sets. */
void UnloadSoundSets(SNDBANK *bank)
{
    SNDSET *set;
    SNDLAYER *l;
    SNDMEMBER *m;
    SNDENTRY *e;
    unsigned int i;
    unsigned int j;
    unsigned int k;

    if (bank && bank->sets) {
        set = bank->sets;
        for (i = 0; i < bank->numSets; i++, set++) {
            for (j = 0; j < set->count; j++) {
                l = set->layers[j];
                m = l->members[0];
                for (k = 0; k < l->count; k++, m++) {
                    e = m->entry;
                    if (e->loaded) {
                        fmem_Free(e->data);
                        e->data = 0;
                        e->loaded = 0;
                    }
                }
            }
        }
    }
}

/* 0x563790: the volume (bits 0..7) and the level (bits 8..15) of a sound
 * at a distance: 0 out of the range, else (1 - dist/range) squared. */
#pragma warning(disable: 4035)
int SoundVolume(int dist, int range, int vol, int max)
{
#if defined(DFSRC_NOASM) || defined(DFSRC_STACKREALIGN)
    /* (also with -mstackrealign: clang has no register left for the
     * realigned frame beside this assembly) */
    return (int)dfsrc_attenuate(dist, range, (unsigned int)vol, (unsigned int)max);
#else
    __asm {
        push ecx
        push edx
        push ebx
        push esi
        mov eax, dist
        mov ebx, range
        xor ecx, ecx
        cmp eax, ebx
        mov edx, dist
        jge zero
        shl eax, 16
        sar edx, 16
        mov ecx, vol
        div ebx
        mov esi, max
        xor eax, 0FFFFh
        mov ebx, eax
        mul eax
        mul ecx
        mov eax, ebx
        mov ebx, edx
        mul esi
        cmp ebx, esi
        jb level
        mov ebx, esi
    level:
        test ebx, ebx
        je zero
        shr eax, 15
        cmp eax, esi
        jb both
        mov eax, esi
    both:
        shl ebx, 8
        or eax, ebx
        jmp done
    zero:
        xor eax, eax
    done:
        pop esi
        pop ebx
        pop edx
        pop ecx
    }
#endif
}
#pragma warning(default: 4035)

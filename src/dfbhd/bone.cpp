// bone.cpp -- the bones of the animated models: the matrices and points of
// the bones, and the animation state of a model (one animation, or a blend
// of two), whose frame comes from its time.
// Reconstructed for dfsrc from dfbhd.exe (0x4170f0..0x418190); the twelfth
// object of the link. The file name is in its messages ("bone.cpp ln:
// 178").

#include <string.h>
#include "object.h"

// A 3x3 matrix of floats (fixmath.cpp).
struct MATRIX3F {
    float m[3][3];
};

// A bone (100 bytes, bonefile.cpp): its rest matrix at +0x40.
struct BONE {
    char unknown00[0x40];
    MATRIX3F rest;                              // +0x40
};

// A quaternion (x, y, z, w) of fixmath.cpp.
struct QUAT {
    float x, y, z, w;
    QUAT();                                                     // 0x560470
};

// The rotations of a bone in an animation (0x0c bytes): its keys, and the
// number of frames from each key to the next.
struct BONECHAN {
    unsigned short count;                       // +0x00
    unsigned short *times;                      // +0x04
    QUAT *keys;                                 // +0x08
};

// A point of a bone (0x0c bytes).
struct BONEPOINT {
    float x, y, z;
};

// The header of an animation (a bones file).
struct ANIM {
    char unknown00[0x08];
    unsigned int frames;                        // +0x08
    unsigned int unknown0c;                     // +0x0c
    unsigned int flags;                         // +0x10, 2: the bones have points
    unsigned int numbones;                      // +0x14
    BONE *bones;                                // +0x18, then the points of each frame
    BONECHAN *chans;                            // +0x1c
    char *keys;                                 // +0x20, 8 bytes for each frame
    char unknown24[0x44 - 0x24];
    unsigned int length;                        // +0x44
};

// One channel of an animation state (0x10 bytes).
struct ANIMCHANNEL {
    ANIM *anim;                                 // +0x00
    float time;                                 // +0x04
    float speed;                                // +0x08
    int flags;                                  // +0x0c
};

// The animation state of a model (0x38 bytes).
struct ANIMSTATE {
    ANIMCHANNEL a;                              // +0x00
    ANIMCHANNEL b;                              // +0x10, the animation that is blended in
    int steps;                                  // +0x20
    float blend;                                // +0x24
    float step;                                 // +0x28
    ANIM *bind;                                 // +0x2c
    char *key;                                  // +0x30
    int unknown34;                              // +0x34
};

typedef void (*BONEFN)(void);

extern "C" {
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align); // 0x563930
void *fmem_Free(void *p);                                     // 0x563a20
void DefaultBoneFn(void);                                    // 0x44dbe0
void InitBones(int n, int rate, BONEFN fn);
void FreeBones(void);
void SetAnimChannel(ANIMSTATE *s, ANIMCHANNEL *c, ANIM *anim, unsigned int flags, float time);
void InitAnimState(ANIMSTATE *s, int unknown);
void BlendAnim(ANIMSTATE *s, ANIM *anim, int steps, unsigned int flags);
void AnimBones(ANIM *anim, float time);                      // 0x4171a0
void BlendBones(ANIMSTATE *s, ANIMCHANNEL *c, float blend);  // 0x417450
void ComputeBones(ANIMSTATE *s, float *out);
void MulMatrix3(MATRIX3F *a, MATRIX3F *b, MATRIX3F *out);    // 0x5607e0
void TransposeMatrix3(MATRIX3F *m, MATRIX3F *out);           // 0x560b70
void Matrix3ToMatrix4(MATRIX3F *m, float *out);              // 0x560bd0
void QuatToMatrix3(float *q, MATRIX3F *m);                   // 0x560480
void QuatSlerp(float *from, float *to, float t, float *res); // 0x5606d0
}

// The state of the bones (0x715918). InitBones clears it field by field:
// as one structure the stores stay in source order.
struct BONES {
    int unknown00;                              // 0x715918
    char *matrices;                             // 0x71591c, 0x30 bytes for each bone
    char *points;                               // 0x715920, 0x0c bytes for each bone
    float rate;                                 // 0x715924
    BONEFN fn;                                  // 0x715928
};

extern "C" BONES g_Bones;                                    // 0x715918 (C: animmap.c uses it)
BONES g_Bones;

#define g_Unknown715918 g_Bones.unknown00
#define g_BoneMatrices g_Bones.matrices
#define g_BonePoints g_Bones.points
#define g_AnimRate g_Bones.rate
#define g_BoneFn g_Bones.fn

// The speed of an animation, and the key of its time.
#define ANIMSPEED(a) ((float)(a)->frames / g_AnimRate / (a)->unknown0c)
inline char *AnimKey(ANIM *a, float t)
{
    return a->keys + (int)(t / ((float)a->length / a->unknown0c)) * 8;
}
#define ANIMKEY(a, t) AnimKey(a, t)

// near: the last store of g_BoneFn is after "pop esi" in retail, before it
// in ours (the memset of the structure gives the zero stores of retail).
// Tried: a ternary, if/else, "!= NULL", a block pointer, explicit zero
// stores, braces, a return.
// 0x4170f0
// near: retail stores DefaultBoneFn after the pop of esi; ours before it.
// Tried (no change): if/else, fn != 0, a cast, a dead use of fn.
void InitBones(int n, int rate, BONEFN fn)
{
    memset(&g_Bones, 0, sizeof(g_Bones));
    g_AnimRate = (float)rate;
    g_BoneMatrices = (char *)fmem_AllocAlign(n * 0x30, 0x10, 0, "bone.cpp ln: 177", 0xb001);
    g_BonePoints = (char *)fmem_AllocAlign(n * 0xc, 0x10, 0, "bone.cpp ln: 178", 0xb001);
    g_BoneFn = DefaultBoneFn;
    if (fn)
        g_BoneFn = fn;
}

// 0x417180
void FreeBones(void)
{
    fmem_Free(g_BoneMatrices);
    fmem_Free(g_BonePoints);
}

void BoneTrace(float t);    // never defined: no call is emitted
#define BONETRACE(t) { int bonetrace = 0; if (bonetrace) BoneTrace(t); }

// 0x4171a0: the matrices of the bones of anim at the time time (0..1):
// for each bone the two keys of its rotation around the frame, and with
// flag 2 its point between two frames.
// near: the code is retail's but for the stack slots (retail: i -0xc,
// t -0x10, frame -0x14, step -0x18; in the second loop step and t share
// -0x10) and the place of `mats += 0x30` in the first loop (retail adds
// through edx and stores at once). A dead use of t (BONETRACE) keeps its
// store before the test of the key; `sum += *times; j++;` in the body
// gives retail's registers. Tried for the slots: other names for step and
// t, one variable for step and t in the second loop, the locals in the
// blocks of the loops (a larger frame), the order of `mats += 0x30; ch++`.
void AnimBones(ANIM *anim, float time)
{
    char *mats = g_BoneMatrices;
    float *pts = (float *)g_BonePoints;
    BONECHAN *ch = anim->chans;
    QUAT q;
    unsigned int i;
    unsigned int j;
    unsigned int frame;
    unsigned int sum;
    unsigned short *times;
    QUAT *key;
    float step;
    float t;
    int fr;
    BONEPOINT *p;
    BONEPOINT *p2;

    if (!(anim->flags & 2)) {
        for (i = 0; i < anim->numbones; i++) {
            frame = (unsigned int)(anim->unknown0c * time);
            step = 1.0f / anim->unknown0c;
            times = ch->times;
            key = ch->keys;
            sum = 0;
            for (j = 0; j < ch->count; ) {
                if (*times + sum > frame) {
                    t = (time - sum * step) / (*times * step);
                    BONETRACE(t);
                    if (key) {
                        QuatSlerp(&key[0].x, &key[1].x, t, &q.x);
                        QuatToMatrix3(&q.x, (MATRIX3F *)mats);
                    }
                    break;
                }
                sum += *times;
                j++;
                key++;
                times++;
            }
            mats += 0x30;
            ch++;
        }
    } else {
        for (i = 0; i < anim->numbones; i++) {
            frame = (unsigned int)(anim->unknown0c * time);
            step = 1.0f / anim->unknown0c;
            times = ch->times;
            key = ch->keys;
            sum = 0;
            for (j = 0; j < ch->count; ) {
                if (*times + sum > frame) {
                    t = (time - sum * step) / (*times * step);
                    BONETRACE(t);
                    if (key) {
                        QuatSlerp(&key[0].x, &key[1].x, t, &q.x);
                        QuatToMatrix3(&q.x, (MATRIX3F *)mats);
                        if (anim->flags & 2) {
                            t = anim->unknown0c * time;
                            fr = (int)t;
                            t -= fr;
                            p = (BONEPOINT *)&anim->bones[anim->numbones] + fr * anim->numbones + i;
                            if (p) {
                                p2 = p + anim->numbones;
                                pts[0] = (1.0f - t) * p->x + t * p2->x;
                                pts[1] = (1.0f - t) * p->y + t * p2->y;
                                pts[2] = (1.0f - t) * p->z + t * p2->z;
                            }
                        }
                    }
                    break;
                }
                sum += *times;
                j++;
                key++;
                times++;
            }
            ch++;
            mats += 0x30;
            pts += 3;
        }
    }
}

// The key of the rotation of the channel ch of anim at the time time
// (0..1), and in *t the time between that key and the next one. 0 when the
// time is after the last key (*t does not change).
inline QUAT *FindBoneKey(ANIM *anim, BONECHAN *ch, float time, float *t)
{
    unsigned int frame = (unsigned int)(anim->unknown0c * time);
    float step = 1.0f / anim->unknown0c;
    unsigned short *times = ch->times;
    QUAT *key = ch->keys;
    unsigned int sum = 0;
    unsigned int j;

    for (j = 0; j < ch->count; ) {
        if (*times + sum > frame) {
            *t = (time - sum * step) / (*times * step);
            return key;
        }
        sum += *times;
        j++;
        key++;
        times++;
    }
    return 0;
}

// The point of the bone i of anim at the time time between two frames;
// the second frame is numbones (of the first animation, a) points later.
#define BONEPOINTAT(anim, time, i) \
    (t = (anim)->unknown0c * (time), fr = (int)t, t -= fr, \
     (BONEPOINT *)&(anim)->bones[(anim)->numbones] + fr * (anim)->numbones + (i))
#define LERPPOINT(out, p, p2, t) \
    { (out)[0] = (1.0f - (t)) * (p)->x + (t) * (p2)->x; \
      (out)[1] = (1.0f - (t)) * (p)->y + (t) * (p2)->y; \
      (out)[2] = (1.0f - (t)) * (p)->z + (t) * (p2)->z; }

// near: the registers and the order of the four loops.
// 0x417450: the matrices of the bones for the blend of the animation of s
// at its time and the animation of c at its time (blend 0..1): for each
// bone the rotations of the two animations, and between them the blend.
// With flag 2 the points of the bones too (retail bugs: the second frame
// of a point is numbones of the first animation later, also for the
// second animation, and the blend of two points reads after the local).
void BlendBones(ANIMSTATE *s, ANIMCHANNEL *c, float blend)
{
    ANIM *a1 = s->a.anim;
    BONECHAN *ch1 = a1->chans;
    ANIM *a2 = c->anim;
    BONECHAN *ch2 = a2->chans;
    char *mats = g_BoneMatrices;
    float *pts = (float *)g_BonePoints;
    QUAT q1;
    QUAT q2;
    QUAT q;
    unsigned int n;
    unsigned int i;
    QUAT *key;
    float t;
    int fr;
    BONEPOINT *p;
    BONEPOINT *p2;
    BONEPOINT pa;
    BONEPOINT pb;

    n = a1->numbones < a2->numbones ? a1->numbones : a2->numbones;
    if (!(a1->flags & 2) && !(a2->flags & 2)) {
        for (i = 0; i < n; i++) {
            key = FindBoneKey(a1, ch1, s->a.time, &t);
            QuatSlerp(&key[0].x, &key[1].x, t, &q1.x);
            key = FindBoneKey(a2, ch2, c->time, &t);
            QuatSlerp(&key[0].x, &key[1].x, t, &q2.x);
            QuatSlerp(&q1.x, &q2.x, blend, &q.x);
            QuatToMatrix3(&q.x, (MATRIX3F *)mats);
            ch2++;
            mats += 0x30;
            ch1++;
        }
    } else if ((a1->flags & 2) && !(a2->flags & 2)) {
        for (i = 0; i < n; i++) {
            key = FindBoneKey(a1, ch1, s->a.time, &t);
            QuatSlerp(&key[0].x, &key[1].x, t, &q1.x);
            key = FindBoneKey(a2, ch2, c->time, &t);
            QuatSlerp(&key[0].x, &key[1].x, t, &q2.x);
            QuatSlerp(&q1.x, &q2.x, blend, &q.x);
            QuatToMatrix3(&q.x, (MATRIX3F *)mats);
            if (a1->flags & 2) {
                p = BONEPOINTAT(a1, s->a.time, i);
                if (p) {
                    p2 = p + a1->numbones;
                    LERPPOINT(pts, p, p2, t);
                }
            }
            ch2++;
            mats += 0x30;
            pts += 3;
            ch1++;
        }
    } else if (!(a1->flags & 2)) {
        for (i = 0; i < n; i++) {
            key = FindBoneKey(a1, ch1, s->a.time, &t);
            QuatSlerp(&key[0].x, &key[1].x, t, &q1.x);
            key = FindBoneKey(a2, ch2, c->time, &t);
            QuatSlerp(&key[0].x, &key[1].x, t, &q2.x);
            QuatSlerp(&q1.x, &q2.x, blend, &q.x);
            QuatToMatrix3(&q.x, (MATRIX3F *)mats);
            if (a2->flags & 2) {
                p = BONEPOINTAT(a2, c->time, i);
                if (p) {
                    p2 = p + a1->numbones;
                    LERPPOINT(pts, p, p2, t);
                }
            }
            ch2++;
            mats += 0x30;
            pts += 3;
            ch1++;
        }
    } else {
        for (i = 0; i < n; i++) {
            key = FindBoneKey(a1, ch1, s->a.time, &t);
            QuatSlerp(&key[0].x, &key[1].x, t, &q1.x);
            key = FindBoneKey(a2, ch2, c->time, &t);
            QuatSlerp(&key[0].x, &key[1].x, t, &q2.x);
            QuatSlerp(&q1.x, &q2.x, blend, &q.x);
            QuatToMatrix3(&q.x, (MATRIX3F *)mats);
            if (a1->flags & 2) {
                p = BONEPOINTAT(a1, s->a.time, i);
                if (p) {
                    p2 = p + a1->numbones;
                    LERPPOINT(&pa.x, p, p2, t);
                    if (a2->flags & 2) {
                        p = BONEPOINTAT(a2, c->time, i);
                        if (p) {
                            p2 = p + a1->numbones;
                            LERPPOINT(&pb.x, p, p2, t);
                            p = &pa;
                            p2 = &pb + a1->numbones;
                            LERPPOINT(pts, p, p2, blend);
                        }
                    }
                }
            }
            ch2++;
            mats += 0x30;
            pts += 3;
            ch1++;
        }
    }
}

// near: the scheduling of two loads (the same size): retail loads
// anim->unknown0c before the first fild. Tried: an inline AnimSpeed, casts
// to float, the order of the stores, a local for frames, locals for
// frames and unknown0c in the two orders, an inline for the key of the
// state.
// 0x417ef0: starts the channel c of s on anim (flags 0x1000: the flags of
// the animation).
// near: retail loads anim->unknown0c directly after anim->frames (into
// the register of anim); ours loads it after the fild of the frames.
// Tried: locals for the two fields (no change), an inline function for
// the speed (no change), volatile reads of the two fields (the loads are
// retail's, but the pushes of esi and edi move up). Wave 5, forms of
// ANIMSPEED: a double or a float cast of unknown0c, no cast, `/ (rate *
// unknown0c)`, `1.0f / rate * frames / unknown0c`; `frames / unknown0c /
// rate` (the loads are retail's, the order of the divisions is not); a
// volatile read of unknown0c only (as an int it drops the store of the
// zero high part: the field is unsigned).
void SetAnimChannel(ANIMSTATE *s, ANIMCHANNEL *c, ANIM *anim, unsigned int flags, float time)
{
    c->anim = anim;
    if (flags & 0x1000)
        flags = anim->flags;
    c->flags = flags & 0xffff;
    c->time = time;
    c->speed = ANIMSPEED(anim);
    s->key = ANIMKEY(s->a.anim, s->a.time);
}

// 0x417f70
void InitAnimState(ANIMSTATE *s, int unknown)
{
    memset(s, 0, sizeof(ANIMSTATE));
    s->unknown34 = unknown;
}

// near: the registers and the order of the loads.
// 0x417f90: blends anim in over steps updates.
// near: only the load of anim->unknown0c of the inline SetAnimChannel
// (see there). The first part is SetAnimChannel on the channel b: thus
// retail reads s->b.anim and s->b.time again for the key (the volatile
// read keeps the load of the animation after the store of the step).
void BlendAnim(ANIMSTATE *s, ANIM *anim, int steps, unsigned int flags)
{
    if (!s || !anim)
        return;
    SetAnimChannel(s, &s->b, anim, flags, 0.0f);
    s->steps = steps;
    s->blend = 0;
    s->step = 1.0f / steps;
    s->key = ANIMKEY(*(ANIM *volatile *)&s->b.anim, s->b.time);
}

// 0x418060: the 4x4 matrices (by columns, 0x40 bytes each) of the bones of
// the state s: the bones of its animation (or of the blend), relative to
// the rest matrices of the bones of the bind animation (the animation if
// there is none). With the points of the bones when the animation has
// them (flag 2).
// near: ours keeps a zero in esi for the tests and s in edi; retail keeps
// s in esi, anim in the slot of s, i in esi in the first loop, out in its
// slot, and the second loop's counter on the stack. The cause: VC6 puts
// the zero of the two `i = 0` at the top of the function. Tried: a
// counter for each loop (unsigned or int, at the function or in the
// block), `i = 0` before the test of the flags, the branches in the
// other order, an early return after one loop, a local for out in the
// second loop, a count down, `!=`: the zero stays at the top.
void ComputeBones(ANIMSTATE *s, float *out)
{
    ANIM *anim;
    MATRIX3F t;
    MATRIX3F m;
    char *mats;
    BONE *bone;
    float *pts;
    unsigned int i;

    if (s->b.anim)
        BlendBones(s, &s->b, s->blend);
    else
        AnimBones(s->a.anim, s->a.time);
    mats = g_BoneMatrices;
    anim = s->bind ? s->bind : s->a.anim;
    bone = (BONE *)anim->bones;
    if (!(anim->flags & 2)) {
        for (i = 0; i < anim->numbones; i++) {
            TransposeMatrix3(&bone->rest, &t);
            MulMatrix3(&t, (MATRIX3F *)mats, &m);
            Matrix3ToMatrix4(&m, out);
            out += 16;
            bone++;
            mats += 0x30;
        }
    } else {
        pts = (float *)g_BonePoints;
        for (i = 0; i < anim->numbones; i++) {
            TransposeMatrix3(&bone->rest, &t);
            MulMatrix3(&t, (MATRIX3F *)mats, &m);
            Matrix3ToMatrix4(&m, out);
            out[12] = pts[0];
            out[13] = pts[1];
            out[14] = pts[2];
            bone++;
            mats += 0x30;
            out += 16;
            pts += 3;
        }
    }
}

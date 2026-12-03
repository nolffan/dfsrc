/* animmap.h -- the animation maps (animmap.c). */

#ifndef ANIMMAP_H
#define ANIMMAP_H

#ifdef __cplusplus
extern "C" {
#endif

/* The name of an animation and its id (0x28 bytes). */
typedef struct ANIMNAME {
    char name[36];
    int id;
} ANIMNAME;

/* An animation of an anim object: one of a ring of the variants of an id
 * (weapon.h has the same layout). */
typedef struct ANIMSEQ {
    char name[0x40];                            /* +0x00, the .bad file */
    void *data;                                 /* +0x40, the animation (bone.cpp's ANIM) */
    struct ANIMSEQ *next;                       /* +0x44, the next variant */
} ANIMSEQ;

/* An anim object (LoadAnimMap): an animation state of bone.cpp (ANIMSTATE,
 * 0x38 bytes), the current animation and its animations by id. */
typedef struct ANIMOBJ {
    char state[0x3c];                           /* bone.cpp's ANIMSTATE */
    int cur;                                    /* +0x3c, the id of the animation */
    void *data;                                 /* +0x40 */
    ANIMSEQ *seq;                               /* +0x44 */
    ANIMSEQ **anims;                            /* +0x48, by id */
} ANIMOBJ;

/* An anim object of a map: the list of a map file goes through next. */
#define ANIMOBJ_NEXT(o) (*(struct ANIMOBJ **)((char *)(o) + 0x50))
/* The fields of the animation state of an anim object (bone.cpp's
 * ANIMSTATE) and after it. */
#define ANIMOBJ_BIND(o) (*(void **)((char *)(o) + 0x2c))
#define ANIMOBJ_OWNER(o) (*(void **)((char *)(o) + 0x38))
#define ANIMOBJ_4C(o) (*(int *)((char *)(o) + 0x4c))

/* A map file (.adm) and its anim objects. */
typedef struct ANIMMAP {
    char name[0x40];                            /* +0x00, the .adm file */
    int count;                                  /* +0x40, the animations */
    ANIMSEQ *anims[256];                        /* +0x44, by id (a ring of variants each) */
    ANIMOBJ *objs;                              /* +0x444 */
    struct ANIMMAP *next;                       /* +0x448 */
} ANIMMAP;

/* The state of the animation maps (0x14 bytes, g_AnimMaps 0x683f08). */
typedef struct ANIMMAPS {
    int init;                                   /* +0x00 */
    int nummaps;                                /* +0x04 */
    ANIMMAP *maps;                              /* +0x08 */
    ANIMOBJ *cur;                               /* +0x0c, the anim object of the file that is read */
    void *bones;                                /* +0x10, "failsafe.bad" */
} ANIMMAPS;

/* The fields of a model that SetModelFns sets (model.h's MODEL). */
typedef struct MODELTAGS {
    char unknown00[0x1c];
    int numtags;                                /* +0x1c */
    char unknown20[0x40 - 0x20];
    int tags[12];                               /* +0x40, the type tags of the parts */
    void *draw[4];                              /* +0x70, the draw functions of the first four */
    void *matrices;                             /* +0x80 */
} MODELTAGS;

/* A key of the motion of an animation (0x18 bytes). */
typedef struct ANIMMOVE {
    float x, y, z;                              /* +0x00 */
    float unknown0c;                            /* +0x0c */
    float unknown10;                            /* +0x10 */
    int unknown14;                              /* +0x14 */
} ANIMMOVE;

/* A bone of an animation (0x64 bytes, bone.cpp's BONE): the top byte of
 * +0x20 is the index of its matrix. */
typedef struct ANIMBONE {
    char unknown00[0x20];
    unsigned int index;                         /* +0x20 */
    char unknown24[0x64 - 0x24];
} ANIMBONE;

/* The fields of an animation (bone.cpp's ANIM) that AnimMotion reads. */
typedef struct ANIMDEF {
    char unknown00[0x0c];
    unsigned int frames;                        /* +0x0c */
    unsigned int flags;                         /* +0x10 */
    int numbones;                               /* +0x14 */
    struct ANIMBONE *bones;                     /* +0x18 */
    char unknown1c[0x38 - 0x1c];
    unsigned int nummoves;                      /* +0x38 */
    char unknown3c[0x40 - 0x3c];
    ANIMMOVE *moves;                            /* +0x40 */
} ANIMDEF;

/* A channel of an animation state (bone.cpp's ANIMCHANNEL). */
typedef struct ANIMCHAN {
    ANIMDEF *anim;                              /* +0x00 */
    float time;                                 /* +0x04 */
    float speed;                                /* +0x08 */
    int flags;                                  /* +0x0c */
} ANIMCHAN;

/* An animation state of bone.cpp (its ANIMSTATE): the channel, the channel
 * that is blended in, and the blend. */
typedef struct ANIMBLEND {
    ANIMCHAN a;                                 /* +0x00 */
    ANIMCHAN b;                                 /* +0x10 */
    int steps;                                  /* +0x20 */
    float blend;                                /* +0x24 */
    float step;                                 /* +0x28 */
} ANIMBLEND;

/* The tokens of a line of a token file (tokfile.h's TOKENS). */
typedef struct ANIMTOKENS {
    int count;
    char *token[30];
} ANIMTOKENS;

/* The owner of an anim object (0x414bd0 reads it at +0x34). */
typedef struct ANIMOWNER {
    char unknown00[0x34];
    ANIMOBJ *animobj;                           /* +0x34 */
} ANIMOWNER;

ANIMNAME *AnimName(int id);                                 /* 0x4114b0 */
int AnimId(char *name);                                     /* 0x4114f0 */
void InitAnimMaps(void);                                    /* 0x412fc0 */
void FreeAnimMaps(void);                                    /* 0x413090 */
int LoadAnimMap(char *name, int magic, ANIMOBJ **out);      /* 0x413260 */
int AnimMapLine(ANIMTOKENS *t);                             /* 0x413560 */
ANIMSEQ *LoadAnimSeq(char *name);                           /* 0x413630 */
void AddAnimSeq(ANIMSEQ *seq, ANIMOBJ *obj, int id);        /* 0x413920 */
void AnimMotion(ANIMCHAN *c, ANIMMOVE *out);                /* 0x414560 */
void StepAnim(ANIMBLEND *s);                                /* 0x414640 */
void SetModelFns(MODELTAGS *model);                         /* 0x414840 */
void FreeAnimObj(void *obj);                                /* 0x4148e0 */
void NewAnimObj(void *owner);                               /* 0x414960 */
void SetAnim(ANIMOBJ *obj, int anim);                       /* 0x414b80 */
int NextAnim(ANIMOWNER *owner);                             /* 0x414bd0 */

#ifdef __cplusplus
}
#endif

#endif

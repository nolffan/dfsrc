/* animmap.c -- the animation maps: the names of the animations of the
 * people and their ids, and the ".adm" map files that give the animations
 * of each model (with "failsafe.bad" when a map is missing).
 * Reconstructed for dfsrc from dfbhd.exe (0x4114b0..0x414c20); the ninth
 * object of the link, a C object. The file name is in its error messages
 * ("animmap.c ln:78").
 */

#include <stdlib.h>
#include <string.h>
#include "animmap.h"

/* bone.cpp, bonefile.cpp, effects.cpp and the C library (C linkage) */
void InitBones(int n, int rate, int (*fn)(ANIMOWNER *owner));                       /* 0x4170f0 */
void SetAnimChannel(void *s, void *c, void *anim, unsigned int flags, float time); /* 0x417ef0 */
void InitAnimState(void *s, void *unknown);                                        /* 0x417f70 */
void BlendAnim(void *s, void *anim, int steps, unsigned int flags);                /* 0x417f90 */
void FreeBones(void);                                                              /* 0x417180 */
int ParseFile(char *file, int (*fn)(ANIMTOKENS *t), int magic);                    /* 0x4c6230 */
int file_ExistsEx(char *name);                                                     /* 0x564200 */
void *LoadBonesFile(char *name);                                                   /* 0x416fb0 */
void GetModelFns(int tag, void **draw, void **before);                             /* 0x48da20 */
void *GetMatrixFn(int tag);                                                        /* 0x48dac0 */
void *fmem_AllocAlign(int size, int unused1, int unused2, char *name, int align);  /* 0x563930 */
void *fmem_Free(void *p);                                                          /* 0x563a20 */
void ComputeBones(void *s, float *out);                                            /* 0x418060 */

/* A 4x4 matrix of floats (fixmath.cpp's FMATRIX). */
typedef struct ANIMMATRIX {
    float m[16];
} ANIMMATRIX;

void FTranslation(ANIMMATRIX *m, float x, float y, float z);                       /* 0x55d680 */
ANIMMATRIX *FMulMatrix(ANIMMATRIX *a, ANIMMATRIX *b);                              /* 0x55d780 */

/* The events of the last frame of an animation (the unknown14 of its
 * motion: bits that the soldiers test). */
int g_AnimEvents = 0;                                        /* 0x683f04 */
ANIMMAPS *g_AnimMaps = 0;                                   /* 0x683f08 */

/* bone.cpp's g_Bones (0x715918): its function at the end of an animation
 * (+0x10); bone.cpp gives it C linkage. */
typedef struct ANIMBONES {
    char unknown00[0x10];
    void (*fn)(ANIMBLEND *s, float time);       /* +0x10 */
} ANIMBONES;

extern ANIMBONES g_Bones;                                   /* 0x715918 */

/* The names of the animations and their ids (0x6201f8). */
ANIMNAME g_AnimNames[158] = {
    { "reset", 0 },
    { "idle", 1 },
    { "idle_2", 2 },
    { "idle_look", 15 },
    { "idle_2_look", 16 },
    { "idle_3", 3 },
    { "idle_4", 4 },
    { "idle_5", 5 },
    { "idle_6", 6 },
    { "idle_7", 7 },
    { "idle_8", 8 },
    { "idle_9", 9 },
    { "idle_10", 10 },
    { "idle_11", 11 },
    { "idle_12", 12 },
    { "walk_forward", 44 },
    { "walk_back", 48 },
    { "jog_forward", 82 },
    { "stop", 119 },
    { "climb_idle", 30 },
    { "climb_up", 31 },
    { "climb_top", 32 },
    { "climb_down", 33 },
    { "climb_left", 35 },
    { "climb_right", 34 },
    { "guard", 85 },
    { "guard_attack", 99 },
    { "guard_leave", 117 },
    { "guard_look", 116 },
    { "guard_cover", 118 },
    { "run_2", 100 },
    { "run_3", 101 },
    { "burn", 89 },
    { "burn_2", 90 },
    { "burn_3", 91 },
    { "burn_4", 92 },
    { "hover", 93 },
    { "sit", 94 },
    { "emplaced", 97 },
    { "emplaced_2", 98 },
    { "roll_left", 95 },
    { "roll_right", 96 },
    { "emote_1", 21 },
    { "emote_2", 22 },
    { "emote_3", 23 },
    { "emote_4", 24 },
    { "emote_5", 25 },
    { "emote_6", 26 },
    { "emote_7", 27 },
    { "emote_8", 28 },
    { "emote_9", 29 },
    { "crawl_forward", 83 },
    { "crawl_attack", 84 },
    { "crawl_die", 245 },
    { "run_forward", 36 },
    { "jump_loop", 115 },
    { "attack", 17 },
    { "attack_2", 18 },
    { "attack_3", 19 },
    { "attack_4", 20 },
    { "swim_idle", 70 },
    { "swim_forward", 71 },
    { "swim_left", 112 },
    { "swim_right", 113 },
    { "swim_back", 111 },
    { "swim_attack", 76 },
    { "wash_idle", 72 },
    { "wash_walk", 73 },
    { "wash_run", 74 },
    { "cover_idle", 77 },
    { "cover_run", 78 },
    { "wounded_walk", 102 },
    { "wounded_run", 103 },
    { "dragger_walk", 109 },
    { "dragger_idle", 108 },
    { "draggee", 110 },
    { "grenade_1l", 104 },
    { "grenade_1r", 105 },
    { "grenade_2l", 106 },
    { "grenade_2r", 107 },
    { "cover_attack", 79 },
    { "cover_attack_2", 80 },
    { "out_of_ground", 68 },
    { "post_attack", 69 },
    { "reload", 75 },
    { "hold_rope", 81 },
    { "pre_attack", 86 },
    { "run_attack", 87 },
    { "run_away", 88 },
    { "death_fire", 242 },
    { "death_pungi", 243 },
    { "death_drown", 244 },
    { "crawl_die", 245 },
    { "death_grenade_forward", 238 },
    { "death_grenade_right", 239 },
    { "death_grenade_back", 240 },
    { "death_grenade_left", 241 },
    { "death_bullet_hip_forward", 178 },
    { "death_bullet_hip_right", 179 },
    { "death_bullet_hip_back", 180 },
    { "death_bullet_hip_left", 181 },
    { "death_bullet_torso_forward", 182 },
    { "death_bullet_torso_right", 183 },
    { "death_bullet_torso_back", 184 },
    { "death_bullet_torso_left", 185 },
    { "death_bullet_head_forward", 186 },
    { "death_bullet_head_right", 187 },
    { "death_bullet_head_back", 188 },
    { "death_bullet_head_left", 189 },
    { "death_bullet_rightshoulder_forward", 190 },
    { "death_bullet_rightshoulder_right", 191 },
    { "death_bullet_rightshoulder_back", 192 },
    { "death_bullet_rightshoulder_left", 193 },
    { "death_bullet_leftshoulder_forward", 194 },
    { "death_bullet_leftshoulder_right", 195 },
    { "death_bullet_leftshoulder_back", 196 },
    { "death_bullet_leftshoulder_left", 197 },
    { "death_bullet_rightarm_forward", 198 },
    { "death_bullet_rightarm_right", 199 },
    { "death_bullet_rightarm_back", 200 },
    { "death_bullet_rightarm_left", 201 },
    { "death_bullet_leftarm_forward", 202 },
    { "death_bullet_leftarm_right", 203 },
    { "death_bullet_leftarm_back", 204 },
    { "death_bullet_leftarm_left", 205 },
    { "death_bullet_righthand_forward", 206 },
    { "death_bullet_righthand_right", 207 },
    { "death_bullet_righthand_back", 208 },
    { "death_bullet_righthand_left", 209 },
    { "death_bullet_lefthand_forward", 210 },
    { "death_bullet_lefthand_right", 211 },
    { "death_bullet_lefthand_back", 212 },
    { "death_bullet_lefthand_left", 213 },
    { "death_bullet_rightthigh_forward", 214 },
    { "death_bullet_rightthigh_right", 215 },
    { "death_bullet_rightthigh_back", 216 },
    { "death_bullet_rightthigh_left", 217 },
    { "death_bullet_leftthigh_forward", 218 },
    { "death_bullet_leftthigh_right", 219 },
    { "death_bullet_leftthigh_back", 220 },
    { "death_bullet_leftthigh_left", 221 },
    { "death_bullet_rightcalf_forward", 222 },
    { "death_bullet_rightcalf_right", 223 },
    { "death_bullet_rightcalf_back", 224 },
    { "death_bullet_rightcalf_left", 225 },
    { "death_bullet_leftcalf_forward", 226 },
    { "death_bullet_leftcalf_right", 227 },
    { "death_bullet_leftcalf_back", 228 },
    { "death_bullet_leftcalf_left", 229 },
    { "death_bullet_rightfoot_forward", 230 },
    { "death_bullet_rightfoot_right", 231 },
    { "death_bullet_rightfoot_back", 232 },
    { "death_bullet_rightfoot_left", 233 },
    { "death_bullet_leftfoot_forward", 234 },
    { "death_bullet_leftfoot_right", 235 },
    { "death_bullet_leftfoot_back", 236 },
    { "death_bullet_leftfoot_left", 237 },
    { "?unlisted?", 0 },
};
unsigned int g_NumAnimNames = 158;                          /* 0x621aa8 */

/* 0x4114b0: the name of the animation id (the last entry if there is
 * none). */
ANIMNAME *AnimName(int id)
{
    unsigned int i;

    for (i = 0; i < g_NumAnimNames - 1; i++)
        if (g_AnimNames[i].id == id)
            break;
    return &g_AnimNames[i];
}

/* buf takes the start of s as long as p; true if it is p. */
#define PREFIX(s, q) (p = q, strcpy(buf, s), buf[strlen(p)] = 0, !_stricmp(buf, p))

/* near: retail keeps id in its stack slot and reloads it at each return
 * (volatile gives that); the last name of a group then shares the end of
 * the function with its return id. */
/* 0x4114f0: the id of the animation "anim_<name>" of an animation map
 * (-1 if the name is not known). */
int AnimId(char *name)
{
    volatile int id = -1;
    char *p;
    char buf[260];

    if (!name || !*name)
        return -1;
    if (PREFIX(name, "anim_reset")) {
        if (!_stricmp(name, "anim_reset"))
            return 0;
        return id;
    }
    if (!_stricmp(name, "anim_out_of_ground"))
        return 0x44;
    if (!_stricmp(name, "anim_run_away"))
        return 0x58;
    if (!_stricmp(name, "anim_run_attack"))
        return 0x57;
    if (!_stricmp(name, "anim_cover_attack_2"))
        return 0x50;
    if (!_stricmp(name, "anim_pre_attack"))
        return 0x56;
    if (!_stricmp(name, "anim_jump_start"))
        return 0x72;
    if (!_stricmp(name, "anim_jump_loop"))
        return 0x73;
    if (!_stricmp(name, "anim_post_attack"))
        return 0x45;
    if (!_stricmp(name, "anim_hold_rope"))
        return 0x51;
    if (!_stricmp(name, "anim_swim_idle"))
        return 0x46;
    if (!_stricmp(name, "anim_swim_forward"))
        return 0x47;
    if (!_stricmp(name, "anim_swim_back"))
        return 0x6f;
    if (!_stricmp(name, "anim_swim_right"))
        return 0x71;
    if (!_stricmp(name, "anim_swim_left"))
        return 0x70;
    if (!_stricmp(name, "anim_wash_idle"))
        return 0x48;
    if (!_stricmp(name, "anim_wash_walk"))
        return 0x49;
    if (!_stricmp(name, "anim_wash_run"))
        return 0x4a;
    if (!_stricmp(name, "anim_reload"))
        return 0x4b;
    if (!_stricmp(name, "anim_swim_attack"))
        return 0x4c;
    if (!_stricmp(name, "anim_cover_idle"))
        return 0x4d;
    if (!_stricmp(name, "anim_cover_run"))
        return 0x4e;
    if (!_stricmp(name, "anim_wounded_walk"))
        return 0x66;
    if (!_stricmp(name, "anim_wounded_run"))
        return 0x67;
    if (!_stricmp(name, "anim_dragger_idle"))
        return 0x6c;
    if (!_stricmp(name, "anim_dragger_walk"))
        return 0x6d;
    if (!_stricmp(name, "anim_draggee"))
        return 0x6e;
    if (!_stricmp(name, "anim_grenade_1l"))
        return 0x68;
    if (!_stricmp(name, "anim_grenade_1r"))
        return 0x69;
    if (!_stricmp(name, "anim_grenade_2l"))
        return 0x6a;
    if (!_stricmp(name, "anim_grenade_2r"))
        return 0x6b;
    if (!_stricmp(name, "anim_cover_attack"))
        return 0x4f;
    if (!_stricmp(name, "anim_guard"))
        return 0x55;
    if (!_stricmp(name, "anim_guard_attack"))
        return 0x63;
    if (!_stricmp(name, "anim_guard_leave"))
        return 0x75;
    if (!_stricmp(name, "anim_guard_look"))
        return 0x74;
    if (!_stricmp(name, "anim_guard_cover"))
        return 0x76;
    if (!_stricmp(name, "anim_stop"))
        return 0x77;
    if (!_stricmp(name, "anim_run_2"))
        return 0x64;
    if (!_stricmp(name, "anim_run_3"))
        return 0x65;
    if (!_stricmp(name, "anim_burn"))
        return 0x59;
    if (!_stricmp(name, "anim_jog_forward"))
        return 0x52;
    if (!_stricmp(name, "anim_crawl_forward"))
        return 0x53;
    if (!_stricmp(name, "anim_crawl_attack"))
        return 0x54;
    if (!_stricmp(name, "anim_crawl_die"))
        return 0xf5;
    if (!_stricmp(name, "anim_burn_2"))
        return 0x5a;
    if (!_stricmp(name, "anim_burn_3"))
        return 0x5b;
    if (!_stricmp(name, "anim_burn_4"))
        return 0x5c;
    if (!_stricmp(name, "anim_hover"))
        return 0x5d;
    if (!_stricmp(name, "anim_sit"))
        return 0x5e;
    if (!_stricmp(name, "anim_roll_left"))
        return 0x5f;
    if (!_stricmp(name, "anim_roll_right"))
        return 0x60;
    if (!_stricmp(name, "anim_emplaced"))
        return 0x61;
    if (!_stricmp(name, "anim_emplaced_2"))
        return 0x62;
    if (!_stricmp(name, "anim_emote_1"))
        return 0x15;
    if (!_stricmp(name, "anim_emote_2"))
        return 0x16;
    if (!_stricmp(name, "anim_emote_3"))
        return 0x17;
    if (!_stricmp(name, "anim_emote_4"))
        return 0x18;
    if (!_stricmp(name, "anim_emote_5"))
        return 0x19;
    if (!_stricmp(name, "anim_emote_6"))
        return 0x1a;
    if (!_stricmp(name, "anim_emote_7"))
        return 0x1b;
    if (!_stricmp(name, "anim_emote_8"))
        return 0x1c;
    if (!_stricmp(name, "anim_emote_9"))
        return 0x1d;
    if (PREFIX(name, "anim_wpn")) {
        if (!_stricmp(name, "anim_wpn_idle"))
            return 1;
        if (!_stricmp(name, "anim_wpn_fire"))
            return 3;
        if (!_stricmp(name, "anim_wpn_recoil"))
            return 4;
        if (!_stricmp(name, "anim_wpn_reload"))
            return 5;
        if (!_stricmp(name, "anim_wpn_empty"))
            return 6;
        if (!_stricmp(name, "anim_wpn_switchto"))
            return 7;
        if (!_stricmp(name, "anim_wpn_switchfrom"))
            return 8;
        if (!_stricmp(name, "anim_wpn_switchrank"))
            return 9;
        if (!_stricmp(name, "anim_wpn_empty_idle"))
            return 2;
        return id;
    }
    if (PREFIX(name, "anim_idle")) {
        if (!_stricmp(name, "anim_idle"))
            return 1;
        if (!_stricmp(name, "anim_idle_2"))
            return 2;
        if (!_stricmp(name, "anim_idle_look"))
            return 0xf;
        if (!_stricmp(name, "anim_idle_2_look"))
            return 0x10;
        if (!_stricmp(name, "anim_idle_3"))
            return 3;
        if (!_stricmp(name, "anim_idle_4"))
            return 4;
        if (!_stricmp(name, "anim_idle_5"))
            return 5;
        if (!_stricmp(name, "anim_idle_6"))
            return 6;
        if (!_stricmp(name, "anim_idle_7"))
            return 7;
        if (!_stricmp(name, "anim_idle_8"))
            return 8;
        if (!_stricmp(name, "anim_idle_9"))
            return 9;
        if (!_stricmp(name, "anim_idle_10"))
            return 0xa;
        if (!_stricmp(name, "anim_idle_11"))
            return 0xb;
        if (!_stricmp(name, "anim_idle_12"))
            return 0xc;
        if (!_stricmp(name, "anim_idle_crouch"))
            return 0xd;
        if (!_stricmp(name, "anim_idle_prone"))
            return 0xe;
        return id;
    }
    if (PREFIX(name, "anim_attack")) {
        if (!_stricmp(name, "anim_attack"))
            return 0x11;
        if (!_stricmp(name, "anim_attack_2"))
            return 0x12;
        if (!_stricmp(name, "anim_attack_3"))
            return 0x13;
        if (!_stricmp(name, "anim_attack_4"))
            return 0x14;
        return id;
    }
    if (PREFIX(name, "anim_run")) {
        if (!_stricmp(name, "anim_run_forward"))
            return 0x24;
        if (!_stricmp(name, "anim_run_forwardright"))
            return 0x25;
        if (!_stricmp(name, "anim_run_right"))
            return 0x26;
        if (!_stricmp(name, "anim_run_backright"))
            return 0x27;
        if (!_stricmp(name, "anim_run_back"))
            return 0x28;
        if (!_stricmp(name, "anim_run_backleft"))
            return 0x29;
        if (!_stricmp(name, "anim_run_left"))
            return 0x2a;
        if (!_stricmp(name, "anim_run_forwardleft"))
            return 0x2b;
        return id;
    }
    if (PREFIX(name, "anim_climb")) {
        if (!_stricmp(name, "anim_climb_idle"))
            return 0x1e;
        if (!_stricmp(name, "anim_climb_up"))
            return 0x1f;
        if (!_stricmp(name, "anim_climb_top"))
            return 0x20;
        if (!_stricmp(name, "anim_climb_down"))
            return 0x21;
        if (!_stricmp(name, "anim_climb_right"))
            return 0x22;
        if (!_stricmp(name, "anim_climb_left"))
            return 0x23;
        return id;
    }
    if (PREFIX(name, "anim_walk")) {
        if (!_stricmp(name, "anim_walk_forward"))
            return 0x2c;
        if (!_stricmp(name, "anim_walk_forwardright"))
            return 0x2d;
        if (!_stricmp(name, "anim_walk_right"))
            return 0x2e;
        if (!_stricmp(name, "anim_walk_backright"))
            return 0x2f;
        if (!_stricmp(name, "anim_walk_back"))
            return 0x30;
        if (!_stricmp(name, "anim_walk_backleft"))
            return 0x31;
        if (!_stricmp(name, "anim_walk_left"))
            return 0x32;
        if (!_stricmp(name, "anim_walk_forwardleft"))
            return 0x33;
        if (!_stricmp(name, "anim_walk_crouch_forward"))
            return 0x34;
        if (!_stricmp(name, "anim_walk_crouch_forwardright"))
            return 0x35;
        if (!_stricmp(name, "anim_walk_crouch_right"))
            return 0x36;
        if (!_stricmp(name, "anim_walk_crouch_backright"))
            return 0x37;
        if (!_stricmp(name, "anim_walk_crouch_back"))
            return 0x38;
        if (!_stricmp(name, "anim_walk_crouch_backleft"))
            return 0x39;
        if (!_stricmp(name, "anim_walk_crouch_left"))
            return 0x3a;
        if (!_stricmp(name, "anim_walk_crouch_forwardleft"))
            return 0x3b;
        if (!_stricmp(name, "anim_walk_prone_forward"))
            return 0x3c;
        if (!_stricmp(name, "anim_walk_prone_forwardright"))
            return 0x3d;
        if (!_stricmp(name, "anim_walk_prone_right"))
            return 0x3e;
        if (!_stricmp(name, "anim_walk_prone_backright"))
            return 0x3f;
        if (!_stricmp(name, "anim_walk_prone_back"))
            return 0x40;
        if (!_stricmp(name, "anim_walk_prone_backleft"))
            return 0x41;
        if (!_stricmp(name, "anim_walk_prone_left"))
            return 0x42;
        if (!_stricmp(name, "anim_walk_prone_forwardleft"))
            return 0x43;
        return id;
    }
    if (PREFIX(name, "anim_death")) {
        if (!_stricmp(name, "anim_death_fire"))
            return 0xf2;
        if (!_stricmp(name, "anim_death_pungi"))
            return 0xf3;
        if (!_stricmp(name, "anim_death_drown"))
            return 0xf4;
        if (PREFIX(name, "anim_death_bullet")) {
            if (!_stricmp(name, "anim_death_bullet_hip_forward"))
                return 0xb2;
            if (!_stricmp(name, "anim_death_bullet_hip_right"))
                return 0xb3;
            if (!_stricmp(name, "anim_death_bullet_hip_back"))
                return 0xb4;
            if (!_stricmp(name, "anim_death_bullet_hip_left"))
                return 0xb5;
            if (!_stricmp(name, "anim_death_bullet_torso_forward"))
                return 0xb6;
            if (!_stricmp(name, "anim_death_bullet_torso_right"))
                return 0xb7;
            if (!_stricmp(name, "anim_death_bullet_torso_back"))
                return 0xb8;
            if (!_stricmp(name, "anim_death_bullet_torso_left"))
                return 0xb9;
            if (!_stricmp(name, "anim_death_bullet_head_forward"))
                return 0xba;
            if (!_stricmp(name, "anim_death_bullet_head_right"))
                return 0xbb;
            if (!_stricmp(name, "anim_death_bullet_head_back"))
                return 0xbc;
            if (!_stricmp(name, "anim_death_bullet_head_left"))
                return 0xbd;
            if (!_stricmp(name, "anim_death_bullet_rightshoulder_forward"))
                return 0xbe;
            if (!_stricmp(name, "anim_death_bullet_rightshoulder_right"))
                return 0xbf;
            if (!_stricmp(name, "anim_death_bullet_rightshoulder_back"))
                return 0xc0;
            if (!_stricmp(name, "anim_death_bullet_rightshoulder_left"))
                return 0xc1;
            if (!_stricmp(name, "anim_death_bullet_leftshoulder_forward"))
                return 0xc2;
            if (!_stricmp(name, "anim_death_bullet_leftshoulder_right"))
                return 0xc3;
            if (!_stricmp(name, "anim_death_bullet_leftshoulder_back"))
                return 0xc4;
            if (!_stricmp(name, "anim_death_bullet_leftshoulder_left"))
                return 0xc5;
            if (!_stricmp(name, "anim_death_bullet_rightarm_forward"))
                return 0xc6;
            if (!_stricmp(name, "anim_death_bullet_rightarm_right"))
                return 0xc7;
            if (!_stricmp(name, "anim_death_bullet_rightarm_back"))
                return 0xc8;
            if (!_stricmp(name, "anim_death_bullet_rightarm_left"))
                return 0xc9;
            if (!_stricmp(name, "anim_death_bullet_leftarm_forward"))
                return 0xca;
            if (!_stricmp(name, "anim_death_bullet_leftarm_right"))
                return 0xcb;
            if (!_stricmp(name, "anim_death_bullet_leftarm_back"))
                return 0xcc;
            if (!_stricmp(name, "anim_death_bullet_leftarm_left"))
                return 0xcd;
            if (!_stricmp(name, "anim_death_bullet_righthand_forward"))
                return 0xce;
            if (!_stricmp(name, "anim_death_bullet_righthand_right"))
                return 0xcf;
            if (!_stricmp(name, "anim_death_bullet_righthand_back"))
                return 0xd0;
            if (!_stricmp(name, "anim_death_bullet_righthand_left"))
                return 0xd1;
            if (!_stricmp(name, "anim_death_bullet_lefthand_forward"))
                return 0xd2;
            if (!_stricmp(name, "anim_death_bullet_lefthand_right"))
                return 0xd3;
            if (!_stricmp(name, "anim_death_bullet_lefthand_back"))
                return 0xd4;
            if (!_stricmp(name, "anim_death_bullet_lefthand_left"))
                return 0xd5;
            if (!_stricmp(name, "anim_death_bullet_rightthigh_forward"))
                return 0xd6;
            if (!_stricmp(name, "anim_death_bullet_rightthigh_right"))
                return 0xd7;
            if (!_stricmp(name, "anim_death_bullet_rightthigh_back"))
                return 0xd8;
            if (!_stricmp(name, "anim_death_bullet_rightthigh_left"))
                return 0xd9;
            if (!_stricmp(name, "anim_death_bullet_leftthigh_forward"))
                return 0xda;
            if (!_stricmp(name, "anim_death_bullet_leftthigh_right"))
                return 0xdb;
            if (!_stricmp(name, "anim_death_bullet_leftthigh_back"))
                return 0xdc;
            if (!_stricmp(name, "anim_death_bullet_leftthigh_left"))
                return 0xdd;
            if (!_stricmp(name, "anim_death_bullet_rightcalf_forward"))
                return 0xde;
            if (!_stricmp(name, "anim_death_bullet_rightcalf_right"))
                return 0xdf;
            if (!_stricmp(name, "anim_death_bullet_rightcalf_back"))
                return 0xe0;
            if (!_stricmp(name, "anim_death_bullet_rightcalf_left"))
                return 0xe1;
            if (!_stricmp(name, "anim_death_bullet_leftcalf_forward"))
                return 0xe2;
            if (!_stricmp(name, "anim_death_bullet_leftcalf_right"))
                return 0xe3;
            if (!_stricmp(name, "anim_death_bullet_leftcalf_back"))
                return 0xe4;
            if (!_stricmp(name, "anim_death_bullet_leftcalf_left"))
                return 0xe5;
            if (!_stricmp(name, "anim_death_bullet_rightfoot_forward"))
                return 0xe6;
            if (!_stricmp(name, "anim_death_bullet_rightfoot_right"))
                return 0xe7;
            if (!_stricmp(name, "anim_death_bullet_rightfoot_back"))
                return 0xe8;
            if (!_stricmp(name, "anim_death_bullet_rightfoot_left"))
                return 0xe9;
            if (!_stricmp(name, "anim_death_bullet_leftfoot_forward"))
                return 0xea;
            if (!_stricmp(name, "anim_death_bullet_leftfoot_right"))
                return 0xeb;
            if (!_stricmp(name, "anim_death_bullet_leftfoot_back"))
                return 0xec;
            if (!_stricmp(name, "anim_death_bullet_leftfoot_left"))
                return 0xed;
            return id;
        }
        if (PREFIX(name, "anim_death_grenade")) {
            if (!_stricmp(name, "anim_death_grenade_forward"))
                return 0xee;
            if (!_stricmp(name, "anim_death_grenade_right"))
                return 0xef;
            if (!_stricmp(name, "anim_death_grenade_back"))
                return 0xf0;
            if (!_stricmp(name, "anim_death_grenade_left"))
                return 0xf1;
            return id;
        }
        return id;
    }
    return id;
}

/* 0x412fc0: the first call sets the bones up and loads the failsafe
 * bones; the next calls start the first animation of each anim object. */
void InitAnimMaps(void)
{
    ANIMMAP *map;
    ANIMOBJ *obj;

    if (!g_AnimMaps) {
        InitBones(0x40, 0x3e, NextAnim);
        g_AnimMaps = (ANIMMAPS *)fmem_AllocAlign(sizeof(ANIMMAPS), 0x10, 0, "animmap.c ln:78", 0xb000);
        g_AnimMaps->init = 0;
        g_AnimMaps->maps = 0;
        g_AnimMaps->nummaps = 0;
        g_AnimMaps->cur = 0;
        g_AnimMaps->bones = LoadBonesFile("failsafe.bad");
        g_AnimMaps->init = 1;
    } else {
        for (map = g_AnimMaps->maps; map; map = map->next) {
            for (obj = map->objs; obj; obj = ANIMOBJ_NEXT(obj)) {
                if (obj->anims[0])
                    SetAnimChannel(obj, obj, obj->anims[0]->data, 0x1000, 0.0f);
            }
        }
    }
}

/* The map file that has the anim object obj, or 0 (for LoadAnimMap and
 * NewAnimObj; it also tests g_AnimMaps). */
static ANIMMAP *AnimMapOf(ANIMOBJ *obj)
{
    ANIMMAP *map;
    ANIMOBJ *o;

    if (g_AnimMaps && obj) {
        for (map = g_AnimMaps->maps; map; map = map->next) {
            for (o = map->objs; o; o = ANIMOBJ_NEXT(o)) {
                if (o == obj)
                    goto found;
            }
        }
    }
    map = 0;
found:
    return map;
}

/* A new anim object (its animation state is cleared). */
static ANIMOBJ *AllocAnimObj(void)
{
    ANIMOBJ *obj;

    obj = (ANIMOBJ *)fmem_AllocAlign(0x54, 0x10, 0, "animmap.c ln:577", 0xb000);
    memset(obj, 0, 0x54);
    InitAnimState(obj, obj);
    return obj;
}

/* A new map file, at the head of the list. */
static ANIMMAP *AllocAnimMap(void)
{
    ANIMMAP *map;

    map = (ANIMMAP *)fmem_AllocAlign(sizeof(ANIMMAP), 0x10, 0, "animmap.c ln:916", 0xb000);
    memset(map, 0, sizeof(ANIMMAP));
    map->next = g_AnimMaps->maps;
    g_AnimMaps->maps = map;
    g_AnimMaps->nummaps++;
    return map;
}

static ANIMMAP *MapOfObj(ANIMOBJ *obj)
{
    ANIMMAP *map;
    ANIMOBJ *o;

    if (g_AnimMaps && obj) {
        for (map = g_AnimMaps->maps; map; map = map->next) {
            for (o = map->objs; o; o = ANIMOBJ_NEXT(o)) {
                if (o == obj)
                    return map;
            }
        }
    }
    return 0;
}

/* A new variant of the animation data, named name; 0 without data. */
static ANIMSEQ *NewSeq(char *name, void *data)
{
    ANIMSEQ *seq;

    if (data) {
        seq = (ANIMSEQ *)fmem_AllocAlign(sizeof(ANIMSEQ), 0x10, 0, "animmap.c ln:558", 0xb000);
        seq->data = data;
        seq->next = 0;
        strcpy(seq->name, name);
    } else
        seq = 0;
    return seq;
}

/* The map file named name, or 0. */
static ANIMMAP *FindMapName(char *name)
{
    ANIMMAP *map;

    if (name) {
        for (map = g_AnimMaps->maps; map; map = map->next) {
            if (!_stricmp(map->name, name))
                return map;
        }
    }
    return 0;
}

/* Frees the animation of seq, and clears it in every variant of every map
 * file that has it. */
static void FreeSeqData(ANIMSEQ *seq)
{
    ANIMMAP *m;
    void *data;
    int j;

    if (seq->data) {
        fmem_Free(seq->data);
        data = seq->data;
        if (g_AnimMaps) {
            for (m = g_AnimMaps->maps; m; m = m->next) {
                for (j = 0; j < 256; j++) {
                    if (m->anims[j] && m->anims[j]->data == data)
                        m->anims[j]->data = 0;
                }
            }
        }
    }
}

/* 0x413090: frees the map files, their animations and anim objects, the
 * failsafe bones and the bones. */
void FreeAnimMaps(void)
{
    ANIMMAP *map;
    ANIMSEQ *head;
    ANIMSEQ *seq;
    ANIMSEQ *next;
    ANIMOBJ *o;
    int i;

    if (!g_AnimMaps || !g_AnimMaps->init)
        return;
    g_AnimMaps->init = 0;
    for (map = g_AnimMaps->maps; map; map = g_AnimMaps->maps) {
        for (i = 0; i < 256; i++) {
            head = map->anims[i];
            seq = head;
            if (head) {
                while (seq->next != head) {
                    FreeSeqData(seq);
                    next = seq;
                    seq = seq->next;
                    fmem_Free(next);
                }
                FreeSeqData(seq);
                fmem_Free(seq);
                map->anims[i] = 0;
            }
        }
        g_AnimMaps->maps = map->next;
        while (map->objs) {
            o = map->objs;
            map->objs = ANIMOBJ_NEXT(o);
            fmem_Free(o);
        }
        fmem_Free(map);
    }
    if (g_AnimMaps->bones)
        fmem_Free(g_AnimMaps->bones);
    fmem_Free(g_AnimMaps);
    g_AnimMaps = 0;
    FreeBones();
}

/* 0x413260: loads the map file name (.adm) and makes its anim object the
 * one that is read (*out). A map file that is loaded already gives its
 * first anim object; without the file the anim object has the failsafe
 * bones. Returns the result of the parse. */
int LoadAnimMap(char *name, int magic, ANIMOBJ **out)
{
    char path[256];
    int ok = 0;
    ANIMMAP *map;
    ANIMOBJ *obj;
    int i;

    if (g_AnimMaps) {
        strcpy(path, name);
        if (path[0]) {
            for (i = strlen(path); i >= 0; i--) {
                if (path[i] == '.') {
                    path[i] = 0;
                    break;
                }
            }
            strcat(path, ".adm");
            map = FindMapName(path);
            if (map && map->objs) {
                g_AnimMaps->cur = map->objs;
                if (out)
                    *out = g_AnimMaps->cur;
                return 1;
            }
            g_AnimMaps->cur = AllocAnimObj();
            if (map) {
                obj = g_AnimMaps->cur;
                map->objs = obj;
                obj->anims = map->anims;
            }
            if (out)
                *out = g_AnimMaps->cur;
            if (!map) {
                if (file_ExistsEx(path)) {
                    ok = ParseFile(path, AnimMapLine, magic);
                    map = MapOfObj(g_AnimMaps->cur);
#ifdef DFSRC_MODERN
                    if (map)    /* the parse can make no map file */
#endif
                    strcpy(map->name, path);
                } else {
                    ok = 0;
                    AddAnimSeq(NewSeq("failsafe.bad", g_AnimMaps->bones), g_AnimMaps->cur, 0);
                }
            }
            ANIMOBJ_BIND(g_AnimMaps->cur) = g_AnimMaps->cur->anims[0]->data;
            obj = g_AnimMaps->cur;
            SetAnimChannel(obj, obj, obj->anims[0]->data, 0x1000, 0);
            g_AnimMaps->cur->cur = 0;
            g_AnimMaps->cur->seq = g_AnimMaps->cur->anims[0];
            g_AnimMaps->cur->data = g_AnimMaps->cur->anims[0]->data;
            return ok;
        }
    }
    return 0;
}

/* 0x413560: a line of a map file: the name of an animation, then its
 * files (up to a comment, "/"). 1 at the end of the file. */
int AnimMapLine(ANIMTOKENS *t)
{
    char name[256];
    int id;
    int i;
    ANIMSEQ *seq;

    if (!t || !t->count)
        return 1;
    name[0] = 0;
    id = AnimId(t->token[0]);
    if (id != -1) {
        for (i = 1; i < t->count; i++) {
            strcpy(name, t->token[i]);
            if (name[0] == '/')
                break;
            if (name[0]) {
                seq = LoadAnimSeq(name);
                if (seq)
                    AddAnimSeq(seq, g_AnimMaps->cur, id);
            }
        }
    }
    return 0;
}

/* The map file that has the anim object obj, or 0. */
static ANIMMAP *FindAnimMap(ANIMOBJ *obj)
{
    ANIMMAP *map;
    ANIMOBJ *o;

    if (obj) {
        for (map = g_AnimMaps->maps; map; map = map->next) {
            for (o = map->objs; o; o = ANIMOBJ_NEXT(o)) {
                if (o == obj)
                    return map;
            }
        }
    }
    return 0;
}

/* 0x413630: the animation file name (.bad): a new variant of the data of
 * a map file that has it already, else of the loaded file, else of the
 * failsafe bones.
 * RETAIL BUG: with an empty name it returns seq without a value.
 * near: retail jumps from the end of the search to the load of the file;
 * ours copies the load there (19 bytes longer in retail). */
ANIMSEQ *LoadAnimSeq(char *name)
{
    ANIMSEQ *seq;
    char path[256];
    ANIMMAP *map;
    ANIMSEQ *head;
    ANIMSEQ *s;
    void *data;
    int i;

    strcpy(path, name);
    if (g_AnimMaps) {
        if (path[0]) {
            for (i = strlen(path); i >= 0; i--) {
                if (path[i] == '.') {
                    path[i] = 0;
                    break;
                }
            }
            strcat(path, ".bad");
            for (map = g_AnimMaps->maps; map; map = map->next) {
                for (i = 0; i < 256; i++) {
                    head = map->anims[i];
                    if (head) {
                        if (!_stricmp(path, head->name))
                            return NewSeq(path, head->data);
                        for (s = head; s->next != head; s = s->next) {
                            if (!_stricmp(path, s->name))
                                return NewSeq(path, s->data);
                        }
                    }
                }
            }
        } else
#ifdef DFSRC_MODERN
            return 0;   /* retail: seq has no value (RETAIL_BUGS.md) */
#else
            return seq;
#endif
    }
    if (!path[0])
#ifdef DFSRC_MODERN
        return 0;   /* retail: seq has no value (RETAIL_BUGS.md) */
#else
        return seq;
#endif
    data = LoadBonesFile(path);
    if (data)
        return NewSeq(path, data);
    return NewSeq("failsafe.bad", g_AnimMaps->bones);
}

/* 0x413920: adds the animation seq to the id id of the map file of obj (a
 * new map file if obj has none yet). The animations of an id are a ring of
 * variants; the ids without an animation take the animation 0. */
void AddAnimSeq(ANIMSEQ *seq, ANIMOBJ *obj, int id)
{
    ANIMMAP *map;
    ANIMSEQ *head;
    ANIMSEQ *p;
    int i;

    if (g_AnimMaps && seq && obj) {
        map = FindAnimMap(obj);
        if (!map) {
            map = (ANIMMAP *)fmem_AllocAlign(sizeof(ANIMMAP), 0x10, 0, "animmap.c ln:437", 0xb000);
            memset(map, 0, sizeof(ANIMMAP));
            map->next = g_AnimMaps->maps;
            g_AnimMaps->maps = map;
            g_AnimMaps->nummaps++;
            ANIMOBJ_NEXT(obj) = 0;
        }
        head = map->anims[id];
        p = map->anims[id];
        if (p && id && p != map->anims[0]) {
            while (p->next != head)
                p = p->next;
            seq->next = head;
            p->next = seq;
            map->anims[id] = seq;
        } else {
            map->anims[id] = seq;
            seq->next = seq;
        }
        map->count++;
        if (!id) {
            for (i = 1; i < 256; i++) {
                if (!map->anims[i])
                    map->anims[i] = map->anims[0];
            }
        }
        obj->anims = map->anims;
        map->objs = obj;
    }
}

/* A part of a model of the game (0x48 bytes, world.h's GMODEL): its
 * parent and its pivot. */
typedef struct BONEPART {
    char unknown00[0x0c];
    int parent;                                 /* +0x0c */
    char unknown10[0x1c - 0x10];
    float x, y, z;                              /* +0x1c */
    char unknown28[0x48 - 0x28];
} BONEPART;

typedef struct BONEMODEL {
    char unknown00[0x10];
    int count;                                  /* +0x10 */
    BONEPART *parts;                            /* +0x14 */
} BONEMODEL;

/* near (606 of 606 bytes): one difference is left. Retail pushes ecx (the
 * slot of the argument -pt[2] of FTranslation) before it stores pt[2];
 * ours stores and loads pt[2] first. Tried: the pivot as a structure copy,
 * the three stores in the other order, the stores in the arguments, a
 * pointer to the part, three scalars (three sets of names). Wave 6: float
 * locals x, y, z or a structure copy (memcpy) with the stores written in
 * the arguments (`-(pt[2] = z)`) give more differences (607 bytes, or
 * other registers).
 * The sums of the position are retail's with a float local for the first
 * addition of each (and a `volatile` read of v[1]). */
/* 0x413a40: the matrices of the parts of model from the bones of the anim
 * object obj: the matrix of each bone, then each part turned about its
 * pivot and moved by the bone of its parent. Returns the number of
 * bones. */
int BoneAnim(ANIMOBJ *obj, ANIMMATRIX *m, BONEMODEL *model)
{
    float v[3];
    float bones[64][16];
    float pos[64][3];
    ANIMMATRIX t;
    ANIMMATRIX p;
    int n = 0;
    int i;
    int j;
    ANIMBONE *bone;
    float *r;
    float pt[3];
    float vx;

    ComputeBones(obj, bones[0]);
    bone = ((ANIMDEF *)obj->data)->bones;
    for (i = 0; i < ((ANIMDEF *)obj->data)->numbones; i++, bone++) {
        j = bone->index >> 24;
        r = m[j].m;
        r[0] = bones[i][0];
        r[1] = -bones[i][4];
        r[2] = -bones[i][8];
        r[4] = -bones[i][1];
        r[5] = bones[i][5];
        r[6] = bones[i][9];
        r[8] = -bones[i][2];
        r[9] = bones[i][6];
        r[10] = bones[i][10];
        r[12] = 0;
        r[13] = 0;
        r[14] = 0;
        r[3] = 0;
        r[7] = 0;
        r[11] = 0;
        r[15] = 1.0f;
        pos[j][0] = -bones[i][12];
        pos[j][1] = bones[i][13];
        pos[j][2] = bones[i][14];
        n++;
    }
    for (i = 0; i < model->count; i++) {
        pt[0] = model->parts[i].x;
        pt[1] = model->parts[i].y;
        pt[2] = model->parts[i].z;
        FTranslation(&t, -pt[0], -pt[1], -pt[2]);
        t = *FMulMatrix(&t, &m[i]);
        if (i) {
            p = m[model->parts[i].parent];
            v[0] = pt[0] * p.m[0] + pt[1] * p.m[4] + pt[2] * p.m[8] + p.m[12];
            v[1] = pt[0] * p.m[1] + pt[1] * p.m[5] + pt[2] * p.m[9] + p.m[13];
            v[2] = pt[0] * p.m[2] + pt[1] * p.m[6] + pt[2] * p.m[10] + p.m[14];
            {
                float a = v[0] + pos[i][0];
                float b;
                float c;

                t.m[12] = a + t.m[12];
                b = *(volatile float *)&v[1] + t.m[13];
                t.m[13] = b + pos[i][1];
                c = v[2] + pos[i][2];
                t.m[14] = c + t.m[14];
            }
        }
        m[i] = t;
    }
    return n;
}

/* A part of a model (0x80 bytes, model.h's MODEL): its parent and its
 * pivot in 16.16 fixed point. */
typedef struct BONEPART2 {
    char unknown00[0x24];
    int parent;                                 /* +0x24 */
    char unknown28[0x34 - 0x28];
    int x, y, z;                                /* +0x34 */
    char unknown40[0x80 - 0x40];
} BONEPART2;

typedef struct BONEMODEL2 {
    char unknown00[0x48];
    int count;                                  /* +0x48 */
    BONEPART2 *parts;                           /* +0x4c */
} BONEMODEL2;

/* The pivot of a part in the axes of the bones. */
#define PIVOTX(p) (-((float)(p)->y * (1.0f / 65536)))
#define PIVOTY(p) ((float)(p)->z * (1.0f / 65536))
#define PIVOTZ(p) ((float)(p)->x * (1.0f / 65536))

/* 0x413ca0: as BoneAnim, for a model whose pivots are in fixed point: each
 * part is turned about the pivot of its parent. */
int BoneAnim2(ANIMOBJ *obj, ANIMMATRIX *m, BONEMODEL2 *model)
{
    float v[3];
    float bones[64][16];
    float pos[64][3];
    ANIMMATRIX t;
    ANIMMATRIX p;
    int n = 0;
    int i;
    int j;
    ANIMBONE *bone;
    float *r;
    float pt[3];
    int parent;
    float pv[3];

    ComputeBones(obj, bones[0]);
    bone = ((ANIMDEF *)obj->data)->bones;
    for (i = 0; i < ((ANIMDEF *)obj->data)->numbones; i++, bone++) {
        j = bone->index >> 24;
        r = m[j].m;
        r[0] = bones[i][0];
        r[1] = -bones[i][4];
        r[2] = -bones[i][8];
        r[4] = -bones[i][1];
        r[5] = bones[i][5];
        r[6] = bones[i][9];
        r[8] = -bones[i][2];
        r[9] = bones[i][6];
        r[10] = bones[i][10];
        r[12] = 0;
        r[13] = 0;
        r[14] = 0;
        r[3] = 0;
        r[7] = 0;
        r[11] = 0;
        r[15] = 1.0f;
        pos[j][0] = -bones[i][12];
        pos[j][1] = bones[i][13];
        pos[j][2] = bones[i][14];
        n++;
    }
    for (i = 0; i < model->count; i++) {
        pt[0] = PIVOTX(&model->parts[i]);
        parent = model->parts[i].parent;
        pt[1] = PIVOTY(&model->parts[i]);
        pt[2] = PIVOTZ(&model->parts[i]);
        pv[0] = PIVOTX(&model->parts[parent]);
        pv[1] = PIVOTY(&model->parts[parent]);
        pv[2] = PIVOTZ(&model->parts[parent]);
        FTranslation(&t, -pv[0], -pv[1], -pv[2]);
        t = *FMulMatrix(&t, &m[i]);
        if (i) {
            p = m[parent];
            v[0] = pt[0] * p.m[0] + pt[1] * p.m[4] + pt[2] * p.m[8] + p.m[12];
            v[1] = pt[0] * p.m[1] + pt[1] * p.m[5] + pt[2] * p.m[9] + p.m[13];
            v[2] = pt[0] * p.m[2] + pt[1] * p.m[6] + pt[2] * p.m[10] + p.m[14];
            t.m[12] = t.m[12] + (pos[i][0] + v[0]);
            t.m[13] = t.m[13] + (v[1] + pos[i][1]);
            t.m[14] = t.m[14] + (pos[i][2] + v[2]);
        }
        m[i] = t;
    }
    return n;
}

/* The fields of a soldier that AnimStep reads (object.h's OBJECT). */
typedef struct ANIMSOLDIER {
    char unknown00[0x20];
    int flags;                                  /* +0x20 */
    char unknown24[0x160 - 0x24];
    int next;                                   /* +0x160, the animation after this one */
    int anim;                                   /* +0x164, the animation */
} ANIMSOLDIER;

/* The motion of the channel c at its time: the body of AnimMotion, written
 * in place. AnimStep uses it for its first channel: retail has the code of
 * AnimMotion there, but a call of AnimMotion for the blended channel. An
 * __inline AnimMotion does not give this: the inline budget of AnimStep then
 * refuses one StepChannel (in the inlined StepAnim) or the wrong call of
 * AnimMotion. The pointers c_ and o_ give retail's order of the products. */
#define ANIMMOTION(c, out) { \
    ANIMCHAN *c_ = (c); \
    ANIMMOVE *o_ = (out); \
    ANIMDEF *anim_ = c_->anim; \
    float t_ = anim_->frames * c_->time / anim_->nummoves; \
    unsigned int i_ = (unsigned int)t_; \
    ANIMMOVE *k_; \
    float s_; \
 \
    t_ -= i_; \
    k_ = &anim_->moves[i_]; \
    s_ = 1.0f - t_; \
    if (c_->flags & 0x10000) { \
        o_->x = 0; \
        o_->y = 0; \
        o_->z = 0; \
        o_->unknown10 = s_ * k_[0].unknown10 + t_ * k_[1].unknown10; \
        o_->unknown0c = s_ * k_[0].unknown0c + t_ * k_[1].unknown0c; \
        o_->unknown14 = 0; \
    } else { \
        o_->x = s_ * k_[0].x + t_ * k_[1].x; \
        o_->y = s_ * k_[0].y + t_ * k_[1].y; \
        o_->z = s_ * k_[0].z + t_ * k_[1].z; \
        o_->unknown10 = s_ * k_[0].unknown10 + t_ * k_[1].unknown10; \
        o_->unknown0c = s_ * k_[0].unknown0c + t_ * k_[1].unknown0c; \
        o_->unknown14 = k_[0].unknown14; \
    } \
}

/* The second read of obj->anim into anim (after the store to +0x4c) and
 * the terms of m.z in this order give retail's registers and products. */
/* 0x413f30: one frame of the animation of the soldier obj and its anim
 * object ao: a new animation is blended in (over 13 steps for the walks
 * and idles, else 9); then the motion of the frame in out (the position
 * by 32768, the turn, and 0x2000 less the height), and the events of the
 * frame in g_AnimEvents. */
void AnimStep(int *out, ANIMOBJ *ao, ANIMSOLDIER *obj)
{
    ANIMBLEND *s = (ANIMBLEND *)ao;
    ANIMSEQ *seq;
    int steps;
    int anim;
    int turn;
    float w;
    float iw;
    ANIMMOVE mb;
    ANIMMOVE m;
    ANIMMOVE ma;

    anim = obj->anim;
    if (anim == 0x1f || anim == 0x20 || anim == 0x21 || anim == 0x1e || anim == 0xf1
        || anim == 0xef || anim == 0xee || anim == 0xf0)
        ANIMOBJ_4C(ao) = 0;
    anim = obj->anim;
    if (anim != ao->cur) {
        steps = 9;
        if (!(obj->flags & 1)) {
            if (anim == 1 || anim == 0xf || anim == 0x10 || anim == 2 || anim == 3
                || anim == 0x6c || anim == 0xe || anim == 0xd || anim == 0x46 || anim == 0x47
                || anim == 0x4c || anim == 0x48 || anim == 0x49 || anim == 0x4a || anim == 0x55
                || anim == 0x5e || anim == 0x52 || anim == 0x2c || anim == 0x30 || anim == 0x24
                || anim == 0x25 || anim == 0x2b || anim == 0x28 || anim == 0x27 || anim == 0x29
                || anim == 0x2a || anim == 0x26 || anim == 0x56 || anim == 0x45 || anim == 0x6e)
                steps = 13;
        }
        seq = ao->anims[anim];
        ao->anims[anim] = seq->next;
        BlendAnim(ao, seq->data, steps, 0x1000);
        ao->cur = obj->anim;
        ao->seq = seq;
        ao->data = seq->data;
    }
    if (obj->next) {
        if (!s->b.anim) {
            if (s->a.flags & 0x20000) {
                obj->anim = obj->next;
                obj->next = 0;
                s->a.flags = s->a.anim->flags & 0xffff;
            } else
                s->a.flags |= 0x40000;
        } else {
            if (s->b.flags & 0x20000) {
                obj->anim = obj->next;
                obj->next = 0;
                s->b.flags = s->b.anim->flags & 0xffff;
            } else
                s->b.flags |= 0x40000;
        }
    }
    StepAnim(s);
    if (s->b.anim) {
        w = s->blend;
        iw = 1.0f - w;
        ANIMMOTION(&s->a, &ma);
        AnimMotion(&s->b, &mb);
        m.x = ma.x * iw + mb.x * w;
        m.y = ma.y * iw + mb.y * w;
        m.z = mb.z * w + ma.z * iw;
        m.unknown10 = ma.unknown10 * iw + mb.unknown10 * w;
        m.unknown0c = ma.unknown0c * iw + mb.unknown0c * w;
        m.unknown14 = mb.unknown14;
    } else
        ANIMMOTION(&s->a, &m);
    turn = (int)(m.unknown0c * 65536.0f);
    out[3] = turn;
    out[4] = 0x2000 - (int)(m.unknown10 * -65536.0f);
    out[0] = (int)(m.z * 32768.0f);
    out[1] = (int)(m.x * 32768.0f);
    out[2] = (int)(m.y * 32768.0f);
    if (ANIMOBJ_4C(ao))
        out[2] = turn - ANIMOBJ_4C(ao);
    ANIMOBJ_4C(ao) = turn;
    g_AnimEvents = m.unknown14;
}

/* 0x414560: the motion of the channel c at its time, between two keys.
 * A float local for the first product of x gives retail's order of the
 * two products. */
void AnimMotion(ANIMCHAN *c, ANIMMOVE *out)
{
    ANIMDEF *anim = c->anim;
    float t = anim->frames * c->time / anim->nummoves;
    unsigned int i = (unsigned int)t;
    ANIMMOVE *k;
    float s;

    t -= i;
    k = &anim->moves[i];
    s = 1.0f - t;
    if (c->flags & 0x10000) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
        out->unknown10 = s * k[0].unknown10 + t * k[1].unknown10;
        out->unknown0c = s * k[0].unknown0c + t * k[1].unknown0c;
        out->unknown14 = 0;
    } else {
        float a = s * k[0].x;

        out->x = a + t * k[1].x;
        out->y = s * k[0].y + t * k[1].y;
        out->z = s * k[0].z + t * k[1].z;
        out->unknown10 = s * k[0].unknown10 + t * k[1].unknown10;
        out->unknown0c = s * k[0].unknown0c + t * k[1].unknown0c;
        out->unknown14 = k[0].unknown14;
    }
}

/* The time of the channel c of s goes on by its speed. At the end, an
 * animation that does not loop (flag 1) stops (0x10000) at its last time;
 * a loop goes again from its start and calls the function of the bones
 * (when nothing is blended in). Flag 0x40000: stop and mark it (0x20000). */
static __inline void StepChannel(ANIMBLEND *s, ANIMCHAN *c)
{
    float t;

    if (c->flags & 0x10000)
        return;
    t = c->time + c->speed;
    c->time = t;
    if (t < 1.0f)
        return;
    if (!(c->flags & 1)) {
        c->flags |= 0x10000;
        c->time = 0.99999f;
        if (c->flags & 0x40000)
            c->flags |= 0x20000;
    } else {
        c->time = t -= 1.0f;
        if (c->flags & 0x40000) {
            c->time = 0.99999f;
            c->flags |= 0x20000;
        } else if (c == &s->a && !s->b.anim)
            g_Bones.fn(s, t);
    }
}

/* 0x414640: the frame of an animation state: both channels go on, and
 * the blend; at its end the blended channel takes the place of the first. */
void StepAnim(ANIMBLEND *s)
{
    if (s->b.anim) {
        StepChannel(s, &s->b);
        StepChannel(s, &s->a);
        s->steps--;
        s->blend += s->step;
        if (s->steps <= 0) {
            s->a = s->b;
            s->b.anim = 0;
        }
    } else
        StepChannel(s, &s->a);
}

/* 0x414840: the draw functions of the parts of a model from their type
 * tags (a tag that is not "bfst" becomes "bone"). */
void SetModelFns(MODELTAGS *model)
{
    void *before;
    int i;

    if (g_AnimMaps && model) {
        for (i = 0; i < model->numtags; i++) {
            if (model->tags[i] != 'bfst')
                model->tags[i] = 'bone';
        }
        GetModelFns(model->tags[0], &model->draw[0], &before);
        GetModelFns(model->tags[1], &model->draw[1], &before);
        GetModelFns(model->tags[2], &model->draw[2], &before);
        GetModelFns(model->tags[3], &model->draw[3], &before);
        model->matrices = GetMatrixFn(model->tags[0]);
    }
}

/* 0x4148e0: removes the anim object of an object (+0x27c) from its map
 * file and frees it. */
void FreeAnimObj(void *obj)
{
    ANIMOBJ *a;
    ANIMMAP *map;
    ANIMOBJ *o;
    ANIMOBJ *prev;

    if (g_AnimMaps) {
        a = *(ANIMOBJ **)((char *)obj + 0x27c);
        map = FindAnimMap(a);
#ifdef DFSRC_MODERN
        /* no anim object, or one in no map file (RETAIL_BUGS.md) */
        if (!a || !map)
            return;
#endif
        prev = 0;
        for (o = map->objs; o; o = ANIMOBJ_NEXT(o)) {
            if (o == a)
                break;
            prev = o;
        }
        if (prev)
            ANIMOBJ_NEXT(prev) = ANIMOBJ_NEXT(o);
        else
            map->objs = ANIMOBJ_NEXT(o);
        if (o)
            fmem_Free(o);
    }
}

/* 0x414960: the anim object of owner (OBJECT+0x27c): the anim object of
 * the map file that is read, or a copy of it when it has an owner. */
void NewAnimObj(void *owner)
{
    ANIMOBJ *obj;
    ANIMMAP *map;
    int i;

    if (!g_AnimMaps)
        return;
    obj = g_AnimMaps->cur;
    if (obj) {
        if (ANIMOBJ_OWNER(obj)) {
            obj = AllocAnimObj();
            map = AnimMapOf(g_AnimMaps->cur);
            if (g_AnimMaps && obj) {
                if (!map)
                    map = AllocAnimMap();
                obj->anims = map->anims;
                ANIMOBJ_NEXT(obj) = map->objs;
                map->objs = obj;
            }
        }
    } else {
        obj = AllocAnimObj();
        if (g_AnimMaps && obj) {
            map = AllocAnimMap();
            obj->anims = map->anims;
            ANIMOBJ_NEXT(obj) = map->objs;
            map->objs = obj;
        }
    }
    if (obj->anims[0]) {
        ANIMOBJ_OWNER(obj) = owner;
        *(ANIMOBJ **)((char *)owner + 0x27c) = obj;
        ANIMOBJ_BIND(obj) = obj->anims[0]->data;
        SetAnimChannel(obj, obj, obj->anims[0]->data, 0x1000, 0);
        ANIMOBJ_4C(obj) = 0;
        *(int *)((char *)owner + 0x160) = 0;
        obj->cur = 0;
        obj->seq = obj->anims[0];
        obj->data = obj->anims[0]->data;
        for (i = 1; i < 256; i++) {
            if (!obj->anims[i])
                obj->anims[i] = obj->anims[0];
        }
    }
}

/* 0x414b80: starts the animation anim of obj (the next of its variants). */
void SetAnim(ANIMOBJ *obj, int anim)
{
    ANIMSEQ *seq;

    if (anim) {
        seq = obj->anims[anim];
        obj->anims[anim] = seq->next;
        SetAnimChannel(obj, obj, seq->data, 0x1000, 0.0f);
        obj->seq = seq;
        obj->cur = anim;
        obj->data = seq->data;
    }
}

/* 0x414bd0: blends the next variant of the current animation in (8
 * steps). 0: the animation has no other variant. */
int NextAnim(ANIMOWNER *owner)
{
    ANIMOBJ *obj = owner->animobj;
    ANIMSEQ **p = &obj->anims[obj->cur];
    ANIMSEQ *seq = *p;

    *p = seq->next;
    if (obj->seq == seq)
        return 0;
    BlendAnim(obj, seq->data, 8, 0x1000);
    obj->seq = seq;
    obj->data = seq->data;
    return 1;
}

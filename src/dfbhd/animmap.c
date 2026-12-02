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

ANIMMAPS *g_AnimMaps;                                       /* 0x683f08 */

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
            return seq;
    }
    if (!path[0])
        return seq;
    data = LoadBonesFile(path);
    if (data)
        return NewSeq(path, data);
    return NewSeq("failsafe.bad", g_AnimMaps->bones);
}

/* 0x413920: adds the animation seq to the id id of the map file of obj (a
 * new map file if obj has none yet). The animations of an id are a ring of
 * variants; the ids without an animation take the animation 0.
 * near: retail keeps the head of the ring in esi and the walk in eax; ours
 * the other way. */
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
        p = head;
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

/* 0x414560: the motion of the channel c at its time, between two keys.
 * near: in the second branch retail loads out after the first fld (x
 * only). */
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
        out->x = s * k[0].x + t * k[1].x;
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

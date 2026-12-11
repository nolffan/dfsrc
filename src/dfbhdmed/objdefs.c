/*
 * objdefs.c: the definitions of the objects of the editor (the parse of
 * the definition files: "begin", "graphic", "husk", ... "end").
 * dfbhdmed.exe 0x422720..; the file goes on into the next range.
 * 0x422790 (the parse of a line) is the editor's version of the game's
 * ParseItemDef (itemdefs.cpp, 0x464350).
 */
#include <stdlib.h>
#include <string.h>

typedef struct TOKENS {
	int count;
	char *token[30];
} TOKENS;

void *fmem_Free(void *p);               /* 0x48f5f0 */
void SetExtension(char *name, char *ext);       /* 0x444f70 (tokfile.c) */

/* An object definition of the editor (0x358 bytes; the second pass of
 * items.def fills it). */
typedef struct MEDOBJDEF {
	char name[0x20];
	int id;                                 /* +0x20 */
	unsigned int flags;                     /* +0x24, "attrib:" */
	int type;                               /* +0x28 */
	char graphic[0x10];                     /* +0x2c */
	char husk[0x10];                        /* +0x3c */
	char huskfinal[0x10];                   /* +0x4c */
	char shadow[0x20];                      /* +0x5c */
	char anim_def[0x54];                    /* +0x7c */
	char ai_function[0x20];                 /* +0xd0 */
	char move_function[0x28];               /* +0xf0 */
	short hp;                               /* +0x118 */
	short unknown11a;
	int armor;                              /* +0x11c */
	char unknown120[0x144 - 0x120];
	int scale;                              /* +0x144 */
	int soundloop;                          /* +0x148 */
	char unknown14c[0x164 - 0x14c];
	char interrupt_sound_id[0x32c - 0x164]; /* +0x164 */
	int accel;                              /* +0x32c, also "phrase_set" */
	int turn_rate;                          /* +0x330, also "face_set" */
	int axle_dist;                          /* +0x334 */
	char unknown338[0x358 - 0x338];
} MEDOBJDEF;

/* The second array of the definitions (0x94 bytes). */
typedef struct MEDOBJNAME {
	char name[0x40];
	char sid[0x20];                         /* +0x40 */
	char aip[0x20];                         /* +0x60 */
	int random_size;                        /* +0x80 */
	int max_attack_dist;                    /* +0x84 */
	int max_engagement_dist;                /* +0x88 */
	int min_engagement_dist;                /* +0x8c */
	int fire_timer;                         /* +0x90 */
} MEDOBJNAME;

MEDOBJNAME *g_8c082a4;                  // 0x8c082a4
int g_8c082a8;                          // 0x8c082a8: the count of the "end" lines, then the current definition
MEDOBJDEF *g_8c082ac;                   // 0x8c082ac
void *g_8c082b0;                        // 0x8c082b0
int g_8c082b4;                          // 0x8c082b4
void *g_8c082c0;                        // 0x8c082c0
int g_8c082c4;                          // 0x8c082c4

// 0x422720
void FreeObjDefs(void)
{
	fmem_Free(g_8c082c0);
	g_8c082c0 = 0;
	g_8c082c4 = 0;
	fmem_Free(g_8c082b0);
	g_8c082b0 = 0;
	g_8c082b4 = 0;
}

// 0x422760: a line of the first pass: it counts the definitions.
int CountObjDef(TOKENS *t, int line)
{
	if (t && !_stricmp(t->token[0], "end"))
		g_8c082a8++;
	return 0;
}

#define DEF g_8c082ac[g_8c082a8]
#define NAME g_8c082a4[g_8c082a8]

// 0x422790: a line of the second pass of items.def: "begin" starts a
// definition, "end" ends it; the other keywords set its fields. The
// editor does not use some keywords of the game: it compares them only
// when the keyword is empty, thus it never finds them. "phrase_set" and
// "face_set" use the fields of "acceleration" and "turn_rate".
int ParseObjDef(TOKENS *t, int line)
{
	int i;
	char **p;

	if (!t)
		return 0;
	if (!_stricmp(t->token[0], "end")) {
		g_8c082a8++;
	} else if (!_stricmp(t->token[0], "begin")) {
		strncpy(DEF.name, t->token[1], 0x1f);
		DEF.name[0x1f] = 0;
		strncpy(NAME.name, t->token[1], 0x3f);
		NAME.name[0x3f] = 0;
		NAME.max_attack_dist = 0x10;
		NAME.max_engagement_dist = 0x140;
		NAME.min_engagement_dist = 0x10;
		NAME.fire_timer = 10;
	} else if (!_stricmp(t->token[0], "id")) {
		DEF.id = atoi(t->token[1]) - 100000;
	} else if (!_stricmp(t->token[0], "graphic")) {
		strcpy(DEF.graphic, t->token[1]);
	} else if (!_stricmp(t->token[0], "husk")) {
		strcpy(DEF.husk, t->token[1]);
	} else if (!_stricmp(t->token[0], "huskfinal")) {
		strcpy(DEF.huskfinal, t->token[1]);
	} else if (!_stricmp(t->token[0], "anim_def")) {
		strcpy(DEF.anim_def, t->token[1]);
	} else if (!_stricmp(t->token[0], "ai_function")) {
		strcpy(DEF.ai_function, t->token[1]);
	} else if (!_stricmp(t->token[0], "move_function")) {
		strcpy(DEF.move_function, t->token[1]);
	} else if (!_stricmp(t->token[0], "acceleration")) {
		DEF.accel = atoi(t->token[1]);
		DEF.accel <<= 10;
	} else if (!_stricmp(t->token[0], "turn_rate")) {
		DEF.turn_rate = atoi(t->token[1]);
		DEF.turn_rate <<= 16;
		DEF.turn_rate /= 360;
		DEF.turn_rate >>= 6;
	} else if (!_stricmp(t->token[0], "axle_dist")) {
		DEF.axle_dist = (int)(atof(t->token[1]) * 65536.0);
	} else if (!_stricmp(t->token[0], "phrase_set")) {
		DEF.accel = atoi(t->token[1]);
	} else if (!_stricmp(t->token[0], "face_set")) {
		DEF.turn_rate = atoi(t->token[1]);
	} else if (!_stricmp(t->token[0], "interrupt_sound_id")) {
		strcpy(DEF.interrupt_sound_id, t->token[1]);
	} else if (!_stricmp(t->token[0], "hp")) {
		DEF.hp = atoi(t->token[1]);
		if (t->count > 2)
			DEF.armor = atoi(t->token[2]);
	} else if (!_stricmp(t->token[0], "type")) {
		if (!_stricmp(t->token[1], "person")) {
			DEF.type = 3;
		} else if (!_stricmp(t->token[1], "vehicle")) {
			DEF.type = 1;
		} else if (!_stricmp(t->token[1], "building")) {
			DEF.type = 5;
		} else if (!_stricmp(t->token[1], "decoration")) {
			DEF.type = 2;
		} else if (!_stricmp(t->token[1], "foliage")) {
			DEF.type = 9;
		} else if (!_stricmp(t->token[1], "powerup")) {
			DEF.type = 10;
		} else if (!_stricmp(t->token[1], "marker")) {
			DEF.type = 4;
		} else if (!_stricmp(t->token[1], "object")) {
			DEF.type = 6;
		} else if (!_stricmp(t->token[1], "effect"))
			DEF.type = 8;
	} else if (!_stricmp(t->token[0], "attrib:")) {
		for (i = 1; i < t->count; i++) {
			p = &t->token[i];
			if (!_stricmp(*p, "good"))
				DEF.flags |= 0x1;
			else if (!_stricmp(*p, "evil"))
				DEF.flags |= 0x2;
			else if (!_stricmp(*p, "aidata"))
				DEF.flags |= 0x4;
			else if (!_stricmp(*p, "fo"))
				DEF.flags |= 0x8;
			else if (!_stricmp(*p, "movecb"))
				DEF.flags |= 0x10;
			else if (!_stricmp(*p, "powerup"))
				DEF.flags |= 0x20;
			else if (!_stricmp(*p, "flesh"))
				DEF.flags |= 0x40;
			else if (!_stricmp(*p, "NoAK"))
				DEF.flags |= 0x80;
			else if (!_stricmp(*p, "NoTool"))
				DEF.flags |= 0x2100;
			else if (!_stricmp(*p, "snap"))
				DEF.flags |= 0x200;
			else if (!_stricmp(*p, "pfoil"))
				DEF.flags |= 0x400;
			else if (!_stricmp(*p, "train"))
				DEF.flags |= 0x800;
			else if (!_stricmp(*p, "S&D"))
				DEF.flags |= 0x1000;
			else if (!_stricmp(*p, "NoCTool"))
				DEF.flags |= 0x2000;
		}
	} else if (!_stricmp(t->token[0], "scale")) {
		DEF.scale = (int)(atof(t->token[1]) * 65536.0);
	} else if (!_stricmp(t->token[0], "default_aip")) {
		strcpy(NAME.aip, t->token[1]);
		SetExtension(NAME.aip, "aip");
		NAME.aip[strlen(NAME.aip) - 4] = 0;
	} else if (!_stricmp(t->token[0], "sid")) {
		strcpy(NAME.sid, t->token[1]);
		SetExtension(NAME.sid, "iai");
		NAME.sid[strlen(NAME.sid) - 4] = 0;
	} else if (!_stricmp(t->token[0], "random_size")) {
		NAME.random_size = atoi(t->token[1]);
	} else if (!_stricmp(t->token[0], "soundloop")) {
		DEF.soundloop = 1;
	} else if (!_stricmp(t->token[0], "max_attack_dist")) {
		NAME.max_attack_dist = atoi(t->token[1]);
	} else if (!_stricmp(t->token[0], "max_engagement_dist")) {
		NAME.max_engagement_dist = atoi(t->token[1]);
	} else if (!_stricmp(t->token[0], "min_engagement_dist")) {
		NAME.min_engagement_dist = atoi(t->token[1]);
	} else if (!_stricmp(t->token[0], "fire_timer")) {
		NAME.fire_timer = atoi(t->token[1]);
	} else if (!_stricmp(t->token[0], "shadow")) {
		strcpy(DEF.shadow, t->token[1]);
		strtok(DEF.shadow, ".");
	} else if (!_stricmp(t->token[0], "")) {
		if (!_stricmp(t->token[0], "door_type")) {
		} else if (!_stricmp(t->token[0], "open_rate")) {
		} else if (!_stricmp(t->token[0], "max_angle")) {
		} else if (!_stricmp(t->token[0], "huskshadow")) {
		} else if (!_stricmp(t->token[0], "num_doors")) {
		} else if (!_stricmp(t->token[0], "door_dir")) {
		} else if (!_stricmp(t->token[0], "interrupt_sound_id2")) {
		} else if (!_stricmp(t->token[0], "shadow_n")) {
		} else if (!_stricmp(t->token[0], "shadow_e")) {
		} else if (!_stricmp(t->token[0], "shadow_s")) {
		} else if (!_stricmp(t->token[0], "shadow_w")) {
		} else if (!_stricmp(t->token[0], "huskshadow_n")) {
		} else if (!_stricmp(t->token[0], "huskshadow_e")) {
		} else if (!_stricmp(t->token[0], "huskshadow_s")) {
		} else if (!_stricmp(t->token[0], "huskshadow_w")) {
		} else if (!_stricmp(t->token[0], "foliagedebris")) {
		} else if (!_stricmp(t->token[0], "input_function")) {
		} else if (!_stricmp(t->token[0], "reverb")) {
		} else if (!_stricmp(t->token[0], "virtualdisplay")) {
		} else if (!_stricmp(t->token[0], "mana")) {
		}
	}
	return 0;
}

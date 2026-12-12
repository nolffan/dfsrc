/* mission.c: the mission of the editor: the text file (load and save),
   the terrain of the map, the items and the selection.
   The file starts before 0x437ef0 (in the range of e08) and can go on
   after 0x43de8d. This file holds the functions of 0x437ef0..0x43de8d. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mission.h"

char *textbin_Find(const char *section, const char *key); /* 0x444c60 (e12): the text of a key */
extern char g_8c05480[];                /* 0x8c05480: a message buffer */
int FindObjDef(int type);               /* 0x423a70 (e04): the definition of a type id */
int file_ExistsEx(char *name);          /* 0x48fd40 (game file.c) */
int file_OpenEx(char *name);            /* 0x48fe10 (game file.c) */
int file_ReadEx(void *buf, int size);   /* 0x48ff20 (game file.c) */
int file_CloseEx(void);                 /* 0x48fd20 (game file.c) */
int file_FileSizeEx(char *name);        /* 0x48ffe0 (game file.c) */
void SetExtension(char *name, char *ext); /* 0x444f70 (e12): set the extension of a file name */
int jpg_GetDimensions(void *buf, int size, int *w, int *h);    /* 0x48c400 (jpeglib): the size of a JPEG image */
int jpg_JPGToRGB(void *buf, int size, int *w, int *h, int **dst, int flags); /* 0x48c7d0 (jpeglib): decode a JPEG image */
extern MEDTERR g_MedTerrain;            /* 0x5fd880: the terrain definition of the map */

void MedClearSelection(MEDMAP *m);
int MedSelectItem(MEDMAP *m, int item);
void MedDeleteSelected(MEDMAP *m);

void med_436680(MEDMAP *m);             /* 0x436680 (e08): clear a map */
int ParseTextFile(char *name, int (*fn)(MEDTOK *tok, int line)); /* 0x4451b0 (e12): read a text file in words */
void med_431250(char *name, char *dir); /* 0x431250 (e08) */
void *text_LoadFile(char *name);           /* 0x48f1f0: load a file */
void med_LoadTrn(MEDAPP *app, char *terrain); /* 0x42fd90 (e08) */
int AddMapTile(int tm, int tile, int x, int y, unsigned char rot, unsigned short layer); /* 0x4255f0 (maptile.c) */
int GroundHeight(MEDMAP *m, int x, int y);    /* 0x424f90: the height of the ground */


MEDMAP *g_ParseMap;                     /* 0x5fe6c8: the map that the parser fills */
int g_ParseIndex;                       /* 0x5fe6cc: the index of the block that the parser reads */
int g_ParseState;                       /* 0x5fd878: the block that the parser reads (0 = none) */
int g_ParseSub;                         /* 0x5fd870 */

int MedParseLine(MEDTOK *tok, int line);
int MedLoadTerrain(MEDMAP *m);
int MedLoadMapJpg(MEDMAP *m);

void InitItem(MEDITEM *it);           /* 0x43e510 (e10): the defaults of a new item */
extern int g_8498310[3];                /* 0x8498310: the position of the view */
extern float g_849830c;                 /* 0x849830c: the zoom of the view */

int g_ParseSub2;                        /* 0x5fd874: the number of triggers or actions read */
MEDWIND *g_ParseWind;                   /* 0x5686a0: the wind that the parser fills */
MEDWIND *g_ParseWindPrev;               /* 0x5686a8 */
int FindLoadout(char *name);             /* 0x4240f0 (e04): the index of a weapon */

/* 0x437ef0 */
/* near: one store of wp_names_red has its base and index registers exchanged
   (mov %eax,(%ecx,%esi,1) in retail, (%esi,%ecx,1) here); other forms of the
   index expression and another loop variable give the same code. Also
   tried (w05): i[...], *(p + i), ((int *)map)[0x13d + i], a byte offset
   cast, a temporary for atoi, ++i, the compare reversed, a loop from 1
   (worse). The wp_names_blue loop has the same source and retail's order. */
int MedParseLine(MEDTOK *tok, int line)
{
    int i, len;
    MEDTRIG *trig;

    if (tok == NULL)
        return g_ParseState != 0;
    switch (g_ParseState) {
    case 0:
        if (_stricmp(tok->argv[0], "begin"))
            return 1;
        if (!_stricmp(tok->argv[1], "general_information")) {
            g_ParseState = 1;
            return 0;
        }
        if (!_stricmp(tok->argv[1], "item")) {
            g_ParseState = 2;
            g_ParseIndex = atoi(tok->argv[2]);
            InitItem(&g_ParseMap->items[g_ParseIndex]);
            return 0;
        }
        if (!_stricmp(tok->argv[1], "waypoint")) {
            g_ParseState = 3;
            g_ParseIndex = atoi(tok->argv[2]);
            return 0;
        }
        if (!_stricmp(tok->argv[1], "event")) {
            g_ParseState = 4;
            g_ParseIndex = atoi(tok->argv[2]);
            return 0;
        }
        if (!_stricmp(tok->argv[1], "group")) {
            g_ParseState = 7;
            g_ParseIndex = atoi(tok->argv[2]);
            return 0;
        }
        if (!_stricmp(tok->argv[1], "wav_list")) {
            g_ParseState = 8;
            g_ParseIndex = atoi(tok->argv[2]);
            return 0;
        }
        if (!_stricmp(tok->argv[1], "layer")) {
            g_ParseState = 9;
            g_ParseIndex = atoi(tok->argv[2]);
            return 0;
        }
        if (!_stricmp(tok->argv[1], "wind")) {
            g_ParseState = 10;
            g_ParseIndex = atoi(tok->argv[2]);
            if (g_ParseIndex == 1) {
                g_ParseWind = malloc(sizeof(MEDWIND));
                g_ParseMap->winds = g_ParseWind;
                memset(g_ParseWind, 0, sizeof(MEDWIND));
                return 0;
            }
            g_ParseWindPrev = g_ParseWind;
            g_ParseWind = malloc(sizeof(MEDWIND));
            memset(g_ParseWind, 0, sizeof(MEDWIND));
            g_ParseWindPrev->next = g_ParseWind;
            return 0;
        }
        if (!_stricmp(tok->argv[1], "areatrig")) {
            g_ParseState = 11;
            g_ParseIndex = atoi(tok->argv[2]);
            return 0;
        }
        if (!_stricmp(tok->argv[1], "briefing")) {
            g_ParseState = 12;
            return 0;
        }
        if (!_stricmp(tok->argv[1], "weapon_availability")) {
            g_ParseState = 14;
            return 0;
        }
        return 1;

    case 1:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "file_version")) {
            g_ParseSub = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "name")) {
            strcpy(g_ParseMap->name, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "designer")) {
            strcpy(g_ParseMap->designer, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "terrain")) {
            strcpy(g_ParseMap->terrain, tok->argv[1]);
            SetExtension(g_ParseMap->terrain, "trn");
            g_ParseMap->terrain[strlen(g_ParseMap->terrain) - 4] = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "cnv_file")) {
            strcpy(g_ParseMap->cnv_file, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "tt_file")) {
            strcpy(g_ParseMap->tt_file, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "terrain_color")) {
            g_ParseMap->terrain_color = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "attrib")) {
            g_ParseMap->attrib = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "visible_if")) {
            g_ParseMap->visible_if = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "notvisible_if")) {
            g_ParseMap->notvisible_if = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "arty")) {
            g_ParseMap->arty = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "water_level")) {
            g_ParseMap->water_level = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "fog_level")) {
            g_ParseMap->fog_level = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "fog_color")) {
            g_ParseMap->fog_color = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "weather_type")) {
            g_ParseMap->weather_type = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "sunset")) {
            strcpy(g_ParseMap->sunset, tok->argv[1]);
            SetExtension(g_ParseMap->sunset, "env");
            g_ParseMap->sunset[strlen(g_ParseMap->sunset) - 4] = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "mapkey_circle"))
            return 0;
        if (!_stricmp(tok->argv[0], "mapkey_fcircle"))
            return 0;
        if (!_stricmp(tok->argv[0], "mapkey_diamond"))
            return 0;
        if (!_stricmp(tok->argv[0], "mapkey_cross"))
            return 0;
        if (!_stricmp(tok->argv[0], "lowest_elev")) {
            g_ParseMap->lowest_elev = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "wp_names_blue")) {
            for (i = 0; i < tok->argc - 1; i++)
                g_ParseMap->wp_names_blue[i] = atoi(tok->argv[i + 1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "wp_names_red")) {
            for (i = 0; i < tok->argc - 1; i++)
                g_ParseMap->wp_names_red[i] = atoi(tok->argv[i + 1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "attribA"))
            return 0;
        if (!_stricmp(tok->argv[0], "attribB"))
            return 0;
        if (!_stricmp(tok->argv[0], "attribN"))
            return 0;
        if (!_stricmp(tok->argv[0], "num_items")) {
            g_ParseMap->nitems = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "num_events")) {
            g_ParseMap->nevents = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "terrain_tile_tga")) {
            strcpy(g_ParseMap->terrain_tile_tga, tok->argv[1]);
            SetExtension(g_ParseMap->terrain_tile_tga, "tga");
            g_ParseMap->terrain_tile_tga[strlen(g_ParseMap->terrain_tile_tga) - 4] = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "loadoutfile")) {
            strcpy(g_ParseMap->loadoutfile, tok->argv[1]);
            if (*tok->argv[1] == 0)
                strcpy(g_ParseMap->loadoutfile, "default");
            SetExtension(g_ParseMap->loadoutfile, "ldo");
            g_ParseMap->loadoutfile[strlen(g_ParseMap->loadoutfile) - 4] = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "tank_loadout")) {
            g_ParseMap->tank_loadout = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "time_limit")) {
            g_ParseMap->time_limit = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "subgoals_win")) {
            g_ParseMap->subgoals_win[0] = atoi(tok->argv[1]);
            g_ParseMap->subgoals_win[1] = atoi(tok->argv[2]);
            g_ParseMap->subgoals_win[2] = atoi(tok->argv[3]);
            g_ParseMap->subgoals_win[3] = atoi(tok->argv[4]);
            g_ParseMap->subgoals_win[4] = atoi(tok->argv[5]);
            g_ParseMap->subgoals_win[5] = atoi(tok->argv[6]);
            g_ParseMap->subgoals_win[6] = atoi(tok->argv[7]);
            g_ParseMap->subgoals_win[7] = atoi(tok->argv[8]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "subgoals_lose")) {
            g_ParseMap->subgoals_lose[0] = atoi(tok->argv[1]);
            g_ParseMap->subgoals_lose[1] = atoi(tok->argv[2]);
            g_ParseMap->subgoals_lose[2] = atoi(tok->argv[3]);
            g_ParseMap->subgoals_lose[3] = atoi(tok->argv[4]);
            g_ParseMap->subgoals_lose[4] = atoi(tok->argv[5]);
            g_ParseMap->subgoals_lose[5] = atoi(tok->argv[6]);
            g_ParseMap->subgoals_lose[6] = atoi(tok->argv[7]);
            g_ParseMap->subgoals_lose[7] = atoi(tok->argv[8]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "win_scores")) {
            g_ParseMap->win_scores[0] = atoi(tok->argv[1]);
            g_ParseMap->win_scores[1] = atoi(tok->argv[2]);
            g_ParseMap->win_scores[2] = atoi(tok->argv[3]);
            g_ParseMap->win_scores[3] = atoi(tok->argv[4]);
            g_ParseMap->win_scores[4] = atoi(tok->argv[5]);
            g_ParseMap->win_scores[5] = atoi(tok->argv[6]);
            g_ParseMap->win_scores[6] = atoi(tok->argv[7]);
            g_ParseMap->win_scores[7] = atoi(tok->argv[8]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "lose_scores")) {
            g_ParseMap->lose_scores[0] = atoi(tok->argv[1]);
            g_ParseMap->lose_scores[1] = atoi(tok->argv[2]);
            g_ParseMap->lose_scores[2] = atoi(tok->argv[3]);
            g_ParseMap->lose_scores[3] = atoi(tok->argv[4]);
            g_ParseMap->lose_scores[4] = atoi(tok->argv[5]);
            g_ParseMap->lose_scores[5] = atoi(tok->argv[6]);
            g_ParseMap->lose_scores[6] = atoi(tok->argv[7]);
            g_ParseMap->lose_scores[7] = atoi(tok->argv[8]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "default_primary")) {
            strcpy(g_ParseMap->default_primary, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "default_secondary")) {
            strcpy(g_ParseMap->default_secondary, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "default_accessory")) {
            strcpy(g_ParseMap->default_accessory, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "wind")) {
            g_ParseMap->wind[0] = atoi(tok->argv[1]);
            g_ParseMap->wind[1] = atoi(tok->argv[2]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "viewx")) {
            g_8498310[0] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "viewy")) {
            g_8498310[1] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "viewz")) {
            g_8498310[2] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "viewzoom")) {
            g_849830c = (float)atof(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "gen_def_val1")) {
            g_ParseMap->gen_def_val[0] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "gen_def_val2")) {
            g_ParseMap->gen_def_val[1] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "gen_def_val3")) {
            g_ParseMap->gen_def_val[2] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "gen_def_val4")) {
            g_ParseMap->gen_def_val[3] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "hardwin")) {
            g_ParseMap->hardwin = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "hardlose")) {
            g_ParseMap->hardlose = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "player_type")) {
            g_ParseMap->player_type = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "max_saves")) {
            g_ParseMap->max_saves = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "map_zoom")) {
            g_ParseMap->map_zoom = (float)atof(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "bonus_expiration")) {
            g_ParseMap->bonus_expiration = atoi(tok->argv[1]);
            return 0;
        }
        break;
    case 2:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "type_id")) {
            g_ParseMap->items[g_ParseIndex].type_id = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "name")) {
            if (!_stricmp(tok->argv[1], "Ruler")) {
                g_ParseMap->items[g_ParseIndex].cls = 0x65;
                return 0;
            }
            if (!_stricmp(tok->argv[1], "MapTile")) {
                g_ParseMap->items[g_ParseIndex].cls = 0x65;
                return 0;
            }
            return 0;
        }
        if (!_stricmp(tok->argv[0], "iai_name"))
            return 0;
        if (!_stricmp(tok->argv[0], "ai_textfile")) {
            strcpy(g_ParseMap->items[g_ParseIndex].ai_textfile, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "id")) {
            g_ParseMap->items[g_ParseIndex].id = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "position")) {
            g_ParseMap->items[g_ParseIndex].pos[0] = atoi(tok->argv[1]);
            g_ParseMap->items[g_ParseIndex].pos[1] = atoi(tok->argv[2]);
            g_ParseMap->items[g_ParseIndex].pos[2] = atoi(tok->argv[3]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "facing")) {
            if (tok->argc < 3)
                return 0;
            g_ParseMap->items[g_ParseIndex].facing[1] = atoi(tok->argv[2]);
            g_ParseMap->items[g_ParseIndex].facing[0] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "alignment") || !_stricmp(tok->argv[0], "team")) {
            g_ParseMap->items[g_ParseIndex].team = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "ai_name"))
            return 0;
        if (!_stricmp(tok->argv[0], "name_index")) {
            g_ParseMap->items[g_ParseIndex].name_index = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "map_symbol")) {
            g_ParseMap->items[g_ParseIndex].map_symbol = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "bmsi_attributes")) {
            g_ParseMap->items[g_ParseIndex].bmsi_attributes = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "nolessthan")) {
            g_ParseMap->items[g_ParseIndex].nolessthan = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "nomorethan")) {
            g_ParseMap->items[g_ParseIndex].nomorethan = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "weapon_type")) {
            g_ParseMap->items[g_ParseIndex].weapon_type = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "sweapon_type")) {
            g_ParseMap->items[g_ParseIndex].sweapon_type = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "grenades")) {
            g_ParseMap->items[g_ParseIndex].grenades = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "group_id")) {
            g_ParseMap->items[g_ParseIndex].group_id = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "group_rel")) {
            g_ParseMap->items[g_ParseIndex].group_rel = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "waypoint_id")) {
            g_ParseMap->items[g_ParseIndex].waypoint_id = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "wpnumber")) {
            g_ParseMap->items[g_ParseIndex].wpnumber = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "wpdistance")) {
            g_ParseMap->items[g_ParseIndex].wpdistance = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "wp_adv_trigger")) {
            g_ParseMap->items[g_ParseIndex].wp_adv_trigger = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "wpgoal0")) {
            g_ParseMap->items[g_ParseIndex].wpgoal[0] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "wpgoal1")) {
            g_ParseMap->items[g_ParseIndex].wpgoal[1] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "wpgoal2")) {
            g_ParseMap->items[g_ParseIndex].wpgoal[2] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "wpgoal3")) {
            g_ParseMap->items[g_ParseIndex].wpgoal[3] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "ttoolindex")) {
            g_ParseMap->items[g_ParseIndex].ttoolindex = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "fov")) {
            g_ParseMap->items[g_ParseIndex].fov = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "alert_state")) {
            g_ParseMap->items[g_ParseIndex].alert_state = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "obliqueness")) {
            g_ParseMap->items[g_ParseIndex].obliqueness = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "waccuracy1")) {
            g_ParseMap->items[g_ParseIndex].waccuracy1 = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "waccuracy2")) {
            g_ParseMap->items[g_ParseIndex].waccuracy2 = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "perception")) {
            g_ParseMap->items[g_ParseIndex].perception2 = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "perception2")) {
            g_ParseMap->items[g_ParseIndex].perception2 = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "perfectionist")) {
            g_ParseMap->items[g_ParseIndex].perfectionist2 = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "perfectionist2")) {
            g_ParseMap->items[g_ParseIndex].perfectionist2 = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "movetimer")) {
            if (g_ParseMap->items[g_ParseIndex].type_id == 0x1775 && g_ParseSub < 2)
                return 0;
            g_ParseMap->items[g_ParseIndex].movetimer = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "crouchtimer")) {
            g_ParseMap->items[g_ParseIndex].crouchtimer = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "shoottimer")) {
            g_ParseMap->items[g_ParseIndex].shoottimer = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "attention")) {
            g_ParseMap->items[g_ParseIndex].attention = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "advancetimer")) {
            g_ParseMap->items[g_ParseIndex].advancetimer = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "edistances")) {
            g_ParseMap->items[g_ParseIndex].edistances[0] = atoi(tok->argv[1]);
            g_ParseMap->items[g_ParseIndex].edistances[1] = atoi(tok->argv[2]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "max_attack_distance")) {
            g_ParseMap->items[g_ParseIndex].max_attack_distance = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "attributes")) {
            g_ParseMap->items[g_ParseIndex].attributes = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "layer")) {
            g_ParseMap->items[g_ParseIndex].layer = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "value"))
            return 0;
        if (!_stricmp(tok->argv[0], "loadoutfile")) {
            strcpy(g_ParseMap->items[g_ParseIndex].loadoutfile, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "bumper")) {
            strncpy(g_ParseMap->items[g_ParseIndex].bumper, tok->argv[1], 4);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "camo_type")) {
            g_ParseMap->items[g_ParseIndex].camo_type = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "speed")) {
            g_ParseMap->items[g_ParseIndex].speed = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "ai")) {
            g_ParseMap->items[g_ParseIndex].ai = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "advance")) {
            g_ParseMap->items[g_ParseIndex].advance = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "formation")) {
            g_ParseMap->items[g_ParseIndex].formation = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "icon_value")) {
            g_ParseMap->items[g_ParseIndex].icon_value = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "ammo_50_cal")) {
            g_ParseMap->items[g_ParseIndex].ammo_50_cal = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "ammo_tow")) {
            g_ParseMap->items[g_ParseIndex].ammo_tow = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "ammo_stinger")) {
            g_ParseMap->items[g_ParseIndex].ammo_stinger = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "ammo_grenade")) {
            g_ParseMap->items[g_ParseIndex].ammo_grenade = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "delay")) {
            g_ParseMap->items[g_ParseIndex].delay = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "smoke_time")) {
            g_ParseMap->items[g_ParseIndex].smoke_time = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "name_override")) {
            strncpy(g_ParseMap->items[g_ParseIndex].name_override, tok->argv[1], 4);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "blink_group_a") || !_stricmp(tok->argv[0], "blink_group")) {
            g_ParseMap->items[g_ParseIndex].blink_group_a = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "blink_group_b")) {
            g_ParseMap->items[g_ParseIndex].blink_group_b = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "blink_parent_a") || !_stricmp(tok->argv[0], "blink_parent")) {
            g_ParseMap->items[g_ParseIndex].blink_parent_a = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "blink_parent_b")) {
            g_ParseMap->items[g_ParseIndex].blink_parent_b = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "extra_mlink")) {
            strcpy(g_ParseMap->items[g_ParseIndex].extra_mlink, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "extra_val1")) {
            g_ParseMap->items[g_ParseIndex].extra_val[0] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "extra_val2")) {
            g_ParseMap->items[g_ParseIndex].extra_val[1] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "extra_val3")) {
            g_ParseMap->items[g_ParseIndex].extra_val[2] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "extra_val4")) {
            g_ParseMap->items[g_ParseIndex].extra_val[3] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "extra_val5")) {
            g_ParseMap->items[g_ParseIndex].extra_val[4] = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "extra_valmode")) {
            g_ParseMap->items[g_ParseIndex].extra_valmode = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "extra_bheight")) {
            g_ParseMap->items[g_ParseIndex].extra_bheight = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "gen_string")) {
            strcpy(g_ParseMap->items[g_ParseIndex].gen_string, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "next_ssn")) {
            g_ParseMap->items[g_ParseIndex].next_ssn = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "active_area")) {
            g_ParseMap->items[g_ParseIndex].active_area = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "mission_critical")) {
            g_ParseMap->items[g_ParseIndex].mission_critical = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "height_lock")) {
            g_ParseMap->items[g_ParseIndex].height_lock = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "color_override")) {
            g_ParseMap->items[g_ParseIndex].color_override = atoi(tok->argv[1]);
            return 0;
        }
        return 1;

    case 3:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "description")) {
            strcpy(g_ParseMap->wps[g_ParseIndex].description, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "color")) {
            g_ParseMap->wps[g_ParseIndex].color = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "noloop")) {
            g_ParseMap->wps[g_ParseIndex].attrib = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "attrib")) {
            g_ParseMap->wps[g_ParseIndex].attrib = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "speed"))
            break;
        return 1;

    case 4:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "name")) {
            strcpy(g_ParseMap->events[g_ParseIndex].name, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "attrib")) {
            g_ParseMap->events[g_ParseIndex].attrib = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "reset_value")) {
            g_ParseMap->events[g_ParseIndex].reset_value = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "delay_value")) {
            g_ParseMap->events[g_ParseIndex].delay_value = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "begin")) {
            if (!_stricmp(tok->argv[1], "triggers")) {
                g_ParseMap->events[g_ParseIndex].ntriggers = atoi(tok->argv[2]);
                g_ParseSub2 = 0;
                g_ParseState = 5;
                return 0;
            }
            if (!_stricmp(tok->argv[1], "actions")) {
                g_ParseMap->events[g_ParseIndex].nactions = atoi(tok->argv[2]);
                g_ParseSub2 = 0;
                g_ParseState = 6;
                return 0;
            }
        }
        return 1;

    case 5:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 4;
            return 0;
        }
        trig = &g_ParseMap->events[g_ParseIndex].triggers[g_ParseSub2++];
        trig->v[0] = atoi(tok->argv[0]);
        trig->v[1] = atoi(tok->argv[1]);
        trig->v[2] = atoi(tok->argv[2]);
        trig->v[3] = atoi(tok->argv[3]);
        trig->v[4] = atoi(tok->argv[4]);
        trig->v[5] = atoi(tok->argv[5]);
        trig->v[6] = atoi(tok->argv[6]);
        if (tok->argc < 8)
            return 0;
        trig->v[7] = atoi(tok->argv[7]);
        return 0;

    case 6:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 4;
            return 0;
        }
        trig = &g_ParseMap->events[g_ParseIndex].actions[g_ParseSub2++];
        trig->v[0] = atoi(tok->argv[0]);
        trig->v[1] = atoi(tok->argv[1]);
        trig->v[3] = atoi(tok->argv[2]);
        trig->v[4] = atoi(tok->argv[3]);
        trig->v[5] = atoi(tok->argv[4]);
        trig->v[6] = atoi(tok->argv[5]);
        if (tok->argc < 7)
            return 0;
        trig->v[2] = atoi(tok->argv[6]);
        trig->v[7] = atoi(tok->argv[7]);
        return 0;

    case 7:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "description")) {
            strcpy(g_ParseMap->groups[g_ParseIndex].description, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "attrib")) {
            g_ParseMap->groups[g_ParseIndex].attrib = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "color")) {
            g_ParseMap->groups[g_ParseIndex].color = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "commander")) {
            g_ParseMap->groups[g_ParseIndex].commander = atoi(tok->argv[1]);
            return 0;
        }
        return 1;

    case 8:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "description")) {
            strcpy(g_ParseMap->wavs[g_ParseIndex].description, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "file_name")) {
            strcpy(g_ParseMap->wavs[g_ParseIndex].file_name, tok->argv[1]);
            return 0;
        }
        return 1;

    case 9:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "description")) {
            strcpy(g_ParseMap->layers[g_ParseIndex].description, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "color")) {
            g_ParseMap->layers[g_ParseIndex].color = atoi(tok->argv[1]);
            return 0;
        }
        return 1;

    case 10:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 0;
            g_ParseWind->next = NULL;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "name")) {
            strcpy(g_ParseWind->name, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "start")) {
            g_ParseWind->start = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "stop")) {
            g_ParseWind->stop = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "heading")) {
            g_ParseWind->heading = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "speed")) {
            g_ParseWind->speed = atoi(tok->argv[1]);
            return 0;
        }
        break;

    case 11:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[0], "description")) {
            strcpy(g_ParseMap->areas[g_ParseIndex].description, tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "color")) {
            g_ParseMap->areas[g_ParseIndex].color = atoi(tok->argv[1]);
            return 0;
        }
        if (!_stricmp(tok->argv[0], "attrib")) {
            g_ParseMap->areas[g_ParseIndex].attrib = atoi(tok->argv[1]);
            return 0;
        }
        return 1;

    case 12:
        if (!_stricmp(tok->argv[0], "endbriefing")) {
            g_ParseState = 0;
            len = strlen(g_ParseMap->briefing);
            for (i = 0; i < len; i++)
                if (g_ParseMap->briefing[i] == '|')
                    g_ParseMap->briefing[i] = '\n';
            return 0;
        }
        strcat(g_ParseMap->briefing, tok->argv[1]);
        return 0;

    case 14:
        if (!_stricmp(tok->argv[0], "end")) {
            g_ParseState = 0;
            return 0;
        }
        i = FindLoadout(tok->argv[0]);
        if (i == -1)
            return 0;
        if (!_stricmp(tok->argv[1], "ALWAYS_OFF")) {
            g_ParseMap->weapons[i] = 0;
            return 0;
        }
        if (!_stricmp(tok->argv[1], "ALWAYS_ON")) {
            g_ParseMap->weapons[i] = 1;
            return 0;
        }
        if (!_stricmp(tok->argv[1], "ARMORY_ONLY")) {
            g_ParseMap->weapons[i] = 2;
            return 0;
        }
        break;
    }
    return 0;
}

/* 0x43b210 */
int MedLoadMissionText(MEDMAP *m, char *name)
{
    char bin[256];
    WIN32_FIND_DATA fd;
    int i, j, max;
    void *data;

    FindFirstFileA(name, &fd);
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY) {
        sprintf(g_8c05480, textbin_Find("Dialog Message", "OPENNING_READONLY"), name);
        MessageBoxA(GetMed()->hwnd, g_8c05480, NULL, 0);
    }
    med_436680(m);
    g_ParseMap = m;
    g_ParseIndex = 0;
    g_ParseState = 0;
    g_ParseSub = 0;
    if (ParseTextFile(name, MedParseLine))
        return 0;
    strcpy(m->path, name);
    GetMed()->f_753540[g_849833c] = 0;
    strcpy(bin, name);
    med_431250(bin, "\\");
    SetExtension(bin, "BIN");
    data = text_LoadFile(bin);
    GetMed()->f_753540[g_849833c] = (int)data;
    if (data == NULL) {
        data = text_LoadFile("medmssn.bin");
        GetMed()->f_753540[g_849833c] = (int)data;
    }
    MedLoadTerrain(m);
    med_LoadTrn(GetMed(), m->terrain);
    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].cls == 0x65) {
            if (m->items[i].type_id >= 3) {
                m->items[i].pos[1] &= 0xffff0000;
                m->items[i].pos[0] &= 0xffff0000;
                m->items[i].extra_val[1] = AddMapTile(GetMed()->f_76cb78[g_849833c],
                    m->items[i].type_id - 3, m->items[i].pos[0], m->items[i].pos[1],
                    m->items[i].extra_val[0], m->items[i].layer);
                if (m->items[i].extra_val[1] < 0) {
                    MedClearSelection(m);
                    MedSelectItem(m, i);
                    MedDeleteSelected(m);
                }
            }
        } else {
            m->items[i].def = FindObjDef(m->items[i].type_id);
            if (m->items[i].def == 0)
                m->items[i].cls = 1;
            else
                m->items[i].cls = g_8c082c0[m->items[i].def].cls;
            if (m->items[i].waccuracy1 > m->items[i].waccuracy2)
                m->items[i].waccuracy1 = m->items[i].waccuracy2;
        }
        if (m->items[i].id == 0) {
            max = 0;
            for (j = 0; j < m->nitems; j++)
                if (m->items[j].id > max)
                    max = m->items[j].id;
            m->items[i].id = max + 1;
        }
    }
    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].height_lock) {
            m->items[i].pos[2] -= GroundHeight(m, m->items[i].pos[0], m->items[i].pos[1]);
            m->items[i].extra_bheight -= GroundHeight(m, m->items[i].pos[0], m->items[i].pos[1]);
        }
    }
    return 1;
}


/* 0x43b580 */
#pragma auto_inline(off)
int MedLoadMapJpg(MEDMAP *m)
{
    int h, w;
    int *dst;
    char name[64];
    int size;
    void *buf;

    strcpy(name, g_MedTerrain.jpg);
    SetExtension(name, "jpg");
    if (!file_ExistsEx(name))
        return 0;
    size = file_FileSizeEx(name);
    buf = malloc(size);
    if (buf == NULL)
        return 0;
    file_OpenEx(name);
    file_ReadEx(buf, size);
    file_CloseEx();
    if (jpg_GetDimensions(buf, size, &w, &h) && w == 0x400 && h == 0x400) {
        dst = m->img;
        if (jpg_JPGToRGB(buf, size, &w, &h, &dst, 0)) {
            free(buf);
            return 1;
        }
        free(buf);
        return 0;
    }
    free(buf);
    return 0;
}
#pragma auto_inline(on)

int LoadTerrDef(char *terrain, MEDTERR *t); /* 0x446450 (e12): read a terrain definition */
void InitImage(MEDTGA *img);           /* 0x420bc0 (e02): init a TGA image */
int LoadTGA(MEDTGA *img, char *name); /* 0x420390 (e02): load a TGA image */
int LoadPicture(MEDTGA *img, char *name); /* 0x420800 (e02): load a PCX image as 32-bit */
void FreeImage(MEDTGA *img);           /* 0x41fe50 (e02): free a TGA image */
void InitPicture(MEDPCX *img);           /* 0x420bb0 (e02): init a PCX image */
int LoadPcxPicture(MEDPCX *img, char *name); /* 0x420130 (e02): load a PCX image */
void FreePicture(MEDPCX *img);           /* 0x41fe30 (e02): free a PCX image */
char *path_Part(char *name, int n);    /* 0x48f0c0: the extension of a file name */
void *fmem_AllocNamed(int size, int unused1, int unused2, char *name); /* 0x48f480 (game) */
void *fmem_Free(void *p);               /* 0x48f5f0 (game) */
void ShadePixels(int *data, int w, int h); /* 0x451970 (e14) */
void SetMissionDefaults(void);                  /* 0x444be0 (e11) */

MEDTERR g_MedTerrain;                   /* 0x5fd880: the terrain definition of the map */

/* 0x43b690 */
int MedLoadTerrain(MEDMAP *m)
{
    int row;
    MEDTGA tga;
    MEDPCX pcx;
    unsigned int i;
    int x, y, d, size;
    char *data;

    memset(m->img, 0, sizeof(m->img));
    memset(m->depth, 0, sizeof(m->depth));
    memset(m->f_d00814, 0, sizeof(m->f_d00814));
    memset(m->f_1100814, 0, sizeof(m->f_1100814));
    memset(m->f_1500818, 0, sizeof(m->f_1500818));
    memset(m->f_c00514, 0, sizeof(m->f_c00514));
    m->f_15c0818 = 1;
    if (m->terrain[0] == 0)
        return 1;
    if (LoadTerrDef(m->terrain, &g_MedTerrain))
        return 0;
    m->f_15c1374 = g_MedTerrain.f_e40;
    m->f_15c1378 = g_MedTerrain.f_e44;
    m->tinfo = g_MedTerrain.info;
    InitImage(&tga);
    file_ExistsEx(g_MedTerrain.jpg);
    if (!MedLoadMapJpg(m)) {
        if (_stricmp(path_Part(g_MedTerrain.jpg, 8), ".tga") == 0) {
            if (LoadTGA(&tga, g_MedTerrain.jpg) == 0)
                memcpy(m->img, tga.data, sizeof(m->img));
        } else if (_stricmp(path_Part(g_MedTerrain.jpg, 8), ".pcx") == 0) {
            if (LoadPicture(&tga, g_MedTerrain.jpg) == 0)
                memcpy(m->img, tga.data, sizeof(m->img));
        }
    }
    file_ExistsEx(g_MedTerrain.info.cpt);
    size = file_FileSizeEx(g_MedTerrain.info.cpt);
    data = fmem_AllocNamed(size, 0x10, 0, "LodStorageStream");
    file_OpenEx(g_MedTerrain.info.cpt);
    file_ReadEx(data, size);
    file_CloseEx();
    i = 0;
    if (*(int *)data == *(int *)"CPT0") {
        MessageBoxA(NULL, "Error, obsolete poly terrain data.  Update .cpt file to latest version",
                    "Error", 0);
        return 0;
    }
    while (*(int *)(data + i) != *(int *)"POLY" && i < (unsigned int)size) {
        if (*(int *)(data + i) == *(int *)"DPTH") {
            i += 4;
            for (y = 0; y < 0x400; y++) {
                for (x = 0; x < 0x400; x++) {
                    m->depth[y * 0x400 + x] = *(unsigned short *)(data + i) * 2;
                    i += 2;
                }
            }
        } else {
            i += 4;
        }
    }
    fmem_Free(data);
    file_ExistsEx(g_MedTerrain.tga);
    if (_stricmp(path_Part(g_MedTerrain.tga, 8), ".tga") == 0) {
        if (LoadTGA(&tga, g_MedTerrain.tga) == 0) {
            memcpy(m->f_1100814, tga.data, tga.w * tga.h * 4);
            ShadePixels(tga.data, tga.w, tga.h);
            memcpy(m->f_d00814, tga.data, tga.w * tga.h * 4);
            SetMissionDefaults();
        }
    } else {
        m->f_15c0818 = 0;
    }
    FreeImage(&tga);
    InitPicture(&pcx);
    file_ExistsEx(g_MedTerrain.pcx);
    if (_stricmp(path_Part(g_MedTerrain.pcx, 8), ".pcx") == 0) {
        if (LoadPcxPicture(&pcx, g_MedTerrain.pcx) == 0) {
            memcpy(m->f_c00514, pcx.data, sizeof(m->f_c00514));
            memcpy(m->f_d00514, pcx.pal, sizeof(m->f_d00514));
            g_38a25a0[g_849833c].f_15c0854 = 0;
        }
    } else {
        m->f_15c0818 = 0;
    }
    FreePicture(&pcx);
    for (y = 0; y < 0x400; y++) {
        for (x = 0; x < 0x400; x++) {
            d = m->depth[(y & 0x3ff) * 0x400 + (x & 0x3ff)];
            if (d == m->depth[((y + 1) & 0x3ff) * 0x400 + (x & 0x3ff)]
                && d == m->depth[((y - 1) & 0x3ff) * 0x400 + (x & 0x3ff)]
                && d == m->depth[(y & 0x3ff) * 0x400 + ((x + 1) & 0x3ff)]
                && d == m->depth[(y & 0x3ff) * 0x400 + ((x - 1) & 0x3ff)])
                m->edge[y * 0x400 + x] = 0;
            else
                m->edge[y * 0x400 + x] = 0x404040;
        }
    }
    m->f_4d0 = g_MedTerrain.f_2e0 >> 15;
    return 1;
}

char *FindObjDefNameOf(int type);             /* 0x423ab0 (e04): the name of a type id */
extern int g_NumLoadouts;                   /* 0x8c05880: the number of weapons */
extern MEDWEAPON g_Loadouts[];           /* 0x8c058a0: the weapons */
void MedBuildAreas(MEDMAP *m);
void MedBuildWaypointLists(MEDMAP *m);
void MedCountGroups(MEDMAP *m);

/* 0x43bb10 */
int MedSaveMissionText(MEDMAP *m, char *name)
{
    int i;
    char *avail;
    SYSTEMTIME st;
    char buf[256];
    WIN32_FIND_DATA fd;
    FILE *f;
    int j, len;
    char *p;

    FindFirstFileA(name, &fd);
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY) {
        sprintf(g_8c05480, textbin_Find("Dialog Message", "OPENNING_READONLY"), name);
        MessageBoxA(GetMed()->hwnd, g_8c05480, NULL, 0);
    }
    f = fopen(name, "w");
    if (f == NULL)
        return 0;
    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].height_lock) {
            m->items[i].pos[2] += GroundHeight(m, m->items[i].pos[0], m->items[i].pos[1]);
            m->items[i].extra_bheight += GroundHeight(m, m->items[i].pos[0], m->items[i].pos[1]);
        }
    }
    GetLocalTime(&st);
    fprintf(f, "// mission metafile, saved on %i/%i/%i, %i:%2i\n",
            st.wMonth, st.wDay, st.wYear, st.wHour, st.wMinute);
    fprintf(f, "\n\n");
    fprintf(f, "begin general_information\n");
    fprintf(f, "  file_version %i\n", 2);
    fprintf(f, "  name \"%s\"\n", m->name);
    fprintf(f, "  designer \"%s\"\n", m->designer);
    fprintf(f, "  terrain %s\n", m->terrain);
    fprintf(f, "  cnv_file %s\n", m->cnv_file);
    fprintf(f, "  tt_file %s\n", m->tt_file);
    fprintf(f, "  terrain_color %i\n", m->terrain_color);
    fprintf(f, "  attrib %i\n", m->attrib);
    fprintf(f, "  visible_if %i\n", m->visible_if);
    fprintf(f, "  notvisible_if %i\n", m->notvisible_if);
    fprintf(f, "  arty %i\n", m->arty);
    fprintf(f, "  water_level %i\n", m->water_level);
    fprintf(f, "  fog_level %i\n", m->fog_level);
    fprintf(f, "  fog_color %i\n", m->fog_color);
    fprintf(f, "  weather_type %i\n", m->weather_type);
    fprintf(f, "  lowest_elev %i\n", m->lowest_elev);
    fprintf(f, "  num_items %i\n", m->nitems);
    fprintf(f, "  num_events %i\n", m->nevents);
    fprintf(f, "  sunset %s\n", m->sunset);
    fprintf(f, "  viewx %i\n", g_8498310[0]);
    fprintf(f, "  viewy %i\n", g_8498310[1]);
    fprintf(f, "  viewz %i\n", g_8498310[2]);
    fprintf(f, "  viewzoom %f\n", g_849830c);
    fprintf(f, "  gen_def_val1 %d\n", m->gen_def_val[0]);
    fprintf(f, "  gen_def_val2 %d\n", m->gen_def_val[1]);
    fprintf(f, "  gen_def_val3 %d\n", m->gen_def_val[2]);
    fprintf(f, "  gen_def_val4 %d\n", m->gen_def_val[3]);
    fprintf(f, "  hardwin %d\n", m->hardwin);
    fprintf(f, "  hardlose %d\n", m->hardlose);
    fprintf(f, "  subgoals_win %i %i %i %i %i %i %i %i\n",
            m->subgoals_win[0], m->subgoals_win[1], m->subgoals_win[2], m->subgoals_win[3],
            m->subgoals_win[4], m->subgoals_win[5], m->subgoals_win[6], m->subgoals_win[7]);
    fprintf(f, "  subgoals_lose %i %i %i %i %i %i %i %i\n",
            m->subgoals_lose[0], m->subgoals_lose[1], m->subgoals_lose[2], m->subgoals_lose[3],
            m->subgoals_lose[4], m->subgoals_lose[5], m->subgoals_lose[6], m->subgoals_lose[7]);
    fprintf(f, "  win_scores %d %d %d %d %d %d %d %d\n",
            m->win_scores[0], m->win_scores[1], m->win_scores[2], m->win_scores[3],
            m->win_scores[4], m->win_scores[5], m->win_scores[6], m->win_scores[7]);
    fprintf(f, "  lose_scores %d %d %d %d %d %d %d %d\n",
            m->lose_scores[0], m->lose_scores[1], m->lose_scores[2], m->lose_scores[3],
            m->lose_scores[4], m->lose_scores[5], m->lose_scores[6], m->lose_scores[7]);
    fprintf(f, "  terrain_tile_tga %s\n", m->terrain_tile_tga);
    fprintf(f, "  wind %i %i\n", m->wind[0], m->wind[1]);
    fprintf(f, "  wp_names_blue %i %i %i %i %i %i %i %i\n",
            m->wp_names_blue[0], m->wp_names_blue[1], m->wp_names_blue[2], m->wp_names_blue[3],
            m->wp_names_blue[4], m->wp_names_blue[5], m->wp_names_blue[6], m->wp_names_blue[7]);
    fprintf(f, "  wp_names_red %i %i %i %i %i %i %i %i\n",
            m->wp_names_red[0], m->wp_names_red[1], m->wp_names_red[2], m->wp_names_red[3],
            m->wp_names_red[4], m->wp_names_red[5], m->wp_names_red[6], m->wp_names_red[7]);
    fprintf(f, "  player_type %i\n", m->player_type);
    fprintf(f, "  max_saves %i\n", m->max_saves);
    fprintf(f, "  map_zoom %.2f\n", m->map_zoom);
    fprintf(f, "  bonus_expiration %i\n", m->bonus_expiration);
    fprintf(f, "  default_primary   %s\n", m->default_primary);
    fprintf(f, "  default_secondary %s\n", m->default_secondary);
    fprintf(f, "  default_accessory %s\n", m->default_accessory);
    fprintf(f, "end general_information\n\n");
    fprintf(f, "begin weapon_availability\n\n");
    for (i = 0; i < g_NumLoadouts; i++) {
        if (g_Loadouts[i].f_40) {
            switch (m->weapons[i]) {
            case 2:
                avail = "ARMORY_ONLY";
                break;
            case 1:
                avail = "ALWAYS_ON";
                break;
            case 0:
                avail = "ALWAYS_OFF";
                break;
            }
            fprintf(f, "  %-20s%s\n", g_Loadouts[i].name, avail);
        }
    }
    fprintf(f, "end weapon_availability\n\n");
    len = strlen(m->briefing);
    if (len) {
        fprintf(f, "begin briefing\n\n");
        for (i = 0; i < len; i += 100) {
            strncpy(buf, m->briefing + i, 100);
            for (j = 0; j < 100; j++)
                if (buf[j] == '\n')
                    buf[j] = '|';
            fprintf(f, "  brief \"%.100s\"\n", buf);
        }
        fprintf(f, "endbriefing\n\n");
    }
    MedBuildAreas(m);
    for (i = 1; i < 100; i++) {
        /* retail tests the description of the waypoint of the same number */
        if (m->areas[i].id || strlen(m->wps[i].description)) {
            fprintf(f, "begin areatrig %i\n", i);
            fprintf(f, "  description \"%s\"\n", m->areas[i].description);
            if (m->areas[i].color)
                fprintf(f, "  color %i\n", m->areas[i].color);
            if (m->areas[i].attrib)
                fprintf(f, "  attrib %i\n", m->areas[i].attrib);
            fprintf(f, "end areatrig\n\n");
        }
    }
    MedBuildWaypointLists(m);
    for (i = 1; i < 0x80; i++) {
        if (m->wps[i].n || strlen(m->wps[i].description)) {
            fprintf(f, "begin waypoint %i\n", i);
            fprintf(f, "  description \"%s\"\n", m->wps[i].description);
            if (m->wps[i].color)
                fprintf(f, "  color %i\n", m->wps[i].color);
            if (m->wps[i].attrib)
                fprintf(f, "  attrib %i\n", m->wps[i].attrib);
            fprintf(f, "end waypoint\n\n");
        }
    }
    MedCountGroups(m);
    for (i = 1; i < 0x40; i++) {
        if (m->groups[i].nitems || strlen(m->groups[i].description)) {
            fprintf(f, "begin group %i\n", i);
            fprintf(f, "  description \"%s\"\n", m->groups[i].description);
            if (m->groups[i].attrib)
                fprintf(f, "  attrib %i\n", m->groups[i].attrib);
            if (m->groups[i].color)
                fprintf(f, "  color %i\n", m->groups[i].color);
            /* retail writes the color as the commander */
            if (m->groups[i].commander)
                fprintf(f, "  commander %i\n", m->groups[i].color);
            fprintf(f, "end group\n\n");
        }
    }
    for (i = 1; i < 0x20; i++) {
        if (strlen(m->wavs[i].file_name) || strlen(m->wavs[i].description)) {
            fprintf(f, "begin wav_list %i\n", i);
            fprintf(f, "  description \"%s\"\n", m->wavs[i].description);
            fprintf(f, "  file_name \"%s\"\n", m->wavs[i].file_name);
            fprintf(f, "end wav_list\n\n");
        }
    }
    for (i = 0; i < 0x20; i++) {
        if (strlen(m->layers[i].description)) {
            fprintf(f, "begin layer %i\n", i);
            fprintf(f, "  description \"%s\"\n", m->layers[i].description);
            fprintf(f, "  color \"%d\"\n", m->layers[i].color);
            fprintf(f, "end layer\n\n");
        }
    }
    for (i = 0; i < m->nevents; i++) {
        fprintf(f, "begin event %i\n", i);
        fprintf(f, "  name \"%s\"\n", m->events[i].name);
        if (m->events[i].attrib)
            fprintf(f, "  attrib %i\n", m->events[i].attrib);
        if (m->events[i].reset_value)
            fprintf(f, "  reset_value %i\n", m->events[i].reset_value);
        if (m->events[i].delay_value)
            fprintf(f, "  delay_value %i\n", m->events[i].delay_value);
        if (m->events[i].ntriggers) {
            fprintf(f, "  begin triggers %i\n", m->events[i].ntriggers);
            for (j = 0; j < m->events[i].ntriggers; j++)
                fprintf(f, "    %i %i %i %i %i %i %i %i\n",
                        m->events[i].triggers[j].v[0], m->events[i].triggers[j].v[1],
                        m->events[i].triggers[j].v[2], m->events[i].triggers[j].v[3],
                        m->events[i].triggers[j].v[4], m->events[i].triggers[j].v[5],
                        m->events[i].triggers[j].v[6], m->events[i].triggers[j].v[7]);
            fprintf(f, "  end triggers\n");
        }
        if (m->events[i].nactions) {
            fprintf(f, "  begin actions %i\n", m->events[i].nactions);
            for (j = 0; j < m->events[i].nactions; j++)
                fprintf(f, "    %i %i %i %i %i %i %i %i\n",
                        m->events[i].actions[j].v[0], m->events[i].actions[j].v[1],
                        m->events[i].actions[j].v[3], m->events[i].actions[j].v[4],
                        m->events[i].actions[j].v[5], m->events[i].actions[j].v[6],
                        m->events[i].actions[j].v[2], m->events[i].actions[j].v[7]);
            fprintf(f, "  end actions\n");
        }
        fprintf(f, "end event\n\n");
    }
    for (i = 0; i < m->nitems; i++) {
        fprintf(f, "begin item %d\n", i);
        fprintf(f, "  type_id %d\n", m->items[i].type_id);
        if (m->items[i].cls == 0x65) {
            if (m->items[i].type_id < 3)
                fprintf(f, "  name \"%s\"\n", "Ruler");
            else
                fprintf(f, "  name \"%s\"\n", "MapTile");
            fprintf(f, "  iai_name \"%.8s\"\n", "");
        } else {
            fprintf(f, "  name \"%s\"\n", FindObjDefNameOf(m->items[i].type_id));
            fprintf(f, "  iai_name \"%.8s\"\n", g_8c082b0[FindObjDef(m->items[i].type_id)].iai_name);
        }
        fprintf(f, "  ai_textfile \"%.8s\"\n", m->items[i].ai_textfile);
        fprintf(f, "  id %i\n", m->items[i].id);
        fprintf(f, "  position %i %i %i\n", m->items[i].pos[0], m->items[i].pos[1], m->items[i].pos[2]);
        if (m->items[i].facing[0] || m->items[i].facing[1])
            fprintf(f, "  facing %i %i\n", m->items[i].facing[0], m->items[i].facing[1]);
        if (m->items[i].team)
            fprintf(f, "  team %i\n", m->items[i].team);
        if (m->items[i].map_symbol)
            fprintf(f, "  map_symbol %i\n", m->items[i].map_symbol);
        if (m->items[i].name_index)
            fprintf(f, "  name_index %i\n", m->items[i].name_index);
        if (m->items[i].bmsi_attributes)
            fprintf(f, "  bmsi_attributes %i\n", m->items[i].bmsi_attributes);
        if (m->items[i].nolessthan)
            fprintf(f, "  nolessthan %i\n", m->items[i].nolessthan);
        if (m->items[i].nomorethan)
            fprintf(f, "  nomorethan %i\n", m->items[i].nomorethan);
        if (m->items[i].weapon_type)
            fprintf(f, "  weapon_type %i\n", m->items[i].weapon_type);
        if (m->items[i].sweapon_type)
            fprintf(f, "  sweapon_type %i\n", m->items[i].sweapon_type);
        if (m->items[i].grenades)
            fprintf(f, "  grenades %i\n", m->items[i].grenades);
        if (m->items[i].group_id)
            fprintf(f, "  group_id %i\n", m->items[i].group_id);
        if (m->items[i].group_rel)
            fprintf(f, "  group_rel %i\n", m->items[i].group_rel);
        if (m->items[i].waypoint_id)
            fprintf(f, "  waypoint_id %i\n", m->items[i].waypoint_id);
        if (m->items[i].wpnumber)
            fprintf(f, "  wpnumber %i\n", m->items[i].wpnumber);
        if (m->items[i].wpdistance)
            fprintf(f, "  wpdistance %i\n", m->items[i].wpdistance);
        if (m->items[i].wp_adv_trigger != -1)
            fprintf(f, "  wp_adv_trigger %i\n", m->items[i].wp_adv_trigger);
        if (m->items[i].wpgoal[0])
            fprintf(f, "  wpgoal0 %i\n", m->items[i].wpgoal[0]);
        if (m->items[i].wpgoal[1])
            fprintf(f, "  wpgoal1 %i\n", m->items[i].wpgoal[1]);
        if (m->items[i].wpgoal[2])
            fprintf(f, "  wpgoal2 %i\n", m->items[i].wpgoal[2]);
        if (m->items[i].wpgoal[3])
            fprintf(f, "  wpgoal3 %i\n", m->items[i].wpgoal[3]);
        if (m->items[i].ttoolindex)
            fprintf(f, "  ttoolindex %i\n", m->items[i].ttoolindex);
        if (m->items[i].fov)
            fprintf(f, "  fov %i\n", m->items[i].fov);
        if (m->items[i].attributes)
            fprintf(f, "  attributes %i\n", m->items[i].attributes);
        if (m->items[i].layer)
            fprintf(f, "  layer %i\n", m->items[i].layer);
        if (m->items[i].alert_state)
            fprintf(f, "  alert_state %i\n", m->items[i].alert_state);
        if (m->items[i].obliqueness)
            fprintf(f, "  obliqueness %i\n", m->items[i].obliqueness);
        if (m->items[i].waccuracy1 > m->items[i].waccuracy2)
            m->items[i].waccuracy1 = m->items[i].waccuracy2;
        if (m->items[i].waccuracy1)
            fprintf(f, "  waccuracy1 %i\n", m->items[i].waccuracy1);
        if (m->items[i].waccuracy2)
            fprintf(f, "  waccuracy2 %i\n", m->items[i].waccuracy2);
        if (m->items[i].perception2)
            fprintf(f, "  perception2 %i\n", m->items[i].perception2);
        if (m->items[i].perfectionist2)
            fprintf(f, "  perfectionist2 %i\n", m->items[i].perfectionist2);
        if (m->items[i].movetimer)
            fprintf(f, "  movetimer %i\n", m->items[i].movetimer);
        if (m->items[i].crouchtimer)
            fprintf(f, "  crouchtimer %i\n", m->items[i].crouchtimer);
        if (m->items[i].shoottimer)
            fprintf(f, "  shoottimer %i\n", m->items[i].shoottimer);
        if (m->items[i].attention)
            fprintf(f, "  attention %i\n", m->items[i].attention);
        if (m->items[i].advancetimer)
            fprintf(f, "  advancetimer %i\n", m->items[i].advancetimer);
        if (m->items[i].max_attack_distance)
            fprintf(f, "  max_attack_distance %d\n", m->items[i].max_attack_distance);
        if (m->items[i].edistances[0] || m->items[i].edistances[1])
            fprintf(f, "  edistances %i %i\n", m->items[i].edistances[0], m->items[i].edistances[1]);
        if (m->items[i].blink_group_a)
            fprintf(f, "  blink_group_a %i\n", m->items[i].blink_group_a);
        if (m->items[i].blink_group_b)
            fprintf(f, "  blink_group_b %i\n", m->items[i].blink_group_b);
        if (m->items[i].blink_parent_a)
            fprintf(f, "  blink_parent_a %i\n", m->items[i].blink_parent_a);
        if (m->items[i].blink_parent_b)
            fprintf(f, "  blink_parent_b %i\n", m->items[i].blink_parent_b);
        fprintf(f, "  extra_mlink \"%s\"\n", m->items[i].extra_mlink);
        fprintf(f, "  extra_val1 %i\n", m->items[i].extra_val[0]);
        fprintf(f, "  extra_val2 %i\n", m->items[i].extra_val[1]);
        fprintf(f, "  extra_val3 %i\n", m->items[i].extra_val[2]);
        fprintf(f, "  extra_val4 %i\n", m->items[i].extra_val[3]);
        fprintf(f, "  extra_val5 %i\n", m->items[i].extra_val[4]);
        fprintf(f, "  extra_valmode %i\n", m->items[i].extra_valmode);
        fprintf(f, "  extra_bheight %d\n", m->items[i].extra_bheight);
        fprintf(f, "  gen_string \"%s\"\n", m->items[i].gen_string);
        if (m->items[i].next_ssn)
            fprintf(f, "  next_ssn %d\n", m->items[i].next_ssn);
        if (m->items[i].active_area)
            fprintf(f, "  active_area %d\n", m->items[i].active_area);
        if (m->items[i].mission_critical)
            fprintf(f, "  mission_critical %d\n", m->items[i].mission_critical);
        if (m->items[i].height_lock)
            fprintf(f, "  height_lock %d\n", m->items[i].height_lock);
        if (m->items[i].color_override)
            fprintf(f, "  color_override %d\n", m->items[i].color_override);
        fprintf(f, "end item\n\n");
    }
    fclose(f);
    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].height_lock) {
            m->items[i].pos[2] -= GroundHeight(m, m->items[i].pos[0], m->items[i].pos[1]);
            m->items[i].extra_bheight -= GroundHeight(m, m->items[i].pos[0], m->items[i].pos[1]);
        }
    }
    return 1;
}

void med_ClearUndo(MEDAPP *app);           /* 0x42d530 (e08) */

/* 0x43ce10 */
int MedAddItem(MEDMAP *m, int type, int x, int y, int z)
{
    int i, max;

    if (m->nitems >= 0x1fa0)
        return 0;
    GetMed()->dirty[g_849833c] = 1;
    med_ClearUndo(GetMed());
    memset(&m->items[m->nitems], 0, sizeof(MEDITEM));
    m->items[m->nitems].type_id = type;
    max = 0;
    for (i = 0; i < m->nitems; i++)
        if (m->items[i].id > max)
            max = m->items[i].id;
    m->items[m->nitems].id = max + 1;
    InitItem(&m->items[m->nitems]);
    m->items[m->nitems].pos[0] = x;
    m->items[m->nitems].pos[1] = y;
    m->items[m->nitems].pos[2] = z;
    m->items[m->nitems].extra_bheight = z;
    m->items[m->nitems].layer = m->layer;
    m->items[m->nitems].extra_val[0] = m->gen_def_val[0];
    m->items[m->nitems].extra_val[1] = m->gen_def_val[1];
    m->items[m->nitems].extra_val[2] = m->gen_def_val[2];
    m->items[m->nitems].extra_val[3] = m->gen_def_val[3];
    m->items[m->nitems].extra_val[4] = 0;
    m->items[m->nitems].extra_mlink[0] = 0;
    m->items[m->nitems].extra_valmode = 0;
    m->nitems++;
    return m->nitems - 1;
}

/* 0x43d020 */
void MedItemToRecord(MEDITEM *src, MEDREC *dst)
{
    int i;
    char *name;

    memset(dst, 0, sizeof(MEDREC));
    dst->type_id = src->type_id;
    dst->id = src->id;
    dst->bmsi_attributes = src->bmsi_attributes;
    dst->facing[0] = src->facing[0] % 360;
    dst->facing[1] = src->facing[1];
    dst->team = src->team;
    dst->map_symbol = src->map_symbol;
    dst->pos[0] = src->pos[0];
    dst->pos[1] = src->pos[1];
    dst->pos[2] = src->pos[2];
    dst->wpdistance = src->wpdistance;
    if (src->waccuracy1 > src->waccuracy2)
        src->waccuracy1 = src->waccuracy2;
    dst->waccuracy1 = src->waccuracy1;
    dst->waccuracy2 = src->waccuracy2;
    dst->perception2 = src->perception2;
    dst->perfectionist2 = src->perfectionist2;
    dst->f_9c = src->max_attack_distance;
    dst->edistances[0] = src->edistances[0];
    dst->edistances[1] = src->edistances[1];
    dst->fov = src->fov;
    dst->alert_state = src->alert_state;
    dst->nomorethan = src->nomorethan;
    dst->nolessthan = src->nolessthan;
    dst->weapon_type = src->weapon_type;
    dst->sweapon_type = src->sweapon_type;
    dst->grenades = src->grenades;
    dst->group_id = src->group_id;
    dst->group_rel = src->group_rel;
    dst->waypoint_id = src->waypoint_id;
    dst->wpnumber = src->wpnumber;
    dst->wp_adv_trigger = src->wp_adv_trigger;
    dst->ttoolindex = src->ttoolindex;
    dst->obliqueness = src->obliqueness;
    dst->name_index = src->name_index;
    dst->movetimer = src->movetimer;
    dst->crouchtimer = src->crouchtimer;
    dst->shoottimer = src->shoottimer;
    dst->attention = src->attention;
    dst->advancetimer = src->advancetimer;
    dst->f_5f = src->blink_group_a;
    dst->f_5e = src->blink_group_b;
    dst->f_5c = src->blink_parent_a;
    dst->f_5d = src->blink_parent_b;
    dst->wpgoal[0] = src->wpgoal[0];
    dst->wpgoal[1] = src->wpgoal[1];
    dst->wpgoal[2] = src->wpgoal[2];
    dst->wpgoal[3] = src->wpgoal[3];
    name = g_8c082b0[FindObjDef(src->type_id)].iai_name;
    for (i = 0; i < 8; i++) {
        if (name[i] == 0)
            break;
        dst->iai_name[i] = name[i];
    }
    name = src->ai_textfile;
    for (i = 0; i < 8; i++) {
        if (name[i] == 0)
            break;
        dst->ai_textfile[i] = name[i];
    }
    strncpy(dst->f_75, src->gen_string, 0x1f);
    dst->f_96 = src->mission_critical;
    dst->f_a0 = src->next_ssn;
    dst->f_a4 = src->active_area;
    dst->f_a8 = src->color_override;
}

/* 0x43d240 */
void MedClearSelection(MEDMAP *m)
{
    int i;

    m->nsel = 0;
    for (i = 0; i < m->nitems; i++)
        m->items[i].flags &= ~2;
}

/* 0x43d280 */
int MedSelectItem(MEDMAP *m, int item)
{
    int i;

    for (i = 0; i < m->nsel; i++)
        if (m->sel[i] == item)
            return 0;
    if (item < m->nitems) {
        m->sel[m->nsel] = item;
        m->nsel++;
        return 1;
    }
    return 0;
}

/* 0x43d2e0 */
int MedDeselectItem(MEDMAP *m, int item)
{
    int i, j;

    for (i = 0; i < m->nsel; i++) {
        if (m->sel[i] == item) {
            for (j = i; j < m->nsel; j++)
                m->sel[j] = m->sel[j + 1];
            m->nsel--;
            return 1;
        }
    }
    return 0;
}

/* 0x43d350 */
int MedToggleSelect(MEDMAP *m, int item)
{
    int i, j;

    for (i = 0; i < m->nsel; i++) {
        if (m->sel[i] == item) {
            for (j = i; j < m->nsel; j++)
                m->sel[j] = m->sel[j + 1];
            m->nsel--;
            return -1;
        }
    }
    m->sel[m->nsel] = item;
    m->nsel++;
    return 1;
}

void DeleteMapTile(int a, int b);          /* 0x425680 (e07) */

/* 0x43d3d0 */
void MedDeleteSelected(MEDMAP *m)
{
    int i, j, k, idx;

    GetMed()->dirty[g_849833c] = 1;
    for (i = 0; i < m->nsel; i++) {
        idx = m->sel[i];
        if (m->items[idx].cls == 0x65 && m->items[idx].type_id >= 3) {
            DeleteMapTile(GetMed()->f_76cb78[g_849833c], m->items[idx].extra_val[1]);
            for (j = 0; j < m->nitems; j++) {
                if (m->items[j].cls == 0x65 && m->items[j].type_id >= 3
                    && m->items[j].extra_val[1] >= m->items[idx].extra_val[1])
                    m->items[j].extra_val[1]--;
            }
        }
        for (j = idx; j < m->nitems - 1; j++)
            m->items[j] = m->items[j + 1];
        m->nitems--;
        for (k = i + 1; k < m->nsel; k++)
            if (m->sel[k] > idx)
                m->sel[k]--;
    }
    MedClearSelection(m);
}

/* 0x43d560 */
void MedShowAll(MEDMAP *m)
{
    int i;

    GetMed()->dirty[g_849833c] = 1;
    for (i = 0; i < m->nitems; i++)
        m->items[i].hidden = 0;
}

/* 0x43d5b0 */
void MedHideSelected(MEDMAP *m)
{
    int i;

    GetMed()->dirty[g_849833c] = 1;
    for (i = 0; i < m->nsel; i++)
        m->items[m->sel[i]].hidden = 1;
}

/* 0x43d610 */
void MedHideUnselected(MEDMAP *m)
{
    int i;

    GetMed()->dirty[g_849833c] = 1;
    for (i = 0; i < m->nitems; i++)
        m->items[i].hidden = 1;
    for (i = 0; i < m->nsel; i++)
        m->items[m->sel[i]].hidden = 0;
}


/* 0x43d690 */
void MedBuildWaypointLists(MEDMAP *m)
{
    int i, j, k, n, wp, def;

    for (i = 0; i < 0x80; i++)
        m->wps[i].n = 0;
    def = FindObjDef(0x1775);
    if (def == 0)
        return;
    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].def == def) {
            wp = m->items[i].waypoint_id;
            if (wp > 0 && wp <= 0x80) {
                m->wps[wp].ids[m->wps[wp].n] = i;
                m->wps[wp].n++;
            } else {
                m->items[i].waypoint_id = 0;
            }
        }
    }
    for (i = 1; i < 0x80; i++) {
        n = m->wps[i].n;
        for (j = 0; j < n - 1; j++) {
            for (k = j + 1; k < n; k++) {
                if (m->items[m->wps[i].ids[j]].wpnumber
                    > m->items[m->wps[i].ids[k]].wpnumber) {
                    m->wps[i].ids[j] ^= m->wps[i].ids[k];
                    m->wps[i].ids[k] ^= m->wps[i].ids[j];
                    m->wps[i].ids[j] ^= m->wps[i].ids[k];
                }
            }
        }
    }
}

/* 0x43d810 */
void MedCountGroups(MEDMAP *m)
{
    int i;

    for (i = 0; i < 0x40; i++)
        m->groups[i].nitems = 0;
    for (i = 0; i < m->nitems; i++)
        if (m->items[i].group_id)
            m->groups[m->items[i].group_id].nitems++;
}

/* 0x43d870 */
void MedBuildAreas(MEDMAP *m)
{
    int i, def;

    for (i = 0; i < 100; i++)
        m->areas[i].id = 0;
    def = FindObjDef(0x177d);
    if (def == 0)
        return;
    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].def == def && m->items[i].wpnumber > 0
            && m->items[i].wpnumber < 100) {
            if (m->areas[m->items[i].wpnumber].id == 0) {
                m->areas[m->items[i].wpnumber].id = m->items[i].wpnumber;
                m->areas[m->items[i].wpnumber].x0 = m->items[i].pos[0];
                m->areas[m->items[i].wpnumber].x1 = m->items[i].pos[0];
                m->areas[m->items[i].wpnumber].y0 = m->items[i].pos[1];
                m->areas[m->items[i].wpnumber].y1 = m->items[i].pos[1];
                m->areas[m->items[i].wpnumber].z0 = m->items[i].pos[2];
                m->areas[m->items[i].wpnumber].z1 = m->items[i].pos[2];
                m->areas[m->items[i].wpnumber].first = i;
            } else {
                if (m->items[i].pos[0] < m->areas[m->items[i].wpnumber].x0) {
                    m->areas[m->items[i].wpnumber].x0 = m->items[i].pos[0];
                    m->areas[m->items[i].wpnumber].first = i;
                }
                if (m->items[i].pos[0] > m->areas[m->items[i].wpnumber].x1)
                    m->areas[m->items[i].wpnumber].x1 = m->items[i].pos[0];
                if (m->items[i].pos[1] < m->areas[m->items[i].wpnumber].y0)
                    m->areas[m->items[i].wpnumber].y0 = m->items[i].pos[1];
                if (m->items[i].pos[1] > m->areas[m->items[i].wpnumber].y1)
                    m->areas[m->items[i].wpnumber].y1 = m->items[i].pos[1];
                if (m->items[i].pos[2] < m->areas[m->items[i].wpnumber].z0)
                    m->areas[m->items[i].wpnumber].z0 = m->items[i].pos[2];
                if (m->items[i].pos[2] > m->areas[m->items[i].wpnumber].z1)
                    m->areas[m->items[i].wpnumber].z1 = m->items[i].pos[2];
            }
        }
    }
}


int MedDeleteTrigger(MEDMAP *m, int ev, int k);

/* 0x43da70 */
int MedDeleteEvent(MEDMAP *m, int ev)
{
    int i, j;

    if (ev < 0)
        return 1;
    if (ev >= m->nevents)
        return 1;
    for (i = ev; i < m->nevents - 1; i++)
        m->events[i] = m->events[i + 1];
    memset(&m->events[m->nevents - 1], 0, sizeof(MEDEVENT));
    m->nevents--;
    for (i = 0; i < m->nevents; i++) {
        for (j = 0; j < m->events[i].ntriggers; j++) {
            if (m->events[i].triggers[j].v[1] == 3) {
                if (m->events[i].triggers[j].v[3] == ev) {
                    MedDeleteTrigger(m, i, j);
                    j--;
                } else if (m->events[i].triggers[j].v[3] > ev) {
                    m->events[i].triggers[j].v[3]--;
                }
            }
        }
        for (j = 0; j < m->events[i].nactions; j++)
            if (m->events[i].actions[j].v[1] == 0x22
                && m->events[i].actions[j].v[3] >= ev)
                m->events[i].actions[j].v[3]--;
    }
    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].type_id == 0x1775) {
            if (m->items[i].wp_adv_trigger > ev) {
                m->items[i].wp_adv_trigger--;
            } else if (m->items[i].wp_adv_trigger == ev) {
                sprintf(g_8c05480, textbin_Find("Dialog Message", "WP_EVENT_DELETED"),
                        m->items[i].waypoint_id, m->items[i].wpnumber, m->items[i].id);
                MessageBoxA(GetMed()->hwnd, g_8c05480,
                            textbin_Find("Dialog Message", "WARNING"), 0);
                m->items[i].wp_adv_trigger = -1;
            }
        }
    }
    return 1;
}

/* 0x43dc70 */
void MedInsertEvent(MEDMAP *m, MEDEVENT *src, int ev)
{
    int i, j;

    if (ev < 0 || ev >= m->nevents)
        return;
    GetMed()->dirty[g_849833c] = 1;
    for (i = m->nevents; i > ev; i--)
        m->events[i] = m->events[i - 1];
    m->events[ev] = *src;
    m->nevents++;
    for (i = 0; i < m->nevents; i++) {
        for (j = 0; j < m->events[i].ntriggers; j++)
            if (m->events[i].triggers[j].v[1] == 3
                && m->events[i].triggers[j].v[3] >= ev)
                m->events[i].triggers[j].v[3]++;
        for (j = 0; j < m->events[i].nactions; j++)
            if (m->events[i].actions[j].v[1] == 0x22
                && m->events[i].actions[j].v[3] >= ev)
                m->events[i].actions[j].v[3]++;
    }
    for (i = 0; i < m->nitems; i++)
        if (m->items[i].type_id == 0x1775 && m->items[i].wp_adv_trigger >= ev)
            m->items[i].wp_adv_trigger++;
}

/* 0x43ddb0 */
int MedDeleteTrigger(MEDMAP *m, int ev, int k)
{
    int i;

    if (ev < 0)
        return 1;
    if (ev >= m->nevents)
        return 1;
    if (k < 0)
        return 1;
    if (k >= m->events[ev].ntriggers)
        return 1;
    GetMed()->dirty[g_849833c] = 1;
    for (i = k; i < m->events[ev].ntriggers - 1; i++)
        m->events[ev].triggers[i] = m->events[ev].triggers[i + 1];
    memset(&m->events[ev].triggers[m->events[ev].ntriggers - 1], 0, sizeof(MEDTRIG));
    m->events[ev].ntriggers--;
    return 1;
}

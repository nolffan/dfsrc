/* mission.c: the mission of the editor: the text file (load and save),
   the terrain of the map, the items and the selection.
   The file starts before 0x437ef0 (in the range of e08) and can go on
   after 0x43de8d. This file holds the functions of 0x437ef0..0x43de8d. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mission.h"

char *med_444c60(const char *section, const char *key); /* 0x444c60 (e12): the text of a key */
extern char g_8c05480[];                /* 0x8c05480: a message buffer */
int med_423a70(int type);               /* 0x423a70 (e04): the definition of a type id */
int file_ExistsEx(char *name);          /* 0x48fd40 (game file.c) */
int file_OpenEx(char *name);            /* 0x48fe10 (game file.c) */
int file_ReadEx(void *buf, int size);   /* 0x48ff20 (game file.c) */
int file_CloseEx(void);                 /* 0x48fd20 (game file.c) */
int file_FileSizeEx(char *name);        /* 0x48ffe0 (game file.c) */
void med_444f70(char *name, char *ext); /* 0x444f70 (e12): set the extension of a file name */
int med_48c400(void *buf, int size, int *w, int *h);    /* 0x48c400 (jpeglib): the size of a JPEG image */
int med_48c7d0(void *buf, int size, int *w, int *h, int **dst, int flags); /* 0x48c7d0 (jpeglib): decode a JPEG image */
extern char g_5fda84[];                 /* 0x5fda84: the name of the map image */

void MedClearSelection(MEDMAP *m);
int MedSelectItem(MEDMAP *m, int item);
void MedDeleteSelected(MEDMAP *m);

void med_436680(MEDMAP *m);             /* 0x436680 (e08): clear a map */
int med_4451b0(char *name, int (*fn)(MEDTOK *tok, int line)); /* 0x4451b0 (e12): read a text file in words */
void med_431250(char *name, char *dir); /* 0x431250 (e08) */
extern char g_4a95a0[];                 /* 0x4a95a0 */
void *med_48f1f0(char *name);           /* 0x48f1f0: load a file */
void med_42fd90(MEDAPP *app, char *terrain); /* 0x42fd90 (e08) */
int med_4255f0(int tm, int tile, int x, int y, unsigned char rot, unsigned short layer); /* 0x4255f0 (maptile.c) */
int med_424f90(MEDMAP *m, int x, int y);    /* 0x424f90: the height of the ground */

MEDMAP *g_ParseMap;                     /* 0x5fe6c8: the map that the parser fills */
int g_ParseIndex;                       /* 0x5fe6cc: the index of the block that the parser reads */
int g_ParseState;                       /* 0x5fd878: the block that the parser reads (0 = none) */
int g_ParseSub;                         /* 0x5fd870 */

int MedParseLine(MEDTOK *tok, int line);
int MedLoadTerrain(MEDMAP *m);
int MedLoadMapJpg(MEDMAP *m);

/* 0x43b210 */
int MedLoadMissionText(MEDMAP *m, char *name)
{
    char bin[256];
    WIN32_FIND_DATA fd;
    int i, j, max;
    void *data;

    FindFirstFileA(name, &fd);
    if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY) {
        sprintf(g_8c05480, med_444c60("Dialog Message", "OPENNING_READONLY"), name);
        MessageBoxA(med_425ae0()->hwnd, g_8c05480, NULL, 0);
    }
    med_436680(m);
    g_ParseMap = m;
    g_ParseIndex = 0;
    g_ParseState = 0;
    g_ParseSub = 0;
    if (med_4451b0(name, MedParseLine))
        return 0;
    strcpy(m->path, name);
    med_425ae0()->f_753540[g_849833c] = 0;
    strcpy(bin, name);
    med_431250(bin, g_4a95a0);
    med_444f70(bin, "BIN");
    data = med_48f1f0(bin);
    med_425ae0()->f_753540[g_849833c] = (int)data;
    if (data == NULL) {
        data = med_48f1f0("medmssn.bin");
        med_425ae0()->f_753540[g_849833c] = (int)data;
    }
    MedLoadTerrain(m);
    med_42fd90(med_425ae0(), m->terrain);
    for (i = 0; i < m->nitems; i++) {
        if (m->items[i].cls == 0x65) {
            if (m->items[i].type_id >= 3) {
                m->items[i].pos[1] &= 0xffff0000;
                m->items[i].pos[0] &= 0xffff0000;
                m->items[i].extra_val[1] = med_4255f0(med_425ae0()->f_76cb78[g_849833c],
                    m->items[i].type_id - 3, m->items[i].pos[0], m->items[i].pos[1],
                    m->items[i].extra_val[0], m->items[i].layer);
                if (m->items[i].extra_val[1] < 0) {
                    MedClearSelection(m);
                    MedSelectItem(m, i);
                    MedDeleteSelected(m);
                }
            }
        } else {
            m->items[i].def = med_423a70(m->items[i].type_id);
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
            m->items[i].pos[2] -= med_424f90(m, m->items[i].pos[0], m->items[i].pos[1]);
            m->items[i].extra_bheight -= med_424f90(m, m->items[i].pos[0], m->items[i].pos[1]);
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

    strcpy(name, g_5fda84);
    med_444f70(name, "jpg");
    if (!file_ExistsEx(name))
        return 0;
    size = file_FileSizeEx(name);
    buf = malloc(size);
    if (buf == NULL)
        return 0;
    file_OpenEx(name);
    file_ReadEx(buf, size);
    file_CloseEx();
    if (med_48c400(buf, size, &w, &h) && w == 0x400 && h == 0x400) {
        dst = m->img;
        if (med_48c7d0(buf, size, &w, &h, &dst, 0)) {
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

int med_446450(char *terrain, MEDTERR *t); /* 0x446450 (e12): read a terrain definition */
void med_420bc0(MEDTGA *img);           /* 0x420bc0 (e02): init a TGA image */
int med_420390(MEDTGA *img, char *name); /* 0x420390 (e02): load a TGA image */
int med_420800(MEDTGA *img, char *name); /* 0x420800 (e02): load a PCX image as 32-bit */
void med_41fe50(MEDTGA *img);           /* 0x41fe50 (e02): free a TGA image */
void med_420bb0(MEDPCX *img);           /* 0x420bb0 (e02): init a PCX image */
int med_420130(MEDPCX *img, char *name); /* 0x420130 (e02): load a PCX image */
void med_41fe30(MEDPCX *img);           /* 0x41fe30 (e02): free a PCX image */
char *med_48f0c0(char *name, int n);    /* 0x48f0c0: the extension of a file name */
void *fmem_AllocNamed(int size, int unused1, int unused2, char *name); /* 0x48f480 (game) */
void *fmem_Free(void *p);               /* 0x48f5f0 (game) */
void med_451970(int *data, int w, int h); /* 0x451970 (e14) */
void med_444be0(void);                  /* 0x444be0 (e11) */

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
    if (med_446450(m->terrain, &g_MedTerrain))
        return 0;
    m->f_15c1374 = g_MedTerrain.f_e40;
    m->f_15c1378 = g_MedTerrain.f_e44;
    m->tinfo = g_MedTerrain.info;
    med_420bc0(&tga);
    file_ExistsEx(g_MedTerrain.jpg);
    if (!MedLoadMapJpg(m)) {
        if (_stricmp(med_48f0c0(g_MedTerrain.jpg, 8), ".tga") == 0) {
            if (med_420390(&tga, g_MedTerrain.jpg) == 0)
                memcpy(m->img, tga.data, sizeof(m->img));
        } else if (_stricmp(med_48f0c0(g_MedTerrain.jpg, 8), ".pcx") == 0) {
            if (med_420800(&tga, g_MedTerrain.jpg) == 0)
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
    if (_stricmp(med_48f0c0(g_MedTerrain.tga, 8), ".tga") == 0) {
        if (med_420390(&tga, g_MedTerrain.tga) == 0) {
            memcpy(m->f_1100814, tga.data, tga.w * tga.h * 4);
            med_451970(tga.data, tga.w, tga.h);
            memcpy(m->f_d00814, tga.data, tga.w * tga.h * 4);
            med_444be0();
        }
    } else {
        m->f_15c0818 = 0;
    }
    med_41fe50(&tga);
    med_420bb0(&pcx);
    file_ExistsEx(g_MedTerrain.pcx);
    if (_stricmp(med_48f0c0(g_MedTerrain.pcx, 8), ".pcx") == 0) {
        if (med_420130(&pcx, g_MedTerrain.pcx) == 0) {
            memcpy(m->f_c00514, pcx.data, sizeof(m->f_c00514));
            memcpy(m->f_d00514, pcx.pal, sizeof(m->f_d00514));
            g_38a25a0[g_849833c].f_15c0854 = 0;
        }
    } else {
        m->f_15c0818 = 0;
    }
    med_41fe30(&pcx);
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

void med_42d530(MEDAPP *app);           /* 0x42d530 (e08) */
void med_43e510(MEDITEM *it);           /* 0x43e510 (e10): the defaults of a new item */

/* 0x43ce10 */
int MedAddItem(MEDMAP *m, int type, int x, int y, int z)
{
    int i, max;

    if (m->nitems >= 0x1fa0)
        return 0;
    med_425ae0()->dirty[g_849833c] = 1;
    med_42d530(med_425ae0());
    memset(&m->items[m->nitems], 0, sizeof(MEDITEM));
    m->items[m->nitems].type_id = type;
    max = 0;
    for (i = 0; i < m->nitems; i++)
        if (m->items[i].id > max)
            max = m->items[i].id;
    m->items[m->nitems].id = max + 1;
    med_43e510(&m->items[m->nitems]);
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
    name = g_8c082b0[med_423a70(src->type_id)].iai_name;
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

void med_425680(int a, int b);          /* 0x425680 (e07) */

/* 0x43d3d0 */
void MedDeleteSelected(MEDMAP *m)
{
    int i, j, k, idx;

    med_425ae0()->dirty[g_849833c] = 1;
    for (i = 0; i < m->nsel; i++) {
        idx = m->sel[i];
        if (m->items[idx].cls == 0x65 && m->items[idx].type_id >= 3) {
            med_425680(med_425ae0()->f_76cb78[g_849833c], m->items[idx].extra_val[1]);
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

    med_425ae0()->dirty[g_849833c] = 1;
    for (i = 0; i < m->nitems; i++)
        m->items[i].hidden = 0;
}

/* 0x43d5b0 */
void MedHideSelected(MEDMAP *m)
{
    int i;

    med_425ae0()->dirty[g_849833c] = 1;
    for (i = 0; i < m->nsel; i++)
        m->items[m->sel[i]].hidden = 1;
}

/* 0x43d610 */
void MedHideUnselected(MEDMAP *m)
{
    int i;

    med_425ae0()->dirty[g_849833c] = 1;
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
    def = med_423a70(0x1775);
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
    def = med_423a70(0x177d);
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
                sprintf(g_8c05480, med_444c60("Dialog Message", "WP_EVENT_DELETED"),
                        m->items[i].waypoint_id, m->items[i].wpnumber, m->items[i].id);
                MessageBoxA(med_425ae0()->hwnd, g_8c05480,
                            med_444c60("Dialog Message", "WARNING"), 0);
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
    med_425ae0()->dirty[g_849833c] = 1;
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
    med_425ae0()->dirty[g_849833c] = 1;
    for (i = k; i < m->events[ev].ntriggers - 1; i++)
        m->events[ev].triggers[i] = m->events[ev].triggers[i + 1];
    memset(&m->events[ev].triggers[m->events[ev].ntriggers - 1], 0, sizeof(MEDTRIG));
    m->events[ev].ntriggers--;
    return 1;
}

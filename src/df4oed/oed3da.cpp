// oed3da.cpp -- the object editor: the .3da file (the text form of a
// model): the writer and the reader.
// Reconstructed for dfsrc from df4oed.exe (0x421120..0x421d40,
// 0x425730..0x4278f0). The names of the file and of the functions are
// ours; the names of the keys are those of the file.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "oed.h"
#include "tokfile.h"

extern char g_UserName[];                               // 0x10fe1ec
extern "C" {
TOKENS Tokenize(char *line);                            // 0x43fde0 (tokfile.cpp)
void SetExtension(char *name, char *ext);               // 0x43fd50 (tokfile.cpp)
}
// Tokenize as the caller sees it (see tokfile.cpp).
typedef TOKENS *(*TOKENIZEFN)(TOKENS *out, char *line);

int g_3daVersion = 1000;                                // 0x4b8bd0, 3da_version of the last file

#pragma auto_inline(off)

// 0x421120: writes the model m to the .3da file; scale is the scale
// factor of the file. Returns 1 if the file does not open, else 0.
int Write3da(MODEL *m, char *file, float scale)
{
    FILE *fp;
    SYSTEMTIME t;
    int i;
    MATERIAL *mat;
    PARTANIM *pa;

    fp = fopen(file, "w");
    if (!fp)
        return 1;
    GetLocalTime(&t);
    fprintf(fp, "/ 3DI metafile, saved on %i/%i/%i, %i:%2i\n", t.wMonth, t.wDay, t.wYear, t.wHour, t.wMinute);
    fprintf(fp, "\n\n");
    fprintf(fp, "begin general_information\n");
    fprintf(fp, "  3da_version %i\n", 3);
    fprintf(fp, "  3di_version %i\n", 2);
    fprintf(fp, "  username    %s\n", g_UserName);
    fprintf(fp, "  attributes: %i\n", m->attributes);
    fprintf(fp, "  render_function %s\n", m->renderfunc);
    fprintf(fp, "  threshold %f\n", m->threshold);
    fprintf(fp, "  num_materials %i\n", m->nmats);
    fprintf(fp, "  scale_factor %f\n", scale);
    fprintf(fp, "  diffuse_set  TRUE\n");
    fprintf(fp, "  pm_enable     %i\n", m->pmenable);
    fprintf(fp, "  pm_polythresh %i\n", m->pmpolythresh);
    fprintf(fp, "  part_anim_enable %i\n", m->partanimenable);
    fprintf(fp, "  fakeskin_z %i\n", m->fakeskinz);
    fprintf(fp, "  polycollision %i\n", m->polycollision);
    fprintf(fp, "end general_information\n\n");
    for (i = 0; i < m->nmats; i++) {
        mat = &m->mats[i];
        fprintf(fp, "begin material %i\n", i);
        fprintf(fp, "  name \"%s\"\n", mat->name);
        fprintf(fp, "  description \"%s\"\n", mat->description);
        if (mat->render)
            fprintf(fp, "  render_attributes %i\n", mat->render);
        if (mat->multitexture)
            fprintf(fp, "  multitexture_flags %i\n", mat->multitexture);
        if (mat->physical)
            fprintf(fp, "  physical_attributes %i\n", mat->physical);
        fprintf(fp, "  color_type %i\n", mat->colortype);
        if (mat->alphatype)
            fprintf(fp, "  alpha_type %i\n", mat->alphatype);
        if (mat->blending)
            fprintf(fp, "  blending_mode %i\n", mat->blending);
        fprintf(fp, "  green_texture \"%s\"\n", mat->texture);
        fprintf(fp, "  alpha_texture \"%s\"\n", mat->alphatexture);
        if (mat->color[0] || mat->color[1] || mat->color[2])
            fprintf(fp, "  color_green %i %i %i\n", mat->color[0], mat->color[1], mat->color[2]);
        if (mat->alphacolor[0] || mat->alphacolor[1] || mat->alphacolor[2])
            fprintf(fp, "  color_alpha %i %i %i\n", mat->alphacolor[0], mat->alphacolor[1], mat->alphacolor[2]);
        if (mat->luminosity)
            fprintf(fp, "  luminosity %i\n", mat->luminosity);
        if (mat->transparency)
            fprintf(fp, "  transparency %i\n", mat->transparency);
        if (mat->specintensity)
            fprintf(fp, "  specular_intensity %i\n", mat->specintensity);
        if (mat->specsharpness)
            fprintf(fp, "  specular_sharpness %i\n", mat->specsharpness);
        if (mat->animframes)
            fprintf(fp, "  anim_frames %i\n", mat->animframes);
        if (mat->animtime)
            fprintf(fp, "  anim_time %i\n", mat->animtime);
        if (mat->animseq)
            fprintf(fp, "  anim_sequence %i\n", mat->animseq);
        if (mat->alphatest)
            fprintf(fp, "  alpha_test %i\n", mat->alphatest);
        fprintf(fp, "  u_offset %f\n", mat->uoffset);
        fprintf(fp, "  v_offset %f\n", mat->voffset);
        fprintf(fp, "  u_tiling %f\n", mat->utiling);
        fprintf(fp, "  v_tiling %f\n", mat->vtiling);
        fprintf(fp, "  use_alpha_pcx %ld\n", mat->alphapcx);
        fprintf(fp, "  mapfunc_u_style  %i\n", mat->mapu.style);
        fprintf(fp, "  mapfunc_u_rate   %f\n", mat->mapu.rate);
        fprintf(fp, "  mapfunc_u_start  %f\n", mat->mapu.start);
        fprintf(fp, "  mapfunc_u_end    %f\n", mat->mapu.end);
        fprintf(fp, "  mapfunc_u_phase  %f\n", mat->mapu.phase);
        fprintf(fp, "  mapfunc_u_ctrlreg %s\n", mat->mapu.ctrlreg);
        fprintf(fp, "  mapfunc_v_style  %i\n", mat->mapv.style);
        fprintf(fp, "  mapfunc_v_rate   %f\n", mat->mapv.rate);
        fprintf(fp, "  mapfunc_v_start  %f\n", mat->mapv.start);
        fprintf(fp, "  mapfunc_v_end    %f\n", mat->mapv.end);
        fprintf(fp, "  mapfunc_v_phase  %f\n", mat->mapv.phase);
        fprintf(fp, "  mapfunc_v_ctrlreg %s\n", mat->mapv.ctrlreg);
        fprintf(fp, "  rgbgen_style  %i\n", mat->rgbgen.style);
        fprintf(fp, "  rgbgen_rate   %f\n", mat->rgbgen.rate);
        fprintf(fp, "  rgbgen_phase  %f\n", mat->rgbgen.phase);
        fprintf(fp, "  rgbgen_sr     %i\n", mat->rgbgen.start[0]);
        fprintf(fp, "  rgbgen_sg     %i\n", mat->rgbgen.start[1]);
        fprintf(fp, "  rgbgen_sb     %i\n", mat->rgbgen.start[2]);
        fprintf(fp, "  rgbgen_er     %i\n", mat->rgbgen.end[0]);
        fprintf(fp, "  rgbgen_eg     %i\n", mat->rgbgen.end[1]);
        fprintf(fp, "  rgbgen_eb     %i\n", mat->rgbgen.end[2]);
        fprintf(fp, "  rgbgen_ctrlreg %s\n", mat->rgbgen.ctrlreg);
        fprintf(fp, "  alphagen_style  %i\n", mat->alphagen.style);
        fprintf(fp, "  alphagen_rate   %f\n", mat->alphagen.rate);
        fprintf(fp, "  alphagen_start  %i\n", (int)mat->alphagen.start);
        fprintf(fp, "  alphagen_end    %i\n", (int)mat->alphagen.end);
        fprintf(fp, "  alphagen_phase  %f\n", mat->alphagen.phase);
        fprintf(fp, "  alphagen_ctrlreg %s\n", mat->alphagen.ctrlreg);
        fprintf(fp, "  reflect_r    %i\n", mat->reflect[0]);
        fprintf(fp, "  reflect_g    %i\n", mat->reflect[1]);
        fprintf(fp, "  reflect_b    %i\n", mat->reflect[2]);
        fprintf(fp, "  reflect_type %i\n", mat->reflecttype);
        fprintf(fp, "  reflect_alpha %i\n", mat->reflectalpha);
        fprintf(fp, "  actionplane_type     %i\n", mat->actionplane);
        fprintf(fp, "  projector_type       %i\n", mat->projector);
        fprintf(fp, "  projector_no_receive %i\n", mat->noreceive);
        fprintf(fp, "  projector_yaw       %i\n", mat->projyaw);
        fprintf(fp, "  projector_pitch     %i\n", mat->projpitch);
        fprintf(fp, "  shader_type         %i\n", mat->shader);
        fprintf(fp, "end material\n\n");
    }
    for (i = 0; i < m->nobjects; i++) {
        pa = &m->partanims[i];
        fprintf(fp, "begin part_animation %i\n", i);
        fprintf(fp, "  rotate_type  %i\n", pa->rotatetype);
        fprintf(fp, "  scale_type   %i\n", pa->scaletype);
        fprintf(fp, "  transform_as %i\n", pa->transformas);
        fprintf(fp, "  yaw_rate     %f\n", pa->yawrate);
        fprintf(fp, "  pitch_rate   %f\n", pa->pitchrate);
        fprintf(fp, "  roll_rate    %f\n", pa->rollrate);
        fprintf(fp, "  yaw_func     %i %1.3f %1.3f %1.3f %1.3f %s\n", pa->yaw.style, pa->yaw.start, pa->yaw.end, pa->yaw.rate, pa->yaw.phase, pa->yaw.ctrlreg);
        fprintf(fp, "  pitch_func   %i %1.3f %1.3f %1.3f %1.3f %s\n", pa->pitch.style, pa->pitch.start, pa->pitch.end, pa->pitch.rate, pa->pitch.phase, pa->pitch.ctrlreg);
        fprintf(fp, "  roll_func    %i %1.3f %1.3f %1.3f %1.3f %s\n", pa->roll.style, pa->roll.start, pa->roll.end, pa->roll.rate, pa->roll.phase, pa->roll.ctrlreg);
        fprintf(fp, "  reverserotate    %i\n", pa->reverserotate);
        fprintf(fp, "  scale_func   %i %1.3f %1.3f %1.3f %1.3f %s\n", pa->scale.style, pa->scale.start, pa->scale.end, pa->scale.rate, pa->scale.phase, pa->scale.ctrlreg);
        fprintf(fp, "  scalex_func   %i %1.3f %1.3f %1.3f %1.3f %s\n", pa->scalex.style, pa->scalex.start, pa->scalex.end, pa->scalex.rate, pa->scalex.phase, pa->scalex.ctrlreg);
        fprintf(fp, "  scaley_func   %i %1.3f %1.3f %1.3f %1.3f %s\n", pa->scaley.style, pa->scaley.start, pa->scaley.end, pa->scaley.rate, pa->scaley.phase, pa->scaley.ctrlreg);
        fprintf(fp, "  scalez_func   %i %1.3f %1.3f %1.3f %1.3f %s\n", pa->scalez.style, pa->scalez.start, pa->scalez.end, pa->scalez.rate, pa->scalez.phase, pa->scalez.ctrlreg);
        fprintf(fp, "end part_animation\n\n");
    }
    // The number of the ambient and the direct light is the count of the
    // part animations (i), as retail does.
    if (m->ambient.style) {
        fprintf(fp, "begin ambientlight %i\n", i);
        fprintf(fp, "  colorgen_style  %i\n", m->ambient.style);
        fprintf(fp, "  colorgen_rate   %f\n", m->ambient.rate);
        fprintf(fp, "  colorgen_phase  %f\n", m->ambient.phase);
        fprintf(fp, "  colorgen_start  %i %i %i\n", m->ambient.start[0], m->ambient.start[1], m->ambient.start[2]);
        fprintf(fp, "  colorgen_end    %i %i %i\n", m->ambient.end[0], m->ambient.end[1], m->ambient.end[2]);
        fprintf(fp, "end ambientlight\n\n");
    }
    if (m->direct.style) {
        fprintf(fp, "begin directlight %i\n", i);
        fprintf(fp, "  colorgen_style  %i\n", m->direct.style);
        fprintf(fp, "  colorgen_rate   %f\n", m->direct.rate);
        fprintf(fp, "  colorgen_phase  %f\n", m->direct.phase);
        fprintf(fp, "  colorgen_start  %i %i %i\n", m->direct.start[0], m->direct.start[1], m->direct.start[2]);
        fprintf(fp, "  colorgen_end    %i %i %i\n", m->direct.end[0], m->direct.end[1], m->direct.end[2]);
        fprintf(fp, "end directlight\n\n");
    }
    for (i = 0; i < m->nlights; i++) {
        fprintf(fp, "begin light %i\n", i);
        fprintf(fp, "  name             \"%s\"\n", m->lights[i].name);
        fprintf(fp, "  colorgen_style   %i\n", m->lights[i].color.style);
        fprintf(fp, "  colorgen_rate    %f\n", m->lights[i].color.rate);
        fprintf(fp, "  colorgen_phase   %f\n", m->lights[i].color.phase);
        fprintf(fp, "  colorgen_start   %i %i %i\n", m->lights[i].color.start[0], m->lights[i].color.start[1], m->lights[i].color.start[2]);
        fprintf(fp, "  colorgen_end     %i %i %i\n", m->lights[i].color.end[0], m->lights[i].color.end[1], m->lights[i].color.end[2]);
        fprintf(fp, "  colorgen_ctrlreg %s\n", m->lights[i].color.ctrlreg);
        fprintf(fp, "end light\n\n");
    }
    fclose(fp);
    return 0;
}

// The sections of a .3da file.
#define S_NONE          0
#define S_GENERAL       1       // general_information
#define S_MATERIAL      2
#define S_PARTANIM      3       // part_animation
#define S_LIGHT         4
#define S_AMBIENT       5       // ambientlight
#define S_DIRECT        6       // directlight

#define KEY(s)  !_stricmp(t[0], s)

// The function of a part animation: style, start, end, rate, phase,
// control register.
#define READFUNC(f) \
    (f).style = atoi(t[1]); \
    (f).start = (float)atof(t[2]); \
    (f).end = (float)atof(t[3]); \
    (f).rate = (float)atof(t[4]); \
    (f).phase = (float)atof(t[5]); \
    strcpy((f).ctrlreg, t[6])

// 0x425730: reads the .3da file into the model m and then the mesh of the
// .ase (or .asc) file of the same name; *scale gets the scale factor.
// Returns 0, 1 if the file does not open, 2 if a section does not end,
// or -line for an unknown section or key.
int Read3da(MODEL *m, char *file, float *scale)
{
    int mat;
    int pa;
    int unused;                 // (zeroed, not used)
    int state;
    int light;
    int line;
    int pcxset;
    int diffuseset;
    FILE *fp;
    TOKENS tk;
    TOKENS tmp;
    char **t;
    int i, j;
    ASESCENE scene;
    char path[288];
    char buf[700];
    OEDLIGHT lights[64];

    line = 0;
    state = 0;
    mat = 0;
    unused = 0;
    light = 0;
    pcxset = 0;
    diffuseset = 0;
    g_3daVersion = 0;
    ModelClear(m);
    AseInit(&scene);
    memset(lights, 0, sizeof(lights));
    fp = fopen(file, "r");
    if (!fp)
        return 1;
    while (fgets(buf, 700, fp)) {
        *strchr(buf, '\n') = 0;
        line++;
        tk = *((TOKENIZEFN)Tokenize)(&tmp, buf);
        if (!tk.count)
            continue;
        t = tk.token;
        if (t[0][0] == '/')
            continue;
        switch (state) {
        case S_NONE:
            if (!KEY("begin")) {
                fclose(fp);
                return -line;
            }
            if (!_stricmp(t[1], "general_information"))
                state = S_GENERAL;
            else if (!_stricmp(t[1], "material")) {
                state = S_MATERIAL;
                mat = atoi(t[2]);
                m->mats[mat].uoffset = 0.0f;
                m->mats[mat].voffset = 0.0f;
                m->mats[mat].utiling = 1.0f;
                m->mats[mat].vtiling = 1.0f;
                m->mats[mat].mapu.style = 0;
                m->mats[mat].mapu.rate = 1.0f;
                m->mats[mat].mapu.start = 0.0f;
                m->mats[mat].mapu.end = 1.0f;
                m->mats[mat].mapu.phase = 0.0f;
                m->mats[mat].mapv.style = 0;
                m->mats[mat].mapv.rate = 1.0f;
                m->mats[mat].mapv.start = 0.0f;
                m->mats[mat].mapv.end = 1.0f;
                m->mats[mat].mapv.phase = 0.0f;
                m->mats[mat].rgbgen.style = 0;
                m->mats[mat].rgbgen.rate = 1.0f;
                m->mats[mat].rgbgen.phase = 0.0f;
                m->mats[mat].rgbgen.start[0] = 0;
                m->mats[mat].rgbgen.start[1] = 0;
                m->mats[mat].rgbgen.start[2] = 0;
                m->mats[mat].rgbgen.end[0] = 255;
                m->mats[mat].rgbgen.end[1] = 255;
                m->mats[mat].rgbgen.end[2] = 255;
                m->mats[mat].alphagen.style = 0;
                m->mats[mat].alphagen.rate = 1.0f;
                m->mats[mat].alphagen.phase = 0.0f;
                m->mats[mat].alphagen.start = 0.0f;
                m->mats[mat].alphagen.end = 255.0f;
                m->mats[mat].reflecttype = 0;
                m->mats[mat].reflect[0] = 255;
                m->mats[mat].reflect[1] = 255;
                m->mats[mat].reflect[2] = 255;
            } else if (!_stricmp(t[1], "part_animation")) {
                state = S_PARTANIM;
                pa = atoi(t[2]);
            } else if (!_stricmp(t[1], "light")) {
                state = S_LIGHT;
                light = atoi(t[2]);
            } else if (!_stricmp(t[1], "ambientlight")) {
                state = S_AMBIENT;
                light = atoi(t[2]);
            } else if (!_stricmp(t[1], "directlight")) {
                state = S_DIRECT;
                light = atoi(t[2]);
            } else {
                fclose(fp);
                return -line;
            }
            break;
        case S_GENERAL:
            if (KEY("end"))
                state = S_NONE;
            else if (KEY("3da_version"))
                g_3daVersion = atoi(t[1]);
            else if (KEY("3di_version"))
                m->version = atoi(t[1]);
            else if (KEY("attributes:"))
                m->attributes = atoi(t[1]);
            else if (KEY("username"))
                ;
            else if (KEY("render_function"))
                strcpy(m->renderfunc, t[1]);
            else if (KEY("threshold"))
                m->threshold = (float)atof(t[1]);
            else if (KEY("num_materials"))
                m->nmats = atoi(t[1]);
            else if (KEY("diffuse_set"))
                diffuseset = 1;
            else if (KEY("scale_factor"))
                *scale = (float)atof(t[1]);
            else if (KEY("pm_enable"))
                m->pmenable = atoi(t[1]);
            else if (KEY("pm_polythresh"))
                m->pmpolythresh = atoi(t[1]);
            else if (KEY("part_anim_enable"))
                m->partanimenable = atoi(t[1]);
            else if (KEY("fakeskin_z"))
                m->fakeskinz = atoi(t[1]);
            else if (KEY("polycollision"))
                m->polycollision = atoi(t[1]);
            else {
                fclose(fp);
                return -line;
            }
            break;
        case S_MATERIAL:
            if (KEY("end")) {
                if (!pcxset)
                    m->mats[mat].alphapcx = m->mats[mat].alphatype == 2;
                pcxset = 0;
                state = S_NONE;
            } else if (KEY("name")) {
                strcpy(m->mats[mat].name, t[1]);
                if (g_3daVersion < 2 && !strchr(m->mats[mat].name, '.')
                        && _stricmp(m->mats[mat].name, "NoName"))
                    SetExtension(m->mats[mat].name, "pcx");
            } else if (KEY("description"))
                strcpy(m->mats[mat].description, t[1]);
            else if (KEY("attributes"))
                ;
            else if (KEY("render_attributes"))
                m->mats[mat].render = atoi(t[1]);
            else if (KEY("multitexture_flags"))
                m->mats[mat].multitexture = atoi(t[1]);
            else if (KEY("physical_attributes"))
                m->mats[mat].physical = atoi(t[1]);
            else if (KEY("color_type"))
                m->mats[mat].colortype = atoi(t[1]);
            else if (KEY("alpha_type"))
                m->mats[mat].alphatype = atoi(t[1]);
            else if (KEY("blending_mode"))
                m->mats[mat].blending = atoi(t[1]);
            else if (KEY("alpha_texture")) {
                strcpy(m->mats[mat].alphatexture, t[1]);
                if (g_3daVersion < 2 && !strchr(m->mats[mat].alphatexture, '.'))
                    strcat(m->mats[mat].alphatexture, ".pcx");
            } else if (KEY("default_texture")) {
                strcpy(m->mats[mat].alphatexture, t[1]);
                if (!strchr(m->mats[mat].alphatexture, '.'))
                    strcat(m->mats[mat].alphatexture, ".pcx");
            } else if (KEY("green_texture")) {
                strcpy(m->mats[mat].texture, t[1]);
                if (!strchr(m->mats[mat].texture, '.'))
                    strcat(m->mats[mat].texture, ".pcx");
            } else if (KEY("brown_texture"))
                ;
            else if (KEY("white_texture"))
                ;
            else if (KEY("color_green")) {
                m->mats[mat].color[0] = atoi(t[1]);
                m->mats[mat].color[1] = atoi(t[2]);
                m->mats[mat].color[2] = atoi(t[3]);
            } else if (KEY("color_brown"))
                ;
            else if (KEY("color_white"))
                ;
            else if (KEY("color_alpha")) {
                m->mats[mat].alphacolor[0] = atoi(t[1]);
                m->mats[mat].alphacolor[1] = atoi(t[2]);
                m->mats[mat].alphacolor[2] = atoi(t[3]);
            } else if (KEY("luminosity"))
                m->mats[mat].luminosity = atoi(t[1]);
            else if (KEY("transparency"))
                m->mats[mat].transparency = atoi(t[1]);
            else if (KEY("specular_intensity"))
                m->mats[mat].specintensity = atoi(t[1]);
            else if (KEY("specular_sharpness"))
                m->mats[mat].specsharpness = atoi(t[1]);
            else if (KEY("anim_frames"))
                m->mats[mat].animframes = atoi(t[1]);
            else if (KEY("anim_time"))
                m->mats[mat].animtime = atoi(t[1]);
            else if (KEY("anim_sequence"))
                m->mats[mat].animseq = atoi(t[1]);
            else if (KEY("alpha_test"))
                m->mats[mat].alphatest = atoi(t[1]);
            else if (KEY("u_offset"))
                m->mats[mat].uoffset = (float)atof(t[1]);
            else if (KEY("v_offset"))
                m->mats[mat].voffset = (float)atof(t[1]);
            else if (KEY("u_tiling"))
                m->mats[mat].utiling = (float)atof(t[1]);
            else if (KEY("v_tiling"))
                m->mats[mat].vtiling = (float)atof(t[1]);
            else if (KEY("use_alpha_pcx")) {
                m->mats[mat].alphapcx = atoi(t[1]);
                pcxset = 1;
            } else if (KEY("mapfunc_u_style"))
                m->mats[mat].mapu.style = atoi(t[1]);
            else if (KEY("mapfunc_u_rate"))
                m->mats[mat].mapu.rate = (float)atof(t[1]);
            else if (KEY("mapfunc_u_start"))
                m->mats[mat].mapu.start = (float)atof(t[1]);
            else if (KEY("mapfunc_u_end"))
                m->mats[mat].mapu.end = (float)atof(t[1]);
            else if (KEY("mapfunc_u_phase"))
                m->mats[mat].mapu.phase = (float)atof(t[1]);
            else if (KEY("mapfunc_u_ctrlreg"))
                strcpy(m->mats[mat].mapu.ctrlreg, t[1]);
            else if (KEY("mapfunc_v_style"))
                m->mats[mat].mapv.style = atoi(t[1]);
            else if (KEY("mapfunc_v_rate"))
                m->mats[mat].mapv.rate = (float)atof(t[1]);
            else if (KEY("mapfunc_v_start"))
                m->mats[mat].mapv.start = (float)atof(t[1]);
            else if (KEY("mapfunc_v_end"))
                m->mats[mat].mapv.end = (float)atof(t[1]);
            else if (KEY("mapfunc_v_phase"))
                m->mats[mat].mapv.phase = (float)atof(t[1]);
            else if (KEY("mapfunc_v_ctrlreg"))
                strcpy(m->mats[mat].mapv.ctrlreg, t[1]);
            else if (KEY("rgbgen_style"))
                m->mats[mat].rgbgen.style = atoi(t[1]);
            else if (KEY("rgbgen_rate"))
                m->mats[mat].rgbgen.rate = (float)atof(t[1]);
            else if (KEY("rgbgen_phase"))
                m->mats[mat].rgbgen.phase = (float)atof(t[1]);
            else if (KEY("rgbgen_sr"))
                m->mats[mat].rgbgen.start[0] = atoi(t[1]);
            else if (KEY("rgbgen_sg"))
                m->mats[mat].rgbgen.start[1] = atoi(t[1]);
            else if (KEY("rgbgen_sb"))
                m->mats[mat].rgbgen.start[2] = atoi(t[1]);
            else if (KEY("rgbgen_er"))
                m->mats[mat].rgbgen.end[0] = atoi(t[1]);
            else if (KEY("rgbgen_eg"))
                m->mats[mat].rgbgen.end[1] = atoi(t[1]);
            else if (KEY("rgbgen_eb"))
                m->mats[mat].rgbgen.end[2] = atoi(t[1]);
            else if (KEY("rgbgen_ctrlreg"))
                strcpy(m->mats[mat].rgbgen.ctrlreg, t[1]);
            else if (KEY("alphagen_style"))
                m->mats[mat].alphagen.style = atoi(t[1]);
            else if (KEY("alphagen_rate"))
                m->mats[mat].alphagen.rate = (float)atof(t[1]);
            else if (KEY("alphagen_phase"))
                m->mats[mat].alphagen.phase = (float)atof(t[1]);
            else if (KEY("alphagen_start"))
                m->mats[mat].alphagen.start = (float)atoi(t[1]);
            else if (KEY("alphagen_end"))
                m->mats[mat].alphagen.end = (float)atoi(t[1]);
            else if (KEY("alphagen_ctrlreg"))
                strcpy(m->mats[mat].alphagen.ctrlreg, t[1]);
            else if (KEY("reflect_type"))
                m->mats[mat].reflecttype = atoi(t[1]);
            else if (KEY("reflect_r"))
                m->mats[mat].reflect[0] = atoi(t[1]);
            else if (KEY("reflect_g"))
                m->mats[mat].reflect[1] = atoi(t[1]);
            else if (KEY("reflect_b"))
                m->mats[mat].reflect[2] = atoi(t[1]);
            else if (KEY("reflect_alpha"))
                m->mats[mat].reflectalpha = atoi(t[1]);
            else if (KEY("actionplane_type"))
                m->mats[mat].actionplane = atoi(t[1]);
            else if (KEY("projector_type"))
                m->mats[mat].projector = atoi(t[1]);
            else if (KEY("projector_no_receive"))
                m->mats[mat].noreceive = atoi(t[1]);
            else if (KEY("projector_yaw"))
                m->mats[mat].projyaw = atoi(t[1]);
            else if (KEY("projector_pitch"))
                m->mats[mat].projpitch = atoi(t[1]);
            else if (KEY("bump_alpha"))
                m->mats[mat].shader = atoi(t[1]) != 0;
            else if (KEY("shader_type"))
                m->mats[mat].shader = atoi(t[1]);
            break;
        case S_PARTANIM:
            if (KEY("end"))
                state = S_NONE;
            else if (KEY("rotate_type"))
                m->partanims[pa].rotatetype = atoi(t[1]);
            else if (KEY("scale_type"))
                m->partanims[pa].scaletype = atoi(t[1]);
            else if (KEY("transform_as"))
                m->partanims[pa].transformas = atoi(t[1]);
            else if (KEY("attach"))
                ;
            else if (KEY("yaw_rate"))
                m->partanims[pa].yawrate = (float)atof(t[1]);
            else if (KEY("pitch_rate"))
                m->partanims[pa].pitchrate = (float)atof(t[1]);
            else if (KEY("roll_rate"))
                m->partanims[pa].rollrate = (float)atof(t[1]);
            else if (KEY("yaw_func")) {
                READFUNC(m->partanims[pa].yaw);
            } else if (KEY("pitch_func")) {
                READFUNC(m->partanims[pa].pitch);
            } else if (KEY("roll_func")) {
                READFUNC(m->partanims[pa].roll);
            } else if (KEY("reverserotate"))
                m->partanims[pa].reverserotate = atoi(t[1]);
            else if (KEY("scale_func")) {
                READFUNC(m->partanims[pa].scale);
            } else if (KEY("scalex_func")) {
                READFUNC(m->partanims[pa].scalex);
            } else if (KEY("scaley_func")) {
                READFUNC(m->partanims[pa].scaley);
            } else if (KEY("scalez_func")) {
                READFUNC(m->partanims[pa].scalez);
            }
            break;
        case S_LIGHT:
            if (KEY("end"))
                state = S_NONE;
            else if (KEY("name"))
                strcpy(lights[light].name, t[1]);
            else if (KEY("colorgen_style"))
                lights[light].color.style = atoi(t[1]);
            else if (KEY("colorgen_rate"))
                lights[light].color.rate = (float)atof(t[1]);
            else if (KEY("colorgen_phase"))
                lights[light].color.phase = (float)atof(t[1]);
            else if (KEY("colorgen_start")) {
                lights[light].color.start[0] = atoi(t[1]);
                lights[light].color.start[1] = atoi(t[2]);
                lights[light].color.start[2] = atoi(t[3]);
            } else if (KEY("colorgen_end")) {
                lights[light].color.end[0] = atoi(t[1]);
                lights[light].color.end[1] = atoi(t[2]);
                lights[light].color.end[2] = atoi(t[3]);
            } else if (KEY("colorgen_ctrlreg"))
                strcpy(lights[light].color.ctrlreg, t[1]);
            break;
        case S_AMBIENT:
            if (KEY("end"))
                state = S_NONE;
            else if (KEY("colorgen_style"))
                m->ambient.style = atoi(t[1]);
            else if (KEY("colorgen_rate"))
                m->ambient.rate = (float)atof(t[1]);
            else if (KEY("colorgen_phase"))
                m->ambient.phase = (float)atof(t[1]);
            else if (KEY("colorgen_start")) {
                m->ambient.start[0] = atoi(t[1]);
                m->ambient.start[1] = atoi(t[2]);
                m->ambient.start[2] = atoi(t[3]);
            } else if (KEY("colorgen_end")) {
                m->ambient.end[0] = atoi(t[1]);
                m->ambient.end[1] = atoi(t[2]);
                m->ambient.end[2] = atoi(t[3]);
            }
            break;
        case S_DIRECT:
            if (KEY("end"))
                state = S_NONE;
            else if (KEY("colorgen_style"))
                m->direct.style = atoi(t[1]);
            else if (KEY("colorgen_rate"))
                m->direct.rate = (float)atof(t[1]);
            else if (KEY("colorgen_phase"))
                m->direct.phase = (float)atof(t[1]);
            else if (KEY("colorgen_start")) {
                m->direct.start[0] = atoi(t[1]);
                m->direct.start[1] = atoi(t[2]);
                m->direct.start[2] = atoi(t[3]);
            } else if (KEY("colorgen_end")) {
                m->direct.end[0] = atoi(t[1]);
                m->direct.end[1] = atoi(t[2]);
                m->direct.end[2] = atoi(t[3]);
            }
            break;
        }
    }
    fclose(fp);
    if (state)
        return 2;
    // Retail bug: the file is closed a second time.
    fclose(fp);
    for (i = 0; i < m->nmats; i++) {
        if (!m->mats[i].blending) {
            if (m->mats[i].alphatype == 1 || m->mats[i].alphatype == 2)
                m->mats[i].blending = 2;
            else
                m->mats[i].blending = 1;
        }
        if (!m->mats[i].multitexture)
            m->mats[i].multitexture = 1;
        if (g_3daVersion < 2 && !m->mats[i].alphapcx)
            m->mats[i].alphatexture[0] = 0;
    }
    strcpy(path, file);
    if (m->attributes & 1) {
        SetExtension(path, "ase");
        ReadAse(&scene, path);
    } else {
        SetExtension(path, "asc");
        ReadAsc(&scene, path);
    }
    AseToModel(m, &scene, *scale);
    if (!diffuseset)
        ModelFixup(m);
    AseFree(&scene);
    // The colors of the lights go to the lights of the mesh of the same
    // name.
    for (i = 0; i <= light; i++) {
        for (j = 0; j < m->nlights; j++) {
            if (!strcmp(lights[i].name, m->lights[j].name))
                m->lights[j].color = lights[i].color;
        }
    }
    return 0;
}

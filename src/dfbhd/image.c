/* image.c -- the images of the menus ([IMAGE]: FILE, CELLS, CELL_HEIGHT,
 * FLAGS, INITCB, INIT_DATA, UNINITCB, RENDERCB): a .tga or .pcx file in
 * frames of GLib2, loaded while a window uses it, or an image that the
 * game draws itself through its callbacks.
 * Reconstructed for dfsrc from dfbhd.exe (0x576400..0x577120); a C object
 * of NovaLogic's C library.
 */

#include <stdlib.h>
#include <string.h>
#include "nlib.h"

/* The flags of GLib2's materials by name (.data 0x6571c0). */
IMAGEMODE g_ImageModes[] = {
    { "STANDARD", 0x300600 },
    { "STANDARD_TRANSPARENT", 0x300651 },
    { "AFUNC_BITMASK", 0xf },
    { "ASRC_BITMASK", 0xf0 },
    { "COLOR_BITMASK", 0xf00 },
    { "AFUNC_NONE", 0x0 },
    { "AFUNC_BLEND", 0x1 },
    { "AFUNC_SRCCOPY", 0x0 },
    { "AFUNC_ADD", 0x2 },
    { "AFUNC_SHADE", 0x3 },
    { "AFUNC_GLOW", 0x4 },
    { "AFUNC_ALPHALIGHT", 0x5 },
    { "AFUNC_MULTIPLY", 0x6 },
    { "AFUNC_DEST", 0x7 },
    { "AFUNC_MULTIPLYDBL", 0x8 },
    { "AFUNC_SQR", 0x9 },
    { "AFUNC_SQRADD", 0xa },
    { "ASRC_NONE", 0x0 },
    { "ASRC_CONSTANT", 0x10 },
    { "ASRC_ITERATED", 0x20 },
    { "ASRC_TEXTURE", 0x30 },
    { "ASRC_TEXTURExCONSTANT", 0x40 },
    { "ASRC_TEXTURExITERATED", 0x50 },
    { "COLOR_NONE", 0x0 },
    { "COLOR_CONSTANT", 0x100 },
    { "COLOR_ITERATED", 0x200 },
    { "COLOR_ITERATEDxCONSTANT", 0x300 },
    { "COLOR_TEXTURE", 0x400 },
    { "COLOR_TEXTURExCONSTANT", 0x500 },
    { "COLOR_TEXTURExITERATED", 0x600 },
    { "COLOR_TEXTURERAMP", 0x700 },
    { "COLOR_TEXTUREdpCONSTANT", 0x800 },
    { "COLOR_TEXTUREdpITERATED", 0x900 },
    { "COLOR2_SQRD", 0x1000 },
    { "APPLYSPECULAR", 0x10000 },
    { "APPLYFOG", 0x20000 },
    { "ALPHATEST", 0x40000 },
    { "NATIVE2X", 0x80000 },
    { "NOWRITEDEPTH", 0x100000 },
    { "NOCHECKDEPTH", 0x200000 },
    { "GMAT_OVR_CLAMPUV1", 0x1000000 },
    { "GMAT_OVR_CLAMPUV2", 0x2000000 },
    { "", 0 },
};

PRIMLIST g_Images;

/* 0x576400 */
void image_Init(void)
{
    g_Images.items = 0;
    g_Images.count = 0;
    g_Images.capacity = 0;
}

/* 0x576420: marks the loaded images that are in use (a new screen keeps
 * them). */
void image_KeepAll(void)
{
    PRIM *p;
    IMAGEPRIM *img;
    int i;

    p = g_Images.items;
    for (i = 0; i < g_Images.count; p++, i++) {
        img = p->data;
        if (img->state == 1 && img->refs > 0)
            img->keep = 1;
    }
}

/* 0x576460: frees the kept images that are no longer in use. */
void image_FreeUnused(void)
{
    PRIM *p;
    IMAGEPRIM *img;
    int i;

    p = g_Images.items;
    for (i = 0; i < g_Images.count; p++, i++) {
        img = p->data;
        if (img->state == 1 && !img->refs && img->keep) {
            GImage_Delete(img->gimage);
            img->gimage = 0;
            img->state = 0;
        }
        img->keep = 0;
    }
}

/* 0x5764c0: loads the file of the image, or calls its INITCB. */
void image_LoadFile(IMAGEPRIM *img)
{
    IMAGEFILE file;

    if (img && !img->state) {
        img->state = 0;
        if (strstr(_strlwr(img->file), ".tga")) {
            InitImage(&file);
            if (!LoadTGA(&file, img->file)) {
                img->w = file.width;
                if (!img->h)
                    img->h = file.height;
                if (file.data) {
                    img->gimage = GImage_New();
                    GImage_CreateFrames(img->gimage, file.data, img->w, img->h,
                                        (unsigned int)img->h / img->frames, img->flags, 0x140000);
                    GImage_SetName(img->gimage, img->file);
                    img->state = 1;
                }
            } else
                Print("ERROR - [IMAGE] primative %s could not be loaded.", img->file);
            FreeImage(&file);
            return;
        }
        if (strstr(_strlwr(img->file), ".pcx")) {
            InitImage(&file);
            if (!LoadPicture(&file, img->file)) {
                img->w = file.width;
                if (!img->h)
                    img->h = file.height;
                if (file.data) {
                    img->gimage = GImage_New();
                    GImage_CreateFrames(img->gimage, file.data, img->w, img->h,
                                        (unsigned int)img->h / img->frames, img->flags, 0x140000);
                    GImage_SetName(img->gimage, img->file);
                    img->state = 1;
                }
            } else
                Print("ERROR - [IMAGE] primative %s could not be loaded.", img->file);
            FreeImage(&file);
            return;
        }
        img->state = 2;
        if (img->initFn)
            img->initFn(img, img->file, img->count, img->data);
    }
}

/* 0x5766a0: the flags of a name of FLAGS. */
unsigned int image_Mode(char *name)
{
    IMAGEMODE *m;

    for (m = g_ImageModes; m->name[0]; m++)
        if (!_stricmp(m->name, name))
            return m->flags;
    return 0;
}

/* 0x5766e0: the image, loaded, with one more user. */
IMAGEPRIM *image_Load(char *name)
{
    IMAGEPRIM *img = image_Find(name);

    if (strlen(name) && _stricmp(name, "NULL")) {
        if (img) {
            if (!img->state)
                image_LoadFile(img);
            if (img->state) {
                img->refs++;
                return img;
            }
        }
        Print("ERROR - [IMAGE] primative (%s) did not load correctly.", name);
    }
    return 0;
}

/* 0x576750: one user less; the last frees the image. */
void image_Unload(char *name)
{
    IMAGEPRIM *img = image_Find(name);

    if (img) {
        if (img->state == 1) {
            if (--img->refs == 0)
                image_Free(img);
        } else if (img->state == 2)
            image_Free(img);
    }
}

/* 0x576790: the destroy function of an image (a kept image stays). */
void image_Free(void *p)
{
    IMAGEPRIM *img = p;

    if (img) {
        if (img->state == 1 && img->gimage) {
            if (!img->keep) {
                GImage_Delete(img->gimage);
                img->gimage = 0;
                img->state = 0;
            }
        } else if (img->state == 2) {
            if (img->uninitFn)
                img->uninitFn(img);
            img->state = 0;
        }
    }
}

/* 0x5767f0 */
IMAGEPRIM *image_Add(IMAGEPRIM *img, int type)
{
    IMAGEPRIM *p;

    p = fmem_Alloc(sizeof(IMAGEPRIM), 1, 0);
    if (p) {
        *p = *img;
        prim_Add(&g_Images, p->name, p, type, image_Free);
    }
    return p;
}

/* 0x576840 */
void image_DestroyAll(void)
{
    PRIM *p;
    IMAGEPRIM *img;
    int i, j;

    p = g_Images.items;
    for (i = 0; i < g_Images.count; p++, i++) {
        img = p->data;
        if (img->state == 1 && img->refs > 0) {
            GImage_Delete(img->gimage);
            img->gimage = 0;
            img->state = 0;
        } else if (img->state == 2 && img->count > 0) {
            for (j = 0; j < img->count; j++)
                fmem_Free(img->data[j]);
            fmem_Free(img->data);
        }
        img->keep = 0;
    }
    Print("[IMAGE] - %d primatives were destroyed.", prim_Destroy(&g_Images));
}

/* 0x5768f0: gives the images the callbacks of the game by their names
 * (a list that ends with an empty name). */
void image_Bind(IMAGECB *cb)
{
    PRIM *p;
    IMAGEPRIM *img;
    int i;

    for (; cb && cb->name[0]; cb++) {
        p = g_Images.items;
        for (i = 0; i < g_Images.count; p++, i++) {
            img = p->data;
            if (img) {
                if (!_stricmp(img->render, cb->name))
                    img->renderFn = cb->fn;
                else if (!_stricmp(img->init, cb->name))
                    img->initFn = cb->fn;
                else if (!_stricmp(img->uninit, cb->name))
                    img->uninitFn = cb->fn;
            }
        }
    }
}

/* 0x5769a0: the image (0 for "" and "NULL"). */
IMAGEPRIM *image_Find(char *name)
{
    PRIM *p = prim_Find(&g_Images, name);

    if (strlen(name) && _stricmp(name, "NULL")) {
        if (p)
            return p->data;
        Print("ERROR - [IMAGE] primative (%s) was not found.", name);
    }
    return 0;
}

/* 0x576a00: a block [IMAGE]. (Retail copies the text of INIT_DATA with
 * memcpy of strlen + 1, not with strcpy: the two give other code.) */
int image_Parse(MNUBLOCK *b)
{
    IMAGEPRIM img;
    unsigned int i;
    char *tok;
    char **data;

    memset(&img, 0, sizeof(img));
    img.frames = 1;
    strcpy(img.name, b->name);
    for (i = 0; i < b->count; i++) {
        if (!_stricmp(b->pair[i].key, "FILE"))
            strcpy(img.file, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "CELLS"))
            img.frames = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "CELL_HEIGHT"))
            img.cellHeight = atoi(b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "FLAGS")) {
            char sep[] = "+|";

            tok = strtok(b->pair[i].value, sep);
            while (tok) {
                img.flags |= image_Mode(tok);
                tok = strtok(0, sep);
            }
        } else if (!_stricmp(b->pair[i].key, "INITCB"))
            strcpy(img.init, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "INIT_DATA")) {
            if (img.data)
                data = fmem_Realloc(img.data, img.count * 4 + 4, 4);
            else
                data = fmem_Alloc(4, 4, 0);
            if (data) {
                img.data = data;
                img.data[img.count] = fmem_Alloc(strlen(b->pair[i].value) + 1, 1, 0);
                if (img.data[img.count]) {
                    memcpy(img.data[img.count], b->pair[i].value, strlen(b->pair[i].value) + 1);
                    img.count++;
                }
            }
        } else if (!_stricmp(b->pair[i].key, "UNINITCB"))
            strcpy(img.uninit, b->pair[i].value);
        else if (!_stricmp(b->pair[i].key, "RENDERCB"))
            strcpy(img.render, b->pair[i].value);
    }
    return image_Add(&img, PRIM_IMAGE) != 0;
}

/* 0x576ce0: draws a frame of the image at x, y of the 800 x 600 screen
 * (w and h 0: its size), or calls its RENDERCB with the rectangle and
 * whether the mouse is in it.
 * near (529 of 521 bytes): retail keeps the number of frames in the slot
 * of arg and g in the slot of img, img in ebp and a zero in esi, and
 * makes w and h with an if/else; the test of the mouse copies the top to
 * edx first (as image_DrawImage). Tried: a block local for the frames. */
void image_Draw(IMAGEPRIM *img, int x, int y, int w, int h, unsigned int frame, int arg)
{
    int r[4];
    void *g;
    int in;

    if (img) {
        if (!img->state)
            image_LoadFile(img);
        if (img->state == 1) {
            if (frame >= img->frames)
                frame = 0;
            g = img->gimage;
            if (g) {
                if (!w)
                    w = img->w;
                if (!h)
                    h = img->h;
                r[0] = (int)(x * g_MnuScaleX + 0.5);
                r[1] = (int)(y * g_MnuScaleY + 0.5);
                r[2] = (int)((unsigned int)w * g_MnuScaleX + 0.5) + r[0];
                r[3] = (int)((unsigned int)h / img->frames * g_MnuScaleY + 0.5) + r[1];
                if (g_MnuGhwState[6])
                    GImage_DrawFrame(g, r, 0xff7f7f7f, frame);
                else
                    GImage_DrawFrame(g, r, 0xffffffff, frame);
            }
        } else if (img->state == 2) {
            r[0] = (int)(x * g_MnuScaleX + 0.5);
            r[1] = (int)(y * g_MnuScaleY + 0.5);
            r[2] = (int)((unsigned int)w * g_MnuScaleX + 0.5) + r[0];
            r[3] = (int)((unsigned int)h / img->frames * g_MnuScaleY + 0.5) + r[1];
            in = g_Mouse.x >= r[0] && g_Mouse.x < r[2] && g_Mouse.y >= r[1] && g_Mouse.y < r[3];
            if (img->renderFn)
                img->renderFn(arg, in, g_Mouse.buttons, img, r, img->flags);
        }
    }
}

/* 0x576f00: draws the image (its first frame size) at x, y of the 800 x
 * 600 screen, or calls its RENDERCB.
 * near: the test of the mouse copies the top to edx first. Tried: the
 * operands of the compares the other way, an inline test of the
 * rectangle (smaller). Wave 3: a local for the top (in a block, in the
 * comma form, in nested ifs), the parameters x and y as the copies of
 * r[0] and r[1], if/else for in, two statements: all give the same
 * code. */
void image_DrawImage(IMAGEPRIM *img, int x, int y, unsigned int w, unsigned int h,
                     int arg)
{
    int r[4];
    void *g;
    int in;

    if (img) {
        if (!img->state)
            image_LoadFile(img);
        if (img->state == 1) {
            g = img->gimage;
            if (g) {
                if (!w)
                    w = img->w;
                if (!h)
                    h = img->h;
                r[0] = (int)(x * g_MnuScaleX + 0.5);
                r[1] = (int)(y * g_MnuScaleY + 0.5);
                r[2] = (int)(w * g_MnuScaleX + 0.5) + r[0];
                r[3] = (int)(h / img->frames * g_MnuScaleY + 0.5) + r[1];
                if (g_MnuGhwState[6])
                    GImage_Draw(g, r, 0xff7f7f7f);
                else
                    GImage_Draw(g, r, 0xffffffff);
            }
        } else if (img->state == 2) {
            r[0] = (int)(x * g_MnuScaleX + 0.5);
            r[1] = (int)(y * g_MnuScaleY + 0.5);
            r[2] = (int)(w * g_MnuScaleX + 0.5) + r[0];
            r[3] = (int)(h / img->frames * g_MnuScaleY + 0.5) + r[1];
            in = g_Mouse.x >= r[0] && g_Mouse.x < r[2] && g_Mouse.y >= r[1] && g_Mouse.y < r[3];
            if (img->renderFn)
                img->renderFn(arg, in, g_Mouse.buttons, img, r, img->flags);
        }
    }
}

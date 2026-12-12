/* gl.c -- reads the game list file (docs/IBGL.md, "The game list file") */
#include <stdlib.h>
#include <string.h>
#include "xn.h"
#include "gl.h"

typedef struct GLFIELDBUF {
    char name[1024];
    int type;
} GLFIELDBUF;

GLFLAG GL_flags[] = {
    { "PasswordFlag", 1 },
    { "NovaWorldFlag", 2 },
    { "StatFlag", 4 },
    { NULL, 0 }
};

/* 0x100018c0 */
void GL_Free(GL *gl)
{
    if (gl != NULL)
        xnmem_Free(gl);
}

/* 0x100018e0: the field with this name (any case), and its index */
GLFIELD *GL_FindField(GL *gl, const char *name, int *index)
{
    GLFIELD *f;
    int i;

    if (gl == NULL)
        return NULL;
    if (name == NULL)
        return NULL;
    f = gl->fields;
    for (i = 0; i < gl->nfields; i++) {
        if (xnstr_SameNoCase(f->name, name)) {
            if (index != NULL)
                *index = i;
            return f;
        }
        f++;
    }
    if (index != NULL)
        *index = -1;
    return NULL;
}

/* 0x10001960: reads the chunks of the file into one GL block. The first
 * pass finds the size of the block, the second fills it */
GL *GL_Parse(const char *data, int size)
{
    const char *end;
    const char *p;
    const char *q;
    const int *s;
    int tag, len;
    int total, nfields, nrows, nplayers;
    int version;
    XNDATE date;
    int fieldidx[128];
    char name[1024];
    char tmp[1024];
    char values[GL_MAXFIELDS][1024];
    GLFIELDBUF fieldnames[GL_MAXFIELDS];
    GLFIELDBUF *fb;
    int nf, nr, i, j, n, rowsize, group, game, idx, count;
    GL *gl;
    GLFIELD *f;
    GLROW *row;
    GLPLAYER *pl;
    char **vals;
    char *str;

    if (data == NULL)
        return NULL;
    if (size <= 0)
        return NULL;
    if (g_xnet == NULL)
        return NULL;
    end = data + size;
    total = sizeof(GL);
    nfields = 0;
    nrows = 0;
    nplayers = 0;
    p = data;
    while (p < end) {
        tag = ((const int *)p)[0];
        len = ((const int *)p)[1];
        p += 8;
        if (p >= end)
            break;
        q = p;
        if (tag == GL_TAG_GLB) {
            xnstr_Copy(name, q, sizeof(name));
            total += strlen(name) + 1;
            s = (const int *)(q + strlen(q) + 1);
            version = *s++;
            date = *(const XNDATE *)s;
            if (version != 0x10000)
                return NULL;
        } else if (tag == GL_TAG_FIEL) {
            s = (const int *)q;
            nfields = *s++;
            if (nfields > GL_MAXFIELDS)
                return NULL;
            fb = fieldnames;
            for (i = nfields; i > 0; i--) {
                xnstr_Copy(fb->name, (const char *)s, sizeof(fb->name));
                total += strlen(fb->name) + 1 + sizeof(GLFIELD);
                s = (const int *)((const char *)s + strlen((const char *)s) + 1);
                fb->type = *s++;
                fb++;
            }
        } else if (tag == GL_TAG_DATA) {
            if (nfields == 0)
                return NULL;
            s = (const int *)q;
            nf = *s++;
            if (nf > GL_MAXFIELDS)
                return NULL;
            nr = *s;
            s += 2;
            for (i = 0; i < nf; i++) {
                fieldidx[i] = *s++;
                if (fieldidx[i] < 0)
                    return NULL;
                if (fieldidx[i] >= nfields)
                    return NULL;
            }
            rowsize = nfields * 5 + sizeof(GLROW);
            for (j = 0; j < nr; j++) {
                nrows++;
                total += rowsize;
                s += 3;
                for (i = 0; i < nf; i++) {
                    if (fieldidx[i] < 0)
                        return NULL;
                    if (fieldidx[i] >= nfields)
                        return NULL;
                    xnstr_Copy(tmp, (const char *)s, sizeof(tmp));
                    total += strlen((const char *)s);
                    s = (const int *)((const char *)s + strlen((const char *)s) + 1);
                }
            }
        } else if (tag == GL_TAG_PLYR) {
            s = (const int *)q;
            n = s[1];
            s += 2;
            nplayers += n;
            total += n * sizeof(GLPLAYER);
            for (i = n; i > 0; i--) {
                total += strlen((const char *)s) + 1;
                s = (const int *)((const char *)s + strlen((const char *)s) + 1);
            }
        } else if (tag == GL_TAG_END)
            break;
        p = q + len;
    }
    if (nfields == 0)
        return NULL;
    gl = (GL *)xnmem_Allocate(g_xnet->pool, total, XNMEM_ZERO, "_GLB");
    if (gl == NULL)
        return NULL;
    gl->size = total;
    gl->fields = (GLFIELD *)(gl + 1);
    gl->nrows = nrows;
    gl->rows = (GLROW *)(gl->fields + nfields);
    gl->players = (GLPLAYER *)(gl->rows + nrows);
    gl->nplayers = nplayers;
    vals = (char **)(gl->players + nplayers);
    gl->nfields = nfields;
    str = (char *)(vals + nrows * nfields);
    gl->strings = str;
    strcpy(str, name);
    str += strlen(str) + 1;
    gl->version = version;
    gl->date = date;
    f = gl->fields;
    fb = fieldnames;
    for (i = nfields; i > 0; i--) {
        f->name = str;
        strcpy(str, fb->name);
        str += strlen(str) + 1;
        f->type = fb->type;
        f++;
        fb++;
    }
    row = gl->rows;
    pl = gl->players;
    p = data;
    while (p < end) {
        tag = ((const int *)p)[0];
        len = ((const int *)p)[1];
        p += 8;
        if (p >= end)
            break;
        q = p;
        if (tag == GL_TAG_GLB || tag == GL_TAG_FIEL)
            ;
        else if (tag == GL_TAG_DATA) {
            s = (const int *)q;
            nf = *s++;
            nr = *s++;
            group = *s++;
            for (i = 0; i < nf; i++)
                fieldidx[i] = *s++;
            for (j = nr; j > 0; j--) {
                row->id = *s++;
                row->addr = *s++;
                row->id2 = *s++;
                row->flags = group;
                row->ping = -2;
                row->pingMs = 0;
                for (i = 0; i < nfields; i++)
                    values[i][0] = 0;
                for (i = 0; i < nf; i++) {
                    xnstr_Copy(values[fieldidx[i]], (const char *)s,
                               sizeof(values[0]));
                    s = (const int *)((const char *)s + strlen((const char *)s) + 1);
                }
                row->values = vals;
                vals += nfields;
                for (i = 0; i < nfields; i++) {
                    row->values[i] = str;
                    strcpy(row->values[i], values[i]);
                    str += strlen(str) + 1;
                }
                row++;
            }
        } else if (tag == GL_TAG_PLYR) {
            s = (const int *)q;
            game = *s++;
            n = *s++;
            for (i = n; i > 0; i--) {
                pl->game = game;
                pl->name = str;
                strcpy(str, (const char *)s);
                str += strlen(str) + 1;
                s = (const int *)((const char *)s + strlen((const char *)s) + 1);
                pl++;
            }
        } else if (tag == GL_TAG_END)
            break;
        p = q + len;
    }
    count = 0;
    if (GL_FindField(gl, "Players", &idx) != NULL) {
        row = gl->rows;
        for (i = gl->nrows; i > 0; i--) {
            count += atoi(row->values[idx]);
            row++;
        }
    }
    gl->totalPlayers = count;
    return gl;
}

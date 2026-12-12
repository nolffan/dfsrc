/* gl.h -- the game list (docs/IBGL.md, "The game list file") */
#ifndef GL_H
#define GL_H

#define GL_TAG_GLB  0x20424c47  /* "GLB " */
#define GL_TAG_FIEL 0x4c454946  /* "FIEL" */
#define GL_TAG_DATA 0x41544144  /* "DATA" */
#define GL_TAG_PLYR 0x52594c50  /* "PLYR" */
#define GL_TAG_END  0x58585858  /* "XXXX" */

#define GL_MAXFIELDS 64

typedef struct GLFIELD {
    char *name;                 /* 0x00 */
    int type;                   /* 0x04 */
} GLFIELD;

typedef struct GLROW {
    int id;                     /* 0x00: the number of the game */
    unsigned long addr;         /* 0x04: the IP address of the server */
    int id2;                    /* 0x08 */
    int flags;                  /* 0x0c: GL_flags; the third word of the DATA chunk */
    char **values;              /* 0x10: one string for each field */
    int ping;                   /* 0x14: 0 reply, 1 sent, -1 timeout, -2 none */
    int pingMs;                 /* 0x18 */
} GLROW;

typedef struct GLPLAYER {
    int game;                   /* 0x00: the first word of the PLYR chunk */
    char *name;                 /* 0x04 */
} GLPLAYER;

/* one block: this header, the fields, the rows, the players, the value
 * pointers, and then the strings */
typedef struct GL {
    int size;                   /* 0x00: the size of the block */
    char *strings;              /* 0x04: the name of the list */
    int version;                /* 0x08: 0x10000 */
    XNDATE date;                /* 0x0c: the date of the list */
    GLFIELD *fields;            /* 0x28 */
    int nfields;                /* 0x2c */
    GLROW *rows;                /* 0x30 */
    int nrows;                  /* 0x34 */
    GLPLAYER *players;          /* 0x38 */
    int nplayers;               /* 0x3c */
    int totalPlayers;           /* 0x40: the sum of the "Players" field */
} GL;

/* a flag of a game (GLROW.flags) */
typedef struct GLFLAG {
    const char *name;
    int value;
} GLFLAG;

extern GLFLAG GL_flags[];

void GL_Free(GL *gl);
GLFIELD *GL_FindField(GL *gl, const char *name, int *index);
GL *GL_Parse(const char *data, int size);

#endif

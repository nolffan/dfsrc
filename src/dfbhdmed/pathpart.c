/* pathpart.c -- the parts of a file name.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x48f0c0..0x48f14f).
 *
 * A file of one function of the C library, between jpeglib.c and the
 * editor's textmgr.c. Its static buffer is the .bss after the globals of
 * jpeglib.c.
 */

#include <stdlib.h>

#define PATH_DRIVE  1
#define PATH_DIR    2
#define PATH_FNAME  4
#define PATH_EXT    8

static char s_pathPart[260];                                       /* 0x5fd1d8 */

/* 0x48f0c0: the parts of "path" that "parts" (PATH_*) gives, in a static
 * buffer. The editor gets the extension with PATH_EXT. */
char *path_Part(char *path, int parts)
{
    char drive[4];
    char ext[256];
    char fname[256];
    char dir[256];

    _splitpath(path, drive, dir, fname, ext);
    if (!(parts & PATH_DRIVE))
        drive[0] = 0;
    if (!(parts & PATH_DIR))
        dir[0] = 0;
    if (!(parts & PATH_FNAME))
        fname[0] = 0;
    if (!(parts & PATH_EXT))
        ext[0] = 0;
    _makepath(s_pathPart, drive, dir, fname, ext);
    return s_pathPart;
}

/* misdef.c -- the default values of a block of settings of the current
 * mission of the editor.
 * Reconstructed for dfsrc from dfbhdmed.exe (0x444be0..0x444c46). */

/* The block of settings (in each mission, at 0x4e62dc4 + the index of
 * the mission * 0x1951ec8). */
typedef struct MISSETTINGS {
    int a;                                      /* +0x00, 0x28 */
    int b;                                      /* +0x04, 0x300 */
    int c;                                      /* +0x08, -0x100 */
    short d;                                    /* +0x0c, 1 */
    short e;                                    /* +0x0e, 0x20 */
    int f;                                      /* +0x10 */
    int g;                                      /* +0x14 */
    int h;                                      /* +0x18, 1000 */
    int i;                                      /* +0x1c, 1000 */
    int j;                                      /* +0x20 */
    int k;                                      /* +0x24 */
} MISSETTINGS;

/* The block in the missions (0x1951ec8 bytes each). */
typedef struct MISBLOCK {
    MISSETTINGS s;
    char unknown28[0x1951ec8 - sizeof(MISSETTINGS)];
} MISBLOCK;

extern int g_849833c;                                       /* 0x849833c: the index of the current mission */
extern MISBLOCK g_4e62dc4[];                                /* 0x4e62dc4: the block of the first mission */

#define M g_4e62dc4[g_849833c].s

/* 0x444be0: sets the default values of the block of the current
 * mission. */
void SetMissionDefaults(void)
{
    M.a = 0x28;
    M.b = 0x300;
    M.c = -0x100;
    M.d = 1;
    M.e = 0x20;
    M.f = 0;
    M.g = 0;
    M.h = 1000;
    M.i = 1000;
    M.j = 0;
    M.k = 0;
}

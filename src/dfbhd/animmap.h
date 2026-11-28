/* animmap.h -- the animation maps (animmap.c). */

#ifndef ANIMMAP_H
#define ANIMMAP_H

#ifdef __cplusplus
extern "C" {
#endif

/* The name of an animation and its id (0x28 bytes). */
typedef struct ANIMNAME {
    char name[36];
    int id;
} ANIMNAME;

ANIMNAME *AnimName(int id);                                 /* 0x4114b0 */
int AnimId(char *name);                                     /* 0x4114f0 */

#ifdef __cplusplus
}
#endif

#endif

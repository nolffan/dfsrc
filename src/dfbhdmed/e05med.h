/*
 * e05med.h: the functions of other parts of the editor that the files of
 * 0x41c0d0..0x4238f4 call (write wave 1, range e05).
 */
#ifndef E05MED_H
#define E05MED_H

void *med_425ae0(void);                         // 0x425ae0: the address of the editor state (0x8498380)
char *med_444c60(const char *section, const char *key); // 0x444c60 (textbin.c): the text of a key
void med_444f70(char *path, const char *ext);   // 0x444f70: SetExtension

#endif

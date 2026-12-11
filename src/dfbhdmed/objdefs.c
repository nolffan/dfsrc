/*
 * objdefs.c: the definitions of the objects of the editor (the parse of
 * the definition files: "begin", "graphic", "husk", ... "end").
 * dfbhdmed.exe 0x422720..; the file goes on into the next range.
 *
 * 0x422790 (the parse of a line, 4452 bytes) is not written yet: it is the
 * editor's version of the game's ParseItemDef (itemdefs.cpp, 0x464350).
 */
#include <string.h>

typedef struct TOKENS {
	int count;
	char *token[30];
} TOKENS;

void *fmem_Free(void *p);               /* 0x48f5f0 */

int g_numObjDefs;                       // 0x8c082a8: the count of the "end" lines
void *g_8c082b0;                        // 0x8c082b0
int g_8c082b4;                          // 0x8c082b4
void *g_8c082c0;                        // 0x8c082c0
int g_8c082c4;                          // 0x8c082c4

// 0x422720
void FreeObjDefs(void)
{
	fmem_Free(g_8c082c0);
	g_8c082c0 = 0;
	g_8c082c4 = 0;
	fmem_Free(g_8c082b0);
	g_8c082b0 = 0;
	g_8c082b4 = 0;
}

// 0x422760: a line of the first pass: it counts the definitions.
int CountObjDef(TOKENS *t, int line)
{
	if (t && !_stricmp(t->token[0], "end"))
		g_numObjDefs++;
	return 0;
}

/*
 * cmdline.c: the command line of the editor ("/16", "/SHOWALL", "/mod").
 * dfbhdmed.exe 0x420bd0..0x420cb7.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "e05med.h"

int g_cmd16Bit;                         // 0x8c096e8: "/16"
int g_cmdShowAll;                       // 0x8c096e4: "/SHOWALL"
int g_8c09800;                          // 0x8c09800
char g_modPff[256];                     // 0x8c09700: "mod\<name>.pff", or ""

// 0x420bd0
void ParseCommandLine(void)
{
	char line[512];
	char *p;

	strcpy(line, GetCommandLine());
	_strupr(line);
	g_cmd16Bit = strstr(line, "/16") != NULL;
	g_cmdShowAll = strstr(line, "/SHOWALL") != NULL;
	g_8c09800 = 0;
	p = strstr(line, "/mod");
	if (!p)
		p = strstr(line, "/MOD");
	if (p) {
		p += 5;
		if (*p) {
			sprintf(g_modPff, "mod\\%s", p);
			SetExtension(g_modPff, "pff");
		}
	} else
		g_modPff[0] = 0;
}

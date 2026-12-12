/* modcfg.c -- the modern build only: the settings of the modern features
 * in modern.ini, in the directory of the exe (never the registry or
 * APPDATA). The file has one section for each area ([Timing], [Mouse],
 * [Controller], ...). A key that is not in the file gets its default,
 * and the default is written into the file, thus the file shows all the
 * settings that the build reads.
 */

#ifdef DFSRC_MODERN

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "modern.h"

static char s_Path[MAX_PATH];

/* The path of modern.ini: the directory of the exe. */
const char *cfg_Path(void)
{
    char *p;

    if (!s_Path[0]) {
        GetModuleFileName(0, s_Path, sizeof(s_Path) - 16);
        p = strrchr(s_Path, '\\');
        if (!p)
            p = strrchr(s_Path, '/');
        if (p)
            p[1] = 0;
        else
            s_Path[0] = 0;
        strcat(s_Path, "modern.ini");
    }
    return s_Path;
}

int cfg_GetInt(const char *section, const char *key, int def)
{
    char buf[32];

    GetPrivateProfileString(section, key, "\x01", buf, sizeof(buf), cfg_Path());
    if (buf[0] == 1) {
        cfg_SetInt(section, key, def);
        return def;
    }
    return atoi(buf);
}

void cfg_SetInt(const char *section, const char *key, int value)
{
    char buf[32];

    sprintf(buf, "%d", value);
    WritePrivateProfileString(section, key, buf, cfg_Path());
}

void cfg_GetString(const char *section, const char *key, const char *def,
                   char *out, int size)
{
    GetPrivateProfileString(section, key, "\x01", out, size, cfg_Path());
    if (out[0] == 1) {
        WritePrivateProfileString(section, key, def, cfg_Path());
        strncpy(out, def, size - 1);
        out[size - 1] = 0;
    }
}

/* [Game] and [Network]: the fixes of the community patches for the
 * retail exe (docs/MODERN.md, "Community patches"). Read once at the start,
 * before the memory of the game is made. */
int g_PoolMB = 512;
int g_SendTicks = 2;
int g_HoleSkip = 1;
int g_ClientNpcFix = 1;

static int Clamp(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

void cfg_ReadGame(void)
{
    g_PoolMB = Clamp(cfg_GetInt("Game", "MissionMemoryMB", 512), 96, 1024);
    g_ClientNpcFix = cfg_GetInt("Game", "ClientNpcFix", 1) != 0;
    g_SendTicks = Clamp(cfg_GetInt("Network", "ServerSendTicks", 2), 0, 12);
    g_HoleSkip = cfg_GetInt("Network", "HoleSkip", 1) != 0;
}

#endif /* DFSRC_MODERN */

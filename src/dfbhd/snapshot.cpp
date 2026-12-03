// snapshot.cpp -- the tag of the game of the server: the game, the kind of
// the host, the count of the players, the network and the type of the
// game, and four bytes of a key ("%s%s%s%s%s%s").
// Reconstructed for dfsrc from dfbhd.exe (0x4ab870..0x4aba70). The name
// of the file is ours.

#include <stdio.h>
#include <string.h>

extern char g_9f2028[];                                      // 0x9f2028, the password of the game
extern int g_9f2194;                                         // 0x9f2194, a dedicated server
extern int g_MaxPlayers;                                     // 0x9f2198, the count of the players
extern int g_GameType;                                       // 0x9f21a4, the type of the game
extern int g_95bb08;                                         // 0x95bb08, the key
extern char g_9ed318[];                                      // 0x9ed318, the tag

extern "C" void MakeGameTag(void);

// 0x4ab870: the tag of the game in g_9ed318.
void MakeGameTag(void)
{
    char type[0x10];
    char key[0x10];
    char count[0x10];
    char net[0x10];
    char host[0x10];
    char game[0x10];
    int n;
    int k;

    sprintf(game, "BHD");
    if (strlen(g_9f2028))
        sprintf(host, "P");
    else
        sprintf(host, "Q");
    n = g_9f2194 ? g_MaxPlayers : g_MaxPlayers - 1;
    if (n <= 0)
        sprintf(count, "___");
    else if (n < 10)
        sprintf(count, "__%i", n);
    else if (n < 100)
        sprintf(count, "_%i", n);
    else if (n < 1000)
        sprintf(count, "%i", n);
    else
        sprintf(count, "___");
    if (!g_9f2194)
        sprintf(net, "S");
    else
        sprintf(net, "P");
    switch (g_GameType) {
    case 2:
        strcpy(type, "COP");
        break;
    case 0:
        strcpy(type, "_DM");
        break;
    case 1:
        strcpy(type, "TDM");
        break;
    case 4:
        strcpy(type, "_KH");
        break;
    case 3:
        strcpy(type, "TKH");
        break;
    case 7:
        strcpy(type, "CTF");
        break;
    case 5:
        strcpy(type, "SAD");
        break;
    case 6:
        strcpy(type, "AAD");
        break;
    case 8:
        strcpy(type, "_FB");
        break;
    case 9:
        strcpy(type, "_FM");
        break;
    }
    k = g_95bb08;
    key[0] = k;
    key[1] = k >> 8;
    key[2] = k >> 16;
    key[3] = k >> 24;
    key[4] = 0;
    sprintf(g_9ed318, "%s%s%s%s%s%s", game, host, count, net, type, key);
}

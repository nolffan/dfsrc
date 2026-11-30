// models.cpp -- the models of the weather: the rain, the snow and the
// splashes (the names of the map, upl.3di), and their particles.
// Reconstructed for dfsrc from dfbhd.exe (0x50e6f0..0x50fb80).

#include <string.h>
#include "render.h"

extern char g_RainModel[0x10];                               // 0xb63340
extern char g_SnowModel[0x10];                               // 0xb63350
extern char g_SplashModel[0x10];                             // 0xb63360

CModel *g_Rain;                                              // 0xc51790
CModel *g_Snow;                                              // 0xc4ef7c
CModel *g_Splash;                                            // 0xc4ef78
CModel *g_Upl;                                               // 0xc51794

// 0x50e6f0: loads the models of the weather of the map.
void LoadWeatherModels(void)
{
    int size;

    if (!g_Rain && g_RainModel[0])
        g_Rain = LoadGpmModel(g_RainModel, &size);
    if (!g_Snow && g_SnowModel[0]) {
        SetLoadFlags(0x300000, 0);
        g_Snow = LoadGpmModel(g_SnowModel, &size);
    }
    if (!g_Splash && g_SplashModel[0]) {
        SetLoadFlags(0x300000, 0);
        g_Splash = LoadGpmModel(g_SplashModel, &size);
    }
    if (!g_Upl) {
        SetLoadFlags(0x300000, 0);
        g_Upl = LoadGpmModel("upl.3di", &size);
    }
    SetLoadFlags(0, 0);
    InitWeather();
}

// 0x50e7d0
void ClearWeatherModels(void)
{
    g_Rain = 0;
    g_Snow = 0;
    g_Splash = 0;
    g_Upl = 0;
}

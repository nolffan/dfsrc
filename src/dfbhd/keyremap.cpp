// keyremap.cpp -- the controls of the menus: the remap of the keys, the
// mouse and the joystick (keylist.k, def_keys.bin, default.key,
// userdef.key), the volumes and the options of the flight.
// Reconstructed for dfsrc from dfbhd.exe (0x4e28d0..0x4e7210). The name of
// the file is ours (the boundaries of the map, not proven). Written so
// far: the list of the keys and the volume sliders.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "menu.h"

// 0x4e3420: the scroll bar "keylist_scroll": the list of the keys.
int keylist_scroll(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = 0;
        g_a8703c = 0;
        g_a87034 = s->items;
        Unknown4e39e0(0, g_a78ff0);
        return g_a87038;
    }
    if (g_a8703c != s->pos) {
        g_a8703c = s->pos;
        Unknown4e39e0(s->pos, s->button);
    }
    return 0;
}

// 0x4e3490: the buttons "Key_listDOWN" and "Key_listUP".
void Key_listDOWN(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, state);
        g_a8703c = b->scroll->pos;
        Unknown4e39e0(b->scroll->pos, b->param1);
    }
}

// 0x4e4f70: the scroll bar "Maplist_scroll": the keys of the player.
int Maplist_scroll(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = 0;
        Unknown4e39e0(g_a8703c, g_a78ff0);
        return g_Pilot->numKeys;
    }
    if (s) {
        g_a8703c = s->pos;
        Unknown4e3e40(s->pos, s->button);
    }
    return 0;
}

// 0x4e4fd0: the buttons "Map_listUP" and "Map_listDOWN".
void Map_listUP(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, state);
        g_a8703c = b->scroll->pos;
        Unknown4e3e40(b->scroll->pos, b->param1);
    }
}

// 0x4e5020: the scroll bar "MainVol_slider" (0..0xff).
int MainVol_slider(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = g_Options.windows_volume;
        return 0xff;
    }
    g_Options.windows_volume = pos;
    return 0;
}

// 0x4e5050: the buttons "Main_Volup" and "Main_Voldn".
void Main_Volup(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Options.windows_volume = b->scroll->pos;
    }
}

// 0x4e5090: the scroll bar "FxVol_slider".
int FxVol_slider(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = g_Options.SFXLevel;
        return 0xff;
    }
    g_Options.SFXLevel = pos;
    return 0;
}

// 0x4e50c0: the buttons "FxVolup" and "FxVoldn".
void FxVolup(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Options.SFXLevel = b->scroll->pos;
    }
}

// 0x4e5100: the scroll bar "MusVol_slider".
int MusVol_slider(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = g_Options.music_volume;
        return 0xff;
    }
    g_Options.music_volume = pos;
    SetMusicVolume(pos);
    return 0;
}

// 0x4e5140: the buttons "MusVolup" and "MusVoldn".
void MusVolup(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Options.music_volume = b->scroll->pos;
        SetMusicVolume(g_Options.music_volume);
    }
}

// 0x4e5190: the scroll bar "DialVol_slider".
int DialVol_slider(SCROLLPRIM *s, int pos)
{
    if (pos == -1) {
        s->pos = g_Options.DialogueLevel;
        return 0xff;
    }
    g_Options.DialogueLevel = pos;
    return 0;
}

// 0x4e51c0: the buttons "DialVolup" and "DialVoldn".
void DialVolup(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Options.DialogueLevel = b->scroll->pos;
    }
}

// 0x4e5200: the scroll bar "RotorVol_slider" (its text shows 0xff - the
// position).
int RotorVol_slider(SCROLLPRIM *s, int pos)
{
    char buf[12];

    if (pos == -1) {
        s->pos = g_Options.rotor_volume;
        return 0xff;
    }
    if (g_Options.rotor_volume != pos) {
        g_Options.rotor_volume = pos;
        sprintf(buf, "%3i", 0xff - pos);
        txt_SetText(s->button, buf);
    }
    return 0;
}

// 0x4e5270: the buttons "RotorVolup" and "RotorVoldn".
void RotorVolup(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Options.rotor_volume = b->scroll->pos;
    }
}

// 0x4e59e0: the button "mouseonoff".
int mouseonoff(BUTTONPRIM *b, int state)
{
    if (state)
        g_Pilot->unknown23f4 ^= state;
    b->unknown2ec = g_Pilot->unknown23f4;
    return 0;
}

// 0x4e5a10: the button "joystickonoff" (grey without a joystick).
int joystickonoff(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Pilot->unknown2400 ^= state;
    } else if (!g_HaveJoyAxis0) {
        b->state = 3;
        g_Pilot->unknown2400 = 0;
    }
    b->unknown2ec = g_Pilot->unknown2400;
    return 0;
}

// 0x4e5a70: the button "flipmouse".
void flipmouse(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown23fc)
            b->pending |= 4;
        else
            b->state = 0;
    } else {
        g_Pilot->unknown23fc ^= state;
    }
}

// 0x4e5ab0: the button "wdmsound": six channels or two; restarts the
// sound.
void wdmsound(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Options.audio_channels == 6)
            b->pending |= 4;
        else
            b->state = 0;
    } else {
        g_Options.audio_channels = g_Options.audio_channels == 6 ? 2 : 6;
        snd_Unknown56ba30();
        menus_StopSound();
        Sleep(100);
        snd_Shutdown();
        Sleep(100);
        g_DsChannels = g_Options.audio_channels;
        snd_Init();
        menus_Unknown4e92a0();
    }
}

// 0x4e5b30: the button "flipjoystick".
void flipjoystick(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2448 == 1) {
            txt_SetState(b->param2, 3);
            b->state = 3;
        } else {
            txt_SetState(b->param2, 0);
            if (g_Pilot->unknown2404)
                b->pending |= 4;
            if (b->state == 3)
                b->state = 0;
        }
    } else {
        g_Pilot->unknown2404 ^= state;
        b->unknown2ec = g_Pilot->unknown2404;
    }
}

// 0x4e6580: the button "altaslagl": the type of the altitude lock.
int altaslagl(BUTTONPRIM *b, int state)
{
    if (state)
        g_Options.AltLockType ^= state;
    b->unknown2ec = g_Options.AltLockType;
    return g_Options.AltLockType;
}

// 0x4e65c0: the button "altlckonoff".
int altlckonoff(BUTTONPRIM *b, int state)
{
    if (state)
        g_Options.AltLock ^= state;
    b->unknown2ec = g_Options.AltLock;
    return g_Options.AltLock;
}

// 0x4e6600: the button "slip_control".
void slip_control(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2454 == 1) {
            b->pending |= 4;
        } else if (b->state == 2) {
            b->pending ^= 4;
            b->state = 0;
        }
    } else {
        g_Pilot->unknown2454 ^= state;
    }
    b->unknown2ec = g_Pilot->unknown2454;
}

// 0x4e66a0: the button "limit_cyclic".
void limit_cyclic(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2458 == 1) {
            b->pending |= 4;
        } else if (b->state == 2) {
            b->pending ^= 4;
            b->state = 0;
        }
    } else {
        g_Pilot->unknown2458 ^= state;
    }
    b->unknown2ec = g_Pilot->unknown2458;
}

// 0x4e6740: the button "rotor_damage".
void rotor_damage(BUTTONPRIM *b, int state)
{
    if (state == 0) {
        if (g_Pilot->unknown2460 == 1) {
            b->pending |= 4;
        } else if (b->state == 2) {
            b->pending ^= 4;
            b->state = 0;
        }
    } else {
        g_Pilot->unknown2460 ^= state;
    }
    b->unknown2ec = g_Pilot->unknown2460;
}

// 0x4e6920: the button "playintro".
int playintro(BUTTONPRIM *b, int state)
{
    if (state)
        g_Pilot->intro ^= state;
    b->unknown2ec = g_Pilot->intro;
    return g_Pilot->intro;
}

// 0x4e6960: the button "playcredits".
int playcredits(BUTTONPRIM *b, int state)
{
    if (state)
        g_Pilot->unknown23f0 ^= state;
    b->unknown2ec = g_Pilot->unknown23f0;
    return g_Pilot->unknown23f0;
}

// 0x4e6e40: the scroll bar "Gamma_slider" (0.5..2.0 in steps of 0.1;
// hidden if the device has no gamma ramp).
int Gamma_slider(SCROLLPRIM *s, int pos)
{
    float g;

    if (pos == -1) {
        if (g_Options.canGamma) {
            s->pos = (int)((float)((g_Gamma - 0.5) * 10.0) + 0.5f);
            return 16;
        }
        s->hidden = 1;
        return 0;
    }
    g = (float)((unsigned int)pos * 0.1 + 0.5);
    if (g_Gamma != g) {
        g_Gamma = g;
        Ghw_SetGammaRamp(g);
    }
    return 0;
}

// 0x4e6ee0: the button "CB_Gamma".
void CB_Gamma(BUTTONPRIM *b, int state)
{
    if (state) {
        scroll_Move(b->scroll, atoi(b->param1));
        g_Gamma = (float)(b->scroll->pos * 0.1 + 0.5);
    } else if (!g_Options.canGamma) {
        b->state = 3;
    }
}

// 0x4e6f50: the button "CB_TerrainDetail".
void CB_TerrainDetail(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.terrain_detail += atoi(b->param1);
        if (g_Options.terrain_detail < 0)
            g_Options.terrain_detail = g_Options.unknown13c[0];
        else if (g_Options.terrain_detail > g_Options.unknown13c[0])
            g_Options.terrain_detail = 0;
    }
    b->unknown2ec = g_Options.terrain_detail;
}

// 0x4e6fc0: the button "CB_ObjectDetail".
void CB_ObjectDetail(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.object_detail += atoi(b->param1);
        if (g_Options.object_detail < 0)
            g_Options.object_detail = g_Options.unknown13c[1];
        else if (g_Options.object_detail > g_Options.unknown13c[1])
            g_Options.object_detail = 0;
    }
    b->unknown2ec = g_Options.object_detail;
}

// 0x4e7030: the button "CB_TextureQuality" (from the limit to 2).
void CB_TextureQuality(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.texture_res += atoi(b->param1);
        if (g_Options.texture_res < g_Options.unknown13c[2])
            g_Options.texture_res = 2;
        else if (g_Options.texture_res > 2)
            g_Options.texture_res = g_Options.unknown13c[2];
    }
    b->unknown2ec = g_Options.texture_res;
}

// 0x4e70b0: the button "CB_WaterQuality" (1..the limit).
void CB_WaterQuality(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.water_quality += atoi(b->param1);
        if (g_Options.water_quality < 1)
            g_Options.water_quality = g_Options.unknown13c[3];
        else if (g_Options.water_quality > g_Options.unknown13c[3])
            g_Options.water_quality = 1;
    }
    b->unknown2ec = g_Options.water_quality;
}

// 0x4e7130: the button "CB_ShadowQuality".
void CB_ShadowQuality(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.shadow_quality += atoi(b->param1);
        if (g_Options.shadow_quality < 0)
            g_Options.shadow_quality = g_Options.unknown13c[4];
        else if (g_Options.shadow_quality > g_Options.unknown13c[4])
            g_Options.shadow_quality = 0;
    }
    b->unknown2ec = g_Options.shadow_quality;
}

// 0x4e71a0: the button "CB_ParticleDensity".
void CB_ParticleDensity(BUTTONPRIM *b, int state)
{
    if (state) {
        g_Options.particle_density += atoi(b->param1);
        if (g_Options.particle_density < 0)
            g_Options.particle_density = g_Options.unknown13c[5];
        else if (g_Options.particle_density > g_Options.unknown13c[5])
            g_Options.particle_density = 0;
    }
    b->unknown2ec = g_Options.particle_density;
}

// 0x4e6ae0: the button "playcreditsnow".
int playcreditsnow(BUTTONPRIM *b, int state)
{
    if (state) {
        ScreenGoto("Credits");
        return 1;
    }
    return 0;
}

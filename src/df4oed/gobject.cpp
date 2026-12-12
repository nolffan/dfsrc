// gobject.cpp -- GLib2's base of the objects: the counts of each type,
// the report of the objects that are left, and the names of the types,
// of the D3D formats and of the depth modes.
// The game's file (src/dfbhd/gobject.cpp).
// Reconstructed for dfsrc from df4oed.exe (0x485b00..0x485bb0 and
// 0x486840..0x486b30).

#include <stdio.h>
#include <windows.h>
#include <d3d8.h>
#include "glib.h"

char g_ObjLine[256];                // 0xecd834
int g_ObjCount[16];                 // 0xecd934: of each type
int g_ObjSerial;                    // 0xecd974
int g_ObjTotal;                     // 0xecd978

const char *GObject_TypeName(int type);                         // 0x5b89d0

// 0x485b00
// dfbhd.exe 0x5b8900
GObject::GObject(int type)
{
    m_Type = type;
    m_Id = g_ObjSerial;
    g_ObjTotal++;
    g_ObjSerial++;
    g_ObjCount[type]++;
}

// 0x485b30
// dfbhd.exe 0x5b8940
GObject::~GObject()
{
    g_ObjTotal--;
    g_ObjCount[m_Type]--;
}

// 0x485b40
// dfbhd.exe 0x5b8960. Writes the objects that are left to the log.
void GObject_Report()
{
    int i, none;

    none = 1;
    for (i = 0; i < 16; i++) {
        if (g_ObjCount[i]) {
            none = 0;
            sprintf(g_ObjLine, "%ld %s objects remaining\n", g_ObjCount[i],
                    GObject_TypeName(i));
            g_Ghw.Log(g_ObjLine);
        }
    }
    if (none)
        g_Ghw.Log("All objects have been deallocated\n");
}

// 0x5b89d0. Retail does not inline it into GObject_Report, which is
// before it (see docs/DFBHD.md, the facts of cl 8799).
#pragma auto_inline(off)
// 0x486840
const char *GObject_TypeName(int type)
{
    switch (type) {
    case 1:
        return "GTexture";
    case 2:
        return "GMaterial";
    case 3:
        return "GImage";
    case 4:
        return "GEnvCube";
    case 5:
        return "GTarget";
    case 6:
        return "GFont";
    case 7:
        return "GMesh";
    default:
        return "<Unknown>";
    }
}
#pragma auto_inline(on)

// 0x4868a0
// dfbhd.exe 0x5b8a30
const char *Ghw_FormatName(D3DFORMAT f)
{
    switch (f) {
    case D3DFMT_R8G8B8:
        return "D3DFMT_R8G8B8";
    case D3DFMT_A8R8G8B8:
        return "D3DFMT_A8R8G8B8";
    case D3DFMT_X8R8G8B8:
        return "D3DFMT_X8R8G8B8";
    case D3DFMT_R5G6B5:
        return "D3DFMT_R5G6B5";
    case D3DFMT_X1R5G5B5:
        return "D3DFMT_X1R5G5B5";
    case D3DFMT_A1R5G5B5:
        return "D3DFMT_A1R5G5B5";
    case D3DFMT_A4R4G4B4:
        return "D3DFMT_A4R4G4B4";
    case D3DFMT_R3G3B2:
        return "D3DFMT_R3G3B2";
    case D3DFMT_A8:
        return "D3DFMT_A8";
    case D3DFMT_A8R3G3B2:
        return "D3DFMT_A8R3G3B2";
    case D3DFMT_X4R4G4B4:
        return "D3DFMT_X4R4G4B4";
    case D3DFMT_A8P8:
        return "D3DFMT_A8P8";
    case D3DFMT_P8:
        return "D3DFMT_P8";
    case D3DFMT_L8:
        return "D3DFMT_L8";
    case D3DFMT_A8L8:
        return "D3DFMT_A8L8";
    case D3DFMT_A4L4:
        return "D3DFMT_A4L4";
    case D3DFMT_V8U8:
        return "D3DFMT_V8U8";
    case D3DFMT_L6V5U5:
        return "D3DFMT_L6V5U5";
    case D3DFMT_X8L8V8U8:
        return "D3DFMT_X8L8V8U8";
    case D3DFMT_Q8W8V8U8:
        return "D3DFMT_Q8W8V8U8";
    case D3DFMT_V16U16:
        return "D3DFMT_V16U16";
    case D3DFMT_W11V11U10:
        return "D3DFMT_W11V11U10";
    case D3DFMT_D16_LOCKABLE:
        return "D3DFMT_D16_LOCKABLE";
    case D3DFMT_D32:
        return "D3DFMT_D32";
    case D3DFMT_D15S1:
        return "D3DFMT_D15S1";
    case D3DFMT_D24S8:
        return "D3DFMT_D24S8";
    case D3DFMT_D16:
        return "D3DFMT_D16";
    case D3DFMT_D24X8:
        return "D3DFMT_D24X8";
    case D3DFMT_D24X4S4:
        return "D3DFMT_D24X4S4";
    case D3DFMT_VERTEXDATA:
        return "D3DFMT_VERTEXDATA";
    case D3DFMT_INDEX16:
        return "D3DFMT_INDEX16";
    case D3DFMT_INDEX32:
        return "D3DFMT_INDEX32";
    case D3DFMT_DXT1:
        return "D3DFMT_DXT1";
    case D3DFMT_DXT3:
        return "D3DFMT_DXT3";
    case D3DFMT_YUY2:
        return "D3DFMT_YUY2";
    case D3DFMT_DXT2:
        return "D3DFMT_DXT2";
    case D3DFMT_DXT4:
        return "D3DFMT_DXT4";
    case D3DFMT_UYVY:
        return "D3DFMT_UYVY";
    case D3DFMT_DXT5:
        return "D3DFMT_DXT5";
    default:
        return "<Unknown>";
    }
}

// 0x486ad0
// dfbhd.exe 0x5b8c60. The names of the modes of the colour and depth buffers.
const char *Ghw_DepthModeName(int mode)
{
    switch (mode) {
    case 1:
    case 16:
        return "c16_d16";
    case 2:
        return "c16_d32";
    case 3:
    case 32:
        return "c32_d32";
    default:
        return "<Unknown>";
    }
}

// folded.cpp: the functions of the game's files that the mission editor
// links, and that the game defines in src/dfbhd/folded.cpp (empty bodies
// that the retail link folded into one copy).
//
// The editor's link folded them too: `ret` at 0x48b0a0 (after the
// functions of gimage.cpp). These definitions are not scored (no address
// comment: the address is shared).

#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include "../dfbhd/glib.h"

extern "C" {

// The body `ret` (retail 0x48b0a0); surface.c calls it.
void Nothing(void) {}

}

// The same bodies with C++ linkage (GLib2).
void Ghw_Idle() {}
int Ghw_Zero() { return 0; }

// Members with the same bodies. The classes are those of the headers.
GVertexBuffer::~GVertexBuffer() {}
GIndexBuffer::~GIndexBuffer() {}
void GTexture::SetFlags(DWORD flags) { m_Flags = flags; }

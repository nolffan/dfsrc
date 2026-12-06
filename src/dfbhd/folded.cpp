// folded.cpp: the empty functions that retail's link folded into one copy.
//
// Many functions of the game are empty, or only return 0. The retail link
// (/OPT:ICF) kept one copy of each body: `ret` at 0x5382e0 and
// `xor eax,eax; ret` at 0x44dbe0, and every call of such a function goes to
// that copy. The objects they came from are not known, so the functions
// that the callers name are defined here, with the callers' names and
// linkage. They are not scored (no address comment: the address is
// shared). Member functions are defined with their classes.

#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <d3d8.h>
#include "glib.h"
#include "render1.h"
#include "object.h"

struct OBJECT;

extern "C" {

// The body `ret` (retail 0x5382e0).
void Nothing(void) {}
void Nothing2(void) {}
void Nothing3(void) {}
void Nop5382e0(void) {}
void Unknown5382e0(void) {}
void ObjectNop(void) {}
void ScriptNop(void) {}
void Print(void) {}
void LoadModelList(void) {}
void PrecacheModel(void) {}
void ResetTeamTasks(void) {}
void mnu_Clip(void) {}
void mnu_Nop(void) {}
void txt_Destroy(void *p) {}
void screen_Destroy(void *p) {}

// The body `return 0` (retail 0x44dbe0).
int Nop44dbe0(void) { return 0; }
int Unknown44dbe0(void) { return 0; }
int ActionCheck(void) { return 0; }
int DefaultBoneFn(void) { return 0; }
int SetChannel(void) { return 0; }
int sys_Idle(void) { return 0; }

}

// The same bodies with C++ linkage.
void EwepFn3(OBJECT *obj, int event, int arg) {}
void Ghw_Idle() {}
int Ghw_Zero() { return 0; }

// Members with the same bodies. The classes are those of the headers.
GVertexBuffer::~GVertexBuffer() {}                          // ret (0x5382e0)
GIndexBuffer::~GIndexBuffer() {}                            // ret (0x5382e0)
GRMMESH::~GRMMESH() {}                                      // ret (0x5382e0)
void GTexture::SetFlags(DWORD flags) { m_Flags = flags; }   // a setter (0x5b2560)

// items.h -- the item definitions (itemdefs.cpp, package P4): the
// definitions of the objects (OBJDEF, 0x7b8 bytes; g_ObjDefs, 0x87a7c8)
// read from items.def and the *.nsi files. The item arrays of items.cpp
// stay in object.h.

#ifndef ITEMS_H
#define ITEMS_H

#include "object.h"

struct TOKENS;
struct TEXTRES;

// The fields of OBJDEF that object.h does not name.
#define DEFSHORT(def, offset) (*(short *)((char *)(def) + (offset)))
#define DEFINT(def, offset) (*(int *)((char *)(def) + (offset)))

extern OBJDEF *g_ObjDefs;                                    // 0x87a7c8
extern int g_NumObjDefs;                                     // 0x87a7cc
extern int g_MaxObjDefs;                                     // 0x87a7d0
extern int g_NumDoors;                                       // 0x95b7d8

extern "C" {
int ParseItemDef(TOKENS *t, int line);                       // 0x464350
int ParseItemHealth(TOKENS *t, int line);                    // 0x466a50
void LoadItemHealth(char *file, int magic);                  // 0x466b40
int LoadItemDefs(char *file, int magic);                     // 0x466b60
int FindObjDefName(char *name);                              // 0x466c70
int FindObjDef(int id);                                      // 0x466cc0
void ClearDefModels(void);                                   // 0x466cf0
void LoadItemNames(TEXTRES *res);                            // 0x466d50
int NewDoor(void);                                           // 0x466df0
OBJDEF *NewObjDef(void);                                     // 0x466e10
void InitObject(OBJECT *obj);                                // 0x466ee0
void LoadDefSounds(void);                                    // 0x466fa0
void Ele0Update(OBJECT *obj, int event, int arg);            // 0x467440
void Ele1Update(OBJECT *obj, int event, int arg);            // 0x467470

// other packages
struct EVENT *GetEvent(void);                                // 0x494110 (glass.cpp)
void RemoveObject(OBJECT *obj);                              // 0x43e2d0 (dlgitems.cpp)
void Destroyed(OBJECT *obj, int how);                        // 0x4a58e0 (srvgame.cpp)
void PlaySoundDelayed(void *sound, VECTOR *pos, OBJECT *src); // 0x4be660 (dbf.cpp)
void ObjectAmbient(OBJECT *obj, int channel, int volume);    // 0x4beba0 (dbf.cpp)
void Unknown5432e0(int x, int y, int n);                     // 0x5432e0
void *FindSoundSet(char *name, void *bank);                  // 0x562a40 (sndtrig.c)
}

extern char g_GameSounds[];                                  // 0x9fb900, the sound bank of the game
extern int g_Server9f2190;                                   // 0x9f2190

#endif

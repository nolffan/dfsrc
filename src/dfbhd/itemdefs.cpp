// itemdefs.cpp -- the definitions of the objects (items.def, the *.nsi
// files of the mods, the health of the items, their names), the start of
// an object from its definition, and the lists of the AI.
// Reconstructed for dfsrc from dfbhd.exe (0x464350..0x467640).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "nlib.h"
#include "tokfile.h"
#include "ainode.h"
#include "items.h"

extern int g_Mods;                                           // 0x95baf8
extern int g_9f2194;                                         // 0x9f2194
extern int g_95b7dc;                                         // 0x95b7dc
extern int g_95b7e0;                                         // 0x95b7e0

extern "C" {
int ParseFile(char *file, PARSEFN fn, int magic);            // 0x4c6230
int ParseTextFile(char *file, PARSEFN fn);                   // 0x4c63f0
void Error(char *message);                                   // 0x4c5ee0
void TouchObject(OBJECT *obj);                               // 0x441a80
void ListInit(LIST *list, int size);
void ListFree(LIST *list);
LINK *ListAdd(LIST *list);
int ListCount(LIST *list);
}

OBJDEF *g_ObjDefs;                                           // 0x87a7c8
int g_NumObjDefs;                                            // 0x87a7cc
int g_MaxObjDefs;                                            // 0x87a7d0 (the next global is at 0x87a7d8)
DOOR g_Doors[0x9600];                                        // 0x87a7d8
int g_NumDoors;                                              // 0x95b7d8
int g_95b7dc;                                                // 0x95b7dc
int g_95b7e0;                                                // 0x95b7e0

// 0x466a50: a line of the health file: the id (+1000000) of a definition
// and its four health values.
// near: retail returns for t == 0 before it saves ebx and edi
// (shrink-wrapping).
int ParseItemHealth(TOKENS *t, int line)
{
    int id;
    short health, a, b, c;
    int i;

    if (t) {
        if ((id = atoi(t->token[0])) != 0) {
            id -= 1000000;
            health = atoi(t->token[1]);
            a = atoi(t->token[2]);
            b = atoi(t->token[3]);
            c = atoi(t->token[4]);
            for (i = 0; i < g_NumObjDefs; i++) {
                if (g_ObjDefs[i].kind == id) {
                    g_ObjDefs[i].maxhealth = health;
                    DEFSHORT(&g_ObjDefs[i], 0x162) = a;
                    DEFSHORT(&g_ObjDefs[i], 0x160) = b;
                    DEFSHORT(&g_ObjDefs[i], 0x164) = c;
                    return 0;
                }
            }
        }
    }
    return 0;
}

// 0x466b40
void LoadItemHealth(char *file, int magic)
{
    ParseFile(file, ParseItemHealth, magic);
}

// 0x466b60: reads the definitions: the *.nsi files of the mods, then
// items.def.
int LoadItemDefs(char *file, int magic)
{
    WIN32_FIND_DATA fd;
    char name[0x100];
    HANDLE h;

    g_NumObjDefs = 0;
    g_MaxObjDefs = 1000;
    if (g_Mods) {
        g_ObjDefs = (OBJDEF *)fmem_AllocNamed(1000 * sizeof(OBJDEF), 0x10, 0, "Item Defs");
        if (g_Mods && (h = FindFirstFile("*.nsi", &fd)) != INVALID_HANDLE_VALUE) {
            do {
                g_95b7dc = 0;
                g_95b7e0 = 0;
                strcpy(name, fd.cFileName);
                ParseTextFile(name, ParseItemDef);
            } while (FindNextFile(h, &fd));
            FindClose(h);
        }
    } else {
        g_ObjDefs = (OBJDEF *)fmem_AllocNamed(1000 * sizeof(OBJDEF), 0x10, 0, "Item Defs");
    }
    g_95b7dc = 0;
    g_95b7e0 = 0;
    ParseFile(file, ParseItemDef, magic);
    return 1;
}

// 0x466c70: the definition of this name, -1 if there is none.
int FindObjDefName(char *name)
{
    int i;

    for (i = 0; i < g_NumObjDefs; i++) {
        if (!_stricmp(name, (char *)&g_ObjDefs[i]))
            return i;
    }
    return -1;
}

// 0x466cc0: the definition of this id, 0 if there is none.
int FindObjDef(int id)
{
    int i;

    for (i = 0; i < g_NumObjDefs; i++) {
        if (g_ObjDefs[i].kind == id)
            return i;
    }
    return 0;
}

// 0x466cf0: forgets the models of the definitions.
void ClearDefModels(void)
{
    int i;

    for (i = 0; i < g_NumObjDefs; i++) {
        g_ObjDefs[i].model = 0;
        DEFINT(&g_ObjDefs[i], 0xc0) = 0;
        DEFINT(&g_ObjDefs[i], 0xc4) = 0;
        DEFINT(&g_ObjDefs[i], 0xf8) = 0;
    }
}

// 0x466d50: the names of the definitions from the text resource.
void LoadItemNames(TEXTRES *res)
{
    TEXTENTRY *e;
    char key[0x20];
    int i;

    for (i = 0; i < g_NumObjDefs; i++) {
        sprintf(key, "STR_ITM%04i", g_ObjDefs[i].kind);
        e = text_Find(res, "Item Names", key);
        if (e && *(char **)e)
            strcpy((char *)&g_ObjDefs[i], *(char **)e);
    }
}

// 0x466df0
int NewDoor(void)
{
    int n = g_NumDoors;

    if (g_NumDoors < 0x9600) {
        g_NumDoors++;
        return n;
    }
    return -1;
}

// 0x466e10: a new definition (the array grows by 50).
OBJDEF *NewObjDef(void)
{
    char msg[0x40];
    OBJDEF *old;
    int i;

    i = g_NumObjDefs++;
    if (g_NumObjDefs >= g_MaxObjDefs) {
        old = g_ObjDefs;
        g_MaxObjDefs += 50;
        g_ObjDefs = (OBJDEF *)fmem_Realloc(g_ObjDefs, g_MaxObjDefs * sizeof(OBJDEF), 0x10);
        sprintf(msg, "Items: item memory expanded, allocated %i, used %i", g_MaxObjDefs, g_NumObjDefs);
        Error(msg);
        if (old != g_ObjDefs)
            ErrorBox(g_hWnd, "check items.def pre-allocation", "Warning! (ok to continue)", 1);
    }
    memset(&g_ObjDefs[i], 0, sizeof(OBJDEF));
    return &g_ObjDefs[i];
}

// 0x466ee0: an object from its definition (OBJECT.used is its index).
void InitObject(OBJECT *obj)
{
    OBJDEF *def;
    void (*fn)(OBJECT *obj);

    if (obj->used && obj->used < g_NumObjDefs) {
        def = &g_ObjDefs[obj->used];
        obj->def = def;
        obj->func22c = (OBJFN)DEFINT(def, 0x10c);
        obj->func224 = (OBJFN)DEFINT(def, 0x12c);
        obj->model = def->model;
        obj->unknown2c = DEFINT(def, 0xc0);
        *(int *)((char *)obj + 0x30) = DEFINT(def, 0xc4);
        *(int *)((char *)obj + 0x154) = DEFINT(def, 0x170);
        obj->health = def->maxhealth;
        *(short *)((char *)obj + 0xe4) = DEFSHORT(def, 0x15e);
        TouchObject(obj);
        fn = (void (*)(OBJECT *))DEFINT(def, 0x11c);
        if (fn && fn != InitObject)
            fn(obj);
    }
}

// 0x466fa0: the sounds of the definitions from their names.
void LoadDefSounds(void)
{
    OBJDEF *def;
    char *name;
    int *id;
    int i;
    int j;

    for (i = 0; i < g_NumObjDefs; i++) {
        def = &g_ObjDefs[i];
        id = (int *)((char *)def + 0x234);
        name = (char *)def + 0x18c;
        for (j = 7; j; j--) {
            if (*name)
                *id = (int)FindSoundSet(name, g_SoundBank);
            id++;
            name += 0x18;
        }
        name = (char *)def + 0x5c9;
        if (*name)
            DEFINT(def, 0x74c) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x5e1;
        if (*name)
            DEFINT(def, 0x750) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x384;
        if (*name)
            DEFINT(def, 0x754) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x5f9;
        if (*name)
            DEFINT(def, 0x758) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x611;
        if (*name)
            DEFINT(def, 0x75c) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x629;
        if (*name)
            DEFINT(def, 0x760) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x641;
        if (*name)
            DEFINT(def, 0x764) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x659;
        if (*name)
            DEFINT(def, 0x768) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x671;
        if (*name)
            DEFINT(def, 0x76c) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x689;
        if (*name)
            DEFINT(def, 0x770) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x6a1;
        if (*name)
            DEFINT(def, 0x774) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x6b9;
        if (*name)
            DEFINT(def, 0x778) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x6d1;
        if (*name)
            DEFINT(def, 0x77c) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x6e9;
        if (*name)
            DEFINT(def, 0x780) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x701;
        if (*name)
            DEFINT(def, 0x784) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x719;
        if (*name)
            DEFINT(def, 0x788) = (int)FindSoundSet(name, g_SoundBank);
        name = (char *)def + 0x731;
        if (*name)
            DEFINT(def, 0x78c) = (int)FindSoundSet(name, g_SoundBank);
    }
}

// 0x467290: a sum of the fields of the definitions (a check that the
// clients have the same items.def), from a.
#define DEFFLOAT(def, offset) (*(float *)((char *)(def) + (offset)))
#define DEFUSHORT(def, offset) (*(unsigned short *)((char *)(def) + (offset)))
extern "C" int Unknown467290(int a)
{
    OBJDEF *def;
    int sum = a;
    int i;

    for (i = 0; i < g_NumObjDefs; i++) {
        def = &g_ObjDefs[i];
        sum += *((unsigned char *)def + 0x166) + ((int)DEFFLOAT(def, 0x188) +
             DEFUSHORT(def, 0x154) +
             DEFUSHORT(def, 0x156) +
             (int)DEFFLOAT(def, 0x158) +
             DEFSHORT(def, 0x15c) +
             DEFINT(def, 0x731) +
             DEFINT(def, 0x719) +
             DEFINT(def, 0x701) +
             DEFINT(def, 0x6e9) +
             DEFINT(def, 0x6d1) +
             DEFINT(def, 0x6b9) +
             DEFINT(def, 0x6a1) +
             DEFINT(def, 0x689) +
             DEFINT(def, 0x671) +
             DEFINT(def, 0x659) +
             DEFINT(def, 0x641) +
             DEFINT(def, 0x629) +
             DEFINT(def, 0x611) +
             DEFINT(def, 0x5f9) +
             DEFINT(def, 0x4f9) +
             DEFINT(def, 0x384) +
             DEFINT(def, 0x344) +
             DEFINT(def, 0x324) +
             DEFINT(def, 0x304) +
             DEFINT(def, 0x2e4) +
             DEFINT(def, 0x0) +
             DEFINT(def, 0x2c4) +
             DEFINT(def, 0x20) +
             DEFINT(def, 0x30) +
             DEFINT(def, 0x34) +
             DEFINT(def, 0x294) +
             DEFINT(def, 0x3c) +
             DEFINT(def, 0x290) +
             DEFINT(def, 0x4c) +
             DEFINT(def, 0x5c) +
             DEFINT(def, 0x6c) +
             DEFINT(def, 0x7c) +
             DEFINT(def, 0x8c) +
             DEFINT(def, 0x9c) +
             DEFINT(def, 0xac) +
             DEFINT(def, 0x104) +
             DEFINT(def, 0x110) +
             DEFINT(def, 0x124) +
             DEFINT(def, 0x134) +
             DEFINT(def, 0x140) +
             DEFINT(def, 0x184) +
             DEFINT(def, 0x180));
    }
    return sum;
}

// 0x467440: the update of an "ele0" object.
void Ele0Update(OBJECT *obj, int event, int arg)
{
    if (!g_Replay)
        obj->delay = 15;
    else
        obj->delay = 62;
}

// 0x467470: the update of an elevator ("ele1"): it moves by its speed
// and plays its sound when it starts.
// near: retail adds -0x400 (add, not sub) and keeps wantyaw in edi.
void Ele1Update(OBJECT *obj, int event, int arg)
{
    int d;

    d = (obj->speed << 10) - 0x400;
    *(PLACE *)&obj->aim = obj->place;
    obj->pos.z += d;
    obj->wantyaw += d;
    obj->motion[2] = d;
    obj->speed = 1;
    if (obj->wantyaw > 0)
        obj->speed = 0;
    if (obj->carrier && obj->carrier->carrier == obj) {
        obj->speed = 2;
        if (obj->wantyaw >= 0x80000)
            obj->speed = 1;
    }
    if (obj->speed != obj->lasty) {
        obj->lasty = obj->speed;
        if (obj->speed == 1)
            PlaySoundDelayed((void *)obj->def->sound, &obj->pos, obj);
        if (g_9f2194)
            ObjectAmbient(obj, 0, 0x10000);
    }
}

// 0x467540
void ListInit(LIST *list, int size)
{
    memset(list, 0, sizeof(LIST));
    list->size = size;
}

// 0x467560
void ListFree(LIST *list)
{
    LINK *next;

    while (list->head) {
        next = list->head->next;
        operator delete(list->head);
        list->head = next;
    }
    list->tail = 0;
    while (list->free) {
        next = list->free->next;
        operator delete(list->free);
        list->free = next;
    }
}

// 0x4675b0: a new link (from the free list) at the end of the list.
LINK *ListAdd(LIST *list)
{
    LINK *tail;
    LINK *l;

    tail = list->tail;
    if (list->free) {
        l = list->free;
        list->free = l->next;
    } else {
        l = (LINK *)operator new(list->size);
    }
    memset(l, 0, list->size);
    if (!tail) {
        list->head = l;
        list->tail = l;
        return l;
    }
    l->prev = tail;
    tail->next = l;
    list->tail = l;
    return l;
}

// 0x467620
int ListCount(LIST *list)
{
    LINK *l;
    int n;

    n = 0;
    for (l = list->head; l; l = l->next)
        n++;
    return n;
}

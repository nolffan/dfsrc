// weapon.cpp -- the weapon definitions (weapon.def, "weapon2:"): 60
// definitions of 0x338 bytes (g_WeaponDefs, 0xa05360), their parser, the
// models and the animation objects of a weapon, the kill zones of the
// claymores.
// Reconstructed for dfsrc from dfbhd.exe (0x4ca7c0..0x4cd9a0). The name
// of the file is ours. Todo: 0x4ca7c0, 0x4ca990, 0x4caa40, 0x4cac40,
// 0x4cacb0, 0x4cad00 and the functions from 0x4cadd0.

#include "object.h"
#include "action.h"

extern "C" {
void FreeModel(void *model, int all);                        // 0x414b80

int WeaponCount(void);
void FreeWeaponModels(void);
WEAPONDEF *WeaponDef(int i);
WEAPONDEF *FindWeaponDef(int id);
WEAPON *FindWeapon(WEAPONDEF *def, WEAPON *slots);
int WeaponItem(int i);
int WeaponDefIndex(WEAPONDEF *def);
}

extern char g_WeaponDefs[NUMWEAPONDEFS][WEAPONDEFSIZE];      // 0xa05360

// 0x4ca980
int WeaponCount(void)
{
    return 42;
}

// 0x4cab60: frees the models of the weapon definitions.
void FreeWeaponModels(void)
{
    int i;
    char *def;

    def = g_WeaponDefs[0];
    for (i = NUMWEAPONDEFS; i; i--, def += WEAPONDEFSIZE)
        if (WPNDEFMODEL(def))
            FreeModel(WPNDEFMODEL(def), 1);
}

// 0x4cab90: the definition i (1..59), if it is loaded.
WEAPONDEF *WeaponDef(int i)
{
    if (i <= 0)
        return 0;
    if (i != i % NUMWEAPONDEFS)
        return 0;
    if (!WPNDEFUSED(g_WeaponDefs[i]))
        return 0;
    return (WEAPONDEF *)g_WeaponDefs[i];
}

// 0x4cabe0: the loaded definition with the id id.
WEAPONDEF *FindWeaponDef(int id)
{
    char *def;
    int i;

    def = g_WeaponDefs[0];
    i = NUMWEAPONDEFS;
    while (!WPNDEFUSED(def) || WPNDEFID(def) != id) {
        i--;
        def += WEAPONDEFSIZE;
        if (i <= 0)
            return 0;
    }
    return (WEAPONDEF *)def;
}

// 0x4cac10: the weapon of slots that has the definition def.
WEAPON *FindWeapon(WEAPONDEF *def, WEAPON *slots)
{
    int i;

    for (i = 0; i < 250; i++)
        if (slots[i].def == def)
            return &slots[i];
    return 0;
}

// 0x4cad60: the ammunition of the definition i.
int WeaponItem(int i)
{
    if (i != i % NUMWEAPONDEFS)
        return 0;
    return ((WEAPONDEF *)g_WeaponDefs[i])->item;
}

// 0x4cad90: the index of def in g_WeaponDefs, or -1.
int WeaponDefIndex(WEAPONDEF *def)
{
    if (!def || (char *)def < g_WeaponDefs[0] || (char *)def > g_WeaponDefs[NUMWEAPONDEFS - 1])
        return -1;
    return (unsigned int)((char *)def - g_WeaponDefs[0]) / WEAPONDEFSIZE;
}

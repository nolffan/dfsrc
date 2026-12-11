/*
 * lod.c: the names of the control registers of the models (a copy of the
 * game's lod.cpp table and FindCtrlReg). dfbhdmed.exe 0x420cc0..0x420cff,
 * the table at 0x4a8cb8.
 */
#include <string.h>

// The control registers of the models, by name (0x20 bytes each).
char g_CtrlRegNames[][0x20] = {
	"LOD_FRAC", "LOD_FADE_IN", "LOD_FADE_OUT", "AUDIO_BEAT", "HUD_HEALTH",
	"HUD_MANA", "HUD_COMPASS", "WPN_TRIGGER", "WPN_HAMMER", "FLICKER", "SWING",
	"NVG_FLIP", "TALK", "DEATH", "ORG_GUNPITCH", "DOOR_00", "DOOR_01",
	"DOOR_02", "DOOR_03", "DOOR_04", "DOOR_05", "DOOR_06", "DOOR_07",
	"DOOR_08", "DOOR_09", "DOOR_10", "DOOR_11", "DOOR_12", "DOOR_13",
	"DOOR_14", "DOOR_15", "UPL_INTENSITY", "LIGHTSWITCH0", "LIGHTSWITCH1",
	"LIGHTSWITCH2", "LIGHTSWITCH3", "PARTICLE_ALPHA", "PARTICLE_RGB",
	"HELO_REAR_GEAR", "HELO_GEARDOORS", "HELO_GEAR", "HELO_GEARB",
	"HELO_BAYDOORS", "HELO_PCANOPY", "HELO_CPCANOPY", "HELO_ROTOR",
	"HELO_TAILROTOR", "HELO_PILOTYAW", "HELO_PILOTPITCH", "HELO_CPILOTYAW",
	"HELO_CPILOTPITCH", "HELO_GUNYAW", "HELO_GUNPITCH", "EWEAP_GUNYAW",
	"EWEAP_GUNPITCH", "WEAP_SPIN", "TRACER_SCALE", "TRACER_WIDTH",
	"VEHICLE_WHEELS", "VEHICLE_STEERING", "VEHICLE_GUNYAW", "VEHICLE_GUNPITCH",
	"OBJECT_DESTROY", "OBJECT_DESTROY01", "OBJECT_DESTROY02",
	"OBJECT_DESTROY03", "OBJECT_DESTROY04", "OBJECT_DESTROY05",
	"VEHICLE_SPECIAL1", "VEHICLE_SPECIAL2", "",
};                                                          // 0x4a8cb8

// 0x420cc0: the number of the register; 0 if there is none.
int FindCtrlReg(char *name)
{
	int i;

	for (i = 0; g_CtrlRegNames[i][0]; i++) {
		if (!_stricmp(name, g_CtrlRegNames[i]))
			return i;
	}
	return 0;
}

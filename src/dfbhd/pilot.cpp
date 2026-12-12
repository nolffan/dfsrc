// pilot.cpp -- the commands of the player: the table of the commands of
// the keyboard (their keys, mouse buttons and joystick axes), the queue of
// the commands of a frame, their record and replay files, the functions
// of the menu elements by their name.
// Reconstructed for dfsrc from dfbhd.exe (0x45f7e0..0x460550).

#include <stdio.h>
#include <string.h>
#include "pilot.h"

// The .bss 0x872158..0x87235c, after that of loadout.cpp (pilot.h: C
// linkage; overlay.cpp uses them).
extern "C" {
int g_CmdBuf[0x80];                                          // 0x872158
int g_NumHeldCmds;                                           // 0x872358
unsigned int g_AxisMask;                                     // 0x87235c
}
int g_CmdMode;                                               // 0x87a7c0
CMDQUEUE g_Cmds;                                             // 0x8733f8
CMDQUEUE g_Cmds2;                                            // 0x878810
FILE *g_CmdRecord;                                           // 0x87239c
FILE *g_CmdReplay;                                           // 0x8723a0
TEXTLOG g_TextLogs[4];                                       // 0x873800
int g_MouseCount[5][5];                                      // 0x879b54 (pilot.h: C linkage)
int g_NumActiveCmds;                                         // 0x879bb8 (player.cpp)
// The size is not known: the next address that the code uses is 0x87a6e8.
int g_JoyCmds[715];                                          // 0x879bbc (pilot.h: C linkage)

extern "C" {
void Nop44dbe0(void);                                        // 0x44dbe0 (one copy of many empty functions)
void TroopCommand(void);                                    // 0x489cc0 (player.cpp)
void TroopKeys(void);                                    // 0x48ad00 (player.cpp)
void CameraView(void);                                       // 0x4882a0 (waypoint.cpp)

// The key commands (.data 0x627bf0, 768 of 0x64 bytes): the command,
// its flags, its help page and order, its keys and mouse buttons, its
// English text and the key of its text. 139 are defined, the others are
// zero.
KEYCMD g_KeyCmdDefs[768] = {                                 // 0x627bf0
    { 0, {0}, 0x0, 0, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Null", "null" },
    { 164, {0}, 0x4200425, 1, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Look Pitch", "lookpitch" },
    { 265, {0}, 0x2425, 1, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Pitch", "pitch" },
    { 269, {0}, 0x425, 1, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Strafe", "strafe" },
    { 267, {0}, 0x1425, 1, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Rudder", "rudder" },
    { 267, {0}, 0x8425, 1, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Rudder", "rudder_alt" },
    { 268, {0}, 0x4425, 1, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Collective", "collective" },
    { 21, {0}, 0x5000000, 10, {0}, 10005, 27, 0, 0, {0}, 0, 0, 0, "!Escape", "escape" },
    { 401, {0}, 0x4000801, 3, {0}, 3001, 113, 0, 0, {0}, 0, 0, 0, "!1st Person View", "view1st" },
    { 402, {0}, 0x4000801, 3, {0}, 3002, 114, 0, 0, {0}, 0, 0, 0, "!Cockpit view", "viewcockpit" },
    { 403, {0}, 0x4000800, 3, {0}, 3003, 115, 0, 0, {0}, 0, 0, 0, "!Chase View", "viewchase" },
    { 420, {0}, 0x5800801, 10, {0}, 10008, 116, 0, 0, {0}, 0, 0, 0, "!Save Game", "SaveGame" },
    { 27, {0}, 0x4000a00, 4, {0}, 4004, 117, 0, 0, {0}, 0, 0, 0, "!Hud Detail", "huddetail" },
    { 32, {0}, 0x4000c01, 4, {0}, 4005, 118, 0, 0, {0}, 0, 0, 0, "!Next Waypoint", "NextWaypoint" },
    { 42, {0}, 0x4000801, 4, {0}, 4006, 119, 0, 0, {0}, 0, 0, 0, "!Next Flag", "nextflag" },
    { 43, {0}, 0x4000c01, 5, {0}, 5012, 120, 0, 0, {0}, 0, 0, 0, "!AudioEmote", "AudioEmote" },
    { 422, {0}, 0x4000800, 10, {0}, 10009, 121, 0, 0, {0}, 0, 0, 0, "!Show Score", "ShowScore" },
    { 2, {0}, 0x4000800, 10, {0}, 10010, 122, 0, 0, {0}, 0, 0, 0, "!Screen Shot", "PrintScreen" },
    { 41, {0}, 0x5000800, 5, {0}, 5001, 9, 0, 0, {0}, 0, 0, 0, "!Objectives", "Objectives" },
    { 63, {0}, 0x5000800, 5, {0}, 5002, 71, 0, 0, {0}, 0, 0, 0, "!Briefing", "Briefing" },
    { 34, {0}, 0x5000800, 10, {0}, 10001, 19, 0, 9, {0}, 0, 0, 0, "!Pause Game", "pause" },
    { 34, {0}, 0x5000800, 10, {0}, 10002, 220, 0, 0, {0}, 0, 0, 0, "!Pause Game2", "pause2" },
    { 201, {0}, 0x4000801, 2, {0}, 2001, 49, 0, 0, {0}, 0, 0, 0, "!Knife", "Knife" },
    { 202, {0}, 0x4000801, 2, {0}, 2002, 50, 0, 0, {0}, 0, 0, 0, "!Sidearm", "Secondary" },
    { 203, {0}, 0x4000801, 2, {0}, 2003, 51, 0, 0, {0}, 0, 0, 0, "!Primary", "Primary" },
    { 204, {0}, 0x4000801, 2, {0}, 2004, 52, 0, 0, {0}, 0, 0, 0, "!Flashbang", "Flashbang" },
    { 205, {0}, 0x4000801, 2, {0}, 2005, 53, 0, 0, {0}, 0, 0, 0, "!FragGrenade", "FragGrenade" },
    { 206, {0}, 0x4000801, 2, {0}, 2006, 54, 0, 0, {0}, 0, 0, 0, "!SmokeGrenade", "SmokeGrenade" },
    { 207, {0}, 0x4000801, 2, {0}, 2007, 55, 0, 0, {0}, 0, 0, 0, "!Accessory", "Accessory" },
    { 208, {0}, 0x4000801, 2, {0}, 2008, 56, 0, 0, {0}, 0, 0, 0, "!Detonator", "Detonator" },
    { 209, {0}, 0x4000801, 2, {0}, 2009, 57, 0, 0, {0}, 0, 0, 0, "!Medpack", "medpack" },
    { 219, {0}, 0x4000001, 2, {0}, 2025, 17, 0, 0, {0}, 0, 0, 0, "!ToSpecial", "ToSpecial" },
    { 220, {0}, 0x4800001, 2, {0}, 2026, 17, 0, 0, {0}, 0, 0, 0, "!FrmSpecial", "FrmSpecial" },
    { 217, {0}, 0x4000801, 2, {0}, 2022, 48, 0, 0, {0}, 0, 0, 0, "|Loadout Menu", "loadout_menu" },
    { 218, {0}, 0x6000801, 5, {0}, 5004, 8, 0, 0, {0}, 0, 0, 0, "!AutoTakedown", "AutoTakedown" },
    { 215, {0}, 0x4000c01, 2, {0}, 2021, 79, 0, 0, {0}, 0, 0, 0, "!Sights Dot Size", "dotsize" },
    { 361, {0}, 0x4000804, 4, {0}, 4003, 189, 0, 0, {0}, 0, 0, 0, "!Radar Zoom Out", "radarout" },
    { 360, {0}, 0x4000804, 4, {0}, 4002, 187, 0, 0, {0}, 0, 0, 0, "!Radar Zoom In", "radarin" },
    { 148, {0}, 0x4000c05, 1, {0}, 1009, 81, 0, 0, {0}, 0, 0, 0, "!Lean/Roll Left", "LeanRoll_left" },
    { 147, {0}, 0x4000c05, 1, {0}, 1010, 69, 0, 0, {0}, 0, 0, 0, "!Lean/Roll Right", "LeanRoll_right" },
    { 39, {0}, 0x5000800, 5, {0}, 5005, 85, 0, 0, {0}, 0, 0, 0, "!Recent Messages", "OldMessages" },
    { 101, {0}, 0x5000800, 5, {0}, 5006, 84, 0, 0, {0}, 0, 0, 0, "!Chat", "talk" },
    { 100, {0}, 0x5000800, 5, {0}, 5007, 89, 0, 0, {0}, 0, 0, 0, "!Team Chat", "stalk" },
    { 134, {0}, 0x1000000, 5, {0}, 5006, 0, 0, 0, {0}, 0, 0, 0, "!SYSOP", "sys" },
    { 166, {0}, 0x4100405, 1, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Absolute Turn Left", "turn_left_abs" },
    { 151, {0}, 0x4000c05, 1, {0}, 1002, 83, 0, 0, {0}, 0, 0, 0, "!Back", "move_back" },
    { 152, {0}, 0x4000c05, 1, {0}, 1001, 87, 0, 0, {0}, 0, 0, 0, "!Forward", "move_forward" },
    { 156, {0}, 0x4000c05, 1, {0}, 1003, 65, 0, 0, {0}, 0, 0, 0, "!StrafeLeft", "strafe_left" },
    { 157, {0}, 0x4000c05, 1, {0}, 1004, 68, 0, 0, {0}, 0, 0, 0, "!StrafeRight", "strafe_right" },
    { 151, {0}, 0x4000c05, 1, {0}, 1006, 40, 0, 0, {0}, 0, 0, 0, "!Back", "alt_move_back" },
    { 152, {0}, 0x4000c05, 1, {0}, 1005, 38, 0, 0, {0}, 0, 0, 0, "!Forward", "alt_move_forward" },
    { 425, {0}, 0x4000405, 1, {0}, 1022, 145, 0, 0, {0}, 0, 0, 0, "!Last_move", "Last_move" },
    { 154, {0}, 0x4000c05, 1, {0}, 1012, 190, 0, 0, {0}, 0, 0, 0, "!LookDown", "look_down" },
    { 155, {0}, 0x4000c05, 1, {0}, 1011, 80, 0, 0, {0}, 0, 0, 0, "!LookUp", "look_up" },
    { 156, {0}, 0x4000c05, 1, {0}, 1007, 37, 0, 0, {0}, 0, 0, 0, "!StrafeLeft", "strafe_left_alt" },
    { 157, {0}, 0x4000c05, 1, {0}, 1008, 39, 0, 0, {0}, 0, 0, 0, "!StrafeRight", "strafe_right_alt" },
    { 158, {0}, 0x4000c05, 1, {0}, 1013, 76, 0, 0, {0}, 0, 0, 0, "!TurnLeft", "turn_left" },
    { 159, {0}, 0x4000c05, 1, {0}, 1014, 186, 0, 0, {0}, 0, 0, 0, "!TurnRight", "turn_right" },
    { 211, {0}, 0x4000e01, 2, {0}, 2016, 219, 1024, 0, {0}, 0, 0, 0, "!Cycle Weapon Prev", "cycleweaponP" },
    { 211, {0}, 0x4000c01, 2, {0}, 2015, 221, 2048, 3, {0}, 0, 0, 0, "!Cycle Weapon Next", "cycleweaponN" },
    { 212, {0}, 0x4000601, 2, {0}, 0, 0, 2048, 0, {0}, 17, 0, 0, "!Decrement Scope Zero", "ScopeZeroDecMse" },
    { 212, {0}, 0x4000401, 2, {0}, 0, 0, 1024, 0, {0}, 17, 0, 0, "!Increment Scope Zero", "ScopeZeroIncMse" },
    { 212, {0}, 0x4000c01, 2, {0}, 2017, 222, 0, 0, {0}, 0, 0, 0, "!Increment Scope Zero", "ScopeZeroInc" },
    { 212, {0}, 0x4000e01, 2, {0}, 2018, 222, 0, 0, {0}, 0, 0, 0, "!Decrement Scope Zero", "ScopeZeroDec" },
    { 40, {0}, 0x4000c01, 5, {0}, 5011, 70, 0, 0, {0}, 0, 0, 0, "!Friendly Tags", "ShowFriendly" },
    { 102, {0}, 0x4000800, 5, {0}, 5008, 75, 0, 0, {0}, 0, 0, 0, "!PlayerList", "playerlist_alt" },
    { 6, {0}, 0x4000c01, 2, {0}, 2014, 191, 2, 0, {0}, 0, 0, 0, "!Toggle Scope", "scope" },
    { 149, {0}, 0x4000c01, 2, {0}, 2012, 13, 1, 1, {0}, 0, 0, 0, "!Fire Weapon", "attack_1" },
    { 150, {0}, 0x4400c01, 2, {0}, 2013, 0, 2, 2, {0}, 0, 0, 0, "!Fire Weapon 2", "attack_2" },
    { 176, {0}, 0x4800c01, 2, {0}, 2011, 16, 0, 0, {0}, 0, 0, 0, "!UseItem", "useitem" },
    { 171, {0}, 0x4000c01, 1, {0}, 1015, 90, 16, 0, {0}, 0, 0, 0, "!Prone", "Prone" },
    { 170, {0}, 0x4000c01, 1, {0}, 1016, 88, 0, 0, {0}, 0, 0, 0, "!Crouch", "Crouch" },
    { 173, {0}, 0x4000c01, 1, {0}, 1017, 67, 0, 0, {0}, 0, 0, 0, "!Stand", "Stand" },
    { 171, {0}, 0x4000c01, 1, {0}, 1018, 34, 0, 0, {0}, 0, 0, 0, "!Prone", "Prone_alt" },
    { 170, {0}, 0x4000c01, 1, {0}, 1019, 35, 0, 0, {0}, 0, 0, 0, "!Crouch", "Crouch_alt" },
    { 173, {0}, 0x4000c01, 1, {0}, 1020, 46, 0, 0, {0}, 0, 0, 0, "!Stand", "Stand_alt" },
    { 35, {0}, 0x4000801, 2, {0}, 2019, 66, 0, 0, {0}, 0, 0, 0, "!Binoculars", "binoculars" },
    { 51, {0}, 0x4000801, 2, {0}, 2020, 78, 0, 0, {0}, 0, 0, 0, "!Night Vision", "NVG" },
    { 210, {0}, 0x4000801, 2, {0}, 2010, 82, 0, 0, {0}, 0, 0, 0, "!Reload", "magazine" },
    { 38, {0}, 0x5000801, 4, {0}, 4001, 77, 0, 0, {0}, 0, 0, 0, "!Map", "map_toggle" },
    { 1, {0}, 0x5000800, 10, {0}, 10002, 192, 0, 0, {0}, 0, 0, 0, "!Command Promptx", "command" },
    { 9, {0}, 0x5000800, 10, {0}, 10003, 112, 0, 0, {0}, 0, 0, 0, "!Help Screen", "help" },
    { 234, {0}, 0x5000800, 10, {0}, 10004, 123, 0, 0, {0}, 0, 0, 0, "!Help Map Screen", "helpmap" },
    { 153, {0}, 0x4000c05, 1, {0}, 1021, 32, 0, 0, {0}, 0, 0, 0, "!Jump", "move_jump" },
    { 126, {0}, 0x4000000, 10, {0}, 10010, 34, 0, 0, {0}, 17, 0, 0, "!Repeat Command", "repeatcommand" },
    { 216, {0}, 0x4000040, 5, {0}, 5010, 57, 0, 0, {0}, 0, 0, 0, "!MedicRequest", "MedicReq" },
    { 57, {0}, 0x4000000, 6, {0}, 6002, 0, 0, 0, {0}, 0, 0, 0, "!Punt CRC", "PuntCRC" },
    { 58, {0}, 0x4000000, 6, {0}, 6003, 0, 0, 0, {0}, 0, 0, 0, "!Punt Log", "PuntLog" },
    { 59, {0}, 0x4000000, 10, {0}, 10011, 0, 0, 0, {0}, 0, 0, 0, "!Scope Scale", "scopescale" },
    { 44, {0}, 0x4000000, 6, {0}, 6001, 0, 0, 0, {0}, 0, 0, 0, "!Punt", "Punt" },
    { 45, {0}, 0x4000000, 6, {0}, 6004, 0, 0, 0, {0}, 0, 0, 0, "!Bozo", "Bozo" },
    { 46, {0}, 0x0, 0, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Null", "" },
    { 47, {0}, 0x4000000, 10, {0}, 10012, 0, 0, 0, {0}, 0, 0, 0, "!Verbose", "Verbose" },
    { 48, {0}, 0x4000000, 6, {0}, 6006, 0, 0, 0, {0}, 0, 0, 0, "!Save Scores", "savescores" },
    { 49, {0}, 0x4000000, 10, {0}, 10013, 0, 0, 0, {0}, 0, 0, 0, "!Dual CPU", "dualcpu" },
    { 3, {0}, 0x4000000, 10, {0}, 10014, 0, 0, 0, {0}, 0, 0, 0, "!Exit Mission", "exit" },
    { 4, {0}, 0x4000000, 10, {0}, 10007, 0, 0, 0, {0}, 0, 0, 0, "!Exit Game", "quit" },
    { 8, {0}, 0x0, 0, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Nodes", "nodes" },
    { 5, {0}, 0x0, 0, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Sky", "sky" },
    { 10, {0}, 0x4000000, 10, {0}, 10015, 0, 0, 0, {0}, 0, 0, 0, "!Flip Mouse", "flipmouse" },
    { 13, {0}, 0x4000000, 10, {0}, 10006, 0, 0, 0, {0}, 0, 0, 0, "!Restart Mission", "restart" },
    { 19, {0}, 0x4000000, 10, {0}, 10016, 0, 0, 0, {0}, 0, 0, 0, "!Lights", "lights" },
    { 20, {0}, 0x4000000, 10, {0}, 10017, 0, 0, 0, {0}, 0, 0, 0, "!Mouse Scale", "mousescale" },
    { 103, {0}, 0x4000000, 6, {0}, 6007, 0, 0, 0, {0}, 0, 0, 0, "!Net Delay", "netdelay" },
    { 104, {0}, 0x4000000, 6, {0}, 6008, 0, 0, 0, {0}, 0, 0, 0, "!Red Talk", "talkred" },
    { 105, {0}, 0x4000000, 6, {0}, 6009, 0, 0, 0, {0}, 0, 0, 0, "!Blue Talk", "talkblue" },
    { 106, {0}, 0x4000000, 6, {0}, 6010, 0, 0, 0, {0}, 0, 0, 0, "!Reset Game", "resetgames" },
    { 107, {0}, 0x4000000, 6, {0}, 6005, 0, 0, 0, {0}, 0, 0, 0, "!Ban", "Ban" },
    { 131, {0}, 0x0, 0, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Ghost", "Ghost" },
    { 129, {0}, 0x0, 0, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Poof", "Poof" },
    { 132, {0}, 0x0, 0, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Warp", "Warp" },
    { 133, {0}, 0x0, 0, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Warp", "Kill" },
    { 130, {0}, 0x0, 0, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!GPS", "GPS" },
    { 108, {0}, 0x4000000, 6, {0}, 6011, 0, 0, 0, {0}, 0, 0, 0, "!Last Game", "LastGame" },
    { 163, {0}, 0x0, 0, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Toggle Item", "toggle_item" },
    { 119, {0}, 0x4000000, 6, {0}, 6012, 0, 0, 0, {0}, 0, 0, 0, "!Lock Game", "lockgame" },
    { 12, {0}, 0x4000000, 10, {0}, 0, 36, 0, 0, {0}, 0, 0, 0, "!Server Screen", "server" },
    { 17, {0}, 0x4000000, 2, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Hide Gun", "showhud" },
    { 410, {0}, 0x4000805, 3, {0}, 3006, 100, 0, 0, {0}, 0, 0, 0, "!Left", "CameraLeft" },
    { 411, {0}, 0x4000805, 3, {0}, 3007, 102, 0, 0, {0}, 0, 0, 0, "!Right", "CameraRight" },
    { 412, {0}, 0x4000805, 3, {0}, 3004, 104, 0, 0, {0}, 0, 0, 0, "!Up", "CameraUp" },
    { 413, {0}, 0x4000805, 3, {0}, 3005, 98, 0, 0, {0}, 0, 0, 0, "!Down", "CameraDown" },
    { 416, {0}, 0x4000801, 3, {0}, 3010, 101, 0, 0, {0}, 0, 0, 0, "!Restore Camera", "CameraRestore" },
    { 414, {0}, 0x4000815, 3, {0}, 3008, 103, 0, 0, {0}, 0, 0, 0, "!Zoom In", "CameraZoomIn" },
    { 415, {0}, 0x4000815, 3, {0}, 3009, 105, 0, 0, {0}, 0, 0, 0, "!Zoom Out", "CameraZoomOut" },
    { 300, {0}, 0x4000801, 5, {0}, 5003, 20, 0, 0, {0}, 0, 0, 0, "!Teammate Commands Menu", "teammatemenu" },
    { 301, {0}, 0x4000001, 13, {0}, 70000, 49, 0, 0, {0}, 0, 0, 0, "!Wingman1", "wingman1" },
    { 302, {0}, 0x4000001, 13, {0}, 70010, 50, 0, 0, {0}, 0, 0, 0, "!Wingman2", "wingman2" },
    { 303, {0}, 0x4000001, 13, {0}, 70020, 51, 0, 0, {0}, 0, 0, 0, "!Wingman3", "wingman3" },
    { 304, {0}, 0x4000001, 13, {0}, 70030, 52, 0, 0, {0}, 0, 0, 0, "!Wingman4", "wingman4" },
    { 305, {0}, 0x4000001, 13, {0}, 70040, 53, 0, 0, {0}, 0, 0, 0, "!Wingman5", "wingman5" },
    { 306, {0}, 0x4000001, 13, {0}, 70050, 54, 0, 0, {0}, 0, 0, 0, "!Wingman6", "wingman6" },
    { 307, {0}, 0x4000001, 13, {0}, 70060, 55, 0, 0, {0}, 0, 0, 0, "!Wingman7", "wingman7" },
    { 308, {0}, 0x4000001, 13, {0}, 70070, 56, 0, 0, {0}, 0, 0, 0, "!Wingman8", "wingman8" },
    { 120, {0}, 0x10, 9, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!FragGrenade", "íòü" },
    { 121, {0}, 0x10, 9, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!SmokeGrenade", "þ<" },
    { 122, {0}, 0x10, 9, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Detonator", "ª(Ô‘" },
    { 123, {0}, 0x10, 9, {0}, 0, 0, 0, 0, {0}, 0, 0, 0, "!Medpack", "SG²C" },
    { 128, {0}, 0x4000800, 4, {0}, 4009, 72, 0, 0, {0}, 0, 0, 0, "!Hud On/Off", "hudonoff" },
};

// The default functions of the menu elements by their name (after those
// of the game, g_ElemFns of itemdefs.cpp).
ELEMFNS g_DefElemFns[2] = {                                  // 0x63a7f0
    { "null", { (void *)Nop44dbe0, (void *)Nop44dbe0, (void *)CameraView } },
    { "troop", { (void *)TroopCommand, (void *)TroopKeys, (void *)CameraView } },
};
int g_NumDefElemFns = sizeof(g_DefElemFns) / sizeof(g_DefElemFns[0]); // 0x63a818
}

// 0x45f7e0: the functions of a menu element by its name (the game's
// table, then the default one; else the first of the game's table).
void FindElemFns(char *name, char *elem)
{
    ELEMFNS *e;
    int n;

    e = g_ElemFns;
    for (n = g_NumElemFns; n > 0; e++, n--) {
        if (!_stricmp(e->name, name)) {
            ((void **)(elem + 0x148))[0] = e->fn[0];
            ((void **)(elem + 0x148))[1] = e->fn[1];
            ((void **)(elem + 0x148))[2] = e->fn[2];
            return;
        }
    }
    e = g_DefElemFns;
    for (n = g_NumDefElemFns; n > 0; e++, n--) {
        if (!_stricmp(e->name, name)) {
            ((void **)(elem + 0x148))[0] = e->fn[0];
            ((void **)(elem + 0x148))[1] = e->fn[1];
            ((void **)(elem + 0x148))[2] = e->fn[2];
            return;
        }
    }
    ((void **)(elem + 0x148))[0] = g_ElemFns[0].fn[0];
    ((void **)(elem + 0x148))[1] = g_ElemFns[0].fn[1];
    ((void **)(elem + 0x148))[2] = g_ElemFns[0].fn[2];
}

// 0x45f8b0
void SetCmdMode(int mode)
{
    g_CmdMode = mode;
}

// 0x45f8c0: adds a command to the queue of the frame (and to the record
// file).
void QueueCommand(int cmd, int target, int a, int b, int c)
{
    CMDREC rec;

    if (g_Cmds.count < 32
        && (g_CmdMode != 1 || !(g_KeyCmdDefs[cmd].flags & 0x1000000))
        && (!g_Multiplayer || !(g_KeyCmdDefs[cmd].flags & 0x2000000))) {
        if (!target)
            target = g_Frame;
        g_Cmds.cmds[g_Cmds.count].cmd = cmd;
        g_Cmds.cmds[g_Cmds.count].target = target;
        g_Cmds.cmds[g_Cmds.count].a = a;
        g_Cmds.cmds[g_Cmds.count].b = b;
        g_Cmds.cmds[g_Cmds.count].c = c;
        if (g_CmdRecord && cmd != 0x7f && cmd != 1) {
            rec.cmd = cmd;
            rec.target = target;
            rec.a = a;
            rec.b = b;
            rec.c = c;
            fwrite(&rec, sizeof(rec), 1, g_CmdRecord);
        }
        g_Cmds.count++;
    }
}

// 0x45f9c0
void QueueCommand2(int cmd, int target, int a, int b, int c)
{
    if (g_Cmds2.count < 32) {
        g_Cmds2.cmds[g_Cmds2.count].cmd = cmd;
        g_Cmds2.cmds[g_Cmds2.count].target = target;
        g_Cmds2.cmds[g_Cmds2.count].a = a;
        g_Cmds2.cmds[g_Cmds2.count].b = b;
        g_Cmds2.cmds[g_Cmds2.count].c = c;
        g_Cmds2.count++;
    }
}

// 0x45fa30: the command i from its mouse button.
int MouseCommand(int i, int target)
{
    int b;
    unsigned int bit;

    if (g_KeyCmdDefs[i].button) {
        b = g_KeyCmdDefs[i].button - 1;
        bit = 1 << (b & 31);
        if (g_JoyState.bits[b >> 5] & bit) {
            if (g_KeyCmdDefs[i].flags & 4) {
                QueueCommand(g_KeyCmdDefs[i].id, target, 0, g_MouseCount[b >> 5][b & 31], 0);
                return 1;
            }
            if (!(g_JoyState.bits[5 + (b >> 5)] & bit)) {
                g_JoyState.bits[5 + (b >> 5)] |= bit;
                QueueCommand(g_KeyCmdDefs[i].id, target, 0, 0, 0);
                return 1;
            }
        }
    }
    return 0;
}

// 0x45fae0: the command i from a joystick axis.
int JoyAxisCommand(int i, int target)
{
    unsigned int flags;

    flags = g_KeyCmdDefs[i].flags;
    if ((flags & 0x1000) && g_JoyState.axis[0]) {
        QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[0], 0, 0);
        return 1;
    }
    if ((flags & 0x2000) && g_JoyState.axis[1]) {
        if (g_InvertAxis1)
            QueueCommand(g_KeyCmdDefs[i].id, target, -g_JoyState.axis[1], 0, 0);
        else
            QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[1], 0, 0);
        return 1;
    }
    if ((flags & 0x4000) && g_JoyState.axis[2]) {
        if (g_InvertAxis2)
            QueueCommand(g_KeyCmdDefs[i].id, target, -g_JoyState.axis[2], 0, 0);
        else
            QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[2], 0, 0);
        return 1;
    }
    if ((flags & 0x8000) && g_JoyState.axis[3]) {
        if (g_InvertAxis3)
            QueueCommand(g_KeyCmdDefs[i].id, target, -g_JoyState.axis[3], 0, 0);
        else
            QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[3], 0, 0);
        return 1;
    }
    if ((flags & 0x10000) && g_JoyState.axis[4]) {
        QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[4], 0, 0);
        return 1;
    }
    if ((flags & 0x20000) && g_JoyState.axis[5]) {
        QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[5], 0, 0);
        return 1;
    }
    if ((flags & 0x40000) && g_JoyState.axis[6]) {
        QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[6], 0, 0);
        return 1;
    }
    if ((flags & 0x80000) && g_JoyState.axis[7]) {
        QueueCommand(g_KeyCmdDefs[i].id, target, g_JoyState.axis[7], 0, 0);
        return 1;
    }
    return 0;
}

// A command from a joystick axis (when its flags say so), else from its
// mouse button.
static inline int AxisOrMouse(int c, int target)
{
    if ((g_KeyCmdDefs[c].flags & g_AxisMask) && JoyAxisCommand(c, target))
        return 1;
    return MouseCommand(c, target);
}

// 0x45fbe0: the commands of the joystick.
// near: register allocation (esi and edi are exchanged: retail keeps c in
// edi and the offset of the command in esi). Tried: no k, k first, the
// order and the types of the locals, an early return, an AxisOrMouse
// with k.
void JoyCommands(int target)
{
    KEYCMD *k;
    int c;
    int b;
    int i;

    if (g_JoyOn) {
        joy_Update();
        for (i = 0; i < g_NumJoyCmds; i++) {
            c = g_JoyCmds[i];
            k = &g_KeyCmdDefs[c];
            if (k->key3 && g_KeyDown[k->key3]) {
                if (AxisOrMouse(c, target))
                    continue;
            }
            if (k->button2) {
                b = k->button2 - 1;
                if (g_JoyState.bits[b >> 5] & (1 << (b & 31))) {
                    if (AxisOrMouse(c, target))
                        continue;
                }
            }
            if (!k->key3 && !k->button2)
                AxisOrMouse(c, target);
        }
    }
}

// 0x45fd30: the commands of the keys that are held.
void HeldKeyCommands(int target)
{
    int key;
    int c;
    int i;

    for (i = 0; i < g_NumHeldCmds; i++) {
        c = g_HeldCmds[i];
        key = g_KeyCmdDefs[c].key;
        if (g_KeyDown[key] && (!(g_KeyCmdDefs[c].flags & 0x80) || g_KeyDown[0x12])
            && (!g_CmdFilter || g_KeyCmdDefs[c].type == g_CmdFilter)
            && ((g_KeyCmdDefs[c].type != 8 && g_KeyCmdDefs[c].type != 12)
                || g_KeyCmdDefs[c].type == g_CmdFilter))
            QueueCommand(g_KeyCmdDefs[c].id, target, 0, g_KeyTime[key] << 2, 0);
    }
}

// 0x9f20e4: the speed of the mouse (links.cpp; not defined yet).
extern int g_MouseSpeed;                                     // 0x9f20e4
extern int g_9f20dc;                                         // 0x9f20dc, the mouse is on
extern int g_9f20e0;                                         // 0x9f20e0, 0: invert the mouse
extern "C" int IsThirdPerson(void);                          // 0x52ce00 (shaders.cpp)
extern "C" int WeaponMode1(void);                            // 0x488d90 (player.cpp)
extern "C" int ClampZoom(void);                              // 0x488260 (waypoint.cpp)

// 0x45fdf0: the commands of the movement of the mouse: the held commands
// of flag 0x200000 get the movement (x with flag 0x100000, else y), those
// of flag 0x100000 get x; a command must have its key (key3) or mouse
// button (key4) down, or none of them. Then the commands of the mouse
// buttons (key2) of the held commands. The zoom of the weapon divides the
// speed. near: our build pushes the two zeros of the calls of the first
// loop before the test of the flag 0x100000 (retail after it), and places
// the loop exits in the other order. Retail puts the calls with x of the
// first loop after the second loop. Tried: one if with "||" for the three
// tests in each loop (51 bytes shorter: worse).
extern "C" void MouseCommands(int target)
{
    int dx, dy;
    int speed;
    int x;
    int i, c;
    unsigned int flags;
    short k, m;

    if (g_ShowMap || !g_f65504 || !g_AppActive || !g_9f20dc)
        return;
    dx = g_Mouse.dx;
    dy = g_Mouse.dy;
    if (!g_9f20e0)
        dy = -dy;
    speed = g_MouseSpeed << 11;
    if (IsThirdPerson() && WeaponMode1() && !g_PlayerState.unknown220)
        speed /= ClampZoom();
    x = FixedMul(speed, dx);
    dy = FixedMul(speed, dy);
    if (x | dy) {
        for (i = 0; i < g_NumHeldCmds; i++) {
            c = g_HeldCmds[i];
            if (g_CmdFilter && g_KeyCmdDefs[c].type != g_CmdFilter)
                continue;
            if ((g_KeyCmdDefs[c].type == 8 || g_KeyCmdDefs[c].type == 12)
                && g_KeyCmdDefs[c].type != g_CmdFilter)
                continue;
            flags = g_KeyCmdDefs[c].flags;
            if (!(flags & 0x200000))
                continue;
            k = g_KeyCmdDefs[c].key3;
            if (k && g_KeyDown[k]) {
                if (!(flags & 0x100000))
                    QueueCommand(g_KeyCmdDefs[c].id, target, dy, 0, 0);
                else
                    QueueCommand(g_KeyCmdDefs[c].id, target, x, 0, 0);
                break;
            }
            m = g_KeyCmdDefs[c].key4;
            if (m && (g_JoyButtons & m)) {
                if (!(flags & 0x100000))
                    QueueCommand(g_KeyCmdDefs[c].id, target, dy, 0, 0);
                else
                    QueueCommand(g_KeyCmdDefs[c].id, target, x, 0, 0);
                break;
            }
            if (!k && !m) {
                if (!(flags & 0x100000))
                    QueueCommand(g_KeyCmdDefs[c].id, target, dy, 0, 0);
                else
                    QueueCommand(g_KeyCmdDefs[c].id, target, x, 0, 0);
                break;
            }
        }
        for (i = 0; i < g_NumHeldCmds; i++) {
            c = g_HeldCmds[i];
            if (g_CmdFilter && g_KeyCmdDefs[c].type != g_CmdFilter)
                continue;
            if ((g_KeyCmdDefs[c].type == 8 || g_KeyCmdDefs[c].type == 12)
                && g_KeyCmdDefs[c].type != g_CmdFilter)
                continue;
            if (!(g_KeyCmdDefs[c].flags & 0x100000))
                continue;
            k = g_KeyCmdDefs[c].key3;
            if (k && g_KeyDown[k]) {
                QueueCommand(g_KeyCmdDefs[c].id, target, x, 0, 0);
                break;
            }
            m = g_KeyCmdDefs[c].key4;
            if (m && (g_JoyButtons & m)) {
                QueueCommand(g_KeyCmdDefs[c].id, target, x, 0, 0);
                break;
            }
            if (!k && !m) {
                QueueCommand(g_KeyCmdDefs[c].id, target, x, 0, 0);
                break;
            }
        }
    }
    for (i = 0; i < g_NumHeldCmds; i++) {
        c = g_HeldCmds[i];
        if (g_CmdFilter && g_KeyCmdDefs[c].type != g_CmdFilter)
            continue;
        if ((g_KeyCmdDefs[c].type == 8 || g_KeyCmdDefs[c].type == 12)
            && g_KeyCmdDefs[c].type != g_CmdFilter)
            continue;
        if (!(g_KeyCmdDefs[c].key2 & g_JoyButtons))
            continue;
        k = g_KeyCmdDefs[c].key3;
        if (k && g_KeyDown[k]) {
            QueueCommand(g_KeyCmdDefs[c].id, target, 0, 0, 0);
            continue;
        }
        m = g_KeyCmdDefs[c].key4;
        if (m && (g_JoyButtons & m)) {
            QueueCommand(g_KeyCmdDefs[c].id, target, 0, 0, 0);
            continue;
        }
        if (!k && !m)
            QueueCommand(g_KeyCmdDefs[c].id, target, 0, 0, 0);
    }
}

// 0x4601b0
void ClearTextLogs(void)
{
    memset(g_TextLogs[0].lines, 0, sizeof(g_TextLogs[0].lines));
    g_TextLogs[0].count = 0;
    memset(g_TextLogs[1].lines, 0, sizeof(g_TextLogs[1].lines));
    g_TextLogs[1].count = 0;
    memset(g_TextLogs[2].lines, 0, sizeof(g_TextLogs[2].lines));
    g_TextLogs[2].count = 0;
    memset(g_TextLogs[3].lines, 0, sizeof(g_TextLogs[3].lines));
    g_TextLogs[3].count = 0;
}

// 0x460200
void StopReplay(void)
{
    if (g_CmdReplay) {
        fclose(g_CmdReplay);
        g_CmdReplay = 0;
        g_GameState = 2;
    }
    g_95b9e4 = 0;
}

// 0x460240
void StopRecord(void)
{
    if (g_CmdRecord) {
        fclose(g_CmdRecord);
        g_CmdRecord = 0;
    }
}

// client.h's message buffer (client.h and menu.h do not go together).
struct MSGBUF {
    char data[0x400];
    int len;                                    // +0x400
};
// server.h's server (its first fields).
struct SVRPLAYER;
struct SERVER {
    int count;                                  // +0x00
    SVRPLAYER *players;                         // +0x04
};

extern MSGBUF g_Msg;                                         // 0x71e0b8 (clientmsg.cpp)
extern SERVER *g_Server;                                     // 0x9ed600 (server.cpp)
extern int g_9f2194;                                         // 0x9f2194 (links.cpp)
extern int g_IsHost;                                         // 0x9f2190
extern int g_Frame;                                          // 0x9f374c

extern "C" {
void WriteKeyList(void);                                     // 0x4e43d0 (keyremap.cpp)
void DumpItems(char *map);                                   // 0x415bc0 (items.cpp)
int BuildText(char *buf, int size, char *s);                 // 0x4234a0 (clientmsg.cpp)
int ClientCommand(char *text);                               // 0x427100 (clientcmd.cpp)
int ServerCommand(SVRPLAYER *pl, char *msg);                 // 0x4a0670 (server.cpp)
TOKENS Tokenize(char *line);                                 // 0x4c64e0 (tokfile.cpp)
int SendKeyCommand(char *text);                              // 0x425f40 (client.cpp)
unsigned int Crc32(char *p, int n);                          // 0x4c6010 (tokfile.cpp)
}

static int StartsWith(char *text, char *key);

// 0x460260: a command that the player types: SAVEKEYS, SAVENFO, STAT
// (to the server), a command of the client or of the server, else the
// name of a key command (or its CRC) and up to three numbers.
// near: in the three inlined StartsWith, our build tests the first
// character of the literal before the loop (retail tests it in the loop),
// and retail keeps the difference of the pointers in the frame.
extern "C" void TypedCommand(char *text)
{
    TOKENS t;
    char hex[0x20];
    unsigned int crc;
    int i;

    if (StartsWith(text, "SAVEKEYS")) {
        WriteKeyList();
        return;
    }
    if (StartsWith(text, "SAVENFO")) {
        DumpItems("debug.nfo");
        return;
    }
    if (StartsWith(text, "STAT")) {
        g_Msg.len = BuildText(g_Msg.data, 0x400, text + 4);
        NetSend(30, 1, -1, g_Msg.data, g_Msg.len);
        return;
    }
    if (g_9f2194) {
        if (ClientCommand(text))
            return;
    } else if (g_IsHost && g_Server && g_Server->players) {
        if (ServerCommand(g_Server->players, text))
            return;
    }
    t = Tokenize(text);
    if (!t.count)
        return;
    if (SendKeyCommand(text))
        return;
    for (i = 0; i < 768; i++) {
        if (!_stricmp(t.token[0], g_KeyCmdDefs[i].name))
            break;
    }
    if (i >= 768) {
        crc = Crc32(t.token[0], strlen(t.token[0]));
        sprintf(hex, "%8x", crc);
        for (i = 0; i < 768; i++) {
            if (*(unsigned int *)g_KeyCmdDefs[i].name == crc)
                break;
        }
        if (i >= 768)
            return;
    }
    if (t.count == 1)
        QueueCommand(i, g_Frame, 0, 0, 0);
    else if (t.count == 2)
        QueueCommand(i, g_Frame, atoi(t.token[1]), 0, 0);
    else if (t.count == 3)
        QueueCommand(i, g_Frame, atoi(t.token[1]), atoi(t.token[2]), 0);
    else if (t.count == 4)
        QueueCommand(i, g_Frame, atoi(t.token[1]), atoi(t.token[2]), atoi(t.token[3]));
}

// 1 if text starts with key (the case is not compared).
static int StartsWith(char *text, char *key)
{
    if (text && key) {
        if (*text) {
            do {
                if (!*key || toupper(*text) != toupper(*key))
                    break;
                text++;
                key++;
            } while (*text);
        }
        if (!*key)
            return 1;
    }
    return 0;
}

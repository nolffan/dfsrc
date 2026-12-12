# The tour: retail, legacy and modern in many missions

This file tells how to start any mission of the single player game, and
gives the results of a comparison of the three executables in nine
missions:

* **retail**: the retail `dfbhd.exe` (`build/retail-run.sh retail`).
* **legacy**: our link of the scored build
  (`src/built/Release/dfbhd-link/dfbhd.exe`, `build/retail-run.sh ours`).
* **modern**: `make modern` (`out/dfbhd-modern/`,
  `build/run.sh out/dfbhd-modern`).

## How to open all missions

In retail, the missions of a campaign open one by one. The game has a
cheat pilot: `ListCampaignMissions` (0x4e08d0) opens each mission of
`MisList.txt` for the pilot whose name is the text `Menu/CS_SUPERFUZZY`
of `game.bin`. In the US release this name is **Vendela**. This works
for retail, legacy and modern, and for the missions of *Team Sabre*.

`build/cmp/unlock.py <dfvplr.sav>` writes the name "Vendela" into the
first pilot of `dfvplr.sav`. It also sets the flag `PLAYER+0x3544` to 1.
Without this flag, `initnewgame` (0x4e1220) sees that all campaigns are
open for the first time, and shows the credits and the movie of the end
(this is why the earlier tries showed the credits).

Then all 27 missions are in the list INSTANT ACTION of the screen Single
Player, in this sequence: the 11 missions of *Team Sabre*, then the 16
missions of *Black Hawk Down* (line 0 is "Drug Smuggling Harbor", line 11
is "Marka Breakdown"). The arrow under the list moves the list by one
line. A player can also type the name "Vendela" in Player Info.

Procedure:

1. Run the game one time. The game writes `dfvplr.sav` (for retail and
   legacy: `out/run/game/`; for modern: `out/dfbhd-modern/`).
2. Run `build/cmp/unlock.py` on that file.
3. Run a steps file of the tour: `RUN_STEPS=build/run-steps/tour-<mission>.txt`.

## The steps files

`build/run-steps/tour-<mission>.txt` starts one mission from the list
INSTANT ACTION and takes these pictures:

| Picture | When |
|---|---|
| `mission`, `loadout`, `load1`, `brief` | the menus, the load and the briefing |
| `game1` | 15 s after the start of the mission |
| `game2` | 30 s |
| `game3` | 60 s |
| `game4` | 70 s, after one turn to the right (`move 300 0`) |

The player does not move. In some missions the player is in a vehicle
that moves (Marka Breakdown, Gasoline Alley, River Raid): then the
pictures show the same place, but not at the same time to the frame.
The time of the load is not the same in each run. Thus compare the
pictures of the game by eye and with `build/cmp/grid.py`, not pixel by
pixel. The pictures of the menus must be identical.

## The missions

| Mission | Steps file | Place, time |
|---|---|---|
| Marka Breakdown | `tour-marka.txt` | desert, day; on a Humvee (.50 cal) |
| Bandit's Crossing | `tour-bandit.txt` | river, dusk; on a boat |
| River Raid | `tour-river.txt` | desert, morning; in a helicopter |
| Gasoline Alley | `tour-gasoline.txt` | town, evening; on a Humvee |
| Radio Aidid | `tour-radio.txt` | city, night |
| Irene | `tour-irene.txt` | city, day; Black Hawks |
| Jungle Airfield Takedown | `tour-jungle.txt` | *Team Sabre*: jungle, dawn, fog |
| Doroud Oil Drilling Platform | `tour-doroud.txt` | *Team Sabre*: sea, night |
| Rebel Mountain Stronghold | `tour-rebel.txt` | *Team Sabre*: mountains, day |

## The results

All runs end with "still running": no build crashes or hangs in these
missions. The Wine logs of the three builds have the same errors (only
the known `resource_unload` lines of Direct3D).

The numbers are the largest difference of mean brightness of a cell of
`build/cmp/grid.py` (8 x 6 cells, 0..255), against retail, for the
pictures `game1`, `game2`, `game3` and `game4`. The pictures of the menus
(`mission`, `loadout`) are identical in all runs. In the briefing the
button "Continue" blinks, thus `brief` can be 2.

| Mission | Legacy | Modern | Notes |
|---|---|---|---|
| Marka Breakdown | 14 34 17 97 | 8 10 12 60 | The Humvee drives: the same views, other times. Houses (470,90,800,300 of `game2`): retail 119/114/103, legacy 121/116/105, modern 120/114/103. |
| Bandit's Crossing | 2 2 13 1 | 2 2 0 0 | The same pictures. `game3`: a yellow mark of the radar blinks. |
| River Raid | 1 26 32 18 | 1 13 18 19 | In a flying helicopter: the view turns with it. |
| Gasoline Alley | 2 21 3 10 | 2 19 4 10 | The truck in front moves. |
| Radio Aidid | 2 2 2 1 | 2 2 2 1 | Night vision: the same pictures (the noise of the goggles). |
| Irene | 4 6 5 1 | 5 5 5 1 | The same pictures. |
| Jungle Airfield Takedown | 2 3 1 9 | 17 16 32 14 | In a flying helicopter. Modern is some frames before the others (a shorter load). |
| Doroud Oil Drilling Platform | 0 0 0 1 | 1 1 1 1 | The same pictures. |
| Rebel Mountain Stronghold | 4 2 9 30 | 6 1 9 70 | In a helicopter, in a fight: the flashes of the guns and the marks of the radar come at other times. |

The text of the messages ("An objective has been added." and the
directive) at `game1` has the same count of white pixels in the three
builds, in all nine missions.

Before the fixes below, the tour showed two differences in all missions,
in legacy and in modern: no message of the game on the screen, and no
mark of the hits on the radar.

## The fixes

The tour found these errors of the decompilation. All are in the shared
source; `make link` and `make progress` pass.

* **The marks of the hits on the radar** (`hud.cpp`). Retail draws a
  red or yellow sector on the radar when a round hits the player or
  passes near the player (`DrawHitSectors`, 0x5035f0). Our source had
  `g_HitMat` as a global of its own that no function set, thus
  `DrawHitSectors` stopped at its first test. Retail reads 0xbf6b84, the
  material of `g_DamageTex` (dmgslice.tga). Evidence: the yellow sectors
  of Gasoline Alley, Bandit's Crossing and Marka Breakdown were in retail
  only. A debug build with logs showed that `RoundPassBy` calls
  `AddHudHit` correctly. Now `g_HitMat` is a macro to `g_DamageTex.mat`.
* **The messages of the game** (`hudmisc.cpp`). The two lists of
  `DrawFadeLines` (0x50ace0), "An objective has been added." and the
  directives, are the logs 2 and 3 of `g_TextLogs` (pilot.cpp), one line
  before each log: 0x875f88 and 0x87738c. Our source had two arrays of
  their own that no function wrote. Evidence: at 15 s in each mission,
  retail showed the messages and legacy and modern did not. After the
  fix, the message of Bandit's Crossing has the same pixels as retail.
* **The script of the mission** (`script.cpp`). `ScriptInit` (0x496b20)
  loads `game.wac`, then the `.wac` file of the mission. It must use
  the name of the mission file (0x9f1f62, `g_9f1f62`). Our source used
  `g_MissionName` of `scores.cpp` (0xd0c650, the title of the mission),
  thus `SPBHD_xx.wac` was not found. `build/dataextent.py` now reports
  this class of error (`SPLIT`).
* **The player list of the command map** (`cmap.cpp`): 24 lines, not 32
  (`SPLIT`: retail's loop ends at `g_PlayerLines[24]`).
* **`g_EditorFlags`** (`cinema.cpp`): the table of retail (Show_Ticks,
  Use_System_Events). The link had a stub of zeros.

Two new checks are in `make progress`:

* `build/dataextent.py`, `SPLIT`: one symbol of ours that the identical
  functions use for two retail objects.
* `build/addrdups.py`: two definitions in the source with the same
  retail address (as `g_HitMat`).

## Open differences

No difference of the rendering stays open in the nine missions. These
differences stay, and they are not errors of the decompilation:

* **Timing.** In vehicles (Marka Breakdown, River Raid, Jungle Airfield
  Takedown, Rebel Mountain Stronghold) the view moves. A small change of
  the load time moves the picture: the grid numbers are large, but the
  pictures show the same objects, light, fog and sky. In Jungle Airfield
  Takedown, modern is some frames before retail; the sky of modern
  `game1` agrees with the sky of retail `game3`.
* **Flashes and marks of hits.** In Rebel Mountain Stronghold, `game4` of
  retail and legacy shows the flash of a gun, and modern does not. A test
  with one picture each second (40 pictures) gave the same count of
  bright pixels in retail and modern at each second. Thus the flash is
  present in modern, at another time.
* **The button "Continue"** of the briefing blinks. The `brief` picture
  can be different by 2.
* **The worklist of `out/progress/nearcheck.csv`.** It gives the
  operands of the near functions that are different from retail. Most
  are differences of the order of the registers or loads. Another agent
  examines the near functions; the tour did not find an effect of them
  on the screen.

The tour does not examine these items: the multiplayer, the cinematics
in the missions, the end of the missions, and the sound.

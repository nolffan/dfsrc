# dfbhd.exe: notes for the modern build

This file records retail behaviour that is not a bug, but that the modern
build of the game must examine. Each item gives what the retail code does
and the address of the function. The modern build can keep, change or
remove the behaviour; record the decision here.

## To review for the modern build

* Clears and copies of blocks of separate globals. These functions clear
  or copy one block that starts at the first global of a group:
  * `InitClient` 0x4258d0: 0x71f4b8, 0xa7d94 bytes (done).
  * `InitHud` 0x500bd0: 0xbf0058, 0x22c bytes (done: see "Decisions").
  * `WinMain` 0x569e60: 0xf654e0, 0xbc bytes, and 0xf655a0, 0x28 bytes.
  * `MakeGameStats` 0x4a3960: 0x9f72e0, 0x2bb8 bytes.
  * `InitGSys` 0x4f90c0: 0xb7fe60, 0x8b8 bytes (done).
  * `ClearItems` 0x414c30: 0x714410, 0x1000 bytes (done).
  * `LodStorageStream::LodStorageStream` 0x538990: 0xe5d750, 0x201c bytes.
  * `StartMission` 0x4b9460: 0x9f52a0, 0x18 bytes (done).
  * `ApplyGameOptions` 0x4daf30: a copy to 0x9f20b4, 0xa dwords (done).

  In retail each block is one object. In our source the block is a
  group of separate globals, so the clear or copy is correct only when
  our link puts the globals in retail's order. The modern build must make
  each group one structure. `ext/tools/structscan.py` lists them
  (`out/gen/structscan-dfbhd.txt`).

## Decisions

* No CD check (`main.cpp`, `CheckCD` 0x4699d0 and `GameStart`). Retail
  reads the drive letter of the disc from `assets.cd` into `g_GameDir`.
  `CheckCD` then sets `g_HaveCD` only when `dfbhd\dfbhdi.BIK` on that
  drive has 300000000 bytes or more and the volume is a CDFS volume with
  the name DFBHD. On the disc the file has 30888360 bytes. Thus the
  directory of the disc must give a false size, as a protection from
  copies. Without `g_HaveCD` the main menu makes Single Player and
  Multiplayer grey. The modern build sets `g_HaveCD` to 1, and
  `g_GameDir` to `.`: the game reads the files of the disc (the movies)
  from `dfbhd\` in its own directory. `build/variant.sh` puts them there.
* The block of the HUD globals, 0xbf0058..0xbf0284 (`hudblock.h`).
  `InitHud` and `Unknown501fc0` clear 0x22c bytes from `g_bf0058`, and
  `Hook467970` fills fields of the block by their offsets. In our link
  `g_bf0058` has 0x14 bytes: the clear set `g_MapObj` to 0 and wrote
  over the table of the HUD hits, and `UpdateHudHits` failed in the first
  frame of a mission. The modern build gives `g_bf0058` the 0x22c bytes,
  and each name of the block is a field at its retail offset.
* The other blocks of globals (`dfsrc_blocks.h`, `src/dfbhd/blocks.c`,
  `build/blocks.py`): `InitClient`, `ClearItems`, `StartMission`,
  `InitGSys` and `ApplyGameOptions`. The modern build clears (or copies
  into) each member of the block, at our address, in place of one
  memset (or copy) from the first member. After the link,
  `build/blocks.py` writes the table of the members into the exe; it finds
  them from the retail address in the comment of each definition.
  `build/blocks.py <exe> --list` shows the table. Before, the memset of
  `InitClient` cleared 0xa7d94 bytes after our `g_ClientDone`, over the
  globals of other modules.
* `g_NwGate` (0x9ddb10, `novaworld.cpp`) is one structure of 0x194
  bytes, as in retail. `g_StatusLobby`, `g_StatusPort`, `g_StatusLabel`
  and `g_StatusAddr` (0x9ddc10..0x9ddca0) are its fields at
  +0x100..+0x190 (`src/dfsrc/dfsrc_net.h`). Before, our source declared
  them as separate globals, and a NovaWorld server sent its reports to the
  address 0. The scored build keeps the separate globals.
* No reserved slot (`netsock_HandleJoin` 0x5befe0, `netsock_ReuseConn`
  0x5bef00). Retail gives the slot 1 of a full server to a join request
  from 65.211.238.x with the port 0xdead (NovaLogic's network), and
  disconnects the client that had it. That network is not NovaLogic's
  now. The modern build refuses that request as "full".
* The network settings are in `network.cfg` in the game directory
  (`netcfg.cpp`; `docs/MULTIPLAYER.md`): a master server, servers for a
  direct IP search, the NovaWorld gate. The search for "LAN IP" games also
  asks these servers. A "LAN IP" server reports to the master server
  (`ServerReport` 0x4ad230) and answers its echo request (the NAT help).
  `tools/dfmaster.py` is the master server. `network.cfg` replaces the
  gate of `_devnova.txt`.

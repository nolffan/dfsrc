# dfbhd.exe: notes for the modern build

This file records retail behaviour that is not a bug, but that the modern
build of the game must examine. Each item gives what the retail code does
and the address of the function. The modern build can keep, change or
remove the behaviour; record the decision here.

## To review for the modern build

* The server always gives a slot to one address (`netsock.cpp`,
  `netsock_HandleJoin` 0x5befe0 and `netsock_ReuseConn` 0x5bef00): when
  the server is full, a join request from the address 65.211.238.x with
  the port 0xdead gets the slot 1, and the client that had the slot 1 is
  disconnected.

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
* The blocks of globals (`src/dfbhd/gblocks.h`). In retail some groups
  of globals are one object: a function clears the group, or copies into
  it, from its first address. Before, our source declared each member as
  a separate global. Thus the clear or the copy wrote over the globals of
  other modules in our link: for example, the memset of `InitClient`
  cleared 0xa7d94 bytes after our `g_ClientDone`. Now each group is one
  object in the source, in all builds, and the old names are macros to
  its fields (the scored code does not change):

  | Block | Bytes | The function | Header |
  |---|--:|---|---|
  | 0x71f4b8 `g_ClientBlock` | 0xa7d94 | `InitClient` 0x4258d0 | `blk_client.h` |
  | 0x714410 `g_ItemBlock` | 0x1000 | `ClearItems` 0x414c30 | `blk_items.h` |
  | 0x9f52a0 `g_Sums` | 0x18 | `StartMission` 0x4b9460 | `blk_sums.h` |
  | 0x9f20b4 `g_Details` | 0x28 | `ApplyGameOptions` 0x4daf30 (a copy) | `blk_detail.h` |
  | 0xb7fe60 `g_Unknownb7fe60` | 0x8b8 | `InitGSys` 0x4f90c0 | `blk_gsys.h` |
  | 0x9f3660 `g_TextColors` | 0x28 | a table: `StartMission`, `overlay.cpp` | `blk_colors.h` |
  | 0x9ddb10 `g_NwGate` | 0x194 | `NwGateLogin` 0x485640 | `blk_nwgate.h` |
  | 0xbf0058 `g_bf0058` | 0x22c | `InitHud` 0x500bd0, `Hook467970` | `hudblock.h` |

  These were one structure before: 0x96c290 `g_PlayerState` (0xe48),
  0x9f72e0 `g_GameStats` (0x2bb8, `MakeGameStats`), 0xa11730 `g_Credits`
  (0x24), 0xf64ec0 `g_Keys` (0x610), 0xf654e0 `g_Sys` (0xbc, `WinMain`)
  and 0xf655a0 `g_Timer` (0x28, `WinMain`). `structscan.py` also gives
  0xe5d750 (0x201c bytes, `LodStorageStream::LodStorageStream` 0x538990):
  this is not a block. The constructor clears its own object
  (`memset(this, 0, sizeof(*this))`), and the scan takes the address in
  `ecx` from the function before it.

# pack.exe

NovaLogic's PFF packer ("PACK Resource Management Utility", version
3.0.55, 22 August 2003), one of the Team Sabre mod tools. It adds files to
a `.pff` file, removes them, merges two `.pff` files and optimizes one.

* `util.cpp` -- the first of the two C++ files of the Rich header: the
  CRC-32, the entry lists, the file functions, the messages, the log, the
  `pack.cd` record (`LogRun`), `packform.lst` (`StampFiles`) and the empty
  `Usage`.
* `pack.cpp` -- the second file: the arguments, `main`, and the PFF file
  (its header, its entry table and trailer, and the copy of the data).
* `pack.h` -- the structures, the switches and the prototypes.
* `pack.dsp`, `pack.dsw` -- the project (Win32 Console Application,
  Release).

The compiler is Visual C++ .NET 2002 (`ext/toolchains/msvc-7.00-9466`,
cl 13.00.9466, link 7.00.9466) with `/ML /O2 /Ob1`: the single-thread
static C runtime (`libc.lib`). With `/O2` alone, the compiler puts small
functions inline that the retail code calls. The functions are in the
retail order.

`Usage` is empty, but `Init` calls it. The compiler removes a call to an
empty function of the same file, thus `Usage` is the last function of
`util.cpp` and `Init` is in `pack.cpp`. This sets where the two files
divide.

## The PFF file

* A 20-byte header (`PFFHeader`): the header size, the signature
  `PFF3`, the entry count, the entry size (36) and the offset of the
  entry table.
* The data of each entry.
* The entry table: one 36-byte `PFFEntry` for each entry (the state, the
  offset, the size, the time, the name in 16 characters, the CRC). The
  state 1 is dead space: the data of a removed file. A new file goes in
  the first dead space that is large enough.
* A 12-byte trailer (`PFFTrailer`): the IPv4 address of the computer
  that wrote the file, a second address that is set only when the first
  is in 65.211.238.x, and the tag `KING`.

## The switches

`/OPT` (or `/COMPACT`) optimizes, `/M` merges, `/MC` merges and cleans,
`/WORK` writes `update.lst`, `/BATCH` writes `update.bat`, `/DUMP` lists
the entry table, `/ENCODE` encodes the data (an XOR with a rotating key),
`/FORCE` forces. No switch sets the log (bit 0x10000).

## Open work

* `CrcUpdate`, `BuildMergeQueue`, `LogRun`, `GetLocalAddress`,
  `Optimize` and `WriteEntries` are near: the register allocation or the
  stack frame is different. `GetLocalAddress` has 12 more bytes of stack
  in the retail code than the variables that it uses.

The retail bugs are in `docs/RETAIL_BUGS.md`.

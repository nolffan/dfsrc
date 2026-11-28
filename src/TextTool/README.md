# TextTool.exe

NovaLogic's text resource tool ("Text Tool" 1.10.22), one of the Team
Sabre mod tools (`modtools/TextTool.exe` of the install). It edits the
game's text: records in groups, each with an ID, a text and a position.

* `texttool.c`, `texttool.h` -- the program (Visual C++ 6.0 SP5, `/ML
  /O2`, the single-thread static C runtime). The retail image has seven
  C objects of cl 12.00.8966 (its Rich header); this source is one file.
  The functions are in the retail order.
* `TextTool.rc`, `res/texttool.ico` -- the resources (`ext/tools/rsrc2rc.py`,
  then `WS_TABSTOP` put back on each `COMBOBOX`). All 8 are byte-identical.
* `TextTool.dsp`, `TextTool.dsw` -- the project (Win32 Application,
  Release, with `comctl32.lib`).

## The files it reads and writes

* `.rc` -- a chunk file (each chunk: a 4-character ID in file order, a
  32-bit size, the data): `DSZE` (12 bytes: the longest text including its
  terminator, 32, 32), `GRUP` (the group count, then 32-byte names), `TDTA`
  (the record count, then 56 bytes of each record), `TEXT` (the texts,
  each with its terminator, in record order).
* `.bin` -- the game's text: a 16-byte header (`RTXT`, the offset and size
  of the group table, the record count), an index (16 bytes a record: the
  text offset and the record's first 12 bytes: x, y, group, justify,
  flags), the texts, padding to 4 bytes, then the group table: the group
  count, for each group the offset of its IDs and its count, the names,
  and the IDs.
* A record is 60 bytes: x, y, group, justify (16 bits each), flags (32),
  the index in its group (16), the ID (32 characters at +0x18), the text
  pointer (+0x38).
* `.txt` -- a listing (Save to Text File), and tab-delimited export and
  import (ID, text, group, x, y).
* `texttool.ini` -- in the Windows directory: the four recent files.
* `stats.txt` -- the reports of merge and import.
* The command line: `/M <old.rc> <new dir or file> [<output dir>]` merges
  (also over wildcards); `/TB` makes each .bin with question marks in place
  of the texts; a `.rc` name opens that file.

## Retail bugs

* `WinMain` never loads an accelerator table: `TranslateAccelerator` is
  always given a NULL handle.
* `LoadRcFile` keeps the texts of the loaded document for reuse even when
  it loads into another document (a merge's): their pointers end in the
  other document.
* `MergeFile` and `MergeFiles` free only the first text of the merged
  file, and never free their match table.
* `ImportFile` processes the values of the last line a second time at the
  end of the file (`fscanf` returns -1, which is not counted an error).
* `GroupsDlgProc`: `WM_VKEYTOITEM` falls through into `WM_COMMAND` for the
  other keys.
* The Export dialog has the title "Load Import Text File"; `SaveRcFile`'s
  error says "Unable to create RC file" for any .rc failure; the Justify
  Type column always shows "LEFT"; "umatched", "Arguemnt" in messages.

## Notes for the decompilation

* A function (`WriteHeaders`) that the linker removed (`/OPT:REF`) left
  its two literals in `.data`, between `SaveIni`'s and `WriteWrapped`'s:
  it is in the source for them, and is never called.
* `SortRecords`, `CountCurrentGroup` and `FirstInCurrentGroup` take an
  argument that they do not use: the retail callers pass one (the source
  had no prototypes).
* VC6 emits a function's string literals in `.data` in the reverse order
  of their use; the case bodies of a switch in source order.

# UPDATE.EXE

NovaLogic's online updater, "NovaLogic Update Wizard v1.0.11d". It gets
the new files of the game from an FTP server and updates the resource file
with `PACK.EXE`. `docs/UPDATE.md` tells what it does, its files and its
server protocol.

The files are in the retail link order. The Rich header has three
compilers for the image's own code, and each file has its compiler:

| File | Retail addresses | Compiler | Contents |
|---|---|---|---|
| `ini.c` | 0x401000-0x4015f0 | VC6 RTM (cl 12.00.8168) | the reader of the INI-like files |
| `novaftp.c` | 0x401600-0x403aa9 | VC5 (cl 11.00.7303) | the FTP client |
| `wizard.c` | 0x403ab0-0x4048df | VC6 RTM | the dialogs of the wizard |
| `process.c` | 0x4048e0-0x404ae2 | VC7 (cl 13.00.9466), C | `CreateProcess` and the wait |
| `xfer.c` | 0x404af0-0x4051f2 | VC6 RTM | one transfer, the shared state, and the file helpers (`OpenRead` to `FileTime`) |
| `items.cpp` | 0x405200-0x405faa | VC7, C++ | the file list, the install, `PACK.EXE` |
| `update.cpp` | 0x405fb0-0x407e80 | VC7, C++ | the texts, the main window, the steps |
| `update.h` | | | the shared declarations |
| `UPDATE.rc`, `res/` | | | the dialogs 101 (welcome), 102 (progress), 110 (contact) and `LICENSE`, the bitmap 106 and the animations 107 to 109 (written by `ext/tools/rsrc2rc.py`; all 8 resources byte-identical) |

The project compiles with `/O2 /Ob1` and links `libcmt.lib`. From
0x407e90, the link puts the `WSOCK32` and `LZ32` import thunks; the C
runtime starts at 0x407f14 (`free`).

How we know the compilers:

* `novaftp.c` is the Rich header's object without a `@comp.id` row. Every
  revision of VC6 puts the stack pops after the calls later and saves the
  registers at a different place; cl 11.00 compiles the file as the retail
  code.
* `ini.c`, `wizard.c` and `xfer.c` are the three C objects of cl
  12.00.8168. Their string literals are in `.data` (VC7 puts them in
  `.rdata`).
* `process.c`: with VC6 its two functions save the registers at the start
  and load the arguments late; with cl 13.00 they are identical. The C
  objects of cl 13.00 in the Rich header are also the C runtime.
* The two C++ objects of the Rich header are `items.cpp` and `update.cpp`.
  Where the image divides them is not proven: no static function or
  inline call shows it.
* The five file helpers at 0x405150 to 0x4051f2 are VC6 code: VC7 puts
  the `push 0` of `ReadBytes` before the `lea`, VC6 after it, as
  retail. Thus they are the end of `xfer.c`, the C file before
  `items.cpp`.

The texts of the dialogs are arrays in `.data` (`szTitle` and the
others). The C++ code uses them, and the C files too, thus they have C
linkage (`update.h`).

## Open work

* `novaftp.c`: `Ftp_Init` (the retail frame has 8 more bytes),
  `FtpTransferDone` (zero in `ebp`, not `ebx`) and `Ftp_Connect` (the
  register allocation).
* `wizard.c`: `LicenseDlgProc` (the inline `strcpy` uses `eax`, not
  `edx`, for its count).
* `update.cpp`: `ReplaceTerr` (the registers of the two `toupper` calls).

The retail bugs are in `docs/RETAIL_BUGS.md`.

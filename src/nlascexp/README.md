# nlascexp.dle

NovaLogic's ASCII scene exporter for 3ds Max 5.1, "NovaLogic ASCII
Exporter - ver.110". It is the SDK sample `AsciiExp` with NovaLogic's
changes. `docs/NLASCEXP.md` tells what it does and how it is built.

The files are in the retail link order. Comments `// 0x1000xxxx` give the
retail address of each function. Comments `dfsrc:` mark NovaLogic's
changes to the sample.

| File | Retail addresses | Contents |
|---|---|---|
| `animout.cpp` | 0x10001000-0x10003d80 | the keys and the samples of the animation (the sample's) |
| `bones.cpp` | 0x10003d80-0x10005110 | the bone numbers: `BN<n>` names and the legacy biped names |
| `export.cpp` | 0x10005110-0x1000b760 | the nodes, the meshes, the materials (the sample's, with the scale and the bones) |
| `nlascexp.cpp` | 0x1000b760-0x1000ccf0 | the DLL entry points, the class descriptor, the dialogs, `DoExport`, the configuration file |
| (not written) | 0x1000ccf0-0x1000e490 | the Physique weights (`*MESH_WEIGHTS`) and the list template that keeps them |
| `nlascexp.h`, `asciitok.h`, `resource.h` | | the shared declarations, the tokens, the resource IDs |
| `nlascexp.rc` | | the dialogs 102 (about) and 103 (options) and the strings (written by `ext/tools/rsrc2rc.py`) |
| `nlascexp.def` | | the five exports |

The project compiles with cl 12.00.8168 (`/G6 /MD /O2 /GX`, `_MBCS`) and
links with link 6.00.8447 against `ext/toolchains/maxsdk-5.1`. From
0x1000e490 the image has the import thunks and the startup code of
`msvcrt.lib`.

## Open work

* The Physique code (0x1000ccf0-0x1000e490): a class that reads the
  weights of a node (constructor 0x1000ccf0, writer 0x1000d210), the
  vertex class (0x94 bytes, two lists) and a thread-safe list template
  (0x48 bytes: three `std::list`, a critical section and three members).
  The template instances and their `std::list` helpers are at
  0x1000b2b0-0x1000b760 and 0x1000d5c0-0x1000e490.
* `ExportMesh` (0x10007450): it needs the Physique class (its destructor
  is inline at the end). The vertex scale and the extended mapping
  option are also not written yet.
* `ExportHelperObject` (0x10006cb0): two loads are in the other order.
* `bOption30` has no control in the dialog. Only the configuration file
  sets it. Its name is ours.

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
| `physique.cpp`, `physique.h` | 0x1000ccf0-0x1000e490 | the Physique weights (`*MESH_WEIGHTS`) and the list template that keeps them |
| `nlascexp.h`, `asciitok.h`, `resource.h` | | the shared declarations, the tokens, the resource IDs |
| `nlascexp.rc` | | the dialogs 102 (about) and 103 (options) and the strings (written by `ext/tools/rsrc2rc.py`) |
| `nlascexp.def` | | the five exports |

The project compiles with cl 12.00.8168 (`/G6 /MD /O2 /GX`, `_MBCS`) and
links with link 6.00.8447 against `ext/toolchains/maxsdk-5.1`. From
0x1000e490 the image has the import thunks and the startup code of
`msvcrt.lib`.

## Open work

* `PhysiqueWeights::Read` (0x1000ce40) and `PhysiqueWeights::Write`
  (0x1000d210): the inline budget of cl differs. Retail puts other list
  functions inline (for example the constructor of `TList<INode*>`).
  `Read` calls `PhysVertex::Flush`: then, as in retail, the two
  `TList::Flush` calls of the first branch are out of line
  (`TList<INode*>::Flush`, 0x1000da50, is identical). In the second
  branch our build still puts `TList<INode*>::Flush` inline.
* `~PhysVertex` (0x1000e050): retail empties the two lists in the body.
  With that body our build also makes `~TList<float>` out of line, and
  retail does not. Our body is empty for now.
* `ExportMesh` (0x10007450): small differences in the face loop and in
  the inline destructor of `PhysiqueWeights` at the end.
* `ExportHelperObject` (0x10006cb0): two loads are in the other order.
* `bOption30` has no control in the dialog. Only the configuration file
  sets it. Its name is ours.

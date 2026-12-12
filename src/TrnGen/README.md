# src/TrnGen/ -- TrnGen.exe, the terrain generator (Team Sabre mod tools)

An MFC AppWizard dialog application with MFC linked statically, Visual C++
6.0 SP5 (`progress/COMPILERS.md`). The source files are in the order of
the retail image's code. Static initialiser stubs (`$E`) mark where each
file defines its global objects.

| Retail code | File | State |
|---|---|---|
| 0x401000..0x4012a0 | `BitStream.cpp` (`CBitStream`) | Done |
| 0x4012a0..0x404610 | `Build.cpp` | See below |
| 0x404610..0x4046c0 | `TrnGen.cpp` (`CTrnGenApp`) | Done |
| 0x404970..0x405a20 | `TrnGenDlg.cpp` (`CAboutDlg`, `CTrnGenDlg`) | Done |
| 0x405a20..0x406f20 | `TriStrip.cpp` (`TriStrip.h`): Microsoft's Xbox triangle stripper (`mstristrip.cpp`, 1999-2000; a copy is in Valve's public SDK as `utils/common/mstristrip.cpp`), as NovaLogic adapted it: `STRIPVERTS` (12 bytes: indices, count, clockwise flag) and `STRIPLIST` (an array for the triangle count, whose `erase` frees the strip) in place of `std::vector` and `std::list`; `bool`s are `BOOL`; a cache of 16, not 18. In Microsoft's order: 0x405a20 `CStripper::CreateStrip`, 0x405ef0 `FindBestCachedStrip` (it also updates `striplen` with the best strip), 0x406140 `CreateLongStrip`, 0x406380 `BuildStrips`, 0x4065f0 `EstimateStripCost`, 0x406620 `InitTriangleInfo`, 0x406760 the constructor, 0x406830 the destructor, 0x406860 `CVertCache::Add`, 0x4068e0 `Stripify`; then `ComputeVertexPermutation` in three parts (0x406a70 `BeginVertexPermutation`, 0x406ac0 `AddVertexPermutation` for each group, 0x406b00 `EndVertexPermutation`, which `std::sort`s: 0x406e00 is STL's `_Sort`). Compiled with **VC6 SP5 (8966), no `/G6`** (as the app's files; 8168 and `/G6` schedule the destructor differently), no precompiled header | Identical: all but these. Near: `FindBestCachedStrip`, `CreateLongStrip` (register allocation, one stack slot), `EndVertexPermutation` (the register of the table in the inlined insertion sort) |
| 0x406f20..0x4070b0 | `Vector.cpp`: Melax's vector functions (`Vector.h`: `sqr`, `magnitude`, `normalize`, the two `operator-`, `operator^` (dot), `operator*` (cross)); `/OPT:REF` removed the others. Compiled with **VC6 SP5 (8966) and `/G6`**: with 8168 the functions that return a `Vector` build it in a temporary; without `/G6` two schedule differently. No precompiled header | Identical (all 7) |
| 0x4070b0..0x408780 | `PMTri.cpp`: Melax's progressive mesh (`PMesh.h`): the globals `vertices`, `triangles`, `g_bClearing` (set while `ProgressiveMesh` frees the last mesh) and the `Triangle`, `Vertex` methods, in Melax's order: 0x4071b0 `Triangle::Triangle`, 0x407480 `~Triangle`, 0x4075c0 `ComputeNormal`, then three that NovaLogic added, which measure the triangle when `vold` moves to `vnew`: 0x407710 `NormalChange` (the cosine between the old and the new normal), 0x4078d0 `Extent` (the largest difference of two corners on one axis), 0x407a90 `AngleChange` (the cube of the largest corner cosine after, less that before, heights scaled by 0.25); 0x408160 `ReplaceVertex`, 0x4083e0 `Vertex::Vertex`, 0x4084e0 `~Vertex`, 0x408690 `RemoveIfNonNeighbor`, 0x408720 `IsBorder` (from Melax's later code). `Vertex::Vertex` is declared `throw()`: retail's `AddVertex` has no exception frame around `new Vertex`, which only that gives. `List::allocate` stores `array_size` once after its if/else (this decides the registers of every inlined `Add`) | Identical: all. `~Vertex` calls `List::DelIndex` (0x40a2b0) out of line for the last removal from `vertices`, thus it has an exception frame: VC6 stops inlining there because the function has grown to its limit. The retail source that made it grow is not known; a `Remove` that is never compiled in (`if (PM_CHECKS)`) gives the same limit |
| 0x408780..0x408cc0 | `PMCost.cpp`: the collapse costs: `ComputeEdgeCollapseCost(u, v, &cost2)` (Melax's curvature from 0.005, times the mean of `(1 + AngleChange * g_fSimplify)^3` over the faces that stay; 1 if a face turns by more than 60 degrees; 1e10 (and `cost2` 1e9) if a face gets an `Extent` over `g_fMaxExtent` (32); 1e10 for a border vertex unless `g_bBorders` and the edge continues a straight border (cosine over 0.999); `cost2` is the cost without the angles), `ComputeEdgeCostAtVertex`, `ComputeAllEdgeCollapseCosts` | Identical: `ComputeEdgeCostAtVertex`, `ComputeAllEdgeCollapseCosts`. Near: `ComputeEdgeCollapseCost` (the straight-border test: retail puts both normalised vectors in temporaries before the dot product; every form with named locals changes the registers of the whole function). The function table splits it at 0x408830 |
| 0x408cc0..0x40a370 | `Mesh.cpp`: first the progressive mesh's `tmp` list, `Collapse`, `AddVertex`, `AddFaces`, `MinimumCostEdge`, `ProgressiveMesh`, `ReduceByCost`, `ReduceTo`; then `CMesh` (0x1ec bytes: counts, capacities, the list of meshes, vertices (40 bytes), triangles (6 bytes), 16 levels of detail from +0x2c); at the end the out-of-line `List` members (0x40a280 destructor, 0x40a2b0 `DelIndex`, 0x40a2e0 `allocate`). `Prepare(maxVerts, minVerts)` and `Simplify(maxVerts, minVerts, a, b)` give the mesh to `ProgressiveMesh` (its third argument is a global that nothing sets), reduce it to 16 levels (`ReduceTo(max - level * (max - min) / 15)`; `Simplify` also `ReduceByCost` down to `a - level * (a - b) / 15`), keep each level's triangles, then put the vertices in the order in which the levels from the coarsest use them, and set `m_nVerts` to level 0's count. PMTri.cpp, PMCost.cpp, Mesh.cpp (and GLib) **cl 12.00.8168, `/G6`**, no precompiled header. | Identical: all but these. Near: `ReduceByCost` (retail keeps the loop's first `fails < 10` test, which VC6 drops for every form tried) |
| 0x40a370..0x40a830 | `GLib.cpp` (`CGLib`, `CGTexture`): NovaLogic's graphics library, the part TrnGen.exe links. Compiled with **cl 12.00.8168 and `/G6`** (VC6 RTM, `build/build.mk`'s `CL_TrnGen__GLib`, the `.dsp`'s file setting): one of the Rich header's seven 8168 C++ objects. No precompiled header. | `Log`, the constructor, `~CGTexture` and the table filler identical; the static initialisers small. Near: the destructor of the statics (0x40a760, `$E22`): retail keeps the null test of the `delete` in the loop (`while (s_pList) delete s_pList;`); every loop form tried drops it |
| 0x40a830..0x40a8ca | MFC's (unaligned `/O1` code: `CSimpleException`'s inline constructor and destructor, `CObject::operator delete`): not the app's | |

`Build.cpp`, in the retail order:

| Retail | Function | State |
|---|---|---|
| 0x4013a0 | `BuildThread` | near (register allocation) |
| 0x4018d0 | `NumBits` | done |
| 0x4018f0 | `ExportCPT` | near: two store orders (`nLevels`, `total` after the level loop) and one register; the loop forms tried do not change them |
| 0x401fb0 | `ConvertToStrips` | done |
| 0x4023a0 | `CTime::operator>=` (out of line, MFC's inline) | done |
| 0x4023b0, 0x4023c0 | the `$E` of `g_DepthMapTime` (a `CTime`) | done (small) |
| 0x4023d0, 0x402520 | `CQuad` constructors (root, child) | near: one stack slot of the `new` temporary (retail keeps it in the slot of the argument `size`, ours in that of the next argument) |
| 0x4026a0 | `~CQuad` | done |
| 0x402730 | `CQuad::Load` | near |
| 0x402920 | `CQuad::Save` | done |
| 0x4029c0 | `SaveOutput` | done (the file mode is `"wb+"`) |
| 0x402a20 | `CQuad::Rasterize` | near, far off (x87 order) |
| 0x402d20 | `MakeTemplates` | near: retail keeps more of the loop invariants of the fan loops in stack slots (its frame is 16 bytes larger) and the registers differ; the code is the same |
| 0x403470 | `CQuad::Build` | near |
| 0x403850 | `TriangulateDepthMap` | done |
| 0x4038f0 | `BuildLOD` | near |
| 0x403a80..0x403ab0 | `~CTpm`, `CTpm()` | done |
| 0x403ad0 | `CTpm(CMesh *)` | done |
| 0x403cd0 | `CTpm::Pack8` | done |
| 0x403d70, 0x403da0 | `Encrypt`, `Decrypt` | done |
| 0x403dd0 | `CTpm::Pack10` | done |
| 0x403e70, 0x403ef0 | `Unpack8`, `Unpack10` | near (the loop's registers) |
| 0x403f80, 0x403fb0 | `CTpm::Read`, `CTpm::Write` | done |
| 0x403fe0 | `CTpm::Save` | near (the file handle's register) |
| 0x404100 | `CTpm::Load` | near |
| 0x4042b0 | `CTpm::ToMesh` | near: retail pushes the arguments of `SetLevelIndices` / `SetLevelTris` once, before the flag test (VC6's merge of the two calls), and two registers swap; `SetLevelTris` takes the `WORD *` of the group |
| 0x404480 | `CTpm::Optimise` | done |
| 0x404610 | `CTpm::Strip` (a tail call of `Optimise`) | done |

`MakeTemplates` (0x402d20): for each of the 4 variants (bit 0: the
coarse edge is the last column, else the first; bit 1: the last row, else
the first), a `CMesh` of 0x1081 vertices (65 x 65: x, y = 0.1 at every 4th
point (x & 3 == 2 and z & 3 == 2) else 0, z, normal (0, 1, 0), u, v = x,
z / 1024, u2, v2 = x, z / 4) with space for 0x2000 triangles: cells of
1 x 1 away from the coarse edges (the diagonal alternates), then along the
coarse edges fans of 4 x 4 and 2 x 2 cells around their centres. Then
`g_fSimplify = 0.01`, `CMesh::Prepare(0x1081, 0x1080)` and
`g_pTemplates[i] = new CTpm(&mesh)`. The vertex loop ends on the vertex
count (`n <= 64 * 65`), not on z. `CQuad::Build` picks a leaf's
template by `((x >> 6) & 1) + ((y >> 5) & 2)`.

`CMesh` (0x1ec bytes, `Mesh.h`): the counts that "VRange" logs are the vertex counts of levels 0 and 15.
Its methods: 0x4091d0 constructor, 0x4091f0 destructor, 0x4092a0
`Alloc(nVerts, nTris)`, 0x409310 `SetVert`, 0x409380 `SetTri`, 0x409400
`Prepare(maxVerts, minVerts)`, 0x409950 `Simplify(maxVerts, minVerts, a, b)`, 0x409ed0
`Add(mesh, flags)`, 0x409fa0 `Merge(mesh, flags)`.

GLib's data (0x42a464..0x42a740) has Direct3D/DirectDraw GUIDs, a table of 32-byte pixel-format entries and `texfmt.txt`, which no linked code uses: the rest of GLib (the renderer, a texture-format dump) was in the source and removed by `/OPT:REF`. `CGLib` is at least 0x8f24 bytes; its `m_pDevice` (+0x8e84) has the device GUID at +0x958.

The depth map's modification time (not its size) is `BUILDINFO::
m_DepthMapTime` (0x42ddd0): a sector's `.tml` file older than it is built
again.

The link folds identical COMDATs (`/OPT:ICF`, the default with
`/OPT:REF`). The retail image has one `List` destructor for all the lists
(the unwind code of `~Vertex`, `Prepare` and `Simplify` jumps to 0x40a280),
one `allocate` for `List<Vertex *>` and `List<Triangle *>`, and
`CWnd::DoDataExchange` in `CListBox`'s vtable is `CObject::Serialize`
(0x401860). `~CException` is `~CVertCache` (0x406130). Only the inline
(select-any) COMDATs fold: `CAboutDlg::DoDataExchange` and the `ret` static
initialisers stay apart.

`Build.cpp` is compiled without the precompiled header: then VC6 puts the
inline functions after their first user, as the retail image does
(`CFileException`'s after `BuildThread`, `CTime::operator>=` at 0x4023a0
after `ConvertToStrips`). With `/Yu` it puts them later. The other app files
use the precompiled header (`TrnGenDlg.cpp`'s inline functions are in the
retail order only with it).

One difference of the layout stays: our link keeps the folded
`CObject::Serialize` / `CWnd::DoDataExchange` in `TrnGenDlg.obj`, the retail
link in `Build.obj` (after `BuildThread`).

**`/G6`**: the library files (`GLib.cpp`, `Mesh.cpp`, and likely the stripifier) were compiled for the Pentium Pro; with the default blend their code schedules differently (the order of a `rep stos`'s setup, a compare before a register copy). The app's own files are not `/G6`.

Facts for the code that is not written yet:

* `CTpm` (0xcc bytes): `WORD x, y`, the packed vertices, their count, and
  16 groups of 12 bytes (index pointer, count, index range, flags: 1 a
  triangle list, 2 strips). A group's indices are stored as 3 per 3 bytes
  if the range is up to 256, 3 per dword (10, 11 and 11 bits; read back
  as 3 x 10 bits) if up to 1024, else as WORDs. The write (0x403fe0), load (0x404100), export
  and optimise (0x404480) loops step 0x18 bytes, 8 times: they process
  only every other group. The constructor (0x403ad0) and the destructor
  process all 16. This is possibly a retail bug.
* The `.cpt` file (0x4018f0): a 0xa0-byte header ("CPT1", terrain name
  64, creator 64, user 16), a "DPTH" chunk (`Output.dep`, 0x200000 bytes),
  a "POLY" chunk: the sectors of a quadtree, each from `S<n>.<ext>` or
  `S<n>_<x>_<y>.<ext>` ("TPM1", `.tml` lists, `.tms` strips), written as
  bit fields (`CBitStream`).
* `CQuad::Build` makes the message "Loaded in Sector ..." and never logs
  it: only "Generating Data ..." reaches the log. (`RETAIL_BUGS.md`)
* The TPM files are rotated byte by byte with the key 0xa55b1eed
  (`CTpm::Encrypt`, `CTpm::Decrypt`).

`CTpm(CMesh *)` (0x403ad0) counts the levels that have triangle lists and
the levels that have strips over every other level only (as the write and
load loops do), and then copies all 16 levels as strips, or as triangle
lists if more levels have lists. For a list group `nIndices` is the count
of triangles, not of indices.

The function table has false starts inside `CTpm::Save` (0x404044 ..
0x404075) and `List::DelIndex` (0x40a2c1). `progress/TrnGen-screen-exclude.csv`
removes them, so that each function is one row.

`TrnGen.rc`: the retail `.rsrc` has the icon after the menu (its data
follows the menu's) and AppWizard's `IDS_ABOUTBOX` string. With these, all
27 resources and their layout are as in the retail image.

The whole image against the retail one (besides the near functions):

* The Rich header: the retail link has 3 more 8966 and 3 more 8168 C++
  objects, one cl 13.00.9178 object, 3 import objects of lib 7.00 (9210),
  one more masm object (7291) and 4 more C objects of the runtime. Their
  code is gone (`/OPT:REF`), but their data stays: the retail `.data` is
  0x223a8 bytes, ours 0x11c48 (0x10760 bytes of `.bss` more), and the retail
  `.rdata` names DDRAW.dll, WINMM.dll and `texfmt.txt`
  (`progress/data-known.txt`).
* The library code: the same functions, but the members of MFC and the C
  runtime are linked in another order (from 0x40a830), so the import
  tables have the same functions of the same DLLs in another order.
* The resources are identical.

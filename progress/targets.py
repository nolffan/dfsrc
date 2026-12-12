"""What the scoreboard scores: the binaries of Delta Force: Black Hawk Down
(V1.5.0.11) with Team Sabre (V1.2.0.0), and where each one's own code, and
ours, is.

ext/tools/progress.py and ext/tools/ratchet.py read this file and nothing
else about the project, so they know no binary by name: a binary is added
here, not in the tools. Plain data, with the evidence for every address
beside it.

TARGETS, one dict per shipped binary, in the README's order:

  label      the binary's name, as the README and functions.csv show it
  what       what it is, for the README
  kind       "image": scored function by function against the shipped
             image's code; "resources": a resource-only image
  shipped    the retail binary, copied by build/reference.sh
  stem       the prefix of its files here and in out/reference/
             (<stem>-functions.csv)
  built      our build of it: a path or glob under the repository, or None
             while it has no source. Its link is read from the response
             file beside it (<built>.rsp): every object and library of ours
             it names is scored, and its .map places our functions. A
             target without a build scores as all unwritten
  optional   True: a missing build is expected (no source yet)
  app        [(lo, hi)]: the image's own code -- everything the scoreboard
             counts. Above it is the C runtime (the static parts of
             libcmt.lib and libcpmt.lib, the import thunks): status `crt`,
             listed, not counted
  middleware [(lo, hi)]: third-party code linked inside `app`: status
             `middleware`, listed, not counted
  third_party  link inputs of ours (file names) that build `middleware`:
             left out of our side

The reconstruction tools (ext/tools/tgt.py) read the same entries: a tool
is given a target by label or stem (`dfbhd.exe`, `dfbhd`).

How the ranges were found: `ext/tools/libscan.py <image> <lib>...` puts
each library's functions in the image. The libraries are those of the
toolchain the Rich header names (COMPILERS.md): msvc-6.00-8966's libcmt.lib
and libcpmt.lib for the VC6 SP5 images (and nafxcw.lib, the static MFC,
for TrnGen.exe), msvc-6.00-8168's libcmt.lib for the
VC6 RTM ones, msvc-7.10-3077's libcmt.lib for the VC .NET 2003 ones (and,
until a Visual C++ .NET 2002 toolchain is held, for the two 2002 ones), and
the DirectX 8.1 SDK's d3dx8.lib. Every one of these images links the C
runtime statically, except nlascexp.dle (MSVCRT.dll, msvc-6.00-8168's
msvcrt.lib). The image's own code ends where the runtime's first
unique hit starts. Until a binary has a link of ours, that boundary is
"provisional", to be pinned from our .map (which names the library of
every function) once there is one, as nolf2src did.

The three game images and df4oed.exe link D3DX (d3dx8.lib: cl 13.00.9178, masm 6.14.8444,
and the Intel-compiled SSE objects d3dxmathsse*.obj, ssefasttable*.obj, the
Rich header's objects without a @comp.id) as one block inside their own
code: it is `middleware`. D3DX carries its own copies of the IJG JPEG
library (6a) and of zlib (`inflate_fast@D3DX`, its last member); the game's
references to libjpeg's message table are D3DX's. The block ends with
inflate_fast (2624 bytes). After it, before the runtime, is more of the
game's own code, compiled as the code before D3DX is (16-byte alignment,
0x90 padding; its first functions are static initializers that register
destructors with atexit), which the link took after d3dx8.lib: so `app`
runs on to the runtime.
"""

REFERENCE = "out/reference"     # build/reference.sh writes it


def _addr_comments(top, cpp=False):
    """own_symbols from the source: a function of ours whose definition
    follows a comment that starts with its shipped address
    (`/* 0x1000d560 ...`) is placed there by name. For the small binaries
    whose layout our partial link does not yet follow. With cpp: own_names
    instead, the names of the C++ files' functions (the leaf of the
    decorated name: `Class::Name` gives Name)."""
    import os
    import re
    pat = re.compile(r"/\* (0x[0-9a-fA-F]{8})\b[^\n]*\n(?:[^\n]*\*/\n)?"
                     r"[^\n(;]*?\b(\w+)\s*\(")
    out = {}
    root = os.path.join(os.path.dirname(os.path.dirname(
        os.path.abspath(__file__))), top)
    for d, _sub, files in os.walk(root):
        for f in files:
            if f.endswith(".cpp" if cpp else ".c"):
                with open(os.path.join(d, f), errors="replace") as fh:
                    text = re.sub(r"__declspec\([^)]*\)", "", fh.read())
                    for m in pat.finditer(text):
                        key = m.group(2) if cpp else "_" + m.group(2)
                        out[key] = int(m.group(1), 16)
    return out
def _decorated_addrs(top, objdir):
    """own_symbols from the source and our objects, by the decorated name:
    each function of ours whose definition follows a comment that starts
    with its shipped address (`// 0x401000` or `/* 0x401000`) is
    placed there. The qualified name of the definition (`Class::Name`, a
    constructor `Class::Class`, a destructor `Class::~Class`, or a plain
    name) is paired with the symbols of the objects of the same name
    (`?Name@Class@@...`, `??0Class@@...`, `??1Class@@...`, `?Name@@...`,
    `_Name`), so that two classes' functions of one name do not take each
    other's address. Overloads of one name pair in the order of the
    definitions and of the symbols."""
    import glob
    import os
    import re
    import struct
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    pat = re.compile(r"(?://|/\*) (0x[0-9a-fA-F]{6,8})\b[^\n]*\n(?:(?://|/\*|\s*\*)[^\n]*\n)*"
                     r"[^\n(;#]*?([\w]+(?:::~?\w+)?)\s*\(")
    src = {}
    for d, _sub, files in os.walk(os.path.join(root, top)):
        for f in sorted(files):
            if f.endswith((".c", ".cpp")):
                with open(os.path.join(d, f), errors="replace") as fh:
                    text = re.sub(r"__declspec\([^)]*\)", "", fh.read())
                for m in pat.finditer(text):
                    src.setdefault(m.group(2), []).append(int(m.group(1), 16))

    def qual(sym):
        m = re.match(r"^\?\?([01])(\w+)@@", sym)
        if m:
            return m.group(2) + "::" + ("~" if m.group(1) == "1" else "") + m.group(2)
        m = re.match(r"^\?(\w+)@(\w+)@@", sym)
        if m:
            return m.group(2) + "::" + m.group(1)
        m = re.match(r"^\?(\w+)@@", sym)
        if m:
            return m.group(1)
        m = re.match(r"^_(\w+?)(?:@\d+)?$", sym)
        return m.group(1) if m else None
    out = {}
    for obj in sorted(glob.glob(os.path.join(root, objdir, "*.obj"))):
        d = open(obj, "rb").read()
        symoff, nsym = struct.unpack_from("<II", d, 8)
        strtab = symoff + nsym * 18
        seen = {}
        i = 0
        while i < nsym:
            e = d[symoff + i * 18:symoff + i * 18 + 18]
            sec, typ, cls, naux = struct.unpack_from("<hHBB", e, 12)
            if cls in (2, 3) and sec > 0 and typ == 0x20:
                if e[:4] == b"\0\0\0\0":
                    o = strtab + struct.unpack_from("<I", e, 4)[0]
                    name = d[o:d.index(b"\0", o)].decode("latin-1")
                else:
                    name = e[:8].rstrip(b"\0").decode("latin-1")
                q = qual(name)
                if q is not None and q in src:
                    k = seen.get(q, 0)
                    seen[q] = k + 1
                    addrs = src[q]
                    out.setdefault(name, addrs[min(k, len(addrs) - 1)])
            i += 1 + naux
    return out
OUT = "out/progress"            # each run's functions.csv and summary.json
DATA = "progress"               # the recorded baseline and the evidence
README = "progress/README.md"   # the progress table (ext/tools/ratchet.py)

# Every hex address cited in these source trees marks the address
# `attempted` in a target with `cites`.
CITED_SRC = []

# No prebuilt static library of the game's ships: every library is built
# from source and scored inside the binaries that link it.
LIBS = []
SHIPPED_LIB = None
SHIPPED_AS = {}
SHIPPED_ENV = None

DRIVER_OBJS = set()

D3DX_SIZE_INFLATE_FAST = 2624   # d3dx8.lib's last member in each image

TARGETS = [
    # ---- the game ------------------------------------------------------
    dict(label="dfbhd.exe", what="the game", kind="image",
         shipped=REFERENCE + "/dfbhd.exe", stem="dfbhd",
         built="src/built/Release/dfbhd-link/dfbhd.exe", optional=True,
         # While the game does not link yet (src/dfbhd/dfbhd.dsp builds a
         # library of the objects written so far), its objects are scored
         # without a map or an image of ours.
         partial_objs=["src/built/Release/dfbhd/*.obj"],
         # provisional: libcmt.lib from sprintf.obj (0x5c1c1f), libcpmt.lib
         # from 0x5d3770, libcmt.lib again from 0x5e10be to .text's end.
         # _text (0x5e5000..0x60f1a0) and _TEXT (0x610000..0x61000c) are
         # the segments of the hand-written assembly objects; they are not
         # in `app` until the objects that make them are known.
         app=[(0x00401000, 0x005c1c1f)],
         # D3DX: d3dxmath.obj's WithinEpsilon (0x578440) to the end of
         # inflate_fast (0x5a7f60 + 2624)
         middleware=[(0x00578440, 0x005a7f60 + D3DX_SIZE_INFLATE_FAST)],
         third_party=["d3dx8.lib", "stubs.obj", "binkw32.lib", "APIClient.lib", "IBrowse.lib"]),
    dict(label="dfbhdlc.exe", what="the game, the LAN client (no browser, no host)",
         kind="image",
         shipped=REFERENCE + "/dfbhdlc.exe", stem="dfbhdlc",
         built="src/built/Release/dfbhdlc-link/dfbhdlc.exe", optional=True,
         # The same source as dfbhd.exe, linked seven minutes later, without
         # IBrowse.dll (its import table does not name it, and its Rich
         # header has no implib 7.10 row); the "Large Install" setup type
         # copies it from the disc. It is scored from its link
         # (build/link.sh dfbhdlc): the objects of dfbhd, with the objects
         # of src/dfbhdlc/dfbhdlc.dsp (the same files, compiled with
         # /D DFSRC_LC) in the place of those of the same names. The
         # objects are also the unplaced fallback. libcmt.lib from
         # sprintf.obj (0x5bbd7f; _fpmath and _cfltcvt_init before it are
         # screen-exclude rows)
         partial_objs=["src/built/Release/dfbhd/*.obj"],
         app=[(0x00401000, 0x005bbd7f)],
         middleware=[(0x00574430, 0x005a3f42 + D3DX_SIZE_INFLATE_FAST)],
         third_party=["d3dx8.lib"]),
    dict(label="dfbhdmed.exe", what="the mission editor", kind="image",
         shipped=REFERENCE + "/dfbhdmed.exe", stem="dfbhdmed",
         built="src/built/Release/dfbhdmed-link/dfbhdmed.exe", optional=True,
         # build/medlink.sh links the editor from the objects of its
         # project (src/dfbhdmed/dfbhdmed.dsp), /OPT:REF as retail, with
         # stubs for the globals that no file defines yet. Without that
         # link, it is scored from the objects.
         partial_objs=["src/built/Release/dfbhdmed/*.obj"],
         # provisional: libcmt.lib from ftol.obj (0x490a30). The two import
         # thunks of comdlg32.lib (0x4523d0, 0x4523d6: fileio.c calls
         # GetOpenFileNameA and GetSaveFileNameA without __declspec(dllimport))
         # are not the editor's code.
         app=[(0x00401000, 0x004523d0), (0x004523dc, 0x00490a30)],
         # D3DX: from 0x4523dc to the end of inflate_fast (0x481a2e, 693
         # bytes, `ret` at 0x481ce2); GLib2 follows at 0x481cf0 (the
         # bodies `ret` that its link folded, then the guards of its
         # globals and Ghw_Init)
         middleware=[(0x004523dc, 0x00481ce3)],
         third_party=["d3dx8.lib", "stubs.obj", "aliases.obj"]),
    # ---- the game's DLLs -----------------------------------------------
    dict(label="IBrowse.dll", what="the in-game web browser", kind="image",
         shipped=REFERENCE + "/IBrowse.dll", stem="IBrowse",
         built="src/built/Release/IBrowse/IBrowse.dll", optional=True,
         # provisional: libcmt.lib (7.10) from strncpy.obj (0x100280b0).
         # The link puts the 13 WSOCK32 import thunks (0x1001cd90 to
         # 0x1001cdde, our .map: wsock32:WSOCK32.dll) between NovaLogic's
         # objects and libpng: they are the link's, not counted
         app=[(0x10001000, 0x1001cd90), (0x1001cdde, 0x100280b0)],
         # .text$x, $yc, $yd: the exception funclets, the initializers
         # and the terminators of our objects
         compiler_output=[(0x10038380, 0x100387aa)],
         # the functions of libpng 1.2.1 and zlib 1.1.3 (/O1, so /Gy) that
         # nothing in the DLL calls: the retail link's /OPT:REF removed
         # them (the shipped image has none of them), ours keeps them
         # (/OPT:NOREF) until the DLL is complete
         discarded=r"^(libpng|zlib)\(\w+\.obj\):_(png_("
                   r"build_grayscale_palette|get_PLTE|get_asm_flagmask|"
                   r"get_asm_flags|get_bit_depth|get_cHRM|get_cHRM_fixed|"
                   r"get_channels|get_color_type|get_compression_buffer_size|"
                   r"get_compression_type|get_error_ptr|get_filter_type|"
                   r"get_gAMA_fixed|get_hIST|get_iCCP|get_image_height|"
                   r"get_image_width|get_interlace_type|get_mem_ptr|"
                   r"get_mmx_bitdepth_threshold|get_mmx_flagmask|"
                   r"get_mmx_rowbytes_threshold|get_oFFs|get_pCAL|get_pHYs|"
                   r"get_pixel_aspect_ratio|get_pixels_per_meter|"
                   r"get_rgb_to_gray_status|get_rowbytes|get_rows|get_sBIT|"
                   r"get_sCAL|get_sPLT|get_signature|get_tIME|get_tRNS|get_text|"
                   r"get_unknown_chunks|get_user_chunk_ptr|"
                   r"get_user_transform_ptr|get_valid|get_x_offset_microns|"
                   r"get_x_offset_pixels|get_x_pixels_per_meter|"
                   r"get_y_offset_microns|get_y_offset_pixels|"
                   r"get_y_pixels_per_meter|permit_empty_plte|"
                   r"permit_mng_features|read_init|read_init_2|read_init_3|"
                   r"read_png|read_rows|set_asm_flags|"
                   r"set_compression_buffer_size|set_crc_action|set_dither|"
                   r"set_filler|set_invalid|set_invert_alpha|set_invert_mono|"
                   r"set_keep_unknown_chunks|set_mmx_thresholds|set_packing|"
                   r"set_packswap|set_read_status_fn|set_read_user_chunk_fn|"
                   r"set_read_user_transform_fn|set_rgb_to_gray|"
                   r"set_rgb_to_gray_fixed|set_rows|set_shift|"
                   r"set_strip_error_numbers|set_swap|set_swap_alpha|"
                   r"set_unknown_chunk_location|set_user_transform_info|"
                   r"start_read_image|"
                   r"convert_to_rfc1123|data_freer|destroy_info_struct|"
                   r"info_init|reset_zstream|set_sig_bytes"
                   r")|get_crc_table|inflateSetDictionary|inflateSync|"
                   r"inflateSyncPoint|"
                   r"inflate_blocks_sync_point|inflate_set_dictionary|zError|"
                   r"zlibVersion)$",
         own_symbols=_addr_comments("src/IBrowse"),
         own_names=_addr_comments("src/IBrowse", cpp=True)),
    dict(label="IBGL.dll", what="the in-game browser's network library",
         kind="image",
         shipped=REFERENCE + "/IBGL.dll", stem="IBGL",
         built="src/built/Release/IBGL/IBGL.dll", optional=True,
         # the WS2_32.dll import thunks that xn calls (0x100117b0), then
         # libcmt.lib (7.10) from toupper.obj (0x100117ce)
         app=[(0x10001000, 0x100117b0)],
         own_symbols=_addr_comments("src/IBGL"),
         own_names=_addr_comments("src/IBGL", cpp=True)),
    dict(label="CMPRSSH1.DLL", what="the compression library", kind="image",
         shipped=REFERENCE + "/CMPRSSH1.DLL", stem="CMPRSSH1",
         built="src/built/Release/CMPRSSH1/CMPRSSH1.DLL", optional=True,
         # provisional: libcmt.lib (8168) from dllcrt0.obj (0x10001490)
         app=[(0x10001000, 0x10001490)]),
    # ---- the updaters and the tools ------------------------------------
    dict(label="UPDATE.EXE", what="the online updater", kind="image",
         shipped=REFERENCE + "/UPDATE.EXE", stem="UPDATE",
         built="src/built/Release/UPDATE/UPDATE.EXE", optional=True,
         # libcmt.lib (7.10, standing in for 7.00) from free.obj
         # (0x407f14); the WSOCK32 and LZ32 import thunks before it
         # (0x407e90) are the link's
         app=[(0x00401000, 0x00407e90)]),
    dict(label="REVUPDAT.EXE", what="the update helper", kind="image",
         shipped=REFERENCE + "/REVUPDAT.EXE", stem="REVUPDAT",
         built="src/built/Release/REVUPDAT/REVUPDAT.EXE", optional=True,
         # provisional: libcmt.lib (8168) from sprintf.obj (0x4014b0)
         app=[(0x00401000, 0x004014b0)]),
    dict(label="pack.exe", what="the PFF archive packer", kind="image",
         shipped=REFERENCE + "/pack.exe", stem="pack",
         built="src/built/Release/pack/pack.exe", optional=True,
         # libc.lib (msvc-7.00-9466) from printf.obj (0x403f58); the
         # four WSOCK32 import thunks before it (0x403f40) are the link's
         app=[(0x00401000, 0x00403f40)]),
    # ---- the mod tools (the Team Sabre disc's MODTools folder) -----------
    dict(label="df4oed.exe", what="the object editor (mod tool)", kind="image",
         shipped=REFERENCE + "/df4oed.exe", stem="df4oed",
         built="src/built/Release/df4oed-link/df4oed.exe", optional=True,
         # build/oedlink.sh links the editor from the objects of its
         # project (src/df4oed/df4oed.dsp), /OPT:REF as retail, with stubs
         # for what is not written yet. Without that link, it is scored
         # from the objects.
         partial_objs=["src/built/Release/df4oed/*.obj"],
         own_symbols=_decorated_addrs("src/df4oed", "src/built/Release/df4oed"),
         # libcpmt.lib (msvc-7.00-9466) from 0x4881a0 (an incremental-link
         # style `jmp` to newop.obj's operator new 0x4881a5, then
         # std::exception's and std::_String_base's members and
         # nomemory.obj), libcmt.lib from fpinit.obj (0x48832d) and
         # atof.obj (0x48837c): ext/tools/libscan.py --min=4. The image's
         # own code ends with pff.c's last function (0x488130..0x488193).
         # The static initializers of the editor's own objects and their
         # atexit destructors follow the runtime, from 0x49a490 to 0x49a850
         # (the first one of libcpmt.lib).
         app=[(0x00401000, 0x004881a0), (0x0049a490, 0x0049a850)],
         # D3DX: d3dxmath.obj's WithinEpsilon (0x44bfc0) to the end of
         # inflate_fast (0x47b6cd, 693 bytes, as in dfbhdmed.exe); GLib2
         # follows at 0x47b990
         middleware=[(0x0044bfc0, 0x0047b6cd + 693)],
         third_party=["d3dx8.lib", "stubs.obj"]),
    dict(label="TrnGen.exe", what="the terrain generator (mod tool)", kind="image",
         shipped=REFERENCE + "/TrnGen.exe", stem="TrnGen",
         built="src/built/Release/TrnGen/TrnGen.exe", optional=True,
         # static MFC 6 (nafxcw.lib, build 8569). The image's own code ends
         # with GLib.cpp's last function (0x40a790..0x40a82f); from 0x40a830
         # is MFC's (unaligned /O1 code: CSimpleException's constructor and
         # destructor, then CObject::operator delete at 0x40a8ca, which
         # libscan.py --min=8 places), wincore.obj from 0x40a950,
         # libcmt.lib from 0x40af19, and nafxcw.lib again from 0x419072
         app=[(0x00401000, 0x0040a830)]),
    dict(label="TextTool.exe", what="the text tool (mod tool)", kind="image",
         shipped=REFERENCE + "/TextTool.exe", stem="TextTool",
         built="src/built/Release/TextTool/TextTool.exe", optional=True,
         # libcmt.lib from isctype.obj (0x40696c); the two comdlg32
         # import thunks before it (0x406960, our .map) are the link's
         app=[(0x00401000, 0x00406960)]),
    dict(label="nlascexp.dle", what="the 3ds Max 5.1 ASCII exporter (mod tool)",
         kind="image",
         shipped=REFERENCE + "/nlascexp.dle", stem="nlascexp",
         built="src/built/Release/nlascexp/nlascexp.dle", optional=True,
         # links the C runtime as MSVCRT.dll. From 0x1000e490 (our .map):
         # the core.dll import thunks, operator delete of msvcprt.lib
         # (delop_s.obj, 0x1000e4a8), more import thunks, then msvcrt.lib's
         # atonexit.obj (0x1000e4cc)
         app=[(0x10001000, 0x1000e490)]),
]

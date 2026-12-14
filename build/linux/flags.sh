# build/linux/flags.sh -- the compiler's flags of the game's files for
# Linux, sourced by probe.sh and the tests (tests/noasm). Sets FLAGS.
#   $DXVK         DXVK Native's include/native
#   $PROBE_FLAGS  more flags: -DDFSRC_NOASM builds the C versions of the
#                 inline assembly on 32-bit x86 too (docs/PORTING.md)
# -gline-tables-only and -funwind-tables: a crash's backtrace with file and
# line (seh.c; addr2line), through every frame. (No frame pointer: the inline
# assembly needs ebp.)
# -mstackrealign: each function aligns its own stack to 16 bytes. 32-bit
# Linux code (clang's, DXVK's) assumes a 16-byte stack and uses aligned SSE
# moves on it; the game, as Windows, keeps only 4 (its assembly calls C
# with any stack), which made a movaps fault. DFSRC_STACKREALIGN: the one
# block of assembly that leaves no register for it has its C version.
# MS extensions (__int64, __declspec, ...) and the inline assembly of MSVC
# (-fasm-blocks): still 32-bit x86. -O2 as the real build: at -O0 clang
# has too few registers for some of the inline assembly (models.cpp). -fpermissive: errors of old C++ that
# GCC and clang accept with it.
FLAGS=(--target=i686-linux-gnu -m32 -fno-pic -O2 -gline-tables-only -gdwarf-4 -funwind-tables -mstackrealign -DDFSRC_STACKREALIGN -fms-extensions -fasm-blocks -fdelayed-template-parsing
  -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks -Wno-everything
  -Werror=implicit-function-declaration -Werror=implicit-int
  -D DFSRC_MODERN -D DFSRC_CLANG -D DFSRC_LINUX -D_GNU_SOURCE -include dfsrc_crt.h
  -I src/platform/linux/include -I src/platform/d3dx8 -I "$DXVK/windows" -I "$DXVK/directx" -I src/dfsrc ${PROBE_FLAGS:-})

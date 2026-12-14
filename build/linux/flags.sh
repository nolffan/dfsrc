# build/linux/flags.sh -- the compiler's flags of the game's files for
# Linux, sourced by probe.sh and the tests (tests/noasm). Sets FLAGS.
#   $DXVK         DXVK Native's include/native
#   $PROBE_FLAGS  more flags: -DDFSRC_NOASM builds the C versions of the
#                 inline assembly on 32-bit x86 too (docs/PORTING.md)
#   $DFSRC_ARCH   x86 (the default: 32-bit, as the game), armv7 (32-bit ARM,
#                 the Quest's 32-bit apps), x86_64 or aarch64
#                 (64-bit: the C versions of the assembly; sets ARCH_M and
#                 ARCH_TARGET for the scripts' compiles and links)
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
case "${DFSRC_ARCH:-x86}" in
  x86)     ARCH_TARGET=i686-linux-gnu; ARCH_M=-m32
           ARCH_FLAGS=(-fno-pic -mstackrealign -DDFSRC_STACKREALIGN -fasm-blocks) ;;
  x86_64)  ARCH_TARGET=x86_64-linux-gnu; ARCH_M=-m64; ARCH_FLAGS=(-DDFSRC_NOASM) ;;
  aarch64) ARCH_TARGET=aarch64-linux-gnu; ARCH_M=; ARCH_FLAGS=(-DDFSRC_NOASM) ;;
  armv7)   ARCH_TARGET=arm-linux-gnueabihf; ARCH_M=
           ARCH_FLAGS=(-DDFSRC_NOASM -march=armv7-a -mfpu=neon -mfloat-abi=hard -fno-pic) ;;
  *) echo "flags.sh: DFSRC_ARCH: x86, armv7, x86_64 or aarch64" >&2; exit 1 ;;
esac
FLAGS=(--target=$ARCH_TARGET $ARCH_M "${ARCH_FLAGS[@]}" -O2 -gline-tables-only -gdwarf-4 -funwind-tables -fms-extensions -fdelayed-template-parsing
  -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks -Wno-everything
  -Werror=implicit-function-declaration -Werror=implicit-int
  -D DFSRC_MODERN -D DFSRC_CLANG -D DFSRC_LINUX -D_GNU_SOURCE -include dfsrc_crt.h
  -I src/platform/linux/include -I src/platform/d3dx8 -I "$DXVK/windows" -I "$DXVK/directx" -I src/dfsrc ${PROBE_FLAGS:-})

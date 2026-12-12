# Source this to get the build environment. It runs inside the build
# container (docker/Dockerfile; `make shell` gives you one), where Wine is on
# PATH and the toolchains are ext/toolchains/ in this checkout
# (ext/toolchains/README.md). The compile and link command lines themselves
# are build/build.mk's.

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
for f in msvc-6.00-8966/BIN/cl.exe msvc-6.00-8168/BIN/cl.exe msvc-6.00-9782/Common/MSDev98/Bin/RC.EXE \
         msvc-7.10-3077/bin/cl.exe dxsdk-8.1/include/d3d8.h; do
    if [ ! -f "$REPO/ext/toolchains/$f" ]; then
        echo "error: ext/toolchains/$f not found -- the toolchain is missing (ext/toolchains/README.md)" >&2
        return 1 2>/dev/null || exit 1
    fi
done
if ! command -v wine >/dev/null 2>&1; then
    echo "error: wine is not on PATH -- run this inside the build container (make shell)" >&2
    return 1 2>/dev/null || exit 1
fi
export WINEDEBUG=-all
export WINEDLLOVERRIDES="mscoree,mshtml="
# the project's own header directory, which ext/tools/mkdeps.py follows
export MKDEPS_PROJECT_INCLUDE=src/dfsrc

# Extra flags for every compile and every link (for later debug and modern
# builds). Empty: the release build's command lines are then exactly what
# the project files say, and only the release build is scored.
export DFSRC_CFLAGS="${DFSRC_CFLAGS:-}"
export DFSRC_LDFLAGS="${DFSRC_LDFLAGS:-}"
export DFSRC_RCFLAGS="${DFSRC_RCFLAGS:-}"

# Compile and link through build/build.mk: each listed target, DFSRC_JOBS
# at a time (default: one per CPU), each job's output kept together.
dfsrc_make() {
    make -C "$REPO" -f build/build.mk --no-print-directory -Otarget \
        -j"${DFSRC_JOBS:-$(nproc)}" "$@"
}

# ---------------------------------------------------------------------------
# The tools by hand, for the one-function loop and experiments
# (ext/tools/guides/02_the_loop.md): the compilers, linkers and resource
# compiler build/build.mk uses, in the same environment -- src/ as drive S:,
# ext/toolchains/ as T:, the DirectX 8.1 SDK first on the INCLUDE and LIB
# paths, src/dfsrc last -- so that a command line copied out of an object's
# <object>.cmd gives the same object. They use their own Wine prefix,
# out/tools-wine (or $DFSRC_TOOLS_PREFIX), so they never touch the build's.
#
#   run_cl /nologo /O2 /c foo.c   cl 12.00.8966 (VC6 SP5), unless CL_REV=<rev>
#                                 names another toolchain: 8168, 8447, 9044,
#                                 9782 (ext/toolchains/msvc-6.00-<rev>) or
#                                 7.00 (msvc-7.00-9466), 7.10 (msvc-7.10-3077),
#                                 5.00 (msvc-5.00-7303)
#   run_link, run_lib             the linker and librarian of the same
#   run_rc                        RC from VC6 SP6
#   dfsrc_wpath <path>            the Windows path the tools see
TC="$REPO/ext/toolchains"
DXSDK="$TC/dxsdk-8.1"
VC9782="$TC/msvc-6.00-9782"
dfsrc_wpath() {
    local p
    p="$(realpath -m "$1")"
    case "$p" in
        "$REPO/src"|"$REPO/src"/*)      p="s:${p#"$REPO/src"}" ;;
        "$TC"|"$TC"/*)                  p="t:${p#"$TC"}" ;;
        *)                              p="z:$p" ;;
    esac
    echo "${p//\//\\}"
}
dfsrc_vc() {        # the toolchain directory, and its bin, include and lib names
    case "${CL_REV:-8966}" in
        7.00) echo "$TC/msvc-7.00-9466 bin include lib atlmfc" ;;
        7.10) echo "$TC/msvc-7.10-3077 bin include lib atlmfc" ;;
        9782) echo "$TC/msvc-6.00-9782/VC98 Bin Include Lib MFC" ;;    # the portable SP6 tree's layout
        5.00) echo "$TC/msvc-5.00-7303 BIN INCLUDE LIB MFC" ;;         # Visual C++ 5.0 (UPDATE.EXE's novaftp.c)
        *)    [ -d "$TC/msvc-6.00-${CL_REV:-8966}" ] || { echo "error: CL_REV=$CL_REV: no $TC/msvc-6.00-$CL_REV" >&2; return 1; }
              echo "$TC/msvc-6.00-${CL_REV:-8966} BIN INCLUDE LIB MFC" ;;
    esac
}
dfsrc_tools_env() {  # the prefix, made the first time, with S: and T:
    local vc bin inc lib mfc
    read -r vc bin inc lib mfc < <(dfsrc_vc) || return 1
    # DFSRC_TOOLS_PREFIX: a Wine prefix of one's own. Agents that compile at
    # the same time must not share one: their compilers' intermediate files
    # in the prefix's temporary directory mix (C1900 "Il mismatch").
    export WINEPREFIX="${DFSRC_TOOLS_PREFIX:-$REPO/out/tools-wine}"
    if [ ! -f "$WINEPREFIX/.ready" ]; then
        mkdir -p "$WINEPREFIX"
        wine wineboot -i >/dev/null 2>&1 || true
        wineserver -w || true
        touch "$WINEPREFIX/.ready"
    fi
    ln -sfn "$REPO/src" "$WINEPREFIX/dosdevices/s:"
    ln -sfn "$TC" "$WINEPREFIX/dosdevices/t:"
    export WINEPATH="$(dfsrc_wpath "$vc")\\$bin;$(dfsrc_wpath "$VC9782")\\Common\\MSDev98\\Bin"
    local mi="\\$mfc\\INCLUDE" ml="\\$mfc\\LIB"
    [ "$mfc" = atlmfc ] && { mi="\\atlmfc\\include;$(dfsrc_wpath "$vc")\\PlatformSDK\\include"; ml="\\atlmfc\\lib;$(dfsrc_wpath "$vc")\\PlatformSDK\\lib"; }
    export INCLUDE="$(dfsrc_wpath "$DXSDK")\\include;$(dfsrc_wpath "$vc")\\$inc;$(dfsrc_wpath "$vc")$mi;$(dfsrc_wpath "$REPO/src/dfsrc")"
    export LIB="$(dfsrc_wpath "$DXSDK")\\lib;$(dfsrc_wpath "$vc")\\$lib;$(dfsrc_wpath "$vc")$ml"
    DFSRC_BIN="$vc/$bin"
}
run_cl()   { ( dfsrc_tools_env && wine "$DFSRC_BIN/cl.exe" "$@" $DFSRC_CFLAGS ); }
run_link() { ( dfsrc_tools_env && wine "$DFSRC_BIN/link.exe" $DFSRC_LDFLAGS "$@" ); }
run_lib()  { ( dfsrc_tools_env && wine "$DFSRC_BIN/lib.exe" "$@" ); }
run_rc()   { ( dfsrc_tools_env && wine "$VC9782/Common/MSDev98/Bin/RC.EXE" $DFSRC_RCFLAGS "$@" ); }

# Sourced by the Makefile (and later build scripts): the retail game the
# build takes its data from -- Delta Force: Black Hawk Down (USA, V1.5.0.11)
# with Team Sabre (USA, V1.2.0.0) installed over it, from your own images of
# the two discs, by build/discs.py -- and whether it is the right one.
#
# RETAIL_RELEASE   the name of the install directory
# DFSRC_RETAIL     where it is installed: out/retail/dfbhd-ts-usa by default.
#                  The game directory is its game/, and the files the game
#                  reads from the disc (the movies) are in its cd/.
# retail_dir       prints out/retail/dfbhd-ts-usa, if it is installed
# retail_install   installs the release from the disc images in isos/ (or
#                  $DFSRC_ISOS), unless it is installed already from the
#                  same build/retail-files.txt (`make retail` runs it)
# retail_verify    checks every installed file against
#                  build/retail-files.txt (DFSRC_SKIP_RETAIL_CHECK=1 skips it)
RETAIL_RELEASE=dfbhd-ts-usa

retail_repo() { (cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd); }

retail_root() { echo "${DFSRC_RETAIL:-$(retail_repo)/out/retail/$RETAIL_RELEASE}"; }

retail_dir() {
    local d
    d="$(retail_root)"
    if [ -f "$d/.retail-files" ] && [ -f "$d/game/dfbhd.exe" ] && [ -f "$d/game/EXP1.PFF" ]; then
        echo "$d"; return 0
    fi
    echo "error: the retail game is not installed in $d" >&2
    echo "       run make retail (it needs your two disc images in isos/: see docs/BUILDING.md)" >&2
    return 1
}

retail_install() {
    local d list
    d="$(retail_root)"
    list="$(retail_repo)/build/retail-files.txt"
    # the D, F and W lines: what is installed (the comments and the S lines,
    # where the files are on a mounted disc, do not change the install)
    if [ -f "$d/.retail-files" ] &&
       cmp -s <(grep '^[DFW]' "$d/.retail-files") <(grep '^[DFW]' "$list"); then
        return 0
    fi
    echo "== installing $RETAIL_RELEASE from your disc images (build/discs.py, once)"
    python3 "$(retail_repo)/build/discs.py" install "$d"
}

retail_verify() {
    local d
    d="$(retail_dir)" || return 1
    [ "${DFSRC_SKIP_RETAIL_CHECK:-0}" = 1 ] && return 0
    # a stamp skips re-hashing 1.3 GB on every build while the files are unchanged
    local stamp key
    stamp="$(retail_repo)/out/.retail-verified"
    key="$( { grep '^[DFW]' "$(retail_repo)/build/retail-files.txt";
              cd "$d" && find . -type f -printf '%p %s %T@\n' | sort; } | sha256sum | cut -d' ' -f1)"
    if [ -f "$stamp" ] && [ "$(cat "$stamp")" = "$key" ]; then
        return 0
    fi
    echo "== checking $d against build/retail-files.txt"
    if ! python3 "$(retail_repo)/build/discs.py" verify "$d"; then
        echo "error: the installed $RETAIL_RELEASE does not match build/retail-files.txt." >&2
        echo "       Install it again: rm -rf $d && make retail" >&2
        return 1
    fi
    mkdir -p "$(dirname "$stamp")" && echo "$key" > "$stamp"
}

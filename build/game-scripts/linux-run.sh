#!/bin/sh
# linux-run.sh -- start Delta Force: Black Hawk Down (built from source)
# with Wine.
#
#   ./linux-run.sh [game args...]
#   ./linux-run.sh --help
#
# The game runs from this directory, and writes its settings and its saves
# here (not in the registry, not in the Wine prefix).
#
# The modern build (build/variant.sh modern) needs no disc: it reads the
# files of the disc (the movies) from dfbhd/ in this directory. The
# release build is the retail game: without its disc in a drive (and
# assets.cd, the drive's letter, from the retail installer), Single Player
# and Multiplayer stay grey in the main menu.
#
# A public archive (a release): run ./linux-install.sh first, which copies
# the game's data from your discs into this directory (INSTALL.md).
#
# Environment:
#   WINEPREFIX   the Wine prefix to use (default: $HOME/.wine-dfbhd, made
#                on the first run, so your own prefix is left alone)
#   WINE         the wine binary (default: wine)
#   WINEDEBUG    Wine's log channels (default: fixme-all)
#
# Sound: the game plays through DirectSound, so Wine's audio must work on
# this machine (winecfg > Audio).
set -e
cd "$(dirname "$0")"
case "${1:-}" in
--help|-h) sed -n '2,/^set -e$/{/^set -e$/d;p}' "./${0##*/}" | sed 's/^# \{0,1\}//'; exit 0 ;;
esac
WINEPREFIX="${WINEPREFIX:-$HOME/.wine-dfbhd}"
WINEDEBUG="${WINEDEBUG:-fixme-all}"
export WINEPREFIX WINEDEBUG
WINE="${WINE:-wine}"
command -v "$WINE" >/dev/null 2>&1 || { echo "linux-run.sh: '$WINE' not found -- install Wine (32-bit support needed)" >&2; exit 1; }
# a game directory built without the retail game (NODISCS=1) does not play
if [ -f NOT-PLAYABLE.txt ]; then cat NOT-PLAYABLE.txt >&2; exit 1; fi
if [ ! -f resource.pff ]; then
    echo "linux-run.sh: the game's data is not here (resource.pff)." >&2
    [ -f linux-install.sh ] && echo "  Copy it from your discs first: ./linux-install.sh --help" >&2
    exit 1
fi

# The modern build (build/variant.sh sets this when it installs the script).
MODERN=

if [ -n "$MODERN" ] && [ ! -f dfbhd/DFBHDi.bik ]; then
    echo "linux-run.sh: no movies in dfbhd/ (the files of the disc): the game plays without them" >&2
fi

# a prefix to set up: make it now if it does not exist yet
[ -d "$WINEPREFIX/dosdevices" ] || "$WINE" wineboot -i >/dev/null 2>&1 || true

exec "$WINE" dfbhd.exe "$@"

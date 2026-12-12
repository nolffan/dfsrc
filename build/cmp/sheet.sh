#!/usr/bin/env bash
# A contact sheet of pictures (on the host; ImageMagick in the build image):
#   build/cmp/sheet.sh <out.png> <columns> <a.png> [b.png ...]   (paths under the repository)
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
out=$1; cols=$2; shift 2
docker run --rm -u "$(id -u):$(id -g)" -v "$REPO:/repo" dfsrc-build \
  bash -c 'cd /repo && o=$1 && c=$2 && shift 2 && montage "$@" -tile ${c}x -geometry 400x300+2+2 "$o"' x "$out" "$cols" "$@" 2>&1 | grep -v initialis

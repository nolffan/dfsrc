#!/usr/bin/env bash
# Make a git worktree of this repository for one agent (or person), ready
# to build and score, without copying the large inputs.
#
#   build/worktree.sh <name> [<base>]     (on the host)
#
# Makes ../dfsrc-wt/<name> on a new branch wt/<name> from <base> (default
# master). The submodules ext/toolchains and ext/tools, the installed game
# (out/retail) and the reference images (out/reference) are HARD LINKS of
# this tree's files: no disk space, and nothing in the build writes to them.
# The build directory, out/progress and the Wine prefixes are the
# worktree's own (.build/, the build's rules, starts as a copy of this
# tree's), so builds and scores in different worktrees do not
# disturb each other.
#
# Remove it as soon as its work is merged (build/mergeq.sh with REMOVE=1,
# or git worktree remove ../dfsrc-wt/<name>): finished worktrees and their
# builds filled the disk once. build/worktree.sh --list shows their sizes.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"
if [ "${1:-}" = --list ]; then   # each worktree, its size and the free space
  git -C "$REPO" worktree list | while read -r d _; do du -sh "$d" 2>/dev/null; done
  df -h "$REPO" | tail -1; exit 0
fi
name=${1:?usage: build/worktree.sh <name> [<base>] | --list}
free=$(df -BG --output=avail "$REPO" | tail -1 | tr -dc 0-9)
[ "$free" -ge 50 ] || { echo "worktree.sh: only ${free} GB free: remove finished worktrees first" >&2; exit 1; }
base=${2:-master}
wt="$(dirname "$REPO")/dfsrc-wt/$name"
cd "$REPO"
[ -e "$wt" ] && { echo "worktree.sh: $wt exists" >&2; exit 1; }
git worktree add -q -b "wt/$name" "$wt" "$base"
for sub in ext/toolchains ext/tools; do
  mkdir -p "$wt/$sub"
  # the files, without the submodule's .git file
  (cd "$REPO/$sub" && find . -mindepth 1 -maxdepth 1 ! -name .git -exec cp -al {} "$wt/$sub/" \;)
done
mkdir -p "$wt/out"
for d in retail reference; do
  [ -d "$REPO/out/$d" ] && cp -al "$REPO/out/$d" "$wt/out/$d"
done
# the build's rules (dsp2mk.py writes them at a build): build/try.sh reads
# its compile line from them, so it works before the worktree's first build
[ -d "$REPO/.build" ] && cp -r "$REPO/.build" "$wt/.build"
# ... and the scorer's extents (out/progress/functions.csv), which try.sh
# and fndiff.py read, until the worktree's first make progress
[ -f "$REPO/out/progress/functions.csv" ] && mkdir -p "$wt/out/progress" \
  && cp "$REPO/out/progress/functions.csv" "$wt/out/progress/"
echo "worktree.sh: $wt on branch wt/$name (from $base)"

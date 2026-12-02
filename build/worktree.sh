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
# worktree's own, so builds and scores in different worktrees do not
# disturb each other.
#
# To remove it: git worktree remove ../dfsrc-wt/<name> (and the branch,
# when it is merged).
set -euo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"
name=${1:?usage: build/worktree.sh <name> [<base>]}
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
echo "worktree.sh: $wt on branch wt/$name (from $base)"

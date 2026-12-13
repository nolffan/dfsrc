#!/usr/bin/env bash
# REMOVE=1 removes the worktree after its merge (do it when its agent is done)
# Merge worktree branches into master, one at a time (on the host).
#
#   MERGE_TITLE="<text>" build/mergeq.sh <name>...
#
# For each <name>: merges wt/<name> (no fast-forward), links and scores
# (make link, make progress). A conflict only in docs/ keeps both sides
# (each block of facts of the two branches); any other conflict, a failed
# link or a FAIL of the score stops the queue and aborts that merge.
# Then make progress-update records the new scores, and the merge is
# committed (signed) as "Merge branch 'wt/<name>': <MERGE_TITLE>", with
# the subjects of the branch's commits. A lock lets one queue run at a
# time. The logs are in out/merge/.
set -uo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO"
mkdir -p out/merge
exec 9>out/merge/lock
flock 9
title=${MERGE_TITLE:-near functions made identical}
[ "$(git branch --show-current)" = master ] || { echo "mergeq.sh: not on master" >&2; exit 1; }

union() {   # keep both sides of each conflict block of a file
    python3 - "$1" <<'PY'
import re, sys
p = sys.argv[1]; s = open(p, encoding='utf-8').read()
def both(m):
    a, b = m.group(1), m.group(2)
    return a + ('' if not a or a.endswith('\n\n') else '\n') + b
s = re.sub(r'<<<<<<< [^\n]*\n(.*?)=======\n(.*?)>>>>>>> [^\n]*\n', both, s, flags=re.S)
open(p, 'w', encoding='utf-8').write(s)
PY
}

# disk: stop when less than 50 GB is free (the worktrees and their builds
# filled the disk once)
free=$(df -BG --output=avail . | tail -1 | tr -dc 0-9)
if [ "$free" -lt 50 ]; then
    echo "STOP: only ${free} GB free: remove finished worktrees first (build/worktree.sh --list)"; exit 1
fi
# the submodules (ext/) follow the gitlinks of the index: after the merge
# the merged commits are built and scored; after an abort, master's again.
# The commits come from the root copies in ~/src (ext/<x> is ~/src/<x>).
subs() {
    for s in $(git config -f .gitmodules --get-regexp '\.path$' | awk '{print $2}'); do
        [ -d "$HOME/src/${s#ext/}/.git" ] && git -C "$s" fetch -q "$HOME/src/${s#ext/}" 2>/dev/null
    done
    git submodule update -q
}
abort() { git merge --abort; subs; exit 1; }
for name in "$@"; do
    b=wt/$name
    log=out/merge/$name.log
    echo "=== $name"
    git merge --no-ff --no-commit "$b" > "$log" 2>&1
    u=$(git diff --name-only --diff-filter=U)
    subs
    # the evidence and the hashes of the score are made again below
    # (make progress-update): keep master's copy
    for f in $(echo "$u" | grep -E '^progress/(evidence\.json|summary\.json|README\.md|hashes/)'); do
        git checkout --ours -- "$f" && git add -- "$f"
    done
    u=$(git diff --name-only --diff-filter=U)
    if [ -n "$u" ]; then
        # the docs and the lists of known differences: keep both sides
        if [ -n "$(echo "$u" | grep -vE '^docs/|^progress/[a-z]+-known\.txt$')" ]; then
            echo "STOP: $name: conflicts outside docs/: $(echo $u)"; abort
        fi
        for f in $u; do union "$f"; git add "$f"; done
        echo "conflicts kept both sides: $(echo $u)"
    fi
    if ! make link >> "$log" 2>&1; then
        echo "STOP: $name: the link failed ($log)"; abort
    fi
    if ! make modern >> "$log" 2>&1; then
        echo "STOP: $name: the modern build failed ($log)"; abort
    fi
    make progress >> "$log" 2>&1
    grep -E '^dfbhd.exe  ' "$log" | tail -1
    # ACCEPT_LOSSES=1: the losses of byte-identical functions and the rises of
    # the unwritten or unplaced counts are accepted
    # (give the reason in MERGE_TITLE or the branch); other FAILs still stop
    bad=$(grep -E '^FAIL|no longer are' "$log")
    [ "${ACCEPT_LOSSES:-}" = 1 ] && bad=$(echo "$bad" | grep -vE 'no longer are|functions went up')
    if [ -n "$bad" ]; then
        echo "$bad" | head -5
        echo "STOP: $name: the score fails ($log)"; abort
    fi
    make progress-update ${ACCEPT_LOSSES:+ACCEPT_LOSSES=1} >> "$log" 2>&1 || { echo "STOP: $name: progress-update failed ($log)"; abort; }
    git add -A src docs progress build
    if git diff --cached | grep -qE '^\+.*(/home/|@[a-z0-9-]+\.(com|me|org|net))'; then
        echo "STOP: $name: identifying text staged"; abort
    fi
    printf "Merge branch '%s': %s\n\n%s\n\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\n" \
        "$b" "$title" "$(git log --format='- %s' master.."$b" | head -12)" | git commit -q -S -F -
    git log --oneline -1 | cat
    # REMOVE=1: the agent of the branch has finished: remove its worktree
    # now (never keep finished worktrees: they fill the disk)
    if [ "${REMOVE:-}" = 1 ] && [ -d "../dfsrc-wt/$name" ]; then
        git worktree remove --force "../dfsrc-wt/$name" && echo "removed ../dfsrc-wt/$name"
    fi
done
echo ALLDONE

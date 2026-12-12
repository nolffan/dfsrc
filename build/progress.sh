#!/usr/bin/env bash
# The scoreboard: how much of the build is byte-identical to the retail game,
# held to what has already been recorded. See progress/README.md.
#
#   make progress           (on the host: runs `build/progress.sh check` in a
#                            container)
#   make progress-update    (`build/progress.sh update`: record the run)
#   make progress-ci        (`build/progress.sh ci`: the check without the
#                            retail game)
#   build/progress.sh check|update|ci   (inside the build container, or on
#                                        a host with Python 3)
#
# Scores what the last build left in the tree (each binary progress/targets.py
# names, and the objects and libraries its link read); it compiles nothing.
# Needs the installed retail game (build/retail.sh): its binaries are
# copied into out/reference/ the first time.
#
#   check   ext/tools/progress.py, then ext/tools/ratchet.py check: fails if
#           a function recorded in progress/identical.txt no longer matches
#           (COMPLETE=1: also unless every function matches; COVERED=1:
#           unless nothing is unwritten or unplaced)
#   update  ext/tools/progress.py, then ext/tools/ratchet.py update: records
#           the run in progress/ and rewrites progress/README.md's table
#           (ACCEPT_LOSSES=1 to record a run that lost functions). Each check
#           also records what it compared against as hashes (--hashes), into
#           progress/hashes/ when every check passes: what `ci` checks against
#   ci      the same checks without the retail game or its images, against
#           progress/hashes/ (ext/tools/hashcheck.py, `datacheck.py ci`,
#           `fpconst.py --targets --ci`, `vtabcheck.py --targets --ci`)
#   both    then ext/tools/datacheck.py: the text in our images' data against
#           the retail images'; fails on a difference progress/data-known.txt
#           does not list; ext/tools/fpconst.py --targets: the float
#           constants our placed functions load; ext/tools/vtabcheck.py
#           --targets: our vtables and the callees and globals our placed
#           functions reach (progress/vtab-known.txt); ext/tools/evidence.py:
#           what the run rested on
#
# Before anything is scored, the cached retail images in out/reference/ are
# checked against progress/reference.sha256 (copied again once if they
# differ, or if the tables' stamp does): a stale or altered cache would be
# scored as if it were retail.
set -e
cd "$(dirname "${BASH_SOURCE[0]}")/.."

mode="${1:-check}"
case "$mode" in
    check|update) ;;
    ci)
        if [ ! -d progress/hashes ]; then
            echo "PASS: nothing recorded in progress/hashes/ yet (no function of ours is identical)"
            exit 0
        fi
        rc=0
        echo "functions and resources (ext/tools/hashcheck.py, progress/hashes/):"
        python3 ext/tools/hashcheck.py check || rc=1
        echo
        python3 ext/tools/datacheck.py ci || rc=1
        echo
        echo "float constants (ext/tools/fpconst.py --ci):"
        python3 ext/tools/fpconst.py --targets --ci || rc=1
        echo
        echo "vtables and wiring (ext/tools/vtabcheck.py --ci):"
        python3 ext/tools/vtabcheck.py --targets --ci || rc=1
        echo
        if [ $rc = 0 ]; then
            echo "PASS: everything recorded in progress/hashes/ is unchanged (new matches are found only by make progress-update)"
        else
            echo "FAIL: see above"
        fi
        exit $rc ;;
    *) echo "usage: build/progress.sh check|update|ci" >&2; exit 2 ;;
esac
H=
[ "$mode" = update ] && H=--hashes
rm -rf out/progress/hashes

# The cached retail images in out/reference/ are what is scored: they have
# to be the retail images progress/reference.sha256 names, every run, not
# merely present. The tables derived from them are stamped with what made
# them (that list and ext/tools/enumfuncs.py, by content): a different stamp
# copies everything again.
refcheck() { (cd out/reference && sha256sum --quiet -c ../../progress/reference.sha256); }
stamp=$(cat progress/reference.sha256 ext/tools/enumfuncs.py build/reference.sh | sha256sum | cut -d' ' -f1)
if ! refcheck 2>/dev/null || [ "$(cat out/reference/.stamp 2>/dev/null)" != "$stamp" ]; then
    echo "== retail images -> out/reference/ (for scoring only; missing, stale, or not the ones progress/reference.sha256 names)"
    bash build/reference.sh
    refcheck || { echo "error: out/reference/ still differs from progress/reference.sha256" >&2; exit 1; }
    echo "$stamp" > out/reference/.stamp
fi

python3 ext/tools/progress.py $H
echo
rc=0
if [ "$mode" = check ]; then
    python3 ext/tools/ratchet.py check ${COMPLETE:+--complete} ${COVERED:+--covered} || rc=$?
else
    python3 ext/tools/ratchet.py update ${ACCEPT_LOSSES:+--accept-losses} || rc=$?
fi
# ... the text in the images' data against the retail text, held to the
# differences progress/data-known.txt lists (update: drops the ones that are
# gone)
echo
python3 ext/tools/datacheck.py "$mode" $H || rc=1
# ... and the float constants behind the masked relocations
echo
echo "float constants (ext/tools/fpconst.py):"
python3 ext/tools/fpconst.py --targets $H || rc=1
# ... and every vtable slot and every call and global our identically placed
# functions reach, against the shipped ones (progress/vtab-known.txt)
echo
echo "vtables and wiring (ext/tools/vtabcheck.py):"
python3 ext/tools/vtabcheck.py --targets $H || rc=1
# ... and where our calls go (ext/tools/callcheck.py): the scorer masks call
# targets, so a call to the wrong function is "identical". dfbhd.exe's
# objects are not linked yet, so this is the only check of their callees. A
# WRONG or SPLIT call fails unless progress/calls-known.txt lists it (one
# line per finding: its first words as callcheck prints them, a TAB, the
# reason). MERGED (two of our names for one function) is only counted: those
# names have to agree before the game can link.
echo
echo "calls (ext/tools/callcheck.py, dfbhd.exe's objects):"
python3 ext/tools/callcheck.py out/reference/dfbhd.exe src/built/Release/dfbhd/*.obj > out/progress/calls.txt 2>&1 || true
python3 - <<'PY' || rc=1
import sys
known = [l.split("\t")[0].strip() for l in open("progress/calls-known.txt") if l.strip() and not l.startswith("#")]
bad, merged = [], 0
for l in open("out/progress/calls.txt"):
    l = l.rstrip()
    if l.startswith("MERGED"):
        merged += 1
    elif l.startswith(("WRONG", "SPLIT")) and not any(l.startswith(k) for k in known):
        bad.append(l)
for l in bad:
    print("  NEW " + l)
print("  %d MERGED (one function, several names of ours: they must agree before the game links; out/progress/calls.txt)" % merged)
if bad:
    print("FAIL: %d call(s) to the wrong function; fix them, or list them with their reason in progress/calls-known.txt" % len(bad))
    sys.exit(1)
print("PASS: no call to a wrong function that progress/calls-known.txt does not list")
PY
# ... and the names that the link of the game cannot take (build/dupcheck.py):
# a symbol that two objects define outside COMDATs (two functions with one
# name) fails unless progress/dups-known.txt lists it, and so does a global
# that the objects declare with two types or linkages (the link makes two
# variables of it: one of them is a stub).
echo
echo "names for the link (build/dupcheck.py, dfbhd.exe's objects):"
python3 build/dupcheck.py src/built/Release/dfbhd/*.obj > out/progress/dups.txt 2>&1 || true
python3 - <<'PY' || rc=1
import sys
known = {l.split("\t")[0].strip() for l in open("progress/dups-known.txt") if l.strip() and not l.startswith("#")}
bad, two = [], 0
for l in open("out/progress/dups.txt"):
    l = l.rstrip()
    if l.startswith("DUPLICATE") and l.split()[1].rstrip(":") not in known:
        bad.append(l)
    elif l.startswith("TWO TYPES"):
        two += 1
for l in bad:
    print("  NEW " + l)
print("  %d global(s) declared with two types or linkages (out/progress/dups.txt)" % two)
for l in open("out/progress/dups.txt"):
    if l.startswith("TWO TYPES"):
        print("  NEW " + l.rstrip())
if bad:
    print("FAIL: %d symbol(s) defined twice; give one of them another name, or list it in progress/dups-known.txt" % len(bad))
if two:
    print("FAIL: %d global(s) with two types or linkages: give every declaration the type and the linkage of the definition (or a macro on it)" % two)
if bad or two:
    sys.exit(1)
print("PASS: no symbol defined twice that progress/dups-known.txt does not list, and one type and linkage for each global")
PY
# ... and the size of our globals (build/dataextent.py): an identical
# function that reads or writes past the end of our global (retail's object
# is larger), or two globals of ours that are one retail address, fails
# unless progress/dataextent-known.txt lists it. The SPAN and END lines of
# out/progress/dataextent.txt are signs to examine, not failures.
echo
echo "sizes of the globals (build/dataextent.py, dfbhd.exe):"
python3 build/dataextent.py --image=out/reference/dfbhd.exe \
    --ours=src/built/Release/dfbhd-link/dfbhd.exe --map=src/built/Release/dfbhd-link/dfbhd.map \
    --pairs=out/progress/pairs.csv --label=dfbhd.exe --objs=src/built/Release/dfbhd \
    --known=progress/dataextent-known.txt --span --src=src/dfbhd \
    > out/progress/dataextent.txt 2>&1 || true
python3 - <<'PY' || rc=1
import sys
new = [l.rstrip() for l in open("out/progress/dataextent.txt")
       if l.split(" ")[0] in ("PAST", "BEFORE", "MERGED", "SPLIT") and not l.rstrip().endswith("(known)")]
span = sum(1 for l in open("out/progress/dataextent.txt") if l.startswith("SPAN"))
for l in new:
    print("  NEW " + l)
print("  %d SPAN sign(s) to examine (out/progress/dataextent.txt)" % span)
if new:
    print("FAIL: %d access(es) past the end of a global, or one retail address with two globals of ours: give the global retail's size or make them one object, or list it in progress/dataextent-known.txt" % len(new))
    sys.exit(1)
print("PASS: no access past the end of a global of ours, and no retail address with two of our globals, that progress/dataextent-known.txt does not list")
PY
# ... and two definitions in the source with one retail address
# (build/addrdups.py): two objects in our link, one in retail
echo
echo "globals with one retail address (build/addrdups.py, src/dfbhd):"
if python3 build/addrdups.py src/dfbhd; then
    echo "PASS: no two definitions of globals with the same retail address"
else
    echo "FAIL: two definitions of globals with the same retail address: make one a macro to the other"
    rc=1
fi
# ... and the operands of the NEAR functions (ext/tools/nearcheck.py): a
# wrong field, constant, string or callee hides in the noise of a near
# function (the scorer and fndiff blank them). A worklist, not a gate:
# out/progress/nearcheck.csv.
echo
python3 ext/tools/nearcheck.py --label=dfbhd.exe --retail=out/reference/dfbhd.exe \
    --ours=src/built/Release/dfbhd-link/dfbhd.exe --map=src/built/Release/dfbhd-link/dfbhd.map \
    | head -1 || true
# ... and what all of it rested on, kept with the baseline when one is
# recorded
echo
python3 ext/tools/evidence.py || rc=1
[ "$mode" = update ] && [ $rc = 0 ] && cp out/progress/evidence.json progress/evidence.json
if [ "$mode" = update ] && [ $rc = 0 ] && [ -d out/progress/hashes ]; then
    rm -rf progress/hashes && cp -r out/progress/hashes progress/hashes
fi
exit $rc

#!/usr/bin/env bash
# Compile and link: build/build.mk, in parallel.
#
#   build/compile.sh [target...]     (inside the build container)
#
# Targets are build/build.mk's: all (the default), a project by its name
# (CMPRSSH1, REVUPDAT, ...), or any output file. DFSRC_JOBS sets
# the number of parallel jobs (default: the CPU count).
set -e
source "$(dirname "$0")/env.sh"
cd "$REPO"
dfsrc_make "${@:-all}"

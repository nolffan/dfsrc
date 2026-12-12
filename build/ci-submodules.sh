#!/usr/bin/env bash
# Get the submodules for a build without the full history (CI; also good
# for a first checkout on a slow line):
#
#   build/ci-submodules.sh
#
# ext/tools: the commit that this repository records, without history.
# ext/toolchains: the same, but only the directories of TOOLCHAINS (the
# compilers and SDKs that the build uses: build/build.mk, build/env.sh,
# progress/COMPILERS.md), and only their files (a partial clone: git
# fetches no other file). The repository has more toolchains than dfsrc
# uses.
#
# The URLs are those of .gitmodules. They are SSH URLs; CI rewrites them to
# HTTPS (git config url.https://github.com/.insteadOf git@github.com:),
# as both repositories are public. DFSRC_TOOLCHAINS_UPLOAD_PACK=<command>
# sets the upload-pack of the toolchains fetch (a local test from a
# file:// URL needs uploadpack.allowFilter and allowAnySHA1InWant).
set -euo pipefail
cd "$(dirname "$0")/.."

TOOLCHAINS="msvc-5.00-7303 msvc-6.00-8168 msvc-6.00-8447 msvc-6.00-8799
            msvc-6.00-8966 msvc-6.00-9044 msvc-6.00-9782 msvc-7.00-9466
            msvc-7.10-3077 dxsdk-8.1 maxsdk-5.1"

git submodule sync --quiet
git submodule update --init --depth 1 ext/tools

sub=ext/toolchains
sha=$(git ls-tree HEAD "$sub" | awk '{print $3}')
url=$(git config -f .gitmodules "submodule.$sub.url")
url=$(git ls-remote --get-url "$url")         # with the insteadOf rewrite
[ -n "$sha" ] && [ -n "$url" ] || { echo "ci-submodules.sh: no $sub in this commit" >&2; exit 1; }
if [ "$(git -C "$sub" rev-parse HEAD 2>/dev/null)" = "$sha" ]; then
    echo "== $sub: at $sha already"
    exit 0
fi
echo "== $sub: $sha from $url (only: $(tr -s " \n" "  " <<< "$TOOLCHAINS"))"
case "$sub" in ext/toolchains) ;; *) exit 1 ;; esac
rm -rf "$sub"
mkdir -p "$sub"
git -C "$sub" init -q
git -C "$sub" config core.sparseCheckout true
git -C "$sub" config core.sparseCheckoutCone false
{ echo '/*.md'; for d in $TOOLCHAINS; do echo "/$d/"; done; } > "$(git -C "$sub" rev-parse --absolute-git-dir)/info/sparse-checkout"
fetch=(git -C "$sub" fetch -q --depth 1 --filter=blob:none)
[ -n "${DFSRC_TOOLCHAINS_UPLOAD_PACK:-}" ] && fetch+=(--upload-pack="$DFSRC_TOOLCHAINS_UPLOAD_PACK")
"${fetch[@]}" "$url" "$sha"
# (a checkout from an unborn branch writes every file: read-tree keeps to
# the sparse list)
git -C "$sub" update-ref --no-deref HEAD FETCH_HEAD
git -C "$sub" read-tree -mu HEAD
git submodule init "$sub" >/dev/null
echo "== $sub: $(du -sh "$sub" | cut -f1) checked out"

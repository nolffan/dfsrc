# build/linux/deps.sh -- DXVK (ext/dxvk) for the Linux build, sourced by
# the build's and the tests' scripts:
#
#   dfsrc_need_dxvk headers    DXVK Native's DirectX headers (the game's files)
#   dfsrc_need_dxvk full       all of DXVK and its submodules (build/linux/dxvk.sh)
#
# It works in each way the source can come:
#   - a clone with --recursive: nothing to do;
#   - a clone without it: the submodule is fetched (git submodule update);
#   - a download without git's data (GitHub's "Download ZIP"): ext/dxvk is
#     empty, so DXVK is cloned there at the commit that this branch pins
#     (DFSRC_DXVK_COMMIT below; keep it the same as the submodule's).
# It needs git and the network the first time. It stops with a message
# when it cannot.

DFSRC_DXVK_URL=https://github.com/doitsujin/dxvk
DFSRC_DXVK_COMMIT=167f9de161a4f1b71a5e53f6202ac3d241952ae1

dfsrc_die() {
  echo "dfsrc: $*" >&2
  exit 1
}

dfsrc_need_dxvk() {
  local what=${1:-headers}
  local root=${ROOT:?}
  local src=$root/ext/dxvk
  local inner=(include/native/directx)
  [ "$what" = full ] && inner=(include/native/directx include/vulkan include/spirv
                               subprojects/libdisplay-info subprojects/dxbc-spirv)

  # done already?
  if [ -f "$src/include/native/directx/d3d8.h" ]; then
    if [ "$what" = headers ] || [ -f "$src/subprojects/dxbc-spirv/submodules/spirv_headers/include/spirv/unified1/spirv.h" ]; then
      return 0
    fi
  fi
  command -v git > /dev/null || dfsrc_die "git is needed to fetch DXVK (ext/dxvk): install git"

  # DXVK's own source
  if [ ! -f "$src/meson.build" ]; then
    if git -C "$root" rev-parse --is-inside-work-tree > /dev/null 2>&1; then
      echo "dfsrc: fetching the submodule ext/dxvk (the clone was made without --recursive)" >&2
      git -C "$root" submodule update --init ext/dxvk \
        || dfsrc_die "cannot fetch ext/dxvk: run 'git submodule update --init ext/dxvk' and check the network"
    else
      echo "dfsrc: this copy has no git data (a ZIP download?): cloning DXVK into ext/dxvk" >&2
      rm -rf "$src"
      git clone "$DFSRC_DXVK_URL" "$src" \
        && git -C "$src" checkout -q "$DFSRC_DXVK_COMMIT" \
        || dfsrc_die "cannot clone DXVK; better: 'git clone --recursive -b linux-native https://github.com/shaeshame/dfsrc-lin'"
    fi
  fi
  # its submodules (the headers; for the full build, the others too)
  git -C "$src" submodule update --init --depth 1 "${inner[@]}" \
    || git -C "$src" submodule update --init "${inner[@]}" \
    || dfsrc_die "cannot fetch DXVK's submodules (${inner[*]})"
  if [ "$what" = full ]; then
    git -C "$src/subprojects/dxbc-spirv" submodule update --init --depth 1 \
      || git -C "$src/subprojects/dxbc-spirv" submodule update --init \
      || dfsrc_die "cannot fetch the submodule of DXVK's dxbc-spirv"
  fi
  [ -f "$src/include/native/directx/d3d8.h" ] || dfsrc_die "ext/dxvk has no DirectX headers after the fetch"
}

#!/bin/bash
# Builds the XMB Remastered HOME menu (projects/sMenu) for qlaunch-ext.
# Output: projects/sMenu/build-qext/sMenu.dnro  ->  install as sdmc:/qlaunch-ext/menus/menu.dnro
#
# Required (see docs/BUILDING.md):
#   QEXT_DIR        Horizon-OC/qlaunch-ext checkout with submodules (SDL-dlink, libnx-dlink, FFmpeg-dlink)
#   SDL3_PREFIX     staged SDL3 + SDL3_ttf + SDL3_image (+webp) + SDL3_mixer
#   ATMOSPHERE_DIR  Atmosphere checkout (libvapours / libstratosphere headers)
#   LIBNX           libnx (master) install prefix, e.g. .../opt/devkitpro/libnx
set -e
: "${DEVKITPRO:=/opt/devkitpro}"
export DEVKITPRO PATH="$DEVKITPRO/tools/bin:$DEVKITPRO/devkitA64/bin:$DEVKITPRO/portlibs/switch/bin:$PATH"
for v in QEXT_DIR SDL3_PREFIX ATMOSPHERE_DIR LIBNX; do
  [ -n "${!v}" ] || { echo "error: set $v (see docs/BUILDING.md)"; exit 1; }
done
cd "$(dirname "$0")/../projects/sMenu"
make -f qext.mk -j"$(getconf _NPROCESSORS_ONLN)" QEXT_DIR="$QEXT_DIR" SDL3_PREFIX="$SDL3_PREFIX" \
     ATMOSPHERE_DIR="$ATMOSPHERE_DIR" LIBNX="$LIBNX" "$@"
echo "built: $(pwd)/build-qext/sMenu.dnro"

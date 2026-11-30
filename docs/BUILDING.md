# Building sLaunch XMB Remastered

This repo is the sLaunch v2.5.2 tree with the XMB Remastered changes. Only the HOME menu (`projects/sMenu`, built for qlaunch-ext) and `projects/sSystem` (non-blocking power requests) differ from upstream.

## Toolchain
- devkitPro (`devkitA64`, `switch-dev`, `switch-curl`, `switch-zlib`, `switch-mbedtls`, `switch-freetype`, `switch-harfbuzz`, `switch-libpng`, `switch-libopus`, `switch-opusfile`, `switch-libogg`, `switch-bzip2`, `switch-cmake`, `switch-pkg-config`) and `uam`.
- macOS or Linux with cmake, ninja and python3.

## Dependencies the menu build needs
| Variable | What |
|---|---|
| `QEXT_DIR` | [qlaunch-ext](https://github.com/Horizon-OC/qlaunch-ext) checkout **with submodules** (SDL-dlink + neko3d, libnx-dlink, FFmpeg-dlink configured) |
| `SDL3_PREFIX` | Static staging prefix with SDL3 (from SDL-dlink), SDL3_ttf 3.2.2, SDL3_image 3.4.8 (+ libwebp 1.4.0, static, PIC) and SDL3_mixer 3.2.4 |
| `ATMOSPHERE_DIR` | Atmosphère source (libvapours / libstratosphere headers) |
| `LIBNX` | libnx **master** installed to a prefix (`…/opt/devkitpro/libnx`) |

## Build
```sh
export QEXT_DIR=… SDL3_PREFIX=… ATMOSPHERE_DIR=… LIBNX=…
./scripts/build-menu.sh
# -> projects/sMenu/build-qext/sMenu.dnro   (install as sdmc:/qlaunch-ext/menus/menu.dnro)
```

### Check before installing (recommended)
Every symbol the menu imports must exist in the loader or in sLaunch's `lib/*.dnro`. Otherwise the menu won't load.
```sh
aarch64-none-elf-nm -D -u projects/sMenu/build-qext/sMenu.elf | awk '{print $NF}' | sort -u > imports.txt
```
Compare `imports.txt` against the loader's exports and the dynamic symbols of `sdl3.dnro`, `ffmpeg.dnro`, `neko3d.dnro`, `json.dnro`, `miniini.dnro` and `xxhash.dnro` from your SD card. Zero missing means it's safe.

## In-game overlay (`extras/quick-settings-overlay`)
```sh
cd extras/quick-settings-overlay
export DEVKITPRO=/opt/devkitpro PATH=/opt/devkitpro/devkitA64/bin:/opt/devkitpro/tools/bin:$PATH
make -j8            # -> quick-settings.ovl
bash host/build.sh  # optional: renders PNG previews on your computer
```
It talks to Horizon-OC (`hoc:clk`) through the vendored client in `third_party/hocclk`.

## Ultrahand with the R3 trigger (`extras/ultrahand`)
```sh
git clone --branch v2.6.0 --recursive https://github.com/ppkantorski/Ultrahand-Overlay
cd Ultrahand-Overlay
patch -p1 < /path/to/extras/ultrahand/r3-quick-settings-trigger.patch
make -j8 LIBNX=<libnx at commit 511a041^>/opt/devkitpro/libnx   # -> ovlmenu.ovl
```
Ultrahand 2.6.0 builds against an older libnx (the parent of commit `511a041`). Install `ovlmenu.ovl` to `sdmc:/switch/.overlays/`.

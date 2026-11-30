# sLaunch XMB Remastered

![version](https://img.shields.io/badge/version-1.0.0-white) ![based on](https://img.shields.io/badge/based%20on-sLaunch%202.5.2-lightgrey) ![layout](https://img.shields.io/badge/layout-XMB%20%2F%20PS3-white) ![license](https://img.shields.io/badge/license-GPLv3-lightgrey)

**A PS3-style XMB HOME menu for modded Nintendo Switch consoles.** It adds a Quick Settings panel, live weather, smooth animations and an Apps column, and there's a matching in-game Quick Settings overlay.

<p align="center">
  <img src="docs/screenshots/xmb-apps.jpg" width="49%" alt="XMB Apps column">
  <img src="docs/screenshots/lock-screen.jpg" width="49%" alt="Lock screen with weather">
</p>
<p align="center">
  <img src="docs/screenshots/options.jpg" width="49%" alt="Options menu (X)">
  <img src="docs/screenshots/xmb-media.jpg" width="49%" alt="XMB Media column">
</p>
<p align="center">
  <img src="docs/screenshots/xmb-settings.jpg" width="62%" alt="XMB Settings column">
  <img src="docs/screenshots/quick-settings.jpg" width="27%" alt="Quick Settings panel (hold R)">
</p>

## ⬇️ Download

| Package | What's inside | Get it |
|---|---|---|
| **Menu** (most people) | XMB Remastered HOME menu + panel fonts | [**slaunch-xmb-remastered.zip**](https://github.com/SKY1XS/slaunch-xmb-remastered/releases/latest/download/slaunch-xmb-remastered.zip) |
| **Complete** | Menu + in-game Quick Settings overlay + Ultrahand with the hold-R3 trigger | [**slaunch-xmb-remastered-complete.zip**](https://github.com/SKY1XS/slaunch-xmb-remastered/releases/latest/download/slaunch-xmb-remastered-complete.zip) |
| **Drifting sticks?** | Menu with [StickGuard NX](https://github.com/SKY1XS/nx-stickguard) built in | [**xmb-remastered-stickguard.zip**](https://github.com/SKY1XS/nx-stickguard/releases/latest/download/xmb-remastered-stickguard.zip) |

Or browse the files ready to copy: [`sdcard/`](sdcard) (menu) and [`sdcard-extras/`](sdcard-extras) (in-game panel).

### You also need (install these first)
| Package | Version | Link |
|---|---|---|
| Atmosphère (custom firmware) | 1.12.x | [Atmosphere-NX/Atmosphere](https://github.com/Atmosphere-NX/Atmosphere/releases) |
| sLaunch (the base this runs on) | **v2.5.2** | [etonedemid/slaunch](https://github.com/etonedemid/slaunch/releases/tag/v2.5.2) |
| *Optional:* Horizon-OC (extra temperature sensors, smoother panel) | 2.6.x | [Horizon-OC](https://github.com/Horizon-OC/Horizon-OC/releases) |
| *Optional, Complete package:* nx-ovlloader | 2.0.x | [ppkantorski/nx-ovlloader](https://github.com/ppkantorski/nx-ovlloader/releases) |

## ⚡ Easy install

1. Install Atmosphère and **sLaunch v2.5.2** (above) and boot into CFW once.
2. Download a package from the table.
3. Put the SD card in your computer (or use Hekate → Tools → USB Tools → SD Card).
4. **Unzip it to the root of the SD card** and let it merge and overwrite.
   *Or run the installer, which backs up your old files first:* `python3 tools/install.py <SD path>` (add `--extras` for the in-game panel).
5. On the Switch: sLaunch **Theming → Layout → XMB**, and turn on **PS3 style**.
6. **Fully restart** the console (Power → Restart). The menu only changes after a restart.

### Where the files go
```
SD card root
├── qlaunch-ext/
│   └── menus/
│       └── menu.dnro            ← the XMB Remastered HOME menu (replaces sLaunch's)
├── slaunch/
│   └── fonts/
│       └── qs/
│           ├── Roboto-Regular.ttf   ← Quick Settings font
│           └── Roboto-Medium.ttf
└── switch/                      ← Complete package only
    └── .overlays/
        ├── quick-settings.ovl   ← in-game Quick Settings (hold R3)
        └── ovlmenu.ovl          ← Ultrahand 2.6.0 + R3 trigger (back up yours!)
```
Optional: `sdcard/slaunch/config-examples/shortcuts.example.txt` shows how to add homebrew to the **Apps** column ([guide](docs/INSTALL.md#2-apps-column-optional)).

### Controls
| Where | Button | Does |
|---|---|---|
| HOME / lock screen | **Hold R** | Quick Settings panel |
| HOME | **L / R**, Left / Right | Switch categories (wraps around) |
| HOME | **X** | Options |
| In a game (Complete) | **Hold R3** | In-game Quick Settings |
| Panel | **A** on a slider | Reset it · **B** or **R** closes |

---

## Features

### HOME menu (XMB, PS3 style)
- **Animated intro.** Category icons drop in one by one from left to right, then the entries roll in like a wheel. The intro replays every time the menu comes up: boot, wake, or back from an app.
- **Smooth navigation.**
  - L / R and Left / Right switch categories and wrap around.
  - Lists wrap top ↔ bottom with a glide instead of a snap.
  - Entries roll in on every column change.
  - The right stick navigates too.
- **Apps column** next to Games. YouTube, Discord and any homebrew shortcut tagged `Apps` go here, with the most recently opened one on top.
- **Column order:** Games · Apps · Homebrew · Media · Network · User · Settings. RetroArch playlist columns are hidden.
- **12-hour clock** and a month/day date everywhere. The lock screen reads like *"Monday, November 30"*.
- **Live weather** (°F) under the clock on HOME and on the lock screen.
  - Your location comes from your IP, cached for a day. Forecast from [Open-Meteo](https://open-meteo.com), with no API key, refreshed every 15 minutes.
  - Smooth vector icons: sun, moon, clouds, rain, drizzle, thunder, snow, fog, wind.
- **Welcome screen** with your nickname and a startup jingle, on boot and after waking.
- **Launch / close / return animations:**
  - Launching a game: a bounce, then a fade.
  - Closing a game: an ease to black and back.
  - Pressing HOME in a game: the game's last frame shrinks and melts into the menu.
- **Options (X)** slides down from the top, with a gliding highlight. Touch works.
- **Discord**: HOME on Discord goes home. Opening Discord while a game runs asks to close the game first.

### Quick Settings panel (hold **R** on any screen, including the lock screen)
- Slides in from the right. Black and white, Roboto font, every element aligned on a shared grid.
- **Status card:** battery and a temperature sensor (System / CPU / GPU / Memory / Board / Battery), each rated *Optimal / Warm / Hot*. Change the sensor with Left/Right, A or a tap.
- **System Music card:** track name, previous / play-pause / next, repeat (all / one), shuffle, and a progress bar with times.
- **Sliders:** Main Volume (the real console volume, same as the volume buttons), Music, Sound Effects, Brightness. Press A on a slider to reset it.
- **Switches:** Airplane Mode, Wi-Fi, Bluetooth.
- **Power row:** Sleep, Restart, Power Off, Hekate.
  - Mariko consoles get a plain reboot, which lands in Hekate through the modchip.
  - Erista consoles get a payload reboot.
- Gliding focus ring, full touch support (tap, drag a slider, tap outside to close), and navigation sounds.
- If [Horizon-OC](https://github.com/Horizon-OC/Horizon-OC) is installed, it briefly raises the clocks while the panel slides, so the slide stays at 60 fps. Without it, the panel still works.

### In-game Quick Settings (optional, `extras/`)
- The same panel as a Tesla overlay, over any game or app. Open it by **holding R3** (the right stick button) for about 0.3 s.
- It controls the HOME menu's music (`music.txt`) and sound-effect volume, so both panels stay in sync.
- It needs [Ultrahand Overlay](https://github.com/ppkantorski/Ultrahand-Overlay) 2.6.0 with the small trigger patch in `extras/ultrahand/`.

---

## More docs
- Full install guide, Apps column, Mariko tip, troubleshooting: [docs/INSTALL.md](docs/INSTALL.md)
- Building from source: [docs/BUILDING.md](docs/BUILDING.md)
- What changed: [CHANGELOG.md](CHANGELOG.md)

> **Drifting sticks (hall/TMR replacements)?** Grab the build with [StickGuard NX](https://github.com/SKY1XS/nx-stickguard) built in. It ignores boot drift and real pushes work straight away.

## Uninstall
Put your original `menu.dnro` back (or reinstall sLaunch v2.5.2) and restart.

## Credits
- **[sLaunch](https://github.com/etonedemid/slaunch)** by etonedemid. This project is a fork of it (GPLv3).
- **[uLaunch](https://github.com/XorTroll/uLaunch)** by XorTroll & contributors, which sLaunch is based on (GPLv2).
- **[qlaunch-ext](https://github.com/Horizon-OC/qlaunch-ext)**, the loader the menu runs in.
- **switch-quick-settings** by VelizarSeleznev, the base of the in-game overlay (GPLv2).
- **[Ultrahand Overlay](https://github.com/ppkantorski/Ultrahand-Overlay)** by ppkantorski.
- **Roboto** (Apache 2.0) and Roboto Flex / Material Symbols (OFL / Apache 2.0) fonts by Google.
- Weather data by [Open-Meteo](https://open-meteo.com). Location by ipinfo.io / ip-api.com.

## License
GPLv3, same as sLaunch. See [LICENSE](LICENSE) and [THIRDPARTY.md](THIRDPARTY.md). The in-game overlay in `extras/quick-settings-overlay` stays under its own GPLv2 license.

*Not affiliated with Nintendo or Sony. Use at your own risk.*

# Installing sLaunch XMB Remastered

## Requirements
- A modded Switch with **Atmosphère 1.12.x**.
- **sLaunch v2.5.3** installed and working (it provides the loader, libraries and assets XMB Remastered runs on).
- Optional: [Horizon-OC](https://github.com/Horizon-OC/Horizon-OC). The panel uses it for extra temperature sensors and a smoother slide.

## 1. The menu
1. Back up `sdmc:/qlaunch-ext/menus/menu.dnro`.
2. Copy the release zip's `qlaunch-ext/` and `slaunch/` folders to the SD root, and let it overwrite files.
3. In sLaunch: **Theming → Layout → XMB**, and turn on **PS3 style**.
4. Restart the console fully (Power → Restart). Replacing `menu.dnro` does nothing until a restart.

## 2. Apps column (optional)
YouTube (the official app) and Discord go into **Apps** automatically. To add homebrew:
1. Open `sdmc:/slaunch/config/users/<your user>/settings.txt` and make sure it has `retroarch=1` (that switch also enables shortcuts).
2. Create `shortcuts.txt` in the same folder. One line per app, fields separated by **TABs**:
   ```
   /switch/Switify/Switify.nro	Spotify		Apps	sdmc:/slaunch/icons/apps/spotify.png
   ```
   (nro path, name, arguments, category, icon). See `sdcard/slaunch/config-examples/shortcuts.example.txt`.
3. Restart.

Homebrew opened from the menu runs in **applet mode** (little memory) unless you set a homebrew donor: on a fully installed game, open **Options (X) → More → Use as homebrew donor**. Apps like Switify need this.

### Homebrew games in the Games column
Game ports (Black Ops II, Skate 3 and so on) can sit in **Games** instead of **Homebrew**. List their .nro paths, one per line, in `sdmc:/slaunch/config/hb_games.txt`:
```
sdmc:/switch/skate3.nro
sdmc:/switch/t6game/t6zm.nro
```
They move over the next time the menu rebuilds its list (a restart always does it). Lines starting with `#` are ignored.

To hide a port's .nro once it has its own forwarder (so it doesn't appear twice), list it the same way in `sdmc:/slaunch/config/hb_hidden.txt`.

## 3. In-game Quick Settings (optional)
1. Build or download `quick-settings.ovl` and put it in `sdmc:/switch/.overlays/`.
2. Install Ultrahand Overlay 2.6.5 **built with** `extras/ultrahand/r3-quick-settings-trigger.patch` (see [BUILDING.md](BUILDING.md)).
3. In a game, hold **R3** for about 0.3 s. The panel opens about a second later. It won't open over the HOME menu, which has its own panel on R.

## Files XMB Remastered creates
| Path | What |
|---|---|
| `slaunch/cache/weather.txt`, `weather_loc.txt`, `weather.log` | weather cache and log |
| `slaunch/cache/apps_recent.txt` | Apps column order |
| `slaunch/cache/menu_up` | exists while the HOME menu has the screen (the in-game trigger checks it) |
| `slaunch/cache/qs_open` | exists while the HOME panel is open |
| `slaunch/cache/qs_music_path.txt`, `qs_durations.txt` | shared with the in-game panel's music card |

## Mariko tip
On Mariko/modchip consoles, a payload reboot hangs the console. XMB Remastered already uses a plain reboot for its Hekate button. For the system's own power menu, set `power_menu_reboot_function = str!normal` in `atmosphere/config/system_settings.ini`.

## Troubleshooting
- **Menu didn't change:** you didn't fully restart.
- **Panel text uses the console font:** the Roboto files are missing from `slaunch/fonts/qs/`.
- **No weather:** the console needs internet. It retries every 30 s; see `slaunch/cache/weather.log`.
- **Crash or black screen:** put your backup `menu.dnro` back, then send `slaunch/boot.log` and any `atmosphere/crash_reports/*_0100000000001000.log` in an issue.

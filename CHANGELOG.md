# Changelog

## v1.0.0 (2026-11-30)
First public release, based on sLaunch v2.5.2.

### HOME menu
- XMB/PS3: animated intro (categories drop in, entries roll in like a wheel), roll-in on every column change, wrap-around columns (L/R and Left/Right), gliding list wrap, right-stick navigation.
- Apps column (YouTube, Discord, shortcuts tagged `Apps`), recent-on-top; new column order; RetroArch playlist columns hidden.
- 12-hour clock and month/day dates everywhere.
- Live weather on HOME and the lock screen (IP location, Open-Meteo, vector icons).
- Welcome screen + jingle on boot and wake; intro replays whenever the menu comes up.
- Launch bounce + fade; close-app ease out/in; HOME-from-game crossfade from the game's last frame; the menu fades in on every load.
- Options (X) slides down with a gliding highlight and touch.
- Discord: HOME returns home; asks to close a running game first.

### Quick Settings (hold R)
- New panel: status card with selectable temperature sensors, System Music card, Main Volume / Music / Sound Effects / Brightness sliders, Airplane / Wi-Fi / Bluetooth, Sleep / Restart / Power Off / Hekate.
- Roboto font, grid-aligned layout, gliding focus ring, full touch, nav sounds.
- Pre-warmed on R-down (no first-open stall); optional Horizon-OC clock boost while sliding.

### Stability
- Power requests no longer block (Restart / Power Off / Hekate could freeze the console).
- Hekate button: plain reboot on Mariko, payload reboot on Erista.
- Weather worker is joined before the menu shuts down.
- The panel checks that Horizon-OC is running before connecting, so it never hangs waiting for it.

### Extras
- In-game Quick Settings overlay (same design), opened by holding R3 via a small Ultrahand 2.6.0 patch.

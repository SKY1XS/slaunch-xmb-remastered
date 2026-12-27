# Changelog

## v1.2.0 (2026-12-26)
Now based on **sLaunch v2.6.0** (build 37).

### From sLaunch v2.6.0
- Moving from uLaunch, CardsNX or HomeNX: sLaunch offers to bring over your folders, order, names, hidden games, homebrew, icons, covers and wallpapers (Theming > Bring over a setup).
- The installer lists and removes what would put another menu back over sLaunch.
- Bluetooth, Music, Network and Themes show their icons in every layout.
- Plus the rest of the [v2.6.0 changes](https://github.com/etonedemid/slaunch/releases/tag/v2.6.0).

### XMB Remastered
- Every XMB Remastered feature carried over unchanged, including the HOME-from-game crossfade alongside v2.6.0's new HOME handling.
- Homebrew game ports listed in `sdmc:/slaunch/config/hb_games.txt` show in the **Games** column instead of **Homebrew** (see docs/INSTALL.md).
- Homebrew listed in `sdmc:/slaunch/config/hb_hidden.txt` is left out of the XMB (for ports that have their own forwarder).

## v1.1.0 (2026-12-07)
Now based on **sLaunch v2.5.3** (build 34).

### From sLaunch v2.5.3
- Games no longer crash the console's audio (2162-0002) while the menu is in the background.
- No more freeze after closing a game with a big library.
- Homebrew can be renamed (X > Rename) and given custom icons.
- Restart, Power Off and Hekate close the running game first, so they never hang with a game open.
- Plus the rest of the [v2.5.3 changes](https://github.com/etonedemid/slaunch/releases/tag/v2.5.3).

### XMB Remastered
- Every XMB Remastered feature carried over unchanged.
- Restart / Power Off keep the non-blocking request, combined with v2.5.3's close-the-game-first step.
- Fixed: after pressing HOME in a game, the cursor could jump to a different game when the list refreshed. It now stays on the same entry.

### Extras
- Ultrahand hold-R3 trigger updated to **Ultrahand 2.6.5**.

## v1.0.0 (2026-11-30)
First public release, based on sLaunch v2.5.2. It's the 32nd build of the menu; see *Development history* below.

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

---

## Development history (private builds before v1.0.0)

| Builds | Date | What came in |
|---|---|---|
| prototypes | Nov 27–28 | Binary-patched sLaunch: 12-hour clock, Apps column, YouTube/Discord in Apps, recent-on-top |
| 1–7 | Nov 28 | Rebuilt from source. First Quick Settings panel (R hold), nav sounds, XMB intro, column order, Main Volume slider, non-blocking power requests, Mariko-safe Hekate reboot |
| 8–11 | Nov 29 | Touch on the panel, Roboto restyle, grid-aligned layout, selectable temperature sensors, vector icons, wheel roll-in, live weather (HOME + lock screen) |
| 12–19 | Nov 29 | Ease slide, gliding list wrap, launch bounce + fade, Discord flow, music/SFX defaults, cards-first drawing, persisted volume |
| 20–24 | Nov 29 | Gliding focus rings, Options slide-down + touch, close-app fade, crash fix (volume), panel pre-warm (no first-open stall), clock boost while sliding |
| 25–32 | Nov 29–30 | Close-fade timing, weather/Horizon-OC stability fixes, HOME-from-game crossfade from the game's last frame |
| 33–34 | Dec 7 | Rebased on sLaunch v2.5.3; Ultrahand 2.6.5; cursor kept on the same entry after a list refresh |
| 35–36 | Dec 7 | hb_games.txt (ports in the Games column) and hb_hidden.txt (hide homebrew) |
| 37 | Dec 26 | Rebased on sLaunch v2.6.0 |

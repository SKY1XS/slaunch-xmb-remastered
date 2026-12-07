# Ultrahand: hold R3 for Quick Settings

`r3-quick-settings-trigger.patch` adds one feature to [Ultrahand Overlay](https://github.com/ppkantorski/Ultrahand-Overlay) **v2.6.5**: holding the right stick button (R3) for about 0.3 s inside a game or app opens `sdmc:/switch/.overlays/quick-settings.ovl` directly.

- A quick R3 click (under 0.3 s) is left to the game.
- It doesn't fire while the XMB Remastered HOME menu has the screen (`sdmc:/slaunch/cache/menu_up`) or while the HOME panel is open (`sdmc:/slaunch/cache/qs_open`).
- Ultrahand's normal combo and swipe still work.

Build steps are in [../../docs/BUILDING.md](../../docs/BUILDING.md). Ultrahand is © ppkantorski, GPLv2.

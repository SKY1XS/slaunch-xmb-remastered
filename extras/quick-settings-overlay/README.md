# In-game Quick Settings overlay

A Tesla overlay that draws the same Quick Settings panel as the XMB Remastered HOME menu, over any game or app.

- Status card (battery + selectable temperature sensor), System Music card (drives the HOME menu's music), Main Volume / Music / Sound Effects / Brightness, Airplane / Wi-Fi / Bluetooth, Sleep / Restart / Power Off / Hekate.
- Opens on the right side (`sdmc:/config/quick-settings/side` = `R`). Log: `sdmc:/config/quick-settings/log.txt`.
- Temperatures and clocks come from Horizon-OC (`hoc:clk`) when it's installed.
- The layer width must stay a multiple of 32 px (480). Other widths draw garbage.

Build: `make -j8` (see [../../docs/BUILDING.md](../../docs/BUILDING.md)). Install to `sdmc:/switch/.overlays/quick-settings.ovl` and use Ultrahand with the R3 trigger patch from `../ultrahand/`.

Based on [switch-quick-settings](https://github.com/VelizarSeleznev/switch-quick-settings) by VelizarSeleznev (GPLv2). The original screenshots are in `docs-original/`. Fonts: Roboto Flex (OFL) and Material Symbols (Apache 2.0); licenses are in `fonts/`.

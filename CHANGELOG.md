# Changelog – dragon_gfx (graphics mod for "The I of the Dragon")

All notable changes to `dragon_gfx.dll`. Versions up to v45 were counted as v1, v2, …; from v0.45 on the version is shown as v0.XX.

## v0.71 – 2026-11-30
- All INI sections and keys renamed to English (e.g. `[Aufloesung]` -> `[Display]`, `[Grafik]` -> `[Graphics]`, `NebelAus` -> `FogOff`). Settings from an old INI are taken over automatically at the first start and the old entries are removed.
- All source code and INI comments are now in English.

## v0.70 – 2026-11-29
- New submenu **Resolution and window**: resolution list (AUTO = desktop, 1280x720 … 5120x2160), window mode **fullscreen / window / borderless window** (`[Display] WindowMode`), preview of the matching HUD size, restart hint. Takes effect after a game restart.
- Exclusive fullscreen now also supports HUD scaling (the game is offered an extra display mode for its virtual resolution). If fullscreen fails, the mod falls back to a borderless window automatically.
- Window mode: normal window with title bar, client area = selected resolution, centred.
- HUD scale steps 350 % and 400 % added; HUD AUTO shows the computed value.

## v0.69 – 2026-11-27
- Statistics box can be dragged with the mouse while the menu is open (`[Overlay] StatisticsX/StatisticsY`), button to reset its position.
- Menu reorganised into fold-out submenus: Image and view, HUD and displays, Free Cam, Minimap, Controls, Debug.
- New switch for the info bar at the top.

## v0.68 – 2026-11-27
- New **statistics display**: VRAM usage of the game (DXGI, Windows 10+), RAM, loaded textures and vertex/index buffers (count + MB), draws and triangles per frame (`[Overlay] Statistics`).
- The "target circle off" switch was removed: with HUD off the target circle is always hidden, spell ground effects stay visible.

## v0.67 – 2026-11-27
- HUD off hides only the target circle; ground effects of spells stay visible.

## v0.64 – v0.66 – 2026-11-27
- Terrain is drawn up to the full view distance (`[Graphics] FullTerrain`); the game's lower internal far plane is overridden with the registry values (takes effect after restart).
- View distance / object distance options up to 9000 / 12000.

## v0.60 – v0.63 – 2026-11-27
- Option to turn off the distance fog (`[Graphics] FogOff`).
- Free Cam: the game keyboard is now reliably blocked while Free Cam is active; controls hint can be switched off (`[Overlay] FreeCamHint`).
- HUD off keeps spell effects visible.

## v0.59 – 2026-11-27
- **Free Cam** (taken over from the trainer): detach the camera from the dragon, WASD/mouse, own key (`[Overlay] FreeCamKey`, default Page Down).

## v0.48 – v0.58 – 2026-11-27
- Frame time graph (`[Overlay] FrametimeGraph`).
- HUD off/on key (`[Overlay] HudKey`, default Scroll Lock) for screenshots; menus stay visible.
- Target circle hidden with the HUD; animal/unit layers stay visible.
- Frame capture shows the calling game functions (debugging).

## v0.45 – v0.47 – 2026-11-26
- Mod folder renamed to `dragon_gfx-mod`; version shown in the menu title bar.
- Slider for the terrain recalculation pacing after terrain spells (`[Graphics] ShadowTargetFps`).
- Rebindable menu key.
- Debug options in `[Debug]` (log, frame capture, profiles, texture dump), all off by default.

## v29 – v44 – 2026-11-25 / 2026-11-26
- **Minimap**: move to any corner or drag freely, size 50–200 %, coordinates below the map, flight boundary outline (rotatable, expandable), optional unexplored-map background, on/off.
- Menu size buttons (− / +), German/English language switch, tooltips for every option.
- Fixes for the main menu being enlarged when the game is started via Steam (resolution change hook, foreign SetViewport calls from the Steam overlay are passed through).

## v23 – v28 – 2026-11-25
- Fixed hitches: static D3DX loaded and freed advapi32/user32 on every use (`[Graphics] D3DXFix`).
- Terrain/shadow recalculation after terrain spells no longer locks frames to 30 ms (`[Graphics] ShadowBudgetMs`, `ShadowTargetFps`, `ShadowMinMs`).
- Sampling profiler for slow frames and hitches (debugging).

## v11 – v16 – 2026-11-23
- In-game **graphics settings** submenu (quality, shadows, view distance, anti-aliasing, VSync, …) with hardware check of unsupported values.
- Fix for FOV build-up and a crash at 0x469B23 (backbuffer lock with MSAA).
- Help texts for every graphics setting; menus rendered in a 4:3 stage with black sides.

## v3 – v10 – 2026-11-22 / 2026-11-23
- **Widescreen**: Hor+ field of view, FOV slider, borderless window.
- **HUD scaling** via a virtual game resolution (e.g. 1720x720 on 3440x1440) with the image rendered at full resolution.
- Fixes for shadows, render targets and vertex buffer handling on level changes.

## v1 – v2 – 2026-11-22
- First version: overlay with FPS display, FPS limiter slider, overlay mouse.

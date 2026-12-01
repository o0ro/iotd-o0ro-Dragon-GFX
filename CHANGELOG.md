# Changelog – dragon_gfx (graphics mod for "The I of the Dragon")

All notable changes to `dragon_gfx.dll`. Versions up to v45 were counted as v1, v2, …; from v0.45 on the version is shown as v0.XX.

## v0.98 – 2026-12-01
- NetWing panel: when netwing.dll (multiplayer mod) is loaded, its overlay text (role, ping, event log) is drawn at the top centre during play. No effect without netwing.dll.

## v0.97 – 2026-12-01
- Fix: if only `dragon_gfx.dll` was copied into the game folder, the folder `dragon_gfx-mod` was missing and no setting could be saved (everything was back to default after a restart). The mod now creates the folder itself. If it still cannot write there (e.g. no write permission), the menu shows "SETTINGS CANNOT BE SAVED".

## v0.96 – 2026-12-01
- Minimap performance: the game rewrites the minimap images every frame, and drawing them made the CPU wait for the graphics card (minimap off was about +25 FPS). The mod now copies the images into a ring of its own video textures and draws those instead, so nothing waits. Switch **Map copy** in the minimap menu (`[Minimap] TexCopy`, on by default) for comparison.
- The map update slider from v0.95 is removed again (a lower rate only made the map flicker).
- The mouse cursor is no longer hidden behind the minimap outline and frame: they are now drawn before the cursor.

## v0.95 – 2026-12-01
- Minimap menu: new slider **Map update** (every frame / 30 / 20 / 10 / 5 / 2 / 1 per second). The game rewrites the minimap images every frame, and each time the CPU has to wait for the graphics card. A lower rate gives more FPS; icons and position still move smoothly, only revealing the map is delayed. INI `[Minimap] UpdateHz` (0 = every frame, default).

## v0.94 – 2026-12-01
- New submenu **Shadows per type**: highest shadow resolution separately for dragon, creatures, lairs, civilians and humans/city (STD = by distance as in the game, 4096 … 128, or simple). Takes effect immediately; the menu shows how many shadow casters of each type are in view. INI section `[Shadows]`.
- **Shadow steps** (game setting `LODs`, 3 – 6): with 6 the game also creates 512/256/128 shadow sizes, needed for small values. The distance steps stay as with 3. Restart needed.

## v0.93 – 2026-12-01
- Performance fix: the moved/scaled minimap made the CPU wait for the graphics card on every minimap element (its helper vertex buffer was locked while still in use), so CPU and GPU ran one after the other. With high GPU load (e.g. large shadows) most of the frame time was spent waiting there. The helper buffer is now dynamic and locked with DISCARD. For comparison the MINIMAP menu has a switch **Minimap buffer: fast / old** (`[Minimap] SyncLock`).

## v0.92 – 2026-11-30
- Statistics: new line **ADDRESS SPACE used / max MB** – the memory limit of the 32-bit game (4096 MB). If it is full the game crashes (e.g. shadow resolution 8192). Tooltip explains VRAM as used / allowed by Windows.

## v0.91 – 2026-11-30
- Fix: shadow resolution 8192 made the game crash at start. The 32-bit game runs out of address space, a later vertex buffer for the clouds cannot be created and the game does not check that. 8192 is removed; a stored value above 4096 is set back to 4096 at start (note in the graphics menu).

## v0.90 – 2026-11-30
- Graphics settings: "Shadow texture" renamed to **Shadow resolution**, new values 4096 and 8192 (the game has no upper limit; 8192 needs 350–700 MB video memory, restart needed).
- Shadow distance: new values 300, 500 and 1000 (sharp character shadows further away, costs FPS; takes effect immediately).

## v0.89 – 2026-11-30
- Screenshot label: shadow texture resolution added (`SHADOW RES`).

## v0.88 – 2026-11-30
- Fix: crash with a high HUD size for the resolution (e.g. 1920x1080 at 350 % = game resolution 548x308). The HUD size is now limited so the game resolution stays at least 640x360; the menu shows the limit (`-> MAX 300%`).

## v0.87 – 2026-11-30
- Fix: with HUD size 100 % (and below 720 px height) the game menus were stretched over the full width, because the 4:3 menu area needs the HUD scaling path. That path now also runs at 100 % (factor 1) while the menu bars are on.

## v0.86 – 2026-11-30
- Screenshot label: shows the HUD size (and the internal HUD resolution when scaled). While the SCREENSHOTS menu is open the label is shown and can be dragged with the mouse; a button puts it back to the bottom left. INI: `[Overlay] ShotLabelX`, `ShotLabelY`.

## v0.85 – 2026-11-30
- Fix: minimap options did not work at all with HUD size 100 % (always the case below 720 px height, e.g. 1920x540). The minimap code needed the HUD scaling buffers; it now works without them.

## v0.84 – 2026-11-30
- Fix: minimap options (position, size, outline …) did not work at low game heights such as 1920x540, because the game draws the map smaller there. The detection now scales with the game height.

## v0.83 – 2026-11-30
- Resolution list: 1440x1080 (4:3), 1920x810 (21:9) and 1920x540 (32:9) added.

## v0.82 – 2026-11-30
- Free Cam position memory (FREE CAM menu): 3 slots, each stores the camera location and view direction in the INI (`[FreeCam] Pos1..Pos3`). Load jumps there (and turns Free Cam on), also after a game restart – for screenshots with different settings from the same spot.

## v0.81 – 2026-11-30
- Screenshots: key F9 (changeable in the new SCREENSHOTS menu) saves the game image as PNG to `dragon_gfx-mod/screenshots`. The mod menu and displays are hidden for it. Optionally the main graphics settings are written small at the bottom left into the image (off / small / large). INI: `[Overlay] ShotKey`, `ShotLabel`.

## v0.80 – 2026-11-30
- Photo mode key: default is now F8 (Home is often the menu key). If the photo key collides with another key of the mod, F8 (or P) is used instead. Menu and HUD keys can no longer be rebound to the photo key.

## v0.79 – 2026-11-30
- Photo mode: in free cam, the photo key (default Home, changeable in the FREE CAM menu) freezes the camera and hides the game HUD, info bar, frame time graph, statistics and minimap frame for clean screenshots. Press again to move on. The game itself keeps running.
- Color correction (new submenu): brightness, contrast, color warmth and vignette, applied immediately in game (not in menus). INI section `[Color]`.

## v0.78 – 2026-11-30
- Graphics settings: LOD factor moved next to view distance and object distance. Tooltips explain how they depend on each other: objects are drawn up to the smaller of the object distance and their own model distance, which grows with the LOD factor (and geometry).

## v0.77 – 2026-11-30
- Fix (v0.75): raising the view distance in the game had no visible effect, because the camera's far clipping distance stayed at the old value. The projection is now rebuilt on every view distance change (far clip and fog).

## v0.76 – 2026-11-30
- Graphics settings: geometry, LOD factor, disable LOD, effects, clouds, static shadows, sky, bump distance, shadow filter, shadow distance and models in fog now take effect immediately in the game (like the game itself does after a resolution change). Only settings marked with * still need a game restart.

## v0.75 – 2026-11-30
- View distance from the graphics settings now also applies right after loading a savegame (savegames store their own view distance, e.g. 9000).
- The distance fog is updated to the new view distance, so terrain fades into fog instead of ending at a hard edge.

## v0.74 – 2026-11-30
- View distance and object view distance (graphics settings) take effect immediately with "terrain to view distance" on, also when lowered. Before, a lower value only applied after a game restart.

## v0.73 – 2026-11-30
- Menu: no row is wider than the panel any more. FREE CAM: on/off and key are now two separate rows. Shorter texts for terrain update, HUD internal resolution, "press a key", statistics, CPU profile and the files folder. Button texts are cut to the button width as a safeguard (e.g. long key names).

## v0.72 – 2026-11-30
- Key names (menu key, HUD key, free camera key) are shown in English when the menu language is English (e.g. `SCROLL LOCK` instead of the Windows name `Rollen`).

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

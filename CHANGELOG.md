# Changelog – dragon_gfx (graphics mod for "The I of the Dragon")

All notable changes to `dragon_gfx.dll`. Versions up to v45 were counted as v1, v2, …; from v0.45 on the version is shown as v0.XX.

## v1.35 – 2026-12-25
Measured in the game: `FigureBatch` saves about 35 % of the draw calls, but no time (about 15 ms per frame with and without).
- Fixed: the ground was missing since v1.34. Direct3D 8 has two kinds of index buffers with their own lock function; the mod used the
  function of the wrong kind.
- Fixed: for the same reason `FigureBatch` never combined any creature parts in v1.34. It now works.
- `FigureBatch` leaves parts alone while the game uses software vertex processing (combined drawing breaks the state of Direct3D there).

## v1.34 – 2026-12-25
Broken (ground missing, figure batching without effect), fixed in v1.35.
- Faster drawing of creatures: the game draws them bone by bone, up to 11000 draw calls per frame. Parts with the same texture,
  material and lights are now drawn in one call; the picture stays the same. `[Graphics] FigureBatch=0` in `dragon_gfx.ini` switches
  back to the way of the game. `[Debug] FigureTest=1` compares both ways every 10 s and writes the result to the log.
- Less work per draw call: the vertex format and buffer are no longer asked from Direct3D before every call.
- Removed: `CoreTest` of v1.33 (result: the slow CPU cores are not the reason; the sampling profiler costs about 8 % and should stay off).

## v1.33 – 2026-12-25
- Debug only: `[Debug] CoreTest=1` compares three modes every 10 s (normal, only the fast CPU cores, without the sampling profiler) and
  writes the result to the log.
- Removed: the key thread of v1.32 (`KeyThread`, `KeyTest`). The test showed no gain.

## v1.32 – 2026-12-25
- Test version: key queries in a separate thread. No measurable gain, removed again in v1.33.

## v1.31 – 2026-12-25
- Debug only (AUTO PROFILE): `profil_auto.txt` now compares slow frames with the normal frames next to them (time per section, code
  positions, modules, distance between slow frames). Nothing changes in the game.

## v1.30 – 2026-12-25
- Faster minimap with many enemies: every marker on the map requested a new vertex buffer from the graphics driver, which made the
  game wait. The markers now share one buffer; the picture stays the same.

## v1.29 – 2026-12-25
Not tested in the game yet.
- Faster ground drawing: the game draws the ground with thousands of single draw calls per frame although the texture changes only
  a few dozen times. All triangles with the same texture are now drawn in one call; the picture stays the same. This helps most with
  GROUND TEXTURES 1 to 3, but also without them. `[Graphics] TerrainBatch=0` in `dragon_gfx.ini` switches back to the way of the game.
- ANISOTROPIC FILTER only works where it is visible: on textures with smaller levels (models) and on the ground. Light maps, shadows
  and effects are no longer filtered this way.

## v1.28 – 2026-12-25
Not tested in the game yet.
- New setting GROUND TEXTURES (GRAPHICS SETTINGS, off by default): the game uses the finer ground textures only right around
  the camera; levels 1 to 3 use them farther away. Needs more video memory and loading. `[Graphics] TerrainDetail` (0 to 3).
- ANISOTROPIC FILTER moved from the tab VIEW to the top of GRAPHICS SETTINGS. The ground textures of the game have no smaller
  levels and are mostly magnified, so the filter alone hardly changes the ground; it works on models.
- Fixed: the function `DG_HudHidden` was exported under a decorated name only, so other mods did not notice the hidden HUD.

## v1.27 – 2026-12-25
- Anisotropic filtering (tab VIEW, `[Graphics] Anisotropy` = 0/2/4/8/16, default off): sharper textures on surfaces seen at an angle, above all distant terrain. The game itself only knows linear filtering. Takes effect immediately; checked against the limits of the graphics card.
- Photo mode, tab SCENE: slider RAINBOW shows the game's own rainbow (opposite the sun) in five strengths, 7 % = as faint as in the game. It stays until Free Cam ends.
- Camera path (photo mode, new tab PATH): the camera moves smoothly through up to 12 points or once around the dragon. Duration 5 s to 10 min, repeat, soft start and stop. In Free Cam: P sets a point, Backspace removes the last one, Enter runs and stops it. HUD and panel are hidden meanwhile. Points are stored in `[CamPath]`.
- Time-lapse: switch WITH CAMERA PATH lets the path run during the recording, over exactly the recording time.

## v1.26 – 2026-12-25
- Network game guard: while a network game runs (host or client), photo mode and time-lapse no longer change the time of day, day speed or game speed, because that would only change the world on one PC. The photo panel shows a note instead of these sliders. Camera, colors, effects, screenshots and time-lapse recording keep working. `[Network] Guard=0` in `dragon_gfx.ini` switches the guard off.

## v1.25 – 2026-12-03
- New export `DG_HudHidden()`: other mods can ask whether the game HUD is hidden (HUD key, photo mode). ScaleUp v0.10 uses it to hide its buff and bounty display.

## v1.24 – 2026-12-03
- Time-lapse tab is clearer: four numbered sections (1. RECORDING, 2. TIME OF DAY, 3. GAME, 4. FILE) with tooltips. The calculator now includes the video length: how many times faster the video runs, the game time from-to shown in the video, and how many video seconds one game hour lasts.

## v1.23 – 2026-12-03
- Screenshot with menus (for docs/GitHub): DEBUG page button "SCREENSHOT WITH MENU" (taken after 3 s, so you can open another tab or window first), or instantly with Shift + screenshot key. Menus, displays and the photo panel stay visible.

## v1.22 – 2026-12-02
- Time-lapse tab: three clear sliders instead of presets - RECORDING TIME (10 s to 10 min), START TIME (current or 00:00–23:30) and DAY/NIGHT speed (STOP, NORMAL, or one day in 24 min down to 15 s); shows how many game hours end up in the video. The clip slider is now called VIDEO LENGTH.

## v1.21 – 2026-12-02
- Time-lapse no longer makes the menus blink: frames are taken from the back buffer before menus and displays are drawn (with MSAA it falls back to the old screenshot frames).
- Time-lapse tab: for fixed-length presets the time of day can be NORMAL or STOP (frozen).
- Game graphics settings could not be opened in EmberSight single mode (they were closed every frame because there is no hub); now they close with the main window.

## v1.20 – 2026-12-02
- Time-lapse stopped after the first frame: the game clock does not run in photo mode, so the recording waited forever. DAY/NIGHT presets are now "one day in 30 s / 1 / 2 / 5 min"; the mod moves the time of day itself and takes the frames by real time. Day speed measurement removed.

## v1.19 – 2026-12-02
- Menu window narrower again (50 characters), tabs in two rows (6 + 4); fixed height is learned again ([Overlay] MenuRows3).

## v1.18 – 2026-12-02
- Time-lapse: DAY/NIGHT presets start at once and take their frames by the game clock (one day spread over all frames) instead of waiting for the day speed measurement; remaining time is estimated during recording.
- Time-lapse tab: game speed slider (same value as in SCENE).

## v1.17 – 2026-12-02
- Photo mode, SCENE tab: CAMERA section with field of view (40–160 %) and zoom (x1–x8), photo mode only ([Photo] Fov/Zoom); the normal FOV returns when photo mode ends. Needs the widescreen fix (Hor+).

## v1.16 – 2026-12-02
- Photo mode, TILT-SHIFT tab: spirit level - shows the camera view angle (degrees down) with a bar from -30 to 90; the green zone 30–60 degrees is best for the miniature effect.

## v1.15 – 2026-12-02
- COLOR tab: the photo mode effects (color style, glow, color fringe, film grain, frame format) are available in normal play too, with their own values ([Color] Style/Glow/Fringe/Grain/Format, active while color correction is on). Photo mode keeps its own values.

## v1.14 – 2026-12-02
- Menu window 80 characters wide like the trainer; all 10 tabs in one row (shorter names: GRAFIK, ANZEIGE, BILD, HUD, KAMERA, FARBE, FOTO, SCHATTEN, KARTE, TASTEN). Fixed height is learned again ([Overlay] MenuRows2).

## v1.13 – 2026-12-02
- Minimap, statistics and screenshot label can be dragged again while the EmberSight hub is open (the hub reports "cursor over a panel" everywhere; now only own panels and the start bar block dragging).

## v1.12 – 2026-12-02
- Fixed window height: also counts what a page draws below the row cursor (EmberSight sizes the window by the lowest drawn point), so switching tabs no longer changes the height.

## v1.11 – 2026-12-02
- CONTROLS: the new menu key is shown right after it was set (before, the name only appeared after closing and reopening the menu).

## v1.10 – 2026-12-02
- Photo panel split into tabs (SCENE, COLOR, TILT-SHIFT, EFFECTS, TIME-LAPSE); fixed height stored as `[Overlay] PhotoRows2`.
- Tilt-shift presets (MODEL KIT, CITY FROM ABOVE, FOREGROUND, HORIZON, SOFT, EXTREME) and help tooltips on every tilt slider, plus a "tips for good shots" line.
- New photo mode effects (only while photo mode is on, `[Photo]` in the INI): colour style (black + white, sepia, vivid, faded, cool, golden), glow, colour fringe, animated film grain, frame format bars (2.39:1, 2:1, 1.85:1, 4:3, 1:1, 4:5, 9:16). Glow, colour fringe and style need the copied image (not with MSAA).
- Turning tilt-shift on in the photo panel also turns colour correction on.

## v1.09 – 2026-12-02
- Tilt-shift is much stronger: three blur steps with growing radius (each step starts further from the sharp band), so the blur grows smoothly with the distance. While a tilt setting changes, the sharp band is marked for 2 seconds.
- New MINIATURE LOOK slider (colour correction tab and photo panel, `[Color] Miniature`): with tilt-shift more saturation, more contrast and dark edges, like a model photo. 0 = off.
- Time-lapse can be saved as MP4: format GIF, MP4 H.264, MP4 H.265 or GIF + MP4. MP4 uses Windows Media Foundation (no extra program), 30 frames/s, 640–2560 px wide or like the game window. If Windows has no H.265 encoder, H.264 is used and a message is shown.
- DRAGON GFX window and photo panel keep a fixed height (the tallest page seen, stored as `[Overlay] MenuRows`/`PhotoRows`), so they no longer grow and shrink when tabs or rows change.

## v1.08 – 2026-12-02
- EmberSight single mode (`[Overlay] Mode=0` in `embersight.ini`): the menu key (Insert) opens and closes the DRAGON GFX window again. In hub mode nothing changes.

## v1.07 – 2026-12-02
- Photo mode saves time of day and day speed when it starts and restores them when it ends (switch RESTORE TIME AFTERWARDS); day speed STOP to x1000 like the trainer, game speed back to 100 % afterwards.
- Time-lapse in photo mode: presets DAY/NIGHT x100/x200/x500/x1000 (recording time = one full day at that speed, from the measured day speed) and 30 s / 2 min / 10 min; saved as animated GIF (5–30 s at 20 frames/s, 320–960 px wide, own encoder) in `screenshots`, optionally every frame as PNG.
- Colour correction: soft focus and tilt-shift (focus height, band width, strength), also in the photo mode panel. Not with the game's MSAA anti-aliasing.

## v1.06 – 2026-12-01
- Game graphics settings are shown alone (EmberSight 1.5 `ESP_SOLO`): no dimming, start bar or other windows, so changes can be judged; HUD stays hidden and the game stays paused. Closing EmberSight closes them too.
- Photo mode panel (EmberSight): time of day (half-hour steps) and freeze time, colour correction (switch, brightness, contrast, warmth, vignette), game speed (0 % to 500 %). Time and speed only act while photo mode is on; X hides the panel until the next photo mode.
- Free Cam rests (mouse and keys) while EmberSight is open or a panel has the mouse, so the trainer and other mod windows can be used in Free Cam.

## v1.05 – 2026-12-01
- With EmberSight 1.4: statistics, screenshot info label and minimap frame stay visible (and draggable) while the EmberSight hub hides the HUD; the MINIMAP tab shows the game HUD so minimap changes can be seen.

## v1.04 – 2026-12-01
- No longer reads EmberSight state for the HUD: EmberSight hides the HUD itself while it is open.

## v1.03 – 2026-12-01
- The menu is a window of the EmberSight hub (Insert opens EmberSight, button DRAGON GFX); the own menu key no longer opens it while EmberSight is loaded. The HUD is hidden while EmberSight is open.

## v1.02 – 2026-12-01
- The menu runs on EmberSight (`embersight.dll`, shared overlay of all mods): EmberSight draws frame, header (DBG, DE/EN, ZOOM), tabs, footer, tooltips and the mouse cursor and owns the overlay mouse; position in `embersight-mod\embersight.ini` [Panels]. Language and zoom are shared with all mods. The game graphics settings are a separate panel (X closes it).
- The panel interface moved to EmberSight; `DG_Register` stays as a forwarder. `src/dg_overlay.h` replaced by `src/embersight.h`.
- dragon_gfx calls `ES_Render` from its overlay pass, so all panels are drawn at native resolution on top of the mod's displays (not in screenshot frames).
- Minimap, statistics and screenshot label are still dragged with the overlay cursor while the menu is open.
- Without EmberSight (Mod Patcher: EmberSight off) there is no menu; all settings from `dragon_gfx.ini` keep working. `[Overlay] Scale`/`MouseSpeed` no longer affect the menu (EmberSight `[Overlay] Scale`/`MouseSpeed`).

## v1.01 – 2026-12-01
- Panel interface for other mods (`src/dg_overlay.h`, export `DG_Register`): any mod can show a panel in the overlay; dragon_gfx draws frame, header, drag handle (position in `[Panels]`), close button and rows (lines, buttons, switches, sliders). Size-prefixed structs, so mods and dragon_gfx can be updated independently. The NetWing-only panel code of v0.98/v0.99 is gone (NetWing 0.11 uses the interface).
- Menu in the ROAR trainer's design: wider panel, header with DBG / DE / ZOOM - + , tabs (two rows) instead of fold-out submenus, ON/OFF rows as switches, footer with key hint. Debug page via DBG.

## v1.00 – 2026-12-01
- Fix: on some PCs the minimap had no texture. If copying the map images into the mod's own textures (v0.96) fails on that graphics card, the empty copy was drawn. The copy is now only used after it has worked once; on any error the mod falls back to the game's original texture and writes the reason to the log ("Minimap-Kopie: … fehlgeschlagen").

## v0.99 – 2026-12-01
- NetWing panel in the trainer's style (header NETWING + version). With netwing.dll 0.10+: its menu key (Insert) enables the overlay mouse, the header drags the panel (position stored in netwing.ini), buttons LOG and X.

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

# Dragon GFX – Graphics mod for The I of the Dragon

Graphics mod (`dragon_gfx.dll`) for **The I of the Dragon**: widescreen, higher view distance, FPS limit, free camera, photo mode with tilt-shift and time-lapse, color correction, screenshots and many more display options. Press **Insert** in game to open the mod menu (key can be changed).

![Dragon GFX](screenshots/banner.jpg)

## Contents
- [Requirements](#requirements) · [Installation](#installation)
- [Options](#options)
  - [GENERAL](#general) – FPS, FPS limit, [Graphics settings](#graphics-settings) ([Default vs. maximum](#default-vs-maximum) · [Shadow resolution](#shadow-resolution) · [Anti-aliasing](#anti-aliasing-msaa) · [View distance](#view-distance) · [LOD factor](#lod-factor))
  - [DISPLAY](#display) – resolution, window mode, [Aspect ratios](#aspect-ratios)
  - [VIEW](#view) – FOV, fog, terrain
  - [HUD](#hud) – HUD size, info bar, statistics, [HUD scaling](#hud-scaling)
  - [CAMERA](#camera) – free cam, positions, video
  - [COLOR](#color) – brightness, contrast, warmth, vignette, tilt-shift, effects
  - [PHOTO](#photo) – screenshots, [Photo mode panel](#photo-mode-panel), [Time-lapse](#time-lapse)
  - [SHADOWS](#shadows) – shadow resolution per type
  - [MAP](#map) – minimap
  - [KEYS](#keys) – mouse in window, menu key
  - [Debug page (DBG)](#debug-page-dbg)
- [Files](#files) · [How it is loaded](#how-it-is-loaded)
- [Build](#build) · [Changelog](#changelog) · [License](#license)

## Requirements
- **The I of the Dragon – English Steam version.** Other versions are not supported.
- **[o0ro Modpatcher](https://github.com/o0ro/iotd-o0ro-Modpatcher) – required for installation.** It patches the game EXE so the mod is loaded, and it ships **EmberSight**, the shared overlay that draws the menu. Without EmberSight the mod runs with the settings from `dragon_gfx.ini`, but without a menu.

## Installation
1. Extract the release ZIP into the game folder. It contains `dragon_gfx.dll` and the folder `dragon_gfx-mod`.
2. Run the **o0ro Modpatcher** and enable **Dragon GFX** (it makes the game load `dragon_gfx.dll` instead of `d3d8.dll`; EmberSight is enabled with it).
3. Start the game and press **Insert**. All settings are saved in `dragon_gfx-mod/dragon_gfx.ini`.

The Modpatcher makes a backup of `TheIOfTheDragon.exe` before every change.

## Options

All options are set in the in-game menu (**Insert**), a window with 10 tabs in two rows. Every entry has a help text (tooltip). The header has **DBG** (debug page), **DE/EN** (language) and **ZOOM − / +**; language and zoom are shared with the other mods (EmberSight). Drag the window by its header.

### GENERAL
| Option | Description |
|---|---|
| FPS / resolution | Current frame rate and resolution with aspect ratio |
| FPS limit | Caps the frame rate (off by default) |
| Graphics settings | Opens the game graphics settings as a separate window (see below) |

<p align="center"><img src="screenshots/iotd_gfx_menu_main.png" alt="GENERAL tab" width="420"></p>

#### Graphics settings
The game's own graphics options, with more values than the game offers. Most of them take effect **immediately** in game; settings marked with `*` in the menu still need a restart. A hardware check prevents unsupported anti-aliasing or Z-buffer values.

| Option | Values |
|---|---|
| **Anisotropic filter** | Off, 2x, 4x, 8x, 16x – sharper models and ground seen at an angle (the game only knows linear filtering) |
| **Ground textures** | Off, 1–3 – the game uses its finer ground textures only right around the camera; levels 1–3 use them farther away (more video memory) |
| Quality preset / custom quality | Preset 0–2 / own settings |
| Geometry, effects, clouds, static shadows | 0–2 |
| Sky | On / off |
| **View distance** | 1000 – **12000** |
| **Object distance** | 900 – **12000** |
| **LOD factor** | 0.5 – 4 (detail of distant models) |
| Disable LOD | Always draw the full model |
| Bump mapping, bump distance | On / off, 20 – 200 |
| Shadow resolution, shadow filter, shadow distance | 128 – **4096**, 0–2, 30 – **1000** |
| Stencil shadows* | On / off |
| Models in fog | 100 – 500 |
| Max. lights | 4 – 64 |
| Anti-aliasing (MSAA) | Off, 2x, 4x, 8x |
| Z-buffer bits*, texture compression*, VSync*, triple buffer* | |
| Skip gamepad scan* | Faster start without a gamepad |

<p align="center"><img src="screenshots/iotd_gfx_menu_graphics.png" alt="Game graphics settings" width="420"></p>

Anisotropic filter OFF / 2x / 4x / 8x / 16x (ground textures 3), same view:

![Anisotropic filter comparison](screenshots/iotd_gfx_anisotropy_off-2-4-8-16.jpg)

**Faster drawing** (on by default, the picture stays the same): the game draws the ground and the creatures with thousands of single draw calls per frame. The mod combines parts with the same texture into one call (`[Graphics] TerrainBatch`, `FigureBatch` in `dragon_gfx.ini`; `0` = the way of the game). Minimap markers share one buffer instead of asking the driver for a new one each time.

##### Default vs. maximum
**ALL MAXIMUM** sets every value to the highest supported level, **DEFAULTS** goes back to the game defaults.

| Game defaults | All maximum |
|---|---|
| ![](screenshots/iotd_gfx_settings-default.jpg) | ![](screenshots/iotd_gfx_settings-max.jpg) |

##### Shadow resolution
Resolution of the shadow texture of characters and the dragon. The game has no upper limit; the mod allows up to 4096 (8192 runs the 32-bit game out of address space). Same position:

| Shadow resolution 128 | Shadow resolution 4096 |
|---|---|
| ![](screenshots/iotd_gfx_shadow-res-128.jpg) | ![](screenshots/iotd_gfx_shadow-res-4096.jpg) |

<details>
<summary>All steps: 128 · 256 · 512 · 1024 · 2048 · 4096</summary>

| | |
|---|---|
| ![128](screenshots/iotd_gfx_shadow-res-128.jpg) 128 | ![256](screenshots/iotd_gfx_shadow-res-256.jpg) 256 |
| ![512](screenshots/iotd_gfx_shadow-res-512.jpg) 512 | ![1024](screenshots/iotd_gfx_shadow-res-1024.jpg) 1024 |
| ![2048](screenshots/iotd_gfx_shadow-res-2048.jpg) 2048 | ![4096](screenshots/iotd_gfx_shadow-res-4096.jpg) 4096 |

</details>

##### Anti-aliasing (MSAA)
Smooths jagged edges. Zoomed detail (2×) of the same image:

| Off | 2x |
|---|---|
| ![](screenshots/iotd_gfx_aa-0_zoom.jpg) | ![](screenshots/iotd_gfx_aa-2_zoom.jpg) |
| **4x** | **8x** |
| ![](screenshots/iotd_gfx_aa-4_zoom.jpg) | ![](screenshots/iotd_gfx_aa-8_zoom.jpg) |

<details>
<summary>Full images: off · 2x · 4x · 8x</summary>

| | |
|---|---|
| ![off](screenshots/iotd_gfx_aa-0.jpg) off | ![2x](screenshots/iotd_gfx_aa-2.jpg) 2x |
| ![4x](screenshots/iotd_gfx_aa-4.jpg) 4x | ![8x](screenshots/iotd_gfx_aa-8.jpg) 8x |

</details>

##### View distance
The view distance can be raised from 1000 up to 12000. With *terrain to view distance* (on by default) the terrain is drawn up to the full view distance, and the distance fog moves with it.

| View distance 1000 | View distance 12000 |
|---|---|
| ![](screenshots/iotd_gfx_view-dist_dist-1000.jpg) | ![](screenshots/iotd_gfx_view-dist_dist-12000.jpg) |

<details>
<summary>All steps: 1000 · 1500 · 2000 · 3000 · 4500 · 6000 · 9000 · 12000</summary>

| | |
|---|---|
| ![1000](screenshots/iotd_gfx_view-dist_dist-1000.jpg) 1000 | ![1500](screenshots/iotd_gfx_view-dist_dist-1500.jpg) 1500 |
| ![2000](screenshots/iotd_gfx_view-dist_dist-2000.jpg) 2000 | ![3000](screenshots/iotd_gfx_view-dist_dist-3000.jpg) 3000 |
| ![4500](screenshots/iotd_gfx_view-dist_dist-4500.jpg) 4500 | ![6000](screenshots/iotd_gfx_view-dist_dist-6000.jpg) 6000 |
| ![9000](screenshots/iotd_gfx_view-dist_dist-9000.jpg) 9000 | ![12000](screenshots/iotd_gfx_view-dist_dist-12000.jpg) 12000 |

</details>

##### LOD factor
Controls up to which distance models are drawn in full detail. Objects are drawn up to the smaller of the object distance and their own model distance, which grows with the LOD factor.

| LOD factor 0.5 | LOD factor 4 |
|---|---|
| ![](screenshots/iotd_gfx_lod-0.5.jpg) | ![](screenshots/iotd_gfx_lod-4.jpg) |

<details>
<summary>All steps: 0.5 · 1 · 1.5 · 2 · 3 · 4</summary>

| | |
|---|---|
| ![0.5](screenshots/iotd_gfx_lod-0.5.jpg) 0.5 | ![1](screenshots/iotd_gfx_lod-1.jpg) 1 |
| ![1.5](screenshots/iotd_gfx_lod-1.5.jpg) 1.5 | ![2](screenshots/iotd_gfx_lod-2.jpg) 2 |
| ![3](screenshots/iotd_gfx_lod-3.jpg) 3 | ![4](screenshots/iotd_gfx_lod-4.jpg) 4 |

</details>

### DISPLAY
| Option | Description |
|---|---|
| Resolution | AUTO (desktop) or 1280×720 up to 5120×2160, including 4:3 (1440×1080), ultrawide and 32:9 |
| Mode | Fullscreen, window or borderless window. If fullscreen fails, the mod switches to a borderless window |
| Preview | Shows the resulting HUD size; takes effect after a game restart |

<p align="center"><img src="screenshots/iotd_gfx_menu_resolution.png" alt="DISPLAY tab with tooltip" width="420"></p>

#### Aspect ratios
Same position, FOV 100 %. Thanks to **Hor+** a wider screen shows more to the left and right – nothing is cut off at the top or bottom. The HUD keeps its size and position at the screen edges.

<p align="center">
<img src="screenshots/iotd_gfx_res_1440x1080.jpg" width="331" alt="4:3"><br><sub><b>4:3</b> – 1440×1080</sub><br><br>
<img src="screenshots/iotd_gfx_res_1920x1080.jpg" width="441" alt="16:9"><br><sub><b>16:9</b> – 1920×1080</sub><br><br>
<img src="screenshots/iotd_gfx_res_3440x1440.jpg" width="592" alt="21:9"><br><sub><b>21:9</b> – 3440×1440</sub><br><br>
<img src="screenshots/iotd_gfx_res_1920x540.jpg" width="880" alt="32:9"><br><sub><b>32:9</b> – 1920×540 (window)</sub>
</p>

<details>
<summary>More resolutions: 1920×810 (21:9) · 2560×1440 (window)</summary>

| 21:9 – 1920×810 | 2560×1440 (window) |
|---|---|
| ![](screenshots/iotd_gfx_res_1920x810.jpg) | ![](screenshots/iotd_gfx_res_2560x1440.jpg) |

Any resolution works in window mode, also when it does not match the monitor – e.g. to take ultrawide screenshots on a 16:9 screen. Set it in `dragon_gfx.ini` under `[Display]` (`Width`, `Height`, `WindowMode=1`).

</details>

**Menus in 4:3:** by default the game menus are rendered in a centered 4:3 area with black bars at the sides, separately from the widescreen game view. This keeps menu text, mouse cursor and the 3D menu scene aligned, as the original menus were made for 4:3. The bars can be turned off with `[HUD] MenuBars=0` in `dragon_gfx.ini`.

### VIEW
| Option | Description |
|---|---|
| FOV | Field of view slider. Widescreen uses **Hor+**: wider screens show more to the sides instead of cutting off top and bottom |
| Fog | Turns the game's distance fog off (takes effect immediately) |
| Terrain to view distance | Terrain is drawn up to the full view distance (on by default) |
| Terrain update | Time budget for the terrain recalculation (target FPS or fixed ms) – prevents stutter |

<p align="center"><img src="screenshots/iotd_gfx_menu_img-view.png" alt="VIEW tab" width="420"></p>

| Fog on | Fog off |
|---|---|
| ![](screenshots/iotd_gfx_fog_on.jpg) | ![](screenshots/iotd_gfx_fog_off.jpg) |

### HUD
| Option | Description |
|---|---|
| HUD size | Scales the game HUD up to 400 % (for high resolutions). Limited so the internal game resolution stays at least 640×360 (e.g. max. 300 % at 1920×1080) |
| HUD key | Hides the game HUD and target circle (default **Scroll Lock**) |
| Info bar | FPS and resolution at the top |
| Frame time graph | Shows frame times as a graph |
| Statistics | VRAM use / budget, RAM, address space of the 32-bit game (used / max), textures, buffers, draw calls and triangles per frame; position adjustable |

<p align="center"><img src="screenshots/iotd_gfx_menu_hud-display.png" alt="HUD tab" width="420"></p>

#### HUD scaling
The original HUD has a fixed pixel size and gets tiny on high resolutions. The HUD size enlarges it in steps: the game works with a smaller internal resolution (shown in the image label, e.g. 640×360 at 300 %) and the mod scales it to the real screen. The 3D view stays sharp, as the screenshots show. Same position at 1920×1080:

| HUD 100 % | HUD 300 % |
|---|---|
| ![](screenshots/iotd_gfx_hud_scaling-100.jpg) | ![](screenshots/iotd_gfx_hud_scaling-300.jpg) |

<details>
<summary>All steps: 100 · 125 · 150 · 175 · 200 · 225 · 250 · 300 %</summary>

| | |
|---|---|
| ![100](screenshots/iotd_gfx_hud_scaling-100.jpg) 100 % | ![125](screenshots/iotd_gfx_hud_scaling-125.jpg) 125 % |
| ![150](screenshots/iotd_gfx_hud_scaling-150.jpg) 150 % | ![175](screenshots/iotd_gfx_hud_scaling-175.jpg) 175 % |
| ![200](screenshots/iotd_gfx_hud_scaling-200.jpg) 200 % | ![225](screenshots/iotd_gfx_hud_scaling-225.jpg) 225 % |
| ![250](screenshots/iotd_gfx_hud_scaling-250.jpg) 250 % | ![300](screenshots/iotd_gfx_hud_scaling-300.jpg) 300 % |

</details>

### CAMERA
| Option | Description |
|---|---|
| Free cam | Free camera on / off, key default **Page Down**. WASD / Q / E and mouse, Shift = faster, mouse wheel = speed. The game receives no input while it is active |
| Photo mode | Key default **F8**: freezes the camera and hides the HUD and all mod displays for a clean image. The game keeps running. Opens the [photo mode panel](#photo-mode-panel) |
| Position 1–3 | Save the camera location and view direction to the INI and load it again, also after a restart – for screenshots from the same spot |
| Free cam hint | Shows the controls on screen |

<p align="center"><img src="screenshots/iotd_gfx_menu_freecam.png" alt="CAMERA tab" width="420"></p>

**Video:** free cam demo on YouTube

<p align="center"><a href="https://www.youtube.com/watch?v=YYmgNSZs93c"><img src="https://img.youtube.com/vi/YYmgNSZs93c/maxresdefault.jpg" width="640" alt="Free cam demo (YouTube)"></a><br><sub>▶ Click to watch on YouTube</sub></p>

### COLOR
Takes effect immediately, in game only (not in menus). With reset button.

| Option | Description |
|---|---|
| Brightness, contrast, warmth, vignette | Basic color correction; vignette = dark edges |
| Soft focus | Slight blur over the whole image |
| Tilt-shift | Sharp band with blur above and below (focus height, band width, strength); the band is marked for 2 s while you change it |
| Miniature look | With tilt-shift: more saturation, more contrast and dark edges, like a photo of a model |
| Effects | Color style (black + white, sepia, vivid, faded, cool, golden), glow, color fringe, animated film grain, frame format bars (2.39:1 … 9:16) – the same effects as in photo mode, with their own values |

Soft focus, tilt-shift, glow, color fringe and color style need the copied image and do not work with the game's MSAA anti-aliasing.

<p align="center"><img src="screenshots/iotd_gfx_menu_colorcor.png" alt="COLOR tab" width="420"></p>

| Off | Brightness 50 |
|---|---|
| ![](screenshots/iotd_gfx_color_off.jpg) | ![](screenshots/iotd_gfx_color_bright-150.jpg) |
| **Contrast 150 %** | **Warmth +5** |
| ![](screenshots/iotd_gfx_color_gamma-150.jpg) | ![](screenshots/iotd_gfx_color_warm-+5.jpg) |
| **Warmth −5** | **Combined:** contrast 70 %, warmth 5, vignette 100 % |
| ![](screenshots/iotd_gfx_color_warm--5.jpg) | ![](screenshots/iotd_gfx_color_combinated.jpg) |

### PHOTO
| Option | Description |
|---|---|
| Screenshot key | Default **F9**. Saves the game image as PNG to `dragon_gfx-mod/screenshots`; the mod menu and displays are hidden |
| Settings in image | Writes the main graphics settings and HUD size into the image (off / small / large) – as in the screenshots on this page |
| Label position | While the menu is open the label is shown and can be dragged with the mouse; click = back to the bottom left |
| Screenshot with menu | For guides: **Shift + screenshot key** takes the image with menus, displays and the photo panel visible; the button SCREENSHOT WITH MENU on the debug page takes it after 3 s (time to open another tab or window) |

<p align="center"><img src="screenshots/iotd_gfx_menu_screenshots.png" alt="PHOTO tab with label preview" width="700"></p>

`dragon_gfx-mod/tools/shrink_png.bat` makes the screenshots smaller without any quality loss (double-click, or drag files onto it).

#### Photo mode panel
While photo mode is on (**F8**), a separate panel with six tabs is shown. In a network game ([NetWing](https://github.com/o0ro/iotd-o0ro-NetWing)) photo mode and time-lapse leave time of day, day speed and game speed alone, since that would change the world on one PC only. Time and speed only act while photo mode is on; X hides the panel until the next photo mode.

| Tab | Options |
|---|---|
| SCENE | Time of day (half-hour steps), freeze time, day speed STOP to x1000, game speed 0–500 %, camera field of view 40–160 % and zoom x1–x8 (photo mode only), RAINBOW (the game's own rainbow opposite the sun, five strengths), *restore time afterwards* (time of day, day speed and game speed return when photo mode ends) |
| COLOR | Color correction on / off, brightness, contrast, warmth, vignette |
| TILT-SHIFT | Tilt-shift with presets (MODEL KIT, CITY FROM ABOVE, FOREGROUND, HORIZON, SOFT, EXTREME), focus, width, strength, miniature look, spirit level (camera angle, green zone 30–60° is best for the miniature effect), tips for good shots |
| EFFECTS | Color style, glow, color fringe, film grain, frame format bars (also in screenshots and time-lapses) |
| PATH | Camera path: the camera moves smoothly through up to 12 points or once around the dragon, 5 s to 10 min, repeat, soft start and stop. In Free Cam: **P** sets a point, **Backspace** removes the last one, **Enter** runs and stops it |
| TIME-LAPSE | See below |

| SCENE | COLOR | TILT-SHIFT | EFFECTS | TIME-LAPSE |
|---|---|---|---|---|
| ![](screenshots/iotd_gfx_menu_photo-scene.png) | ![](screenshots/iotd_gfx_menu_photo-color.png) | ![](screenshots/iotd_gfx_menu_photo-tiltshift.png) | ![](screenshots/iotd_gfx_menu_photo-effects.png) | ![](screenshots/iotd_gfx_menu_photo-timelapse.png) |

#### Time-lapse
Records the scene in photo mode and saves it to `dragon_gfx-mod/screenshots`:
- Three sliders: **RECORDING TIME** (10 s – 10 min), **START TIME** (current or 00:00 – 23:30) and **DAY/NIGHT** speed (STOP, NORMAL, or one day in 24 min down to 15 s). The tab shows how many game hours end up in the video; **VIDEO LENGTH** sets the length of the clip.
- Frames are taken before menus and displays are drawn, so nothing blinks (with MSAA: screenshot frames).
- The tab is split into four numbered sections (1. RECORDING, 2. TIME OF DAY, 3. GAME, 4. FILE) with tooltips. A calculator shows how many times faster the video runs, which game time (from – to) it shows and how many video seconds one game hour lasts.
- Format **GIF** (own encoder, 5–30 s at 20 frames/s, 320–960 px wide), **MP4 H.264**, **MP4 H.265** or GIF + MP4. MP4 uses Windows Media Foundation (no extra program), 30 frames/s, 640–2560 px wide or like the game window. Without an H.265 encoder H.264 is used.
- Optionally every frame as PNG.
- Switch **WITH CAMERA PATH**: the camera path runs during the recording, over exactly the recording time.

<p align="center"><img src="screenshots/iotd_gfx_timelapse_demo.gif" alt="Time-lapse demo"><br><sub>Time-lapse GIF made in photo mode (shown smaller here: 560 px, 10 frames/s)</sub></p>

### SHADOWS
Character shadows are the biggest GPU cost of the game: every shadow caster is rendered into its own shadow texture and blurred. This menu sets the highest shadow resolution per type, e.g. dragon 4096 and civilians 128.

| Option | Description |
|---|---|
| Dragon, creatures, lairs, civilians, humans/city | STD (by distance as in the game), 4096 … 128 (at most this size, smaller further away), or simple (no texture shadow). The number in brackets is how many casters of that type are in view |
| Shadow steps | Number of shadow sizes the game creates (3 – 6). With 6 there are also 512, 256 and 128 – needed for small values. Restart needed |

<p align="center"><img src="screenshots/iotd_gfx_menu_shadows.png" alt="SHADOWS tab" width="420"></p>

### MAP
| Option | Description |
|---|---|
| Position | Corner, or drag freely with the mouse |
| Size | In percent |
| Coordinates | Show coordinates, text size |
| Outline | Shows the flight boundary of the area; rotation and expand adjustable |
| Unexplored map | Show or hide unexplored parts |
| Map copy | The mod draws the minimap from its own copies of the map images, so the CPU no longer waits for the graphics card (on by default, much higher FPS). Off = original, for comparison |
| Minimap buffer | Fast (default) or old – the old way makes the CPU wait for the graphics card, only for comparison |

<p align="center"><img src="screenshots/iotd_gfx_menu_minimap.png" alt="MAP tab with minimap" width="640"></p>

### KEYS
| Option | Description |
|---|---|
| Keep mouse in window | The mouse cannot leave the game window |
| Menu key | Key for the mod menu (default **Insert**) |

<p align="center"><img src="screenshots/iotd_gfx_menu_controls.png" alt="KEYS tab" width="420"></p>

### Debug page (DBG)
Log, frame capture, CPU profiles and minimap texture export for troubleshooting. Normally leave everything off.

## Files
| File | Purpose |
|---|---|
| `dragon_gfx.dll` | The mod (game folder) |
| `dragon_gfx-mod/dragon_gfx.ini` | Settings (created by the mod) |
| `dragon_gfx-mod/dragon_gfx.log` | Log |
| `dragon_gfx-mod/screenshots/` | Screenshots (F9) |
| `dragon_gfx-mod/tools/` | `shrink_png` for smaller screenshots |
| `dragon_gfx-mod/windowmode_on.reg` / `windowmode_off.reg` | Optional: switch the game's window mode by double-click |
| `dragon_gfx-mod/wrapper/d3d8.dll` | Optional: custom d3d8 wrapper |

### How it is loaded
`d3d8.dll` is not removed. `dragon_gfx.dll` works as a proxy and loads the real one itself:

```
Original:  TheIOfTheDragon.exe -> d3d8.dll
Modded:    TheIOfTheDragon.exe -> dragon_gfx.dll -> d3d8.dll
```

The real `d3d8.dll` comes from the Windows system folder, or from `dragon_gfx-mod/wrapper/d3d8.dll` if that file exists.

## For mod authors: panel interface

The panel interface (v1.01) moved to **EmberSight** in v1.02: other mods register their panels there (`ES_Register`, header `src/embersight.h`, documented in the [o0ro Modpatcher](https://github.com/o0ro/iotd-o0ro-Modpatcher#for-mod-authors) repository). `DG_Register` of dragon_gfx still exists and forwards to EmberSight. Since v1.25 the export `DG_HudHidden()` tells other mods whether the game HUD is hidden (HUD key, photo mode) – ScaleUp uses it to hide its displays. dragon_gfx calls `ES_Render` from its overlay pass, so all panels are drawn at native resolution on top of the mod's displays and never appear in screenshots.

## Build

Requires LLVM (clang + lld) and a Bash shell (e.g. Git Bash):

```sh
cd src
MSYS_NO_PATHCONV=1 PATH="$PATH:/c/Program Files/LLVM/bin" sh build.sh
```

Output: `src/out/dragon_gfx.dll` → copy it into the game folder.

## Changelog

See [CHANGELOG.md](CHANGELOG.md).

## License

© 2026 [**o0ro**](https://github.com/o0ro) – [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/)

- You may share and modify this work **with credit to [o0ro](https://github.com/o0ro)** and a link to this repository.
- **No commercial use.**
- Modified versions must use the same license.

"The I of the Dragon" and all game files belong to their respective owners. This repository contains no original game files.

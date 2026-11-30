# Dragon GFX – Graphics mod for The I of the Dragon

Graphics mod (`dragon_gfx.dll`) with widescreen support, FPS limit and many display options. Press **Insert** to open the menu (key can be changed).

## Features
- Widescreen with Hor+ FOV and FOV slider for the game itself
- Game menus rendered in 4:3 by default, independent of the widescreen game view (see below)
- Resolution, fullscreen / window / borderless window, HUD scaling up to 400 %
- FPS counter, FPS limit, frametime graph, statistics (VRAM, RAM, draw calls)
- View distance up to 12000, terrain up to view distance, fog off
- Hide the HUD with a key, free camera
- Minimap (position, size, outline, coordinates)
- English / German

## Requirements
- **The I of the Dragon – English Steam version.** Other versions are not supported.
- **[o0ro Modpatcher](https://github.com/o0ro/The-I-of-the-Dragon---o0ro-Modpatcher) – required for installation.** It patches the game EXE so the mod is loaded.

### Menus in 4:3
By default the game menus (main menu, save/load, options, ...) are rendered in a centered 4:3 area with black bars at the sides, separately from the widescreen game view. This keeps the menu text, the mouse cursor and the 3D menu scene aligned, as the original menus were made for 4:3. The bars can be turned off with `[HUD] MenuBars=0` in `dragon_gfx.ini`.

## Installation
1. Extract the release ZIP into the game folder. It contains `dragon_gfx.dll` and the folder `dragon_gfx-mod`.
2. The mod stores its settings in the folder `dragon_gfx-mod` (`dragon_gfx.ini`, `dragon_gfx.log`).
3. Run the **o0ro Modpatcher** and enable **Dragon GFX** (it makes the game load `dragon_gfx.dll` instead of `d3d8.dll`).
4. Optional: `windowmode_on.reg` / `windowmode_off.reg` switch the game's window mode on / off (double-click).
5. Optional: a custom d3d8 wrapper can be placed at `dragon_gfx-mod/wrapper/d3d8.dll`.

The Modpatcher makes a backup of `TheIOfTheDragon.exe` before every change.

### How it is loaded
`d3d8.dll` is not removed. `dragon_gfx.dll` works as a proxy and loads the real one itself:

```
Original:  TheIOfTheDragon.exe -> d3d8.dll
Modded:    TheIOfTheDragon.exe -> dragon_gfx.dll -> d3d8.dll
```

The real `d3d8.dll` comes from the Windows system folder, or from `dragon_gfx-mod/wrapper/d3d8.dll` if that file exists.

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

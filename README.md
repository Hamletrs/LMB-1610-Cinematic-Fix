# 16:10 HUD & Cinematic Fix

### For Larp More Better (LMB)

**v1.1.1 · LMB 0.8.1 · 1920×1200 SDR · Windows x64**

[**Download both fixes**](https://github.com/Hamletrs/LMB-16-10-HUD-Cinematic-Fix/releases/download/v1.1.1/LMB-1610-Cinematic-HUD-Fix-v1.1.1-win64.zip) · [SHA-256](https://github.com/Hamletrs/LMB-16-10-HUD-Cinematic-Fix/releases/download/v1.1.1/LMB-1610-Cinematic-HUD-Fix-v1.1.1-win64.zip.sha256) · [Installation](#install) · [Release notes](https://github.com/Hamletrs/LMB-16-10-HUD-Cinematic-Fix/releases/tag/v1.1.1)

Two independent native DLLs for 16:10 displays. Install both or choose just the fix you need.

| Module | What changes |
| --- | --- |
| **Cinematic Fix** | Removes the broken black bars in cutscenes. Subtitles remain visible in the example below. |
| **HUD Fix** · Series S profile | Gives the minimap, status bars, prompts, pause map and menus the full 1200-pixel height. Aligns the controller reticle with the selected map destination. |

**New in v1.1.1** · Controller users can aim directly at a map icon. HUD Fix now accounts for the 60-pixel vertical offset between the visible ring and the selection point. No third DLL is needed.

## Before and after

A centered 1920×1080 interface leaves **60 pixels above and 60 below** on a 1920×1200 display. HUD Fix uses the full height while preserving the game's own margins. Select any screenshot to open it at full size.

### Pause map

| Before | After |
| :---: | :---: |
| [![Gameplay visible above and below the centered pause map](docs/images/map-before.png)](docs/images/map-before.png) | [![Map reaches the top and bottom of the display](docs/images/map-after.png)](docs/images/map-after.png) |

Look above the navigation tabs and below the map. Both strips of gameplay disappear.

### Open-world HUD

| Before | After |
| :---: | :---: |
| [![Status bars sit low and the minimap floats above the bottom edge](docs/images/hud-before.png)](docs/images/hud-before.png) | [![Status bars move up and the minimap sits closer to the bottom edge](docs/images/hud-after.png)](docs/images/hud-after.png) |

Compare the status bars at the top left, the account balances at the top right and the minimap at the bottom left. The camera angles differ between captures.

### Pause menu

| Before | After |
| :---: | :---: |
| [![Save menu title and controls inset from both edges](docs/images/menu-before.png)](docs/images/menu-before.png) | [![Menu fills the available height with controls near the bottom](docs/images/menu-after.png)](docs/images/menu-after.png) |

The title moves up and the version number and button prompts move down.

### Cutscenes

| Before | After |
| :---: | :---: |
| [![Thin strips of the airport scene show through the black bars](docs/images/before.png)](docs/images/before.png) | [![Airport cutscene fills the screen with subtitle visible](docs/images/after.png)](docs/images/after.png) |

Cinematic Fix removes the bars entirely. The two captures show separate playthroughs of the same shot.

## Install

1. Close the game and launcher. Extract the **win64 ZIP** outside the game folder.
2. Copy the contents of the ZIP's `mods` folder into the `mods` folder next to `larp-launcher.exe`. For just one fix, copy its DLL and matching empty `.enable` file.
3. Start LMB with native mods enabled. Check each installed DLL in the **Mods** tab and look for `ACTIVE` in its latest log entry.

**Upgrading from v1.1.0?** Close the game and replace only `LMB1610Hud.dll`. Keep the matching `.enable` file. If you tested the separate map fix, move `LMB1610MapRing.dll` and its `.enable` file out of the mods folder before restarting. The HUD log should show both `ACTIVE Series S` and `ACTIVE map reticle` on the same line. A second status of `SKIP` means the layout is active but the reticle adjustment was skipped.

**Already using Cinematic Fix v1.0.0?** You can keep it and copy only the two HUD files. No configuration changes, proxy loader or cache rebuild are required.

![Both native DLLs enabled in the LMB Mods tab](docs/images/mods-enabled.png)

```text
LMB/
├── larp-launcher.exe
└── mods/
    ├── LMB1610CinematicFix.dll
    ├── LMB1610CinematicFix.dll.enable
    ├── LMB1610Hud.dll
    └── LMB1610Hud.dll.enable
```

### Logs and removal

Each module creates its own `.dll.log` alongside the DLL. `ACTIVE` means the change was applied. `PROBE` means diagnostics only. `SKIP` explains why the module did nothing. If you see `ERROR`, close the game and remove the affected module. A missing log leaves activation unconfirmed.

Close the game before making changes. Remove one module's `.enable` file to leave it in diagnostic mode. Remove its DLL, enable file and log to uninstall it. The other module works independently.

## Compatibility

**Test setup** · LMB 0.8.1, Series S profile, 1920×1200 SDR, RTX 4060 Laptop GPU, DLSS Balanced, Ray Reconstruction and Streamline Frame Generation configured at 4×.

Both modules require the recognized title build 1.0.2.1 and the launcher's native 1920×1200 SDR mode. HUD Fix requires the Series S profile. Other resolutions are excluded. Avoid overlapping letterbox or HUD mods, virtual HUD overrides and display proxies such as VI-Ultrawide. The plugins leave internal rendering resolution, FOV, graphics settings and shader caches alone.

[Technical notes and tests](docs/TECHNICAL.md) · [Changelog](CHANGELOG.md) · [Credits](CREDITS.md) · [GPL-3.0-or-later](LICENSE)

Author and maintainer: [Hamletrs](https://github.com/Hamletrs).

> This is an independent, unofficial community modification for Larp More Better (LMB). All trademarks and game content belong to their respective owners. No original game files are distributed.

# LMB 16:10 Cinematic Fix

**Experimental v1.0.0 · LMB 0.8.1 · Windows x64 · 1920×1200 SDR**

A standalone native DLL for testing broken black lines during cutscenes. It sets the title's cinematic bar height to zero for one supported output mode. **This removes the bars.** It does not reconstruct their edges or preserve the letterboxed composition.

[Download v1.0.0](https://github.com/Hamletrs/LMB-1610-Cinematic-Fix/releases/tag/v1.0.0) · [Technical notes and testing](docs/TECHNICAL.md) · [Changelog](CHANGELOG.md)

## Before and after

| Before · Fix off | After · Fix on |
| :---: | :---: |
| [![Black bands split by thin strips of the scene above and below the airport cutscene](docs/images/before.png)](docs/images/before.png) | [![The airport cutscene fills the frame with the subtitle still visible](docs/images/after.png)](docs/images/after.png) |

In the left capture, strips of the scene show through the black bars at the top and bottom. On the right, the bars are gone and the subtitle remains visible. These are separate captures of the same shot. Click either image to inspect it at full size.

**Test setup** · LMB 0.8.1, Series S profile, 1920×1200 SDR, RTX 4060 Laptop GPU, DLSS Balanced, Ray Reconstruction and Streamline Frame Generation configured at 4×. This comparison covers one cutscene. Frame pacing and long-session stability remain untested.

## Install

1. Close the game. Download the release ZIP and its SHA-256 file. Check the ZIP with PowerShell using `Get-FileHash .\LMB-1610-Cinematic-Fix-v1.0.0-win64.zip -Algorithm SHA256`.
2. Extract the archive outside the game. Copy the two files from its **mods** folder into the **mods** folder next to the LMB launcher. Keep the original executables and configuration. No proxy DLL or separate ASI loader is needed.
3. Start LMB normally with native mods enabled. Open `mods\LMB1610CinematicFix.dll.log` and read the newest line.

### Mods folder and launcher

```text
LMB/
├── larp-launcher.exe
└── mods/
    ├── LMB1610CinematicFix.dll
    ├── LMB1610CinematicFix.dll.enable
    └── LMB1610CinematicFix.dll.log     (created at startup)
```

In the launcher's **Mods** tab, look for **LMB1610CinematicFix.dll** with the **Native DLL** label and the toggle switched on.

![LMB Mods tab showing LMB1610CinematicFix.dll enabled as a native x64 DLL](docs/images/launcher-mods.png)

### Confirm activation

The toggle lets LMB load the DLL. Check the latest log entry for `ACTIVE` to confirm the fix was applied.

| Log entry | Meaning |
| --- | --- |
| ACTIVE | The in-memory height change succeeded. Check the cutscene visually. |
| PROBE | The signature matches. The enable file is absent, so the plugin only reports compatibility. |
| SKIP | A guard prevented a change. The log gives the reason. |
| ERROR | Close the game and disable the plugin before restarting. |

If the log is absent, activation is unconfirmed. Check the loader, version and write access to the mods directory. Do not force a signature match.

## Disable or uninstall

Close the game first. Remove `LMB1610CinematicFix.dll.enable` to keep diagnostic mode only. Restore the empty file to reactivate. For a complete uninstall remove the DLL, its .enable file and its .log. Relaunch the game. No cache cleanup is required.

## Scope

- Only the recognized LMB 0.8.1 builds and title version 1.0.2.1 are targeted. 1920×1080 and all other output modes are excluded.
- No viewport, scissor, DXGI, D3D12, camera, FOV, internal resolution or upscaler hooks. No shader or pipeline cache edits.
- Avoid other letterbox mods and display proxies, including VI-Ultrawide. Detection cannot cover every renamed or late-loaded module.
- Use the native startup loader only. Do not inject or hot-load this DLL.

Author and maintainer: [Hamletrs](https://github.com/Hamletrs). Licensed under [GPL-3.0-or-later](LICENSE). See [third-party credits](CREDITS.md). No game assets, LMB binaries or proprietary SDKs are distributed.

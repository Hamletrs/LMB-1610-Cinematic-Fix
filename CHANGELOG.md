# Changelog

## v1.1.1 — Controller map selection

- Align the pause-map reticle with the selected destination on the 1920×1200 Series S layout.
- Include the correction in HUD Fix. Cinematic Fix remains independent and unchanged.
- Log reticle activation separately within the HUD log and skip conflicting map hooks.

## v1.1.0 — Cinematic & HUD Fix

- First stable bundle with two independently selectable native modules.
- Restore the full 1920×1200 interface on the Series S profile. The pause map now reaches both screen edges, and the HUD uses the extra 60 pixels at each end.
- Keep the cinematic bar removal logic and add separate activation logs and tests for HUD Fix.
- Include before-and-after captures for gameplay, menus, the pause map and cutscenes.

## v1.0.0 — Pre-release

- Initial Windows x64 DLL for native deferred loading on LMB 0.8.1.
- Restrict the height change to confirmed 1920×1200 native SDR sessions.
- Check host identifiers, title identity, module mapping and instruction context before activation.
- Provide opt-in activation, diagnostic logging and an isolated compatibility harness.
- Confirm startup on an RTX 4060 Laptop GPU.

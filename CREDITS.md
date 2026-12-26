# Credits and provenance

- [Larp More Better contributors](https://github.com/larp-more-better/larp-more-better/tree/v0.8.1) provided the native mod loader and the letterbox technique for title 1.0.2.1. The signature checks and height operation in this project adapt [letterbox.rs](https://github.com/larp-more-better/larp-more-better/blob/v0.8.1/apps/larp/src/letterbox.rs) and [hooks.rs](https://github.com/larp-more-better/larp-more-better/blob/v0.8.1/crates/larp-game/src/hooks.rs) from release v0.8.1, commit 82a3657af3d76bd4daaa305663344a59ff32d8b5, under GPL-3.0-or-later. Changes include a C++ DLL, native session checks, a resolution gate, opt-in file, diagnostics and tests. See [upstream credits](https://github.com/larp-more-better/larp-more-better/blob/v0.8.1/CREDITS.md), including CuddlyBlanket and the larp-frontier contributors.
- [VI-Ultrawide](https://github.com/outcome/VI-Ultrawide/tree/9f5c60f7dc52f06be66a11759ab0408e42736ba4) by PicaroDL and contributors (MIT) was reviewed for display compatibility. No VI-Ultrawide code or binaries are bundled.
- This independent project is maintained by [Hamletrs](https://github.com/Hamletrs). All third-party names belong to their respective owners.

## HUD layout

The Series S companion adapts the UI allocation and layout calculations in [hooks.rs](https://github.com/larp-more-better/larp-more-better/blob/v0.8.1/apps/larp/src/hooks.rs) and [planes.rs](https://github.com/larp-more-better/larp-more-better/blob/v0.8.1/crates/larp-gpu/src/planes.rs) by the LMB contributors. The standalone C++ implementation adds a Series S guard, startup checks and rollback. Gameplay screenshots are provided by Hamletrs for comparison. Rights to the depicted game remain with their respective owners.

## Map reticle

The coordinate conversion and map handler checks follow [mapmouse.rs](https://github.com/larp-more-better/larp-more-better/blob/v0.8.1/crates/larp-hle/src/mapmouse.rs) by the LMB contributors (GPL-3.0-or-later). Hamletrs adapted the correction for the Series S 16:10 layout and integrated it into HUD Fix.

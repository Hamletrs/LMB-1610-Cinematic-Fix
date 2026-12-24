# Technical notes

## Activation

The launcher filters inherited LARP variables. LMB's built-in automatic bar removal targets ratios above (16/9) × 1.01. Its native output path also supports 1920×1200. The deferred loader runs after LMB's built-in letterbox decision and before title execution.

The plugin accepts the timestamp and image-size pairs for the x86-64-v3 and znver5 hosts. It reopens the current process's redirected stdout, checks the title build, mapped base and native SDR mode, then confirms the prepared image module and a 28-byte signature. Host identifiers are compatibility checks, not authentication. The check runs once at startup. Restart after changing modes.

The active path changes two bytes in the four-byte bar-height instruction at title RVA 0x1914942. It restores the original page protection and flushes the CPU instruction cache. The game files and GPU caches are untouched. Explicit native letterbox overrides, unexpected memory protection and detected proxy conflicts prevent activation. No unique cutscene-only viewport identifier was established, so global viewport hooks are excluded.

## Build and test

Use an x64 Native Tools Command Prompt for Visual Studio 2022 with the Windows SDK. From the repository root run

```bat
build.cmd
Tests.exe .\LMB1610CinematicFix.dll "TITLE_DIRECTORY\game_scarlett_master.exe" "IMAGE_DIRECTORY\larp-image-b99f876b74d4a77f.dll"
```

Supply your own original title and the prepared image already produced by LMB. The harness reads the files, maps the PE with SEC_IMAGE and tests a process-private memory change without calling the title entry point. Never distribute those files. The harness uses a transient test-session.tmp in the working directory. Run it in a fresh build directory.

The 16 checks cover DLL loading in an unsupported host, host identifiers, original bytes, page protections, wrong title, excluded and missing modes, mismatched context, conflicting edits, probe mode, simulated redirected stdout, protection restoration, repeat activation and the prepared image layout, private patch and unchanged on-disk site. FIX_TEST admits private test memory and skips production module-name validation. The release DLL is built without that define.

For a visual comparison, replay the same shot with and without the enable file, restarting between runs. Check transitions, subtitles, composition, image artifacts and frame pacing. Keep the same display and graphics settings. Report the log status and reproduction steps after removing private paths. Do not upload complete logs or game files.

## Release integrity

The ZIP includes the source and build instructions. Verify the downloaded ZIP against the SHA-256 recorded in the signed annotated tag using `git tag -v v1.0.0` with a trusted SSH allowed signers file. Compare the key fingerprint independently with [the maintainer's GitHub signing keys](https://api.github.com/users/Hamletrs/ssh_signing_keys). GitHub's commit verification and the checksum cover different artifacts.

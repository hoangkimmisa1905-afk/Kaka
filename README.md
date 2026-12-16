# Zono AutoPilot v0.1.3 — Android / Geometry Dash 2.2091

## What this revision fixes

The previous build stopped at:

```text
Unknown CMake command "setup_geode_mod".
```

The root `CMakeLists.txt` now loads the Geode SDK using `add_subdirectory($ENV{GEODE_SDK} ...)` **before** calling `setup_geode_mod()`, following the current Geode example project structure.

## Target

- Geometry Dash Android: `2.2091`
- Geode SDK declared in `mod.json`: `v6.1.0`
- Build target: Android64 (`arm64-v8a`)
- Mod ID: `zono.autopilot`

## Build from GitHub Actions

1. Replace the old repository files with the contents of this project.
2. Confirm `CMakeLists.txt`, `mod.json`, `src/`, and `.github/workflows/build-android.yml` are directly at the repository root.
3. Open **Actions** and run **Build Zono AutoPilot for Android64**.
4. If the run succeeds, download the `ZonoAutoPilot-Android64` artifact.
5. The artifact should contain the installable `.geode` package.

## Current functionality

This is still a build/load verification skeleton. It hooks `PlayLayer::postUpdate` and logs when the mod loads. It does **not** auto-play, detect spikes, predict jumps, or control any game mode yet.

The AutoPilot AI will be implemented only after the Android64 binary builds and loads successfully.


## Geode 6.1.0 version-field compatibility note
The `geode` value in this version's `mod.json` is `6.1.0` (without a leading `v`). Geode v6.1.0's `GeodeFile.cmake` compares the shortened numeric version strings and leaves the `v` prefix on the mod value, causing `v6.1.0` to mismatch SDK `6.1.0`. This project uses the numeric form as a workaround for that specific build check.

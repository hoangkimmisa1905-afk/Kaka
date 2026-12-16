# Zono AutoPilot v0.1.1 — Android / Geometry Dash 2.2091

## Important: this ZIP is source code, not an installable mod

Do **not** install this ZIP directly in Geode. Geode needs a compiled `.geode`
package containing the Android64 native library named for this mod. The
previous ZIP did not contain that library, which caused the error:

`Unable to find platform binary under the name "zono.autopilot.android64.so"`

This revision fixes the stray leading character in `src/main.cpp`, updates the
CMake minimum version, and adds a GitHub Actions workflow that builds the
Android64 `.geode` package.

## Target configuration

- Geometry Dash Android: `2.2091`
- Geode SDK: `v6.1.0`
- Build target: `Android64` (`arm64-v8a`)
- Mod ID: `zono.autopilot`

## Build from GitHub Actions (can be started from a phone)

1. Create a new GitHub repository.
2. Upload the **contents** of this project folder to the repository root. Make
   sure `mod.json`, `CMakeLists.txt`, `src/`, and `.github/workflows/` are at
   the root; do not upload only the ZIP as a single file.
3. Open the repository's **Actions** tab and select
   **Build Zono AutoPilot for Android64**.
4. Tap **Run workflow** (or push/commit to `main` to trigger the workflow).
5. When the run finishes successfully, open its run page and download the
   `ZonoAutoPilot-Android64` artifact. It contains the installable `.geode` file.
6. Install that `.geode` file using Geode's mod installer.

## Build locally

On a computer with Geode CLI, Android NDK, and the Geode Android64 SDK binaries:

```sh
geode sdk install-binaries -p android64
geode build -p android64
```

The compiled `.geode` package is placed in the `build-android64` output folder.

## Current functionality

This revision is only a **load/build verification skeleton**. It hooks into
`PlayLayer::postUpdate` and writes a load message to the Geode log. It does not
auto-jump, inspect hazards, simulate trajectories, or control any game mode
yet. The actual AutoPilot AI will be developed after the Android64 package
loads successfully.

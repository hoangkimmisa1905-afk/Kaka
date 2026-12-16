# Zono AutoPilot v0.2.0 — Android / Geometry Dash 2.2091

## What's new

- Adds an actual trajectory planner and sends gameplay inputs to **Player 1**.
- Adds a GJBaseGameLayer input gate: with `Lock Manual Jump Input` enabled, manual Player 1 jump/touch inputs are ignored while AutoPilot is in control. Bot-generated inputs are explicitly allowed through the gate.
- Checks lethal object collision rectangles in both the floor and ceiling path, so a candidate jump is rejected if its predicted arc hits an overhead hazard.
- Adds a live HUD (`SAFE`, `JUMP`, `WAIT`, mode-specific decisions).
- Adds a new `logo.png` mod icon.
- Supports Cube, Ship, Ball, UFO, Wave, Robot, Spider and Swing using an approximate trajectory model.

## Target

- Geometry Dash Android 2.2091
- Geode SDK 6.1.0 (the `geode` field is kept as numeric `6.1.0` for the working v0.1.3 CI setup)
- Android64 build target
- Mod ID: `zono.autopilot`

## Build

1. Replace the repository contents with this ZIP's contents.
2. Keep `CMakeLists.txt`, `mod.json`, `logo.png`, `src/`, and `.github/workflows/` directly in the repository root.
3. Open GitHub Actions and run **Build Zono AutoPilot for Android64**.
4. Download the `ZonoAutoPilot-Android64` artifact after a successful run and install the `.geode` package.

## Important limitations

This is the first active-controller build, not a verified perfect solver. It uses a forward trajectory approximation and a curated set of common lethal object IDs. Rotated/custom hazards, trigger-driven geometry, unusual speed changes, portals/orbs/dash interactions, dual-player levels, and platformer mode may still cause mistakes. The bot currently controls Player 1 only. If a mode is disabled in the mod settings, manual play is left enabled for that mode.

Test in Practice Mode first. The trajectory model is intentionally conservative but is not a substitute for the game's exact collision/physics engine.

## Core tests

The independent planner tests can be run on a desktop with:

```sh
g++ -std=c++20 -O2 tests/test_trajectory.cpp -o test_trajectory
./test_trajectory
```

## References / inspiration

The trajectory-planning approach and mode-specific action evaluation were informed by the open-source Auto Dodge project by Borixya (MIT-licensed): https://github.com/Borixya/auto-dodge . This project is an independent implementation and does not include its source files.

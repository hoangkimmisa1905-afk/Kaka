# Zono AutoPilot v0.2.3

Experimental Geode AutoPilot source project for Geometry Dash Android 2.2091 / Geode 6.1.0.

## v0.2.3 changes
- Corrects a critical Cube-physics sign error: with normal gravity, jump velocity is positive and gravity must be negative.
- Uses the game's `GameObjectType::Hazard` / `AnimatedHazard` classification plus known lethal IDs.
- Scans `GJBaseGameLayer::m_objects` and uses `getObjectRect2()` collision bounds.
- Builds a first-nearby-hazard cluster independent of object-array order; adjacent hazards are grouped transitively, and ceiling hazards in the same corridor are retained.
- Cube HUD fields: `O` objects scanned, `H` nearby lethal objects, `D` nearest hazard distance, `VX` measured horizontal speed, `G` grounded state.
- Adds regression tests for Cube gravity direction and hazard-cluster selection.

## Build
Use GitHub Actions workflow `Build Zono AutoPilot for Android64` with the Geode SDK. This archive is source code; it is not a prebuilt `.geode`.

## Testing advice
Start with Stereo Madness in Practice Mode. Confirm `O` is nonzero and `H` rises as the first spike enters scan range. Near the first spike, observe whether HUD changes from `CUBE:SAFE` / `CUBE:WAIT` to `CUBE:JUMP`. If `H` remains zero, hazard classification needs diagnosis; if `H` is positive but no jump occurs, copy the HUD string and relevant GitHub Actions build log.

## Limitations
The Cube trajectory remains an approximation of the live game physics and collision system. Other modes have preliminary controllers only and are not claimed as fully solved. Test in Practice Mode first.

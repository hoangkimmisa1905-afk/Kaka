# Zono AutoPilot v0.3.0 — Cube-first diagnostic build

Target: Geometry Dash Android 2.2091 / Geode 6.1.0.

## Why this is a scope reset
The previous v0.2.x builds compiled but did not demonstrate actual in-level control.
This version drops the unverified multi-mode planner and concentrates on getting
basic Cube control working and observable.

## What changed
- Cube uses a reactive floor-hazard distance trigger rather than relying on the
  previous approximate trajectory planner to decide whether it may act.
- Hazard scan checks both `GJBaseGameLayer::m_objects` and `m_objectLayer`
  children, deduplicating objects.
- Classic hazard IDs are checked directly, including Stereo Madness spike ID 8.
- Commands are sent straight to `PlayerObject::pushButton(PlayerButton::Jump)`
  and released via `releaseButton`, with the returned acceptance state shown in HUD.
- Original `PlayLayer::update` runs before the controller reads the player's
  current position and grounded state.
- HUD explains the decision and reports `OBJ`, `H`, `F`, `C`, `D`, `T`, `G`, `J`, `P`.
- Manual Player 1 jump input is blocked while AutoPilot is active.
- Other modes are deliberately reported as not calibrated instead of being
  falsely described as supported.

## HUD
- `OBJ`: unique objects gathered from level object registry + object layer.
- `H`: nearby classified hazards.
- `F`: hazards classified as floor hazards.
- `C`: hazards classified as ceiling hazards.
- `D`: nearest floor-hazard distance from the player's front edge.
- `T`: jump trigger distance.
- `G`: Geometry Dash grounded flag (`m_isOnGround`).
- `J`: direct jump presses accepted by `PlayerObject::pushButton`.
- `P`: last `pushButton` result (1 accepted, 0 rejected).

Interpretation:
- `OBJ=0`: level object collection scan is not seeing objects.
- `OBJ>0, H=0`: hazard IDs/type classification isn't finding the level's hazards.
- `H>0, F=0`: vertical classification of hazards needs correction.
- `F>0, D>T`: bot is intentionally waiting for the hazard to get closer.
- `F>0, D<=T, G=0`: game does not consider the Cube grounded.
- `F>0, D<=T, G=1, P=0`: the game's PlayerObject rejected the jump input.
- `J` increments and `P=1`: the game accepted the command; if the cube still does not jump,
  inspect game state or another mod interfering with PlayerObject controls.

## Build
Use the included GitHub Actions workflow, `Build Zono AutoPilot for Android64`.
This archive is source code, not a prebuilt `.geode`.

## Scope / limitations
This build intentionally supports standard Cube gameplay only. It is a diagnostic
first step, not a claim of full completion or support for Ship/Ball/UFO/Wave/Robot/
Spider/Swing. The trigger-distance controller is heuristic; test in Practice Mode.

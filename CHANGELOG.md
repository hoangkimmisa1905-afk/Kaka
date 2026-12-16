# Changelog

## v0.3.0
- Reset scope to standard Cube AutoPilot first; other modes explicitly report uncalibrated.
- Replace the old trajectory-only jump decision with a reactive floor-hazard distance trigger.
- Send Player 1 commands directly through `PlayerObject::pushButton` / `releaseButton`.
- Read live grounded state after the original `PlayLayer::update`.
- Scan both the game object registry and object-layer children with pointer deduplication.
- Add granular HUD diagnostics and a separate native unit test for the reactive controller.

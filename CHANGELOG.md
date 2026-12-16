# Changelog

## v0.2.3
- Fixed the Cube simulator gravity sign: normal gravity now accelerates the player downward after a jump.
- Corrected inverted-gravity fall-speed clamping for Cube and Robot simulation.
- Made first-hazard-cluster expansion independent of level-object array ordering and transitive across adjacent hazards.
- Kept hazards above and below the same horizontal corridor in the planner window.
- Expanded Cube HUD diagnostics with scanned object count, nearby hazard count, nearest distance, measured horizontal speed and grounded state.
- Added native regression tests for Cube gravity and first-cluster grouping.

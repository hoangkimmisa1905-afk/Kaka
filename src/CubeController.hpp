#pragma once

#include <algorithm>
#include <cmath>

namespace Zono {

struct CubeObservation {
    bool onGround = false;
    float nearestFloorHazardDistance = -1.f;
    float horizontalSpeed = 9.f;
    bool ceilingBlocksJump = false;
};

enum class CubeAction {
    Wait,
    Jump,
    CeilingBlocked,
    Airborne,
    NoHazard
};

struct CubeDecision {
    CubeAction action = CubeAction::NoHazard;
    float triggerDistance = 0.f;
};

// Conservative reactive controller for standard non-platformer Cube gameplay.
// The trigger is based on measured world displacement, not a guessed player-speed
// multiplier. It deliberately handles one nearby floor hazard at a time.
inline CubeDecision decideCube(CubeObservation const& o) {
    CubeDecision d;
    const float vx = std::clamp(std::abs(o.horizontalSpeed), 2.f, 24.f);
    d.triggerDistance = std::max(42.f, vx * 8.0f + 15.f);

    if (!o.onGround) {
        d.action = CubeAction::Airborne;
        return d;
    }
    if (o.nearestFloorHazardDistance < 0.f) {
        d.action = CubeAction::NoHazard;
        return d;
    }
    if (o.ceilingBlocksJump) {
        d.action = CubeAction::CeilingBlocked;
        return d;
    }
    d.action = o.nearestFloorHazardDistance <= d.triggerDistance
        ? CubeAction::Jump
        : CubeAction::Wait;
    return d;
}

} // namespace Zono

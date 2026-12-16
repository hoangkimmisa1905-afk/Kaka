#pragma once
#include "Hazards.hpp"
#include "Physics.hpp"
#include <algorithm>
#include <functional>
#include <cmath>
#include <limits>
#include <vector>

namespace Zono {
struct Rect {
    float left = 0.f, bottom = 0.f, right = 0.f, top = 0.f;
    bool intersects(Rect const& o) const {
        return right > o.left && left < o.right && top > o.bottom && bottom < o.top;
    }
};
struct SceneObject {
    int id = 0;
    Rect rect;
    bool lethal = false;
    bool pad = false;
    bool orb = false;
};
struct TrajectoryResult {
    bool died = false;
    int deathFrame = -1;
    std::vector<SimState> states;
};

inline Rect stateHitbox(SimState const& s) {
    const float halfW = s.hitboxW * 0.5f;
    const float halfH = s.hitboxH * 0.5f;
    return {s.x - halfW, s.y - halfH, s.x + halfW, s.y + halfH};
}
inline SimState applyPad(SimState s, PadInfo const& pad) {
    s.vy = pad.jumpVelocity * (s.gravFlipped ? -1.f : 1.f);
    if (pad.flipGravity) { s.gravFlipped = !s.gravFlipped; s.vy = -s.vy; s.hasSurface = false; }
    s.onGround = false;
    return s;
}

inline TrajectoryResult simulate(
    SimState initial,
    int steps,
    std::vector<SceneObject> const& scene,
    std::function<bool(int)> const& heldFn
) {
    TrajectoryResult result;
    result.states.reserve(static_cast<size_t>(steps));
    SimState s = initial;
    bool previousHeld = initial.buttonHeld;
    std::vector<int> triggeredPads;

    for (int frame = 0; frame < steps; ++frame) {
        const bool held = heldFn(frame);
        const bool press = held && !previousHeld;
        const bool release = !held && previousHeld;
        previousHeld = held;
        s = stepPhysics(s, press, held, release);
        Rect playerBox = stateHitbox(s);

        for (auto const& object : scene) {
            if (!playerBox.intersects(object.rect)) continue;
            if (object.pad && std::find(triggeredPads.begin(), triggeredPads.end(), object.id) == triggeredPads.end()) {
                auto it = PAD_IDS.find(object.id);
                if (it != PAD_IDS.end()) {
                    s = applyPad(s, it->second);
                    triggeredPads.push_back(object.id);
                    playerBox = stateHitbox(s);
                }
            }
            if (object.lethal) {
                result.died = true;
                result.deathFrame = frame;
                result.states.push_back(s);
                return result;
            }
        }
        result.states.push_back(s);
    }
    return result;
}


// Limit Cube planning to the first nearby hazard cluster. Requiring one jump
// to survive the entire long look-ahead can reject a valid jump over the next
// spike merely because another, unrelated spike appears much later. The bot
// replans on the next game update after clearing this cluster.
inline std::vector<SceneObject> firstHazardCluster(
    SimState const& state,
    std::vector<SceneObject> const& scene,
    float clusterGap = 60.f
) {
    const float playerFront = state.x + state.hitboxW * 0.5f;
    const float playerBack = state.x - state.hitboxW * 0.5f;
    float firstLeft = std::numeric_limits<float>::infinity();

    // Find the leading edge first; do not depend on the order of m_objects.
    for (auto const& object : scene) {
        if (!object.lethal || object.rect.right < playerBack) continue;
        firstLeft = std::min(firstLeft, object.rect.left);
    }
    if (!std::isfinite(firstLeft)) return {};

    // Expand the cluster transitively. Example: A is near B and B is near C,
    // so all three belong to the same decision even if A is not near C.
    float clusterRight = firstLeft;
    bool expanded = true;
    while (expanded) {
        expanded = false;
        for (auto const& object : scene) {
            if (!object.lethal || object.rect.right < firstLeft) continue;
            if (object.rect.left <= clusterRight + clusterGap && object.rect.right > clusterRight) {
                clusterRight = object.rect.right;
                expanded = true;
            }
        }
    }

    std::vector<SceneObject> result;
    const float includeLeft = playerFront - clusterGap;
    const float includeRight = clusterRight + clusterGap;
    for (auto const& object : scene) {
        // Include lethal geometry and interactive pads overlapping the same
        // horizontal decision window, so ceiling hazards are not omitted.
        if (object.rect.right >= includeLeft && object.rect.left <= includeRight) {
            result.push_back(object);
        }
    }
    return result;
}

inline int firstHazardHorizon(
    SimState const& state,
    std::vector<SceneObject> const& cluster,
    int maxSteps,
    int landingMarginFrames = 10
) {
    float farthestRight = -std::numeric_limits<float>::infinity();
    for (auto const& object : cluster) {
        if (object.lethal) farthestRight = std::max(farthestRight, object.rect.right);
    }
    if (!std::isfinite(farthestRight)) return maxSteps;

    const float speed = std::max(0.5f, std::abs(state.vx));
    const float distance = std::max(0.f, farthestRight - state.x + state.hitboxW * 0.5f);
    const int framesToClear = static_cast<int>(std::ceil(distance / speed)) + landingMarginFrames;
    return std::clamp(framesToClear, 18, std::max(18, maxSteps));
}

struct CubePlan {
    bool noJumpSafe = false;
    int noJumpDeathFrame = -1;
    int latestSafeDelay = -1;
    int bestUnsafeDelay = -1;
    int bestUnsafeSurvival = -1;
};

inline CubePlan findCubePlan(SimState const& state, std::vector<SceneObject> const& scene, int steps, int maxDelay = 24) {
    CubePlan plan;
    auto noJump = simulate(state, steps, scene, [](int) { return false; });
    plan.noJumpSafe = !noJump.died;
    plan.noJumpDeathFrame = noJump.deathFrame;
    plan.bestUnsafeSurvival = noJump.deathFrame;
    if (!noJump.died || !state.onGround) return plan;

    maxDelay = std::clamp(maxDelay, 0, std::max(0, steps - 1));
    for (int delay = 0; delay <= maxDelay; ++delay) {
        auto candidate = simulate(state, steps, scene, [delay](int frame) { return frame == delay; });
        if (!candidate.died) {
            plan.latestSafeDelay = delay;
        } else if (candidate.deathFrame > plan.bestUnsafeSurvival) {
            plan.bestUnsafeSurvival = candidate.deathFrame;
            plan.bestUnsafeDelay = delay;
        }
    }
    return plan;
}
} // namespace Zono

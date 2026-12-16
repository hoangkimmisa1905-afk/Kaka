#include "../src/Trajectory.hpp"
#include <cassert>
#include <iostream>
using namespace Zono;

int main() {
    SimState s;
    s.x = 0; s.y = 0; s.vx = 9; s.vy = 0;
    s.hitboxW = 17; s.hitboxH = 17; s.surfaceY = 0; s.hasSurface = true; s.onGround = true;
    s.mode = Mode::Cube;

    // A floor spike should kill a no-input trajectory.
    std::vector<SceneObject> floorSpike = {{8, {75, -5, 110, 20}, true, false, false}};
    auto noJump = simulate(s, 30, floorSpike, [](int) { return false; });
    assert(noJump.died);

    // A one-frame jump should clear that isolated floor spike.
    auto jump = simulate(s, 30, floorSpike, [](int frame) { return frame == 0; });
    assert(!jump.died);
    auto floorPlan = findCubePlan(s, floorSpike, 30, 24);
    assert(!floorPlan.noJumpSafe);
    assert(floorPlan.latestSafeDelay >= 0);

    // A ceiling hazard directly over the jump corridor must invalidate the jump.
    std::vector<SceneObject> floorAndCeiling = {
        {8, {75, -5, 110, 20}, true, false, false},
        {8, {70, 42, 120, 76}, true, false, false}
    };
    auto blockedJump = simulate(s, 30, floorAndCeiling, [](int frame) { return frame == 0; });
    assert(blockedJump.died);
    auto ceilingPlan = findCubePlan(s, floorAndCeiling, 30, 24);
    assert(!ceilingPlan.noJumpSafe);
    assert(ceilingPlan.latestSafeDelay == -1);

    std::cout << "Zono trajectory core tests passed\n";
}

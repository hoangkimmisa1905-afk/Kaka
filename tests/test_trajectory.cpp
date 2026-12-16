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

    // The Cube must arc upwards after a normal-gravity jump (gravity itself
    // must then pull it back down, not accelerate it upward forever).
    auto firstJumpFrame = stepPhysics(s, true, true, false);
    assert(firstJumpFrame.y > s.y);
    SimState falling = s;
    falling.vy = 0.f;
    falling.onGround = false;
    falling.hasSurface = false;
    for (int i = 0; i < 20; ++i) falling = stepPhysics(falling, false, false, false);
    assert(falling.vy < 0.f);

    // First-cluster planning must be independent of scene/object ordering and
    // must exclude a completely separate later obstacle group.
    std::vector<SceneObject> clusters = {
        {8, {300, -5, 335, 20}, true, false, false},
        {8, {120, -5, 155, 20}, true, false, false},
        {8, {75, -5, 110, 20}, true, false, false},
        {8, {165, -5, 200, 20}, true, false, false},
        {8, {88, 44, 118, 78}, true, false, false} // ceiling hazard over the first group
    };
    auto firstCluster = firstHazardCluster(s, clusters, 12.f);
    assert(firstCluster.size() == 4); // three touching/near hazards plus the ceiling hazard
    assert(firstHazardHorizon(s, firstCluster, 90, 12) < 90);

    // A spaced later spike should be left for the next re-plan, not force the
    // current jump to solve an entire section at once.
    std::vector<SceneObject> separated = {
        {8, {75, -5, 110, 20}, true, false, false},
        {8, {140, -5, 175, 20}, true, false, false}
    };
    auto separatedCluster = firstHazardCluster(s, separated, 12.f);
    assert(separatedCluster.size() == 1);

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

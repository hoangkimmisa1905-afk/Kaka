#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// v0.1.1 is a build/load test only. It does not control the player yet.
// Keeping this hook passive makes it possible to verify that the Android64
// binary is loaded before adding movement logic and collision prediction.
class $modify(ZonoPlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        // Planned AI stages (not implemented in this starter build):
        // 1. Read player mode, gravity, speed, and current movement state.
        // 2. Inspect nearby level objects and collision geometry, including
        //    ceiling hazards as well as floor hazards.
        // 3. Simulate candidate input sequences over a short prediction window.
        // 4. Reject any path whose swept player hitbox intersects lethal geometry.
        // 5. Send the first safe input through the game's normal input path.
        (void)dt;
    }
};

$on_mod(Loaded) {
    log::info("Zono AutoPilot v0.1.1 loaded on the current Geode platform.");
}

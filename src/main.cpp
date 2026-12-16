#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// v0.1.2 is still a build/load verification version.
// It does not control the player yet.
class $modify(ZonoPlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        // Planned AutoPilot stages:
        // 1. Read player mode, gravity, speed, and movement state.
        // 2. Inspect nearby level objects and hitboxes, including ceiling hazards.
        // 3. Simulate candidate input sequences over a short prediction window.
        // 4. Reject paths that intersect lethal geometry.
        // 5. Apply the first safe input and re-plan on the next update.
        (void)dt;
    }
};

$on_mod(Loaded) {
    log::info("Zono AutoPilot v0.1.2 loaded.");
}

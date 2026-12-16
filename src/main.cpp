#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

#include "Hazards.hpp"
#include "CubeController.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <unordered_set>
#include <vector>

using namespace geode::prelude;
using namespace cocos2d;
using namespace Zono;

namespace {
struct Runtime {
    bool jumpHeld = false;
    int jumpCount = 0;
    int cooldown = 0;
    float lastX = 0.f;
    float speed = 9.f;
    bool hasLastX = false;
    bool lastPushAccepted = false;
    int lastPushFrame = -1000;
    int frame = 0;
    CCLabelBMFont* hud = nullptr;
};
static Runtime g;

static bool enabled() {
    return Mod::get()->getSettingValue<bool>("enabled");
}
static bool lockManualInput() {
    return Mod::get()->getSettingValue<bool>("lock-input");
}
static bool showHud() {
    return Mod::get()->getSettingValue<bool>("show-overlay");
}
static bool isActive(PlayLayer* pl) {
    return pl && enabled() && !pl->m_isPaused && pl->m_player1 &&
        !pl->m_player1->m_isDead &&
        !(pl->m_levelSettings && pl->m_levelSettings->m_platformerMode);
}

struct Scan {
    int totalObjects = 0;
    int nearbyHazards = 0;
    int floorHazards = 0;
    int ceilingHazards = 0;
    float nearestFloorDistance = -1.f;
    bool ceilingBlocksJump = false;
};

static Rect toRect(CCRect const& r) {
    return {r.getMinX(), r.getMinY(), r.getMaxX(), r.getMaxY()};
}

static bool isHazard(GameObject* object) {
    if (!object) return false;
    // Explicit IDs make the classic spikes (including Stereo Madness ID 8)
    // detectable even if a custom object type classification differs.
    const auto type = object->getType();
    return isLethal(object->m_objectID) ||
           type == GameObjectType::Hazard ||
           type == GameObjectType::AnimatedHazard;
}

static void addObject(GameObject* object, std::unordered_set<GameObject*>& seen,
                      std::vector<GameObject*>& out) {
    if (!object || !seen.insert(object).second) return;
    out.push_back(object);
}

static Scan scanLevel(PlayLayer* layer, PlayerObject* player, float speed,
                      float playerX, float playerY, float playerW, float playerH) {
    Scan scan;
    if (!layer || !player) return scan;

    std::vector<GameObject*> objects;
    std::unordered_set<GameObject*> seen;

    // m_objects is the level's object registry. Also inspect object-layer
    // children as a defensive fallback; pointer deduplication avoids repeats.
    if (layer->m_objects) {
        for (auto* raw : CCArrayExt<CCObject*>(layer->m_objects)) {
            addObject(typeinfo_cast<GameObject*>(raw), seen, objects);
        }
    }
    if (layer->m_objectLayer) {
        if (auto* children = layer->m_objectLayer->getChildren()) {
            for (auto* raw : CCArrayExt<CCObject*>(children)) {
                addObject(typeinfo_cast<GameObject*>(raw), seen, objects);
            }
        }
    }

    scan.totalObjects = static_cast<int>(objects.size());
    const float playerRight = playerX + playerW * 0.5f;
    const float playerBottom = playerY - playerH * 0.5f;
    const float playerTop = playerY + playerH * 0.5f;
    const float vx = std::clamp(std::abs(speed), 2.f, 24.f);
    const float lookAhead = std::max(250.f, vx * 30.f);

    // Approximate maximum Cube rise from the initial velocity and normal
    // gravity. This is only used to reject obviously blocked jumps.
    const float jumpVelocity = 10.5f;
    const float gravityMagnitude = 0.958f;
    const float jumpPeak = (jumpVelocity * jumpVelocity) / (2.f * gravityMagnitude);
    const float maxPlayerTop = playerTop + jumpPeak;

    for (auto* object : objects) {
        if (!isHazard(object) || object->m_isDisabled) continue;
        Rect r = toRect(object->getObjectRect());

        // Ignore malformed rectangles rather than allowing them to create
        // false collision decisions.
        if (r.right - r.left < 1.f || r.top - r.bottom < 1.f) continue;
        if (r.right < playerX - 25.f || r.left > playerX + lookAhead) continue;

        ++scan.nearbyHazards;
        const bool floorHazard =
            r.bottom <= playerBottom + 28.f &&
            r.top >= playerBottom - 28.f;
        const bool ceilingHazard =
            r.bottom > playerTop + 8.f &&
            r.bottom < maxPlayerTop + 15.f;

        if (floorHazard) {
            ++scan.floorHazards;
            const float distance = r.left - playerRight;
            if (scan.nearestFloorDistance < 0.f ||
                distance < scan.nearestFloorDistance) {
                scan.nearestFloorDistance = distance;
            }
        }
        if (ceilingHazard) {
            ++scan.ceilingHazards;
            // A ceiling hazard blocks only when its horizontal range intersects
            // the near jump corridor, not merely because it exists later in level.
            const float jumpCorridorRight = playerRight + vx * 15.f;
            if (r.left <= jumpCorridorRight && r.right >= playerRight) {
                scan.ceilingBlocksJump = true;
            }
        }
    }
    return scan;
}

static void setHud(PlayLayer* layer, const char* text, ccColor3B color) {
    if (g.hud) {
        g.hud->setString(text);
        g.hud->setColor(color);
    }
}

static void releaseBotButton(PlayerObject* player) {
    if (g.jumpHeld && player) {
        player->releaseButton(PlayerButton::Jump);
    }
    g.jumpHeld = false;
}

static bool sendJump(PlayerObject* player) {
    if (!player) {
        g.lastPushAccepted = false;
        return false;
    }
    const bool accepted = player->pushButton(PlayerButton::Jump);
    g.lastPushAccepted = accepted;
    g.lastPushFrame = g.frame;
    if (accepted) {
        g.jumpHeld = true;
        ++g.jumpCount;
    }
    return accepted;
}

} // namespace

// Block manual Player 1 taps while the AutoPilot is active. The bot now calls
// PlayerObject::pushButton directly, so its own command does not pass this gate.
class $modify(ZonoInputGate, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (lockManualInput() && button == 1 && isPlayer1) {
            auto* pl = PlayLayer::get();
            if (pl && static_cast<GJBaseGameLayer*>(pl) == this && isActive(pl)) {
                return;
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

class $modify(ZonoPlayLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        if (g.hud) {
            g.hud->removeFromParentAndCleanup(true);
            g.hud = nullptr;
        }
        g = Runtime{};
        if (showHud() && m_uiLayer) {
            g.hud = CCLabelBMFont::create("ZONO AUTOPILOT | STARTING", "bigFont.fnt");
            if (g.hud) {
                auto win = CCDirector::sharedDirector()->getWinSize();
                g.hud->setScale(0.28f);
                g.hud->setOpacity(230);
                g.hud->setColor({100, 220, 255});
                g.hud->setAnchorPoint({0.5f, 0.5f});
                g.hud->setPosition({win.width * 0.5f, win.height - 18.f});
                g.hud->setZOrder(2000);
                m_uiLayer->addChild(g.hud);
            }
        }
    }

    void runCubePilot() {
        auto* player = m_player1;
        if (!player) {
            setHud(this, "ZONO | NO PLAYER 1", {255, 80, 80});
            return;
        }
        if (player->m_isDead) {
            releaseBotButton(player);
            setHud(this, "ZONO | RESPAWNING", {160, 160, 160});
            return;
        }
        if (player->m_isShip || player->m_isBall || player->m_isBird ||
            player->m_isDart || player->m_isRobot || player->m_isSpider ||
            player->m_isSwing) {
            releaseBotButton(player);
            setHud(this, "ZONO | MODE NOT CALIBRATED (CUBE FIRST)", {255, 160, 80});
            return;
        }

        // One-frame direct press: release a previous press before calculating
        // the next action. pushButton() reaches Player 1 without relying on
        // GJBaseGameLayer's queued-button routing.
        if (g.jumpHeld) {
            releaseBotButton(player);
        }

        const auto playerRect = player->getObjectRect();
        const float left = playerRect.getMinX();
        const float right = playerRect.getMaxX();
        const float bottom = playerRect.getMinY();
        const float top = playerRect.getMaxY();
        const float x = (left + right) * 0.5f;
        const float y = (bottom + top) * 0.5f;
        const float width = std::max(8.f, right - left);
        const float height = std::max(8.f, top - bottom);

        if (!g.hasLastX) {
            g.lastX = x;
            g.hasLastX = true;
        } else {
            const float dx = std::abs(x - g.lastX);
            if (dx >= 0.5f && dx <= 40.f) {
                // This hook executes after the original PlayLayer update,
                // so displacement is measured across completed game frames.
                g.speed = std::clamp(dx, 2.f, 24.f);
            }
            g.lastX = x;
        }

        Scan scan = scanLevel(this, player, g.speed, x, y, width, height);
        CubeObservation observation;
        observation.onGround = player->m_isOnGround;
        observation.nearestFloorHazardDistance = scan.nearestFloorDistance;
        observation.horizontalSpeed = g.speed;
        observation.ceilingBlocksJump = scan.ceilingBlocksJump;
        CubeDecision decision = decideCube(observation);

        if (g.cooldown > 0) --g.cooldown;
        bool acceptedNow = false;
        const bool shouldJump = decision.action == CubeAction::Jump &&
                                g.cooldown == 0 && !g.jumpHeld;
        if (shouldJump) {
            acceptedNow = sendJump(player);
            if (acceptedNow) g.cooldown = 7;
        }

        const char* action = "CUBE:WAIT";
        ccColor3B color{100, 180, 255};
        switch (decision.action) {
            case CubeAction::Wait:
                action = "CUBE:WAIT"; color = {100, 180, 255}; break;
            case CubeAction::Jump:
                action = acceptedNow ? "CUBE:JUMP SENT" :
                         (g.cooldown > 0 ? "CUBE:JUMP COOLDOWN" : "CUBE:JUMP REJECTED");
                color = acceptedNow ? ccColor3B{255, 195, 55} : ccColor3B{255, 80, 80};
                break;
            case CubeAction::CeilingBlocked:
                action = "CUBE:CEILING BLOCK"; color = {255, 100, 100}; break;
            case CubeAction::Airborne:
                action = "CUBE:AIR"; color = {100, 180, 255}; break;
            case CubeAction::NoHazard:
                action = "CUBE:NO FLOOR HAZARD"; color = {255, 170, 80}; break;
        }

        char text[180];
        std::snprintf(text, sizeof(text),
            "ZONO | %s | OBJ:%d H:%d F:%d C:%d D:%.0f T:%.0f G:%d J:%d P:%d",
            action, scan.totalObjects, scan.nearbyHazards,
            scan.floorHazards, scan.ceilingHazards,
            scan.nearestFloorDistance, decision.triggerDistance,
            player->m_isOnGround ? 1 : 0, g.jumpCount,
            g.lastPushAccepted ? 1 : 0);
        setHud(this, text, color);
    }

    void update(float dt) {
        // Update the game first so the controller reads current collision and
        // grounded state. It then sends a direct PlayerObject input for the
        // next simulation step.
        PlayLayer::update(dt);

        ++g.frame;
        if (!enabled()) {
            releaseBotButton(m_player1);
            setHud(this, "ZONO | AUTOPILOT OFF", {160, 160, 160});
            return;
        }
        if (m_isPaused) {
            releaseBotButton(m_player1);
            setHud(this, "ZONO | PAUSED", {160, 160, 160});
            return;
        }
        if (m_levelSettings && m_levelSettings->m_platformerMode) {
            releaseBotButton(m_player1);
            setHud(this, "ZONO | PLATFORMER NOT SUPPORTED", {255, 150, 80});
            return;
        }
        runCubePilot();
    }

    void pauseGame(bool pause) {
        releaseBotButton(m_player1);
        PlayLayer::pauseGame(pause);
    }

    void levelComplete() {
        releaseBotButton(m_player1);
        PlayLayer::levelComplete();
    }

    void resetLevel() {
        releaseBotButton(m_player1);
        g.jumpCount = 0;
        g.cooldown = 0;
        g.hasLastX = false;
        PlayLayer::resetLevel();
    }

    void onQuit() {
        releaseBotButton(m_player1);
        if (g.hud) {
            g.hud->removeFromParentAndCleanup(true);
            g.hud = nullptr;
        }
        PlayLayer::onQuit();
    }
};

$on_mod(Loaded) {
    log::info("Zono AutoPilot v0.3.0 loaded: Cube-first reactive controller using PlayerObject::pushButton.");
}

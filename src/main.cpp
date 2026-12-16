#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include "Hazards.hpp"
#include "Physics.hpp"
#include "Trajectory.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <vector>

using namespace geode::prelude;
using namespace cocos2d;
using namespace Zono;

namespace {
struct RuntimeState {
    bool syntheticHeld = false;
    int jumpCooldown = 0;
    int robotChargeFrames = 0;
    float measuredVX = 5.2f;
    float lastPlayerX = 0.f;
    bool haveLastPlayerX = false;
    CCLabelBMFont* hud = nullptr;
    void reset() {
        syntheticHeld = false;
        jumpCooldown = 0;
        robotChargeFrames = 0;
        measuredVX = 5.2f;
        lastPlayerX = 0.f;
        haveLastPlayerX = false;
        hud = nullptr;
    }
};
static RuntimeState g_runtime;
static bool g_sendingBotInput = false;

static bool cfgEnabled() { return Mod::get()->getSettingValue<bool>("enabled"); }
static bool cfgLockInput() { return Mod::get()->getSettingValue<bool>("lock-input"); }
static int cfgSteps() { return static_cast<int>(Mod::get()->getSettingValue<int64_t>("trajectory-steps")); }
static float cfgLookAhead() { return static_cast<float>(Mod::get()->getSettingValue<double>("look-ahead-px")); }
static bool cfgShowOverlay() { return Mod::get()->getSettingValue<bool>("show-overlay"); }

static Mode getMode(PlayerObject* p) {
    if (p->m_isShip) return Mode::Ship;
    if (p->m_isBall) return Mode::Ball;
    if (p->m_isBird) return Mode::UFO;
    if (p->m_isDart) return Mode::Wave;
    if (p->m_isRobot) return Mode::Robot;
    if (p->m_isSpider) return Mode::Spider;
    if (p->m_isSwing) return Mode::Swing;
    return Mode::Cube;
}
static bool modeEnabled(Mode m) {
    switch (m) {
        case Mode::Cube: return Mod::get()->getSettingValue<bool>("mode-cube");
        case Mode::Ship: return Mod::get()->getSettingValue<bool>("mode-ship");
        case Mode::Ball: return Mod::get()->getSettingValue<bool>("mode-ball");
        case Mode::UFO: return Mod::get()->getSettingValue<bool>("mode-ufo");
        case Mode::Wave: return Mod::get()->getSettingValue<bool>("mode-wave");
        case Mode::Robot: return Mod::get()->getSettingValue<bool>("mode-robot");
        case Mode::Spider: return Mod::get()->getSettingValue<bool>("mode-spider");
        case Mode::Swing: return Mod::get()->getSettingValue<bool>("mode-swing");
    }
    return false;
}
static const char* modeName(Mode m) {
    switch (m) {
        case Mode::Cube: return "CUBE";
        case Mode::Ship: return "SHIP";
        case Mode::Ball: return "BALL";
        case Mode::UFO: return "UFO";
        case Mode::Wave: return "WAVE";
        case Mode::Robot: return "ROBOT";
        case Mode::Spider: return "SPIDER";
        case Mode::Swing: return "SWING";
    }
    return "UNKNOWN";
}
static bool isBotActive(PlayLayer* pl) {
    if (!pl || !cfgEnabled() || pl->m_isPaused || !pl->m_player1 || pl->m_player1->m_isDead) return false;
    if (pl->m_levelSettings && pl->m_levelSettings->m_platformerMode) return false;
    return modeEnabled(getMode(pl->m_player1));
}
static Rect toZonoRect(CCRect const& r) {
    return {r.getMinX(), r.getMinY(), r.getMaxX(), r.getMaxY()};
}
static std::vector<SceneObject> scanScene(PlayLayer* layer, float playerX, float scanWidth) {
    std::vector<SceneObject> scene;
    if (!layer || !layer->m_objectLayer) return scene;
    CCArray* children = layer->m_objectLayer->getChildren();
    if (!children) return scene;

    for (auto* raw : CCArrayExt<CCObject*>(children)) {
        auto* object = dynamic_cast<GameObject*>(raw);
        if (!object || !object->isVisible() || object->m_isDisabled) continue;
        const int id = object->m_objectID;
        const bool lethal = isLethal(id);
        const bool pad = isPad(id);
        if (!lethal && !pad) continue;

        // getObjectRect() is the game's collision rectangle, not the sprite's
        // decorative bounding box. That also lets the planner check ceiling hazards.
        Rect rect = toZonoRect(object->getObjectRect());
        if (rect.right < playerX - 20.f || rect.left > playerX + scanWidth) continue;
        scene.push_back({id, rect, lethal, pad, false});
    }
    return scene;
}
static SimState readPlayerState(PlayerObject* player, Mode mode) {
    SimState s;
    s.x = player->getPositionX();
    s.y = player->getPositionY();
    s.vx = std::max(0.1f, g_runtime.measuredVX);
    s.vy = static_cast<float>(player->m_yVelocity);
    auto box = player->getObjectRect();
    s.hitboxW = std::max(8.f, box.getMaxX() - box.getMinX());
    s.hitboxH = std::max(8.f, box.getMaxY() - box.getMinY());
    s.surfaceY = s.y;
    s.hasSurface = player->m_isOnGround;
    s.gravFlipped = player->m_isUpsideDown;
    s.onGround = player->m_isOnGround;
    s.buttonHeld = g_runtime.syntheticHeld;
    s.robotCharge = g_runtime.robotChargeFrames;
    s.mode = mode;
    return s;
}

struct Decision {
    bool hold = false;
    const char* text = "SAFE";
    ccColor3B color = {100, 230, 100};
};
static Decision evaluate(Mode mode, SimState const& state, std::vector<SceneObject> const& scene, int steps) {
    Decision d;
    auto trajectory = [&](std::function<bool(int)> const& fn) {
        return simulate(state, steps, scene, fn);
    };
    switch (mode) {
        case Mode::Cube: {
            if (!state.onGround) {
                d.hold = false;
                d.text = "CUBE:AIR";
                d.color = {100, 180, 255};
                break;
            }
            if (g_runtime.jumpCooldown > 0) {
                d.text = "CUBE:COOLDOWN";
                d.color = {100, 180, 255};
                break;
            }
            auto plan = findCubePlan(state, scene, steps, 24);
            if (plan.noJumpSafe) {
                d.text = "CUBE:SAFE";
            } else if (plan.latestSafeDelay == 0) {
                d.hold = true;
                d.text = "CUBE:JUMP";
                d.color = {255, 195, 55};
            } else if (plan.latestSafeDelay > 0) {
                d.text = "CUBE:WAIT";
                d.color = {100, 180, 255};
            } else if (plan.bestUnsafeDelay == 0 && plan.bestUnsafeSurvival > plan.noJumpDeathFrame + 1) {
                d.hold = true;
                d.text = "CUBE:BEST EFFORT";
                d.color = {255, 150, 55};
            } else if (plan.bestUnsafeDelay > 0 && plan.bestUnsafeSurvival > plan.noJumpDeathFrame + 1) {
                d.text = "CUBE:WAIT / NO SAFE ARC";
                d.color = {255, 120, 80};
            } else {
                // Ceiling-spike safeguard: do not blindly jump when the
                // simulated jump arc hits something sooner than doing nothing.
                d.hold = false;
                d.text = "CUBE:NO SAFE ARC";
                d.color = {255, 80, 80};
            }
            break;
        }
        case Mode::Ship:
        case Mode::Swing:
        case Mode::Wave: {
            auto holdPath = trajectory([](int) { return true; });
            auto releasePath = trajectory([](int) { return false; });
            if (!holdPath.died && releasePath.died) d.hold = true;
            else if (holdPath.died && !releasePath.died) d.hold = false;
            else if (!holdPath.died && !releasePath.died) d.hold = state.buttonHeld;
            else {
                auto switchToHold = trajectory([&](int frame) { return frame < 4 ? !state.buttonHeld : state.buttonHeld; });
                auto switchToRelease = trajectory([&](int frame) { return frame < 4 ? state.buttonHeld : !state.buttonHeld; });
                if (!switchToHold.died && switchToRelease.died) d.hold = !state.buttonHeld;
                else if (switchToHold.died && !switchToRelease.died) d.hold = state.buttonHeld;
                else d.hold = switchToHold.deathFrame > switchToRelease.deathFrame ? !state.buttonHeld : state.buttonHeld;
            }
            d.text = mode == Mode::Ship ? (d.hold ? "SHIP:UP" : "SHIP:DOWN") :
                     mode == Mode::Wave ? (d.hold ? "WAVE:UP" : "WAVE:DOWN") :
                                          (d.hold ? "SWING:UP" : "SWING:DOWN");
            d.color = {120, 180, 255};
            break;
        }
        case Mode::Ball:
        case Mode::Spider: {
            auto releasePath = trajectory([](int) { return false; });
            if (!releasePath.died) {
                d.hold = false;
                d.text = mode == Mode::Ball ? "BALL:SAFE" : "SPIDER:SAFE";
                break;
            }
            if (state.buttonHeld) {
                d.hold = false; // release this tap before another gravity toggle
                d.text = "FLIP:RELEASE";
                break;
            }
            auto flipPath = trajectory([](int frame) { return frame == 0; });
            d.hold = !flipPath.died;
            d.text = !flipPath.died ? (mode == Mode::Ball ? "BALL:FLIP" : "SPIDER:FLIP") : "FLIP:NO SAFE PATH";
            d.color = !flipPath.died ? ccColor3B{255, 195, 55} : ccColor3B{255, 80, 80};
            break;
        }
        case Mode::Robot: {
            auto releasePath = trajectory([](int) { return false; });
            if (!releasePath.died && g_runtime.robotChargeFrames == 0) {
                d.text = "ROBOT:SAFE";
                break;
            }
            auto const& ph = physicsFor(mode);
            float t = std::min(1.f, static_cast<float>(g_runtime.robotChargeFrames) / std::max(1, ph.robotMaxCharge));
            SimState launch = state;
            launch.vy = (ph.robotMinJump + t * (ph.robotMaxJump - ph.robotMinJump)) * (state.gravFlipped ? -1.f : 1.f);
            launch.onGround = false;
            launch.robotCharge = 0;
            auto releaseLaunch = simulate(launch, steps, scene, [](int) { return false; });
            if (!releaseLaunch.died) {
                d.hold = false;
                d.text = "ROBOT:FIRE";
                d.color = {255, 195, 55};
            } else if (g_runtime.robotChargeFrames < ph.robotMaxCharge) {
                d.hold = true;
                d.text = "ROBOT:CHARGE";
                d.color = {255, 150, 55};
            } else {
                d.hold = false;
                d.text = "ROBOT:PANIC";
                d.color = {255, 80, 80};
            }
            break;
        }
        case Mode::UFO: {
            auto holdPath = trajectory([](int) { return true; });
            auto releasePath = trajectory([](int) { return false; });
            if (!holdPath.died) d.hold = state.buttonHeld;
            else if (!releasePath.died) d.hold = false;
            else d.hold = true;
            d.text = d.hold ? "UFO:BOOST" : "UFO:SAFE";
            d.color = d.hold ? ccColor3B{120,180,255} : ccColor3B{100,230,100};
            break;
        }
    }
    return d;
}
} // namespace

// This gate blocks real player-1 jump/touch input while the bot is in control.
// Synthetic bot actions pass through by setting g_sendingBotInput first.
class $modify(ZonoInputGate, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (!g_sendingBotInput && cfgLockInput() && button == 1 && isPlayer1) {
            auto* play = PlayLayer::get();
            if (play && static_cast<GJBaseGameLayer*>(play) == this && isBotActive(play)) {
                return;
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

class $modify(ZonoPlayLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        if (g_runtime.hud) g_runtime.hud->removeFromParentAndCleanup(true);
        g_runtime.reset();
        if (cfgShowOverlay() && m_uiLayer) {
            g_runtime.hud = CCLabelBMFont::create("ZONO AUTOPILOT", "bigFont.fnt");
            if (g_runtime.hud) {
                auto win = CCDirector::sharedDirector()->getWinSize();
                g_runtime.hud->setScale(0.30f);
                g_runtime.hud->setOpacity(210);
                g_runtime.hud->setColor({100, 220, 255});
                g_runtime.hud->setPosition({win.width * 0.5f, win.height - 15.f});
                g_runtime.hud->setZOrder(200);
                m_uiLayer->addChild(g_runtime.hud);
            }
        }
    }

    void setBotStatus(const char* text, ccColor3B color) {
        if (g_runtime.hud) {
            g_runtime.hud->setString(text);
            g_runtime.hud->setColor(color);
        }
    }

    void sendBotInput(bool down) {
        g_sendingBotInput = true;
        this->handleButton(down, 1, true); // true = Player 1; false would target P2.
        g_sendingBotInput = false;
        g_runtime.syntheticHeld = down;
    }

    void releaseBotInput() {
        if (g_runtime.syntheticHeld) sendBotInput(false);
        g_runtime.robotChargeFrames = 0;
    }

    void processAutoPilot() {
        auto* player = m_player1;
        if (!player) return;
        Mode mode = getMode(player);
        if (!modeEnabled(mode)) {
            releaseBotInput();
            setBotStatus("ZONO AUTOPILOT | MODE OFF", {160, 160, 160});
            return;
        }
        const int steps = std::clamp(cfgSteps(), 30, 180);
        const float scanWidth = cfgLookAhead() + static_cast<float>(steps) * std::max(0.5f, g_runtime.measuredVX);
        auto scene = scanScene(this, player->getPositionX(), scanWidth);
        SimState state = readPlayerState(player, mode);
        Decision decision = evaluate(mode, state, scene, steps);

        if (mode == Mode::Robot) {
            if (decision.hold && state.onGround) ++g_runtime.robotChargeFrames;
            else if (!decision.hold) g_runtime.robotChargeFrames = 0;
        }

        if (decision.hold != g_runtime.syntheticHeld) {
            sendBotInput(decision.hold);
            if (decision.hold && (mode == Mode::Cube || mode == Mode::Ball || mode == Mode::Spider)) {
                g_runtime.jumpCooldown = 5;
            }
        }
        if (g_runtime.jumpCooldown > 0) --g_runtime.jumpCooldown;

        char label[80];
        std::snprintf(label, sizeof(label), "ZONO AUTOPILOT | %s", decision.text);
        setBotStatus(label, decision.color);
    }

    void update(float dt) {
        if (!cfgEnabled()) {
            releaseBotInput();
            setBotStatus("ZONO AUTOPILOT | OFF", {160, 160, 160});
        } else if (m_isPaused) {
            releaseBotInput();
            setBotStatus("ZONO AUTOPILOT | PAUSED", {160, 160, 160});
        } else if (m_levelSettings && m_levelSettings->m_platformerMode) {
            releaseBotInput();
            setBotStatus("ZONO AUTOPILOT | PLATFORMER NOT SUPPORTED", {255, 150, 80});
        } else if (m_player1 && !m_player1->m_isDead) {
            const float x = m_player1->getPositionX();
            if (!g_runtime.haveLastPlayerX) {
                const float estimated = static_cast<float>(std::abs(m_player1->m_playerSpeed)) * std::max(dt, 0.008f);
                g_runtime.measuredVX = std::clamp(estimated, 1.f, 30.f);
                g_runtime.haveLastPlayerX = true;
            } else {
                const float dx = std::abs(x - g_runtime.lastPlayerX);
                if (dx > 0.15f && dx < 60.f) g_runtime.measuredVX = dx;
            }
            g_runtime.lastPlayerX = x;
            processAutoPilot();
        } else {
            releaseBotInput();
            setBotStatus("ZONO AUTOPILOT | RESPAWNING", {160, 160, 160});
        }
        PlayLayer::update(dt);
    }

    void pauseGame(bool pause) {
        releaseBotInput();
        PlayLayer::pauseGame(pause);
    }

    void levelComplete() {
        releaseBotInput();
        PlayLayer::levelComplete();
    }

    void onQuit() {
        releaseBotInput();
        if (g_runtime.hud) {
            g_runtime.hud->removeFromParentAndCleanup(true);
            g_runtime.hud = nullptr;
        }
        g_runtime.reset();
        PlayLayer::onQuit();
    }
};

$on_mod(Loaded) {
    log::info("Zono AutoPilot v0.2.0 loaded: trajectory planner, P1 input routing and manual-input lock ready.");
}

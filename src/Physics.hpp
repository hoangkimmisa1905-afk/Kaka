#pragma once
#include <algorithm>
#include <cmath>

namespace Zono {
enum class Mode { Cube, Ship, Ball, UFO, Wave, Robot, Spider, Swing };

struct ModePhysics {
    float gravity;
    float jumpVelocity;
    float maxFallSpeed;
    float thrustAccel;
    float maxThrustSpeed;
    float waveVYRatio;
    float robotMinJump;
    float robotMaxJump;
    int robotMaxCharge;
};

// Approximate 2.2 physics constants. The engine remains authoritative; this
// model is used to compare candidate actions before issuing one real input.
inline const ModePhysics& physicsFor(Mode mode) {
    static const ModePhysics table[] = {
        {-0.958f, 10.5f, -16.0f, 0.f,   0.f,  0.f, 0.f,  0.f,  0}, // Cube
        {-0.43f,   0.f, -10.0f, 0.67f,  9.f,  0.f, 0.f,  0.f,  0}, // Ship
        {-0.958f,  9.5f, -16.0f, 0.f,   0.f,  0.f, 0.f,  0.f,  0}, // Ball
        {-0.43f,   0.f, -10.0f, 0.55f,  7.f,  0.f, 0.f,  0.f,  0}, // UFO
        { 0.f,     0.f,   0.f,  0.f,    0.f, 1.f, 0.f,  0.f,  0}, // Wave
        {-0.958f,  0.f, -16.0f, 0.f,    0.f, 0.f, 6.5f, 14.5f, 20}, // Robot
        {-0.958f,  9.0f, -14.0f, 0.f,   0.f, 0.f, 0.f,  0.f,  0}, // Spider
        {-0.50f,   0.f, -11.0f, 0.70f, 10.f, 0.f, 0.f,  0.f,  0}  // Swing
    };
    return table[static_cast<int>(mode)];
}

struct SimState {
    float x = 0.f, y = 0.f;
    float vx = 9.09f, vy = 0.f;
    float hitboxW = 17.f, hitboxH = 17.f;
    float surfaceY = 0.f;
    bool hasSurface = false;
    bool gravFlipped = false;
    bool onGround = false;
    bool buttonHeld = false;
    int robotCharge = 0;
    bool dashing = false;
    int dashFrames = 0;
    Mode mode = Mode::Cube;
    bool dead = false;
};

inline SimState stepPhysics(SimState s, bool press, bool held, bool release) {
    if (s.dead) return s;
    auto const& ph = physicsFor(s.mode);
    switch (s.mode) {
        case Mode::Cube: {
            // ph.gravity is negative in normal gravity. The old expression
            // multiplied it by -1 for the normal orientation, accelerating
            // the simulated Cube upwards instead of downwards.
            if (press && s.onGround) {
                s.vy = ph.jumpVelocity * (s.gravFlipped ? -1.f : 1.f);
                s.onGround = false;
            }
            const float gravity = s.gravFlipped ? -ph.gravity : ph.gravity;
            s.vy += gravity;
            if (s.gravFlipped) s.vy = std::min(s.vy, -ph.maxFallSpeed);
            else s.vy = std::max(s.vy, ph.maxFallSpeed);
            s.y += s.vy;
            break;
        }
        case Mode::Ship:
        case Mode::Swing:
            if (held) s.vy += ph.thrustAccel * (s.mode == Mode::Swing && s.gravFlipped ? -1.f : 1.f);
            else s.vy += ph.gravity * (s.mode == Mode::Swing && s.gravFlipped ? -1.f : 1.f);
            s.vy = std::clamp(s.vy, -ph.maxThrustSpeed, ph.maxThrustSpeed);
            s.y += s.vy;
            break;
        case Mode::Ball:
            if (press) {
                s.gravFlipped = !s.gravFlipped;
                s.vy = ph.jumpVelocity * (s.gravFlipped ? 1.f : -1.f) * 0.5f;
                s.onGround = false;
                s.hasSurface = false; // the opposite surface is not known to this approximation
            }
            s.vy += ph.gravity * (s.gravFlipped ? -1.f : 1.f);
            s.vy = std::clamp(s.vy, ph.maxFallSpeed, -ph.maxFallSpeed);
            s.y += s.vy;
            break;
        case Mode::UFO:
            if (press) s.vy = ph.thrustAccel * 5.f * (s.gravFlipped ? -1.f : 1.f);
            else s.vy += ph.gravity * (s.gravFlipped ? -1.f : 1.f);
            s.vy = std::clamp(s.vy, ph.maxFallSpeed, -ph.maxFallSpeed);
            s.y += s.vy;
            break;
        case Mode::Wave:
            s.vy = held ? s.vx * ph.waveVYRatio : -s.vx * ph.waveVYRatio;
            if (s.gravFlipped) s.vy = -s.vy;
            s.y += s.vy;
            break;
        case Mode::Robot: {
            if (held && s.onGround) s.robotCharge = std::min(s.robotCharge + 1, ph.robotMaxCharge);
            if (release && s.onGround && s.robotCharge > 0) {
                const float t = static_cast<float>(s.robotCharge) / static_cast<float>(ph.robotMaxCharge);
                s.vy = (ph.robotMinJump + t * (ph.robotMaxJump - ph.robotMinJump)) * (s.gravFlipped ? -1.f : 1.f);
                s.robotCharge = 0;
                s.onGround = false;
            } else if (press && s.onGround && s.robotCharge == 0) {
                s.vy = ph.robotMinJump * (s.gravFlipped ? -1.f : 1.f);
                s.onGround = false;
            }
            const float gravity = s.gravFlipped ? -ph.gravity : ph.gravity;
            s.vy += gravity;
            if (s.gravFlipped) s.vy = std::min(s.vy, -ph.maxFallSpeed);
            else s.vy = std::max(s.vy, ph.maxFallSpeed);
            s.y += s.vy;
            break;
        }
        case Mode::Spider:
            if (press) {
                s.gravFlipped = !s.gravFlipped;
                s.vy = 0.f;
                s.onGround = false;
                s.hasSurface = false; // teleport destination requires live game collision data
            }
            s.vy += ph.gravity * (s.gravFlipped ? -1.f : 1.f);
            s.vy = std::max(s.vy, ph.maxFallSpeed);
            s.y += s.vy;
            break;
    }

    s.x += s.vx;
    if (s.hasSurface) {
        if (!s.gravFlipped && s.y <= s.surfaceY && s.vy < 0.f) {
            s.y = s.surfaceY; s.vy = 0.f; s.onGround = true;
        } else if (s.gravFlipped && s.y >= s.surfaceY && s.vy > 0.f) {
            s.y = s.surfaceY; s.vy = 0.f; s.onGround = true;
        }
    }
    s.buttonHeld = held;
    return s;
}
} // namespace Zono

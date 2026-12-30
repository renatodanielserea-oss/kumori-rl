#include "mechanics/flick.h"
#include <cmath>
#include <algorithm>

namespace kumori {

Flick::Flick(FlickType type, const Vec3& target)
    : type_(type), target_(target) {}

ControllerInput Flick::step(const GameState& state, float dt) {
    elapsed_ += dt;
    phase_timer_ += dt;

    switch (type_) {
    case FlickType::Front:     return front_flick(state);
    case FlickType::FortyFive: return forty_five_flick(state);
    case FlickType::Musty:     return musty_flick(state);
    case FlickType::Breezi:    return breezi_flick(state);
    }
    return {};
}

ControllerInput Flick::front_flick(const GameState& state) {
    ControllerInput input;
    const auto& car = state.local_car;

    switch (phase_) {
    case 0: // Pop the ball up with a jump
        input.jump = true;
        input.throttle = 1.f;
        phase_ = 1;
        phase_timer_ = 0.f;
        break;

    case 1: // Brief air time to let ball separate
        input.jump = false;
        input.throttle = 1.f;
        if (phase_timer_ > 0.12f) {
            phase_ = 2;
            phase_timer_ = 0.f;
        }
        break;

    case 2: // Front flip into the ball
        input.jump = true;
        input.pitch = -1.f;
        phase_ = 3;
        phase_timer_ = 0.f;
        break;

    case 3: // Follow through
        input.throttle = 1.f;
        input.boost = car.boost > 0.f;
        if (phase_timer_ > 0.6f) {
            state_ = MechanicState::Finished;
        }
        break;
    }
    return input;
}

ControllerInput Flick::forty_five_flick(const GameState& state) {
    ControllerInput input;
    const auto& car = state.local_car;

    // Determine which side to flick based on target direction
    Vec3 to_target = (target_ - car.position).flat().normalized();
    Vec3 car_fwd = car.forward().flat().normalized();
    float cross_z = car_fwd.x * to_target.y - car_fwd.y * to_target.x;
    float side = cross_z > 0.f ? 1.f : -1.f;

    switch (phase_) {
    case 0: // Pop
        input.jump = true;
        input.throttle = 1.f;
        phase_ = 1;
        phase_timer_ = 0.f;
        break;

    case 1: // Wait for ball to lift
        input.jump = false;
        input.throttle = 1.f;
        if (phase_timer_ > 0.1f) {
            phase_ = 2;
            phase_timer_ = 0.f;
        }
        break;

    case 2: // 45-degree diagonal dodge
        input.jump = true;
        input.pitch = -0.7f; // forward component
        input.yaw = side * 0.7f; // side component
        phase_ = 3;
        phase_timer_ = 0.f;
        break;

    case 3:
        input.throttle = 1.f;
        input.boost = car.boost > 0.f;
        if (phase_timer_ > 0.6f) state_ = MechanicState::Finished;
        break;
    }
    return input;
}

ControllerInput Flick::musty_flick(const GameState& state) {
    ControllerInput input;
    const auto& car = state.local_car;

    switch (phase_) {
    case 0: // Jump to pop ball
        input.jump = true;
        input.throttle = 1.f;
        phase_ = 1;
        phase_timer_ = 0.f;
        break;

    case 1: // Hold jump briefly
        input.jump = true;
        input.throttle = 1.f;
        if (phase_timer_ > 0.1f) {
            phase_ = 2;
            phase_timer_ = 0.f;
        }
        break;

    case 2: // Release jump, tilt car nose forward (down)
        input.jump = false;
        input.pitch = 1.f; // nose down — this is the key to the musty
        input.throttle = 1.f;
        if (phase_timer_ > 0.15f) {
            phase_ = 3;
            phase_timer_ = 0.f;
        }
        break;

    case 3: // Backflip — the nose coming down + backflip = the musty flick motion
        input.jump = true;
        input.pitch = 1.f; // backflip
        phase_ = 4;
        phase_timer_ = 0.f;
        break;

    case 4: // Follow through
        input.throttle = 1.f;
        input.boost = car.boost > 0.f;
        if (phase_timer_ > 0.7f) state_ = MechanicState::Finished;
        break;
    }
    return input;
}

ControllerInput Flick::breezi_flick(const GameState& state) {
    ControllerInput input;
    const auto& car = state.local_car;

    switch (phase_) {
    case 0: // Jump
        input.jump = true;
        input.throttle = 1.f;
        phase_ = 1;
        phase_timer_ = 0.f;
        break;

    case 1: // Hold jump + begin tornado spin (air roll + yaw)
        input.jump = true;
        input.roll = 1.f;
        input.yaw = 1.f;
        input.throttle = 1.f;
        if (phase_timer_ > 0.2f) {
            phase_ = 2;
            phase_timer_ = 0.f;
        }
        break;

    case 2: // Release jump, continue spin
        input.jump = false;
        input.roll = 1.f;
        input.yaw = 1.f;
        if (phase_timer_ > 0.1f) {
            phase_ = 3;
            phase_timer_ = 0.f;
        }
        break;

    case 3: // Flick with dodge at the right rotation point
        input.jump = true;
        input.pitch = -1.f; // forward dodge
        phase_ = 4;
        phase_timer_ = 0.f;
        break;

    case 4:
        input.boost = car.boost > 0.f;
        input.throttle = 1.f;
        if (phase_timer_ > 0.7f) state_ = MechanicState::Finished;
        break;
    }
    return input;
}

} // namespace kumori

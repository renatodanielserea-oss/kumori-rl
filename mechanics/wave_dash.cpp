#include "mechanics/wave_dash.h"
#include <cmath>
#include <algorithm>

namespace kumori {

WaveDash::WaveDash(const Vec3& direction)
    : direction_(direction.flat().normalized()) {}

ControllerInput WaveDash::step(const GameState& state, float dt) {
    elapsed_ += dt;
    phase_timer_ += dt;
    ControllerInput input;
    const auto& car = state.local_car;

    switch (phase_) {
    case 0: // Jump
        input.jump = true;
        input.throttle = 1.f;
        input.boost = car.boost > 5.f;
        phase_ = 1;
        phase_timer_ = 0.f;
        break;

    case 1: // Short hold + tilt nose up
        input.jump = true;
        input.pitch = -0.8f; // nose up
        input.throttle = 1.f;
        if (phase_timer_ > 0.06f) {
            phase_ = 2;
            phase_timer_ = 0.f;
        }
        break;

    case 2: // Release jump
        input.jump = false;
        input.pitch = -1.f; // keep tilting up
        input.throttle = 1.f;
        if (phase_timer_ > 0.04f) {
            phase_ = 3;
            phase_timer_ = 0.f;
        }
        break;

    case 3: { // Dodge forward-down into the ground
        // Calculate dodge direction in car-local space
        Vec3 car_forward = car.forward().flat().normalized();
        float dot = car_forward.dot(direction_);
        float cross_z = car_forward.x * direction_.y - car_forward.y * direction_.x;

        input.jump = true;
        input.pitch = -1.f; // forward dodge
        input.yaw = std::clamp(cross_z * 2.f, -1.f, 1.f); // slight angle correction
        input.throttle = 1.f;
        phase_ = 4;
        phase_timer_ = 0.f;
        break;
    }

    case 4: // Wait for landing
        input.jump = false;
        input.throttle = 1.f;
        input.boost = car.boost > 5.f;

        if (car.on_ground && phase_timer_ > 0.05f) {
            state_ = MechanicState::Finished;
        }
        if (phase_timer_ > 1.5f) {
            state_ = MechanicState::Failed;
        }
        break;
    }

    return input;
}

} // namespace kumori

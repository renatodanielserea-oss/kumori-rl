#include "mechanics/half_flip.h"
#include <cmath>

namespace kumori {

HalfFlip::HalfFlip() {}

ControllerInput HalfFlip::step(const GameState& state, float dt) {
    elapsed_ += dt;
    phase_timer_ += dt;
    ControllerInput input;
    const auto& car = state.local_car;

    switch (phase_) {
    case 0: // Drive backward briefly
        input.throttle = -1.f;
        if (phase_timer_ > 0.1f || car.velocity.dot(car.forward()) < -100.f) {
            phase_ = 1;
            phase_timer_ = 0.f;
        }
        break;

    case 1: // Jump
        input.jump = true;
        input.throttle = -1.f;
        phase_ = 2;
        phase_timer_ = 0.f;
        break;

    case 2: // Release jump, wait
        input.jump = false;
        input.throttle = -1.f;
        if (phase_timer_ > 0.08f) {
            phase_ = 3;
            phase_timer_ = 0.f;
        }
        break;

    case 3: // Backflip dodge
        input.jump = true;
        input.pitch = 1.f; // backward
        input.yaw = 0.f;
        phase_ = 4;
        phase_timer_ = 0.f;
        break;

    case 4: // Cancel flip with forward pitch
        input.jump = false;
        input.pitch = -1.f; // cancel the backflip
        if (phase_timer_ > 0.35f) {
            phase_ = 5;
            phase_timer_ = 0.f;
        }
        break;

    case 5: // Air roll 180 to get right way up
        input.pitch = 0.f;
        input.roll = 1.f; // air roll to complete 180
        input.boost = car.boost > 0.f;
        input.throttle = 1.f;

        if (car.on_ground && phase_timer_ > 0.1f) {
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

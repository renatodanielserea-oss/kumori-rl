#include "mechanics/speed_flip.h"
#include <cmath>

namespace kumori {

SpeedFlip::SpeedFlip(Direction dir) : dir_(dir) {}

ControllerInput SpeedFlip::step(const GameState& state, float dt) {
    elapsed_ += dt;
    phase_timer_ += dt;
    ControllerInput input;
    const auto& car = state.local_car;

    float side = (dir_ == Direction::Left) ? -1.f : 1.f;

    switch (phase_) {
    case 0: // Jump + hold for short duration
        input.jump = true;
        input.throttle = 1.f;
        input.boost = true;
        if (phase_timer_ > 0.08f) {
            phase_ = 1;
            phase_timer_ = 0.f;
        }
        break;

    case 1: // Release jump for 1 tick
        input.jump = false;
        input.throttle = 1.f;
        input.boost = true;
        phase_ = 2;
        phase_timer_ = 0.f;
        break;

    case 2: // Diagonal dodge: pitch forward + yaw to side
        input.jump = true;
        input.pitch = -1.f; // forward
        input.yaw = side;   // diagonal direction
        input.throttle = 1.f;
        input.boost = true;
        phase_ = 3;
        phase_timer_ = 0.f;
        break;

    case 3: // Flip cancel: hold pitch UP (positive) to cancel the backflip rotation
        input.jump = false;
        input.pitch = 1.f;  // cancel the flip by holding opposite pitch
        input.yaw = 0.f;
        input.throttle = 1.f;
        input.boost = true;
        if (phase_timer_ > 0.45f) {
            phase_ = 4;
            phase_timer_ = 0.f;
        }
        break;

    case 4: // Air roll to get wheels down
        input.pitch = 0.f;
        input.roll = -side; // roll opposite to level out
        input.throttle = 1.f;
        input.boost = true;

        // Check if we landed
        if (car.on_ground && phase_timer_ > 0.1f) {
            phase_ = 5;
            phase_timer_ = 0.f;
        }

        if (phase_timer_ > 1.0f) {
            state_ = MechanicState::Failed;
            return input;
        }
        break;

    case 5: // Done — drive forward
        state_ = MechanicState::Finished;
        input.throttle = 1.f;
        input.boost = true;
        break;
    }

    return input;
}

} // namespace kumori

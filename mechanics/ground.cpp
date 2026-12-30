#include "mechanics/ground.h"
#include <cmath>
#include <algorithm>

namespace kumori {

GroundDrive::GroundDrive(const Vec3& target, float speed, bool allow_boost)
    : target_(target), desired_speed_(speed), allow_boost_(allow_boost) {}

ControllerInput GroundDrive::step(const GameState& state, float dt) {
    ControllerInput input;
    const auto& car = state.local_car;

    Vec3 to_target = (target_ - car.position).flat();
    float dist = to_target.length();

    if (dist < 100.f) {
        state_ = MechanicState::Finished;
        return input;
    }

    Vec3 direction = to_target.normalized();
    Vec3 car_forward = car.forward().flat().normalized();

    // Steer angle: angle between car forward and target direction
    float dot = car_forward.dot(direction);
    float cross_z = car_forward.x * direction.y - car_forward.y * direction.x;
    float steer_angle = std::atan2(cross_z, dot);

    // Steer proportional to angle, with nonlinear scaling for sharper turns
    input.steer = std::clamp(steer_angle * 3.f, -1.f, 1.f);

    // Powerslide for sharp turns (> ~90 degrees)
    bool sharp_turn = std::abs(steer_angle) > 1.2f;
    input.handbrake = sharp_turn && car.ground_speed() > 500.f;

    // Throttle logic
    float current_speed = car.velocity.dot(car_forward);

    if (sharp_turn) {
        // Slow down for sharp turns
        input.throttle = current_speed > 800.f ? -1.f : 0.3f;
    } else if (current_speed < desired_speed_) {
        input.throttle = 1.f;
        // Boost if we're below desired speed and mostly pointing right way
        if (allow_boost_ && dot > 0.8f && current_speed < desired_speed_ - 200.f) {
            input.boost = car.boost > 0.f;
        }
    } else {
        input.throttle = 0.1f; // coast
    }

    // If we're going backwards relative to target, turn around
    if (dot < -0.5f && dist > 500.f) {
        input.throttle = -1.f;
        input.steer = cross_z > 0 ? 1.f : -1.f;
        input.boost = false;
    }

    return input;
}

DriveTo::DriveTo(const Vec3& target, bool allow_boost)
    : target_(target), allow_boost_(allow_boost) {}

ControllerInput DriveTo::step(const GameState& state, float dt) {
    ControllerInput input;
    const auto& car = state.local_car;

    Vec3 to_target = (target_ - car.position).flat();
    float dist = to_target.length();

    if (dist < 80.f) {
        state_ = MechanicState::Finished;
        return input;
    }

    Vec3 direction = to_target.normalized();
    Vec3 car_forward = car.forward().flat().normalized();
    float dot = car_forward.dot(direction);
    float cross_z = car_forward.x * direction.y - car_forward.y * direction.x;
    float steer_angle = std::atan2(cross_z, dot);

    input.steer = std::clamp(steer_angle * 3.f, -1.f, 1.f);

    // Slow down as we approach
    float desired_speed = std::min(dist * 2.f, rl::CAR_MAX_SPEED);
    float current_speed = car.speed();

    if (current_speed > desired_speed + 200.f) {
        input.throttle = -1.f;
    } else if (current_speed < desired_speed) {
        input.throttle = 1.f;
        if (allow_boost_ && dot > 0.9f && dist > 1000.f && car.boost > 20.f) {
            input.boost = true;
        }
    }

    input.handbrake = std::abs(steer_angle) > 1.5f && current_speed > 400.f;

    return input;
}

} // namespace kumori

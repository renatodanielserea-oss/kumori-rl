#include "mechanics/aerial.h"
#include <algorithm>
#include <cmath>

namespace kumori {

Aerial::Aerial(const Vec3& target, float arrival_time, bool double_jump)
    : target_(target), arrival_time_(arrival_time), double_jump_(double_jump) {}

ControllerInput Aerial::step(const GameState& state, float dt) {
    elapsed_ += dt;
    ControllerInput input;
    const auto& car = state.local_car;

    float time_remaining = arrival_time_ - elapsed_;
    if (time_remaining <= 0.f) {
        state_ = MechanicState::Finished;
        return input;
    }

    // Phase 1: initial jump
    if (!jumped_) {
        input.jump = true;
        jumped_ = true;
        jump_timer_ = 0.f;
        input.pitch = -1.f; // start tilting back immediately
        input.boost = true;
        return input;
    }

    jump_timer_ += dt;

    // Phase 2: hold jump for extra height (up to 0.2s)
    if (jump_timer_ < rl::JUMP_MAX_HOLD_TIME && !double_jumped_) {
        input.jump = true;
        // Aim toward target while holding jump
        auto aim = aim_at(car, (target_ - car.position).normalized());
        input.pitch = aim.pitch;
        input.yaw = aim.yaw;
        input.roll = aim.roll;
        input.boost = true;
        return input;
    }

    // Phase 3: double jump for extra impulse (if enabled)
    if (double_jump_ && !double_jumped_ && jump_timer_ >= rl::JUMP_MAX_HOLD_TIME + 0.05f) {
        input.jump = true;
        double_jumped_ = true;
        auto aim = aim_at(car, (target_ - car.position).normalized());
        input.pitch = aim.pitch;
        input.yaw = aim.yaw;
        input.roll = aim.roll;
        input.boost = true;
        return input;
    }

    // Phase 4: fly toward target with boost + air roll corrections
    Vec3 needed = needed_acceleration(car, time_remaining);
    Vec3 needed_dir = needed.normalized();
    float needed_mag = needed.length();

    auto aim = aim_at(car, needed_dir);
    input.pitch = aim.pitch;
    input.yaw = aim.yaw;
    input.roll = aim.roll;

    // Boost if we need acceleration and we're roughly pointing at target
    float alignment = car.forward().dot(needed_dir);
    input.boost = (alignment > 0.6f) && (needed_mag > 100.f) && (car.boost > 0.f);
    input.throttle = 1.f;

    // Check if close enough to finish
    if (car.position.dist(target_) < 150.f) {
        state_ = MechanicState::Finished;
    }

    return input;
}

ControllerInput Aerial::aim_at(const CarState& car, const Vec3& direction) {
    ControllerInput input;
    Vec3 local = car.orientation.dot(direction);

    // PD controller for air orientation
    input.pitch = std::clamp(-local.z * 5.f - car.angular_velocity.dot(car.right()) * 0.5f, -1.f, 1.f);
    input.yaw   = std::clamp(local.y * 5.f - car.angular_velocity.dot(car.up()) * 0.5f, -1.f, 1.f);
    input.roll  = std::clamp(-local.y * 2.f + car.angular_velocity.dot(car.forward()) * 0.3f, -1.f, 1.f);

    return input;
}

Vec3 Aerial::needed_acceleration(const CarState& car, float time_remaining) {
    if (time_remaining < 0.01f) return Vec3::zero();

    // s = v*t + 0.5*a*t^2  →  a = 2*(s - v*t) / t^2
    Vec3 displacement = target_ - car.position;
    Vec3 gravity_offset = {0.f, 0.f, 0.5f * rl::GRAVITY * time_remaining * time_remaining};

    return (displacement - car.velocity * time_remaining - gravity_offset) * (2.f / (time_remaining * time_remaining));
}

// --- Fast Aerial ---

FastAerial::FastAerial(const Vec3& target, float arrival_time)
    : target_(target), arrival_time_(arrival_time) {}

ControllerInput FastAerial::step(const GameState& state, float dt) {
    elapsed_ += dt;
    phase_timer_ += dt;
    ControllerInput input;
    const auto& car = state.local_car;

    float time_remaining = arrival_time_ - elapsed_;
    if (time_remaining <= 0.f || car.position.dist(target_) < 130.f) {
        state_ = MechanicState::Finished;
        return input;
    }

    Vec3 to_target = (target_ - car.position).normalized();

    switch (phase_) {
    case 0: // First jump press
        input.jump = true;
        input.boost = true;
        input.pitch = -1.f; // tilt nose up immediately
        phase_ = 1;
        phase_timer_ = 0.f;
        break;

    case 1: // Hold jump + tilt + boost (0.15-0.2s)
        input.jump = true;
        input.boost = true;
        input.pitch = -1.f;
        if (phase_timer_ > 0.15f) {
            phase_ = 2;
            phase_timer_ = 0.f;
        }
        break;

    case 2: // Release jump for 1 frame, then double jump
        input.jump = false;
        input.boost = true;
        input.pitch = -1.f;
        phase_ = 3;
        phase_timer_ = 0.f;
        break;

    case 3: // Double jump (no direction to avoid dodge)
        input.jump = true;
        input.pitch = 0.f; // neutral pitch so we don't dodge
        input.yaw = 0.f;
        input.boost = true;
        phase_ = 4;
        phase_timer_ = 0.f;
        break;

    case 4: { // Fly toward target
        // Use orientation PD controller
        Vec3 local = car.orientation.dot(to_target);
        input.pitch = std::clamp(-local.z * 5.f, -1.f, 1.f);
        input.yaw   = std::clamp(local.y * 5.f, -1.f, 1.f);
        input.roll  = std::clamp(-local.y * 2.f, -1.f, 1.f);

        float alignment = car.forward().dot(to_target);
        input.boost = alignment > 0.5f && car.boost > 0.f;
        input.throttle = 1.f;
        break;
    }
    }

    return input;
}

} // namespace kumori

#include "mechanics/kickoff.h"
#include <cmath>
#include <algorithm>

namespace kumori {

Kickoff::Kickoff(KickoffPosition pos) : pos_(pos) {}

KickoffPosition Kickoff::detect_position(const Vec3& car_pos, int team) {
    float y = car_pos.y;
    float x = car_pos.x;
    float abs_y = std::abs(y);

    // Normalize for team (blue=positive Y toward goal, orange=negative)
    // Blue team spawns at negative Y, orange at positive Y
    float sign = (team == 0) ? -1.f : 1.f;
    float ny = y * sign; // positive = further from own goal

    if (abs_y > 4000.f) return KickoffPosition::FarBack;
    if (abs_y > 2500.f) {
        return (x < 0) ? KickoffPosition::OffCenterLeft : KickoffPosition::OffCenterRight;
    }
    return (x < 0) ? KickoffPosition::DiagonalLeft : KickoffPosition::DiagonalRight;
}

ControllerInput Kickoff::step(const GameState& state, float dt) {
    elapsed_ += dt;
    phase_timer_ += dt;
    ControllerInput input;
    const auto& car = state.local_car;
    const auto& ball = state.ball;

    // Kickoff is over when ball is touched
    if (elapsed_ > 0.5f && ball.velocity.length() > 50.f) {
        state_ = MechanicState::Finished;
        return input;
    }

    Vec3 ball_pos = ball.position;
    Vec3 to_ball = (ball_pos - car.position).flat();
    float dist = to_ball.length();
    Vec3 car_fwd = car.forward().flat().normalized();
    Vec3 to_ball_dir = to_ball.normalized();
    float cross_z = car_fwd.x * to_ball_dir.y - car_fwd.y * to_ball_dir.x;

    // SSL kickoff strategy: speed flip toward ball
    switch (phase_) {
    case 0: // Initial drive + boost toward ball
        input.throttle = 1.f;
        input.boost = true;
        input.steer = std::clamp(cross_z * 3.f, -1.f, 1.f);

        // For diagonal positions, start speed flip earlier
        if (pos_ == KickoffPosition::DiagonalLeft || pos_ == KickoffPosition::DiagonalRight) {
            if (phase_timer_ > 0.3f) {
                phase_ = 1;
                phase_timer_ = 0.f;
            }
        }
        // Off-center: slight delay
        else if (pos_ == KickoffPosition::OffCenterLeft || pos_ == KickoffPosition::OffCenterRight) {
            if (phase_timer_ > 0.6f) {
                phase_ = 1;
                phase_timer_ = 0.f;
            }
        }
        // Far back: drive longer before flip
        else {
            if (phase_timer_ > 1.0f) {
                phase_ = 1;
                phase_timer_ = 0.f;
            }
        }
        break;

    case 1: // Jump for speed flip
        input.jump = true;
        input.boost = true;
        input.throttle = 1.f;
        if (phase_timer_ > 0.08f) {
            phase_ = 2;
            phase_timer_ = 0.f;
        }
        break;

    case 2: // Release jump
        input.jump = false;
        input.boost = true;
        phase_ = 3;
        phase_timer_ = 0.f;
        break;

    case 3: { // Diagonal dodge toward ball
        float side = (cross_z > 0) ? 1.f : -1.f;
        input.jump = true;
        input.pitch = -1.f;
        input.yaw = side * 0.8f;
        input.boost = true;
        phase_ = 4;
        phase_timer_ = 0.f;
        break;
    }

    case 4: // Flip cancel
        input.pitch = 1.f;
        input.boost = true;
        input.throttle = 1.f;
        if (phase_timer_ > 0.4f) {
            phase_ = 5;
            phase_timer_ = 0.f;
        }
        break;

    case 5: // Drive into ball
        input.throttle = 1.f;
        input.boost = true;
        input.steer = std::clamp(cross_z * 3.f, -1.f, 1.f);

        if (car.on_ground && dist < 200.f) {
            // Dodge into ball for extra power
            input.jump = true;
            input.pitch = -1.f;
            phase_ = 6;
            phase_timer_ = 0.f;
        }

        if (elapsed_ > 5.f) state_ = MechanicState::Failed;
        break;

    case 6: // Post-kickoff
        input.throttle = 1.f;
        if (phase_timer_ > 0.3f) state_ = MechanicState::Finished;
        break;
    }

    return input;
}

} // namespace kumori

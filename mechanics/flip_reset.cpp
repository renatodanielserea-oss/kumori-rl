#include "mechanics/flip_reset.h"
#include <cmath>
#include <algorithm>

namespace kumori {

FlipReset::FlipReset(const Vec3& shot_target)
    : shot_target_(shot_target) {}

ControllerInput FlipReset::step(const GameState& state, float dt) {
    elapsed_ += dt;
    phase_timer_ += dt;
    ControllerInput input;
    const auto& car = state.local_car;
    const auto& ball = state.ball;

    Vec3 to_ball = ball.position - car.position;
    float ball_dist = to_ball.length();

    switch (phase_) {
    case 0: { // Aerial toward the underside of ball
        // Target point: below the ball
        Vec3 approach_point = ball.position - Vec3{0, 0, rl::BALL_RADIUS + 20.f};
        Vec3 to_approach = approach_point - car.position;
        Vec3 needed_dir = to_approach.normalized();

        Vec3 local = car.orientation.dot(needed_dir);
        input.pitch = std::clamp(-local.z * 4.f, -1.f, 1.f);
        input.yaw   = std::clamp(local.y * 4.f, -1.f, 1.f);

        float alignment = car.forward().dot(needed_dir);
        input.boost = alignment > 0.5f && car.boost > 0.f;
        input.throttle = 1.f;

        if (ball_dist < 400.f) {
            phase_ = 1;
            phase_timer_ = 0.f;
        }
        if (elapsed_ > 4.f) {
            state_ = MechanicState::Failed;
        }
        break;
    }

    case 1: { // Orient car so wheels face the ball (flip car upside down relative to ball)
        Vec3 ball_dir = to_ball.normalized();
        // We want our car's "up" vector to point TOWARD the ball (wheels touching ball)
        // So we need car's -up direction = ball_dir, meaning car up = -ball_dir
        Vec3 desired_up = -ball_dir;

        Vec3 local_up = car.orientation.dot(desired_up);
        // Pitch/roll to get our roof toward the ball
        input.pitch = std::clamp(-local_up.z * 5.f, -1.f, 1.f);
        input.roll  = std::clamp(local_up.y * 5.f, -1.f, 1.f);

        // Gently drift toward ball
        Vec3 local_ball = car.orientation.dot(ball_dir);
        input.yaw = std::clamp(local_ball.y * 2.f, -1.f, 1.f);

        // Light boost to close distance
        input.boost = ball_dist > 200.f && car.boost > 5.f;

        // Check if we got the flip reset (car has_flip becomes true while airborne)
        if (car.has_flip && !car.on_ground) {
            got_reset_ = true;
            phase_ = 2;
            phase_timer_ = 0.f;
        }

        // Also transition if very close (the game state might update next tick)
        if (ball_dist < rl::BALL_RADIUS + 50.f) {
            phase_ = 2;
            phase_timer_ = 0.f;
        }

        if (phase_timer_ > 2.f) {
            state_ = MechanicState::Failed;
        }
        break;
    }

    case 2: { // We have the flip reset — now aim and dodge toward target
        // Wait a brief moment to stabilize
        if (phase_timer_ < 0.1f) {
            // Orient toward target
            Vec3 to_target = (shot_target_ - car.position).normalized();
            Vec3 local = car.orientation.dot(to_target);
            input.pitch = std::clamp(-local.z * 5.f, -1.f, 1.f);
            input.yaw   = std::clamp(local.y * 5.f, -1.f, 1.f);
            input.boost = car.forward().dot(to_target) > 0.5f;
            break;
        }

        // Dodge toward shot target
        Vec3 dodge_dir = (shot_target_ - ball.position).flat().normalized();
        Vec3 local_dodge = car.orientation.dot(dodge_dir);

        input.jump = true;
        input.pitch = std::clamp(-local_dodge.z, -1.f, 1.f);
        input.yaw   = std::clamp(local_dodge.y, -1.f, 1.f);

        phase_ = 3;
        phase_timer_ = 0.f;
        break;
    }

    case 3: // Follow through after dodge
        input.boost = car.boost > 0.f;
        input.throttle = 1.f;
        if (phase_timer_ > 0.5f) {
            state_ = MechanicState::Finished;
        }
        break;
    }

    return input;
}

} // namespace kumori

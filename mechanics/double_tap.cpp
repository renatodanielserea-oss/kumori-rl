#include "mechanics/double_tap.h"
#include "core/physics.h"
#include <cmath>
#include <algorithm>

namespace kumori {

DoubleTap::DoubleTap(const Vec3& target_goal)
    : target_goal_(target_goal) {}

ControllerInput DoubleTap::step(const GameState& state, float dt) {
    elapsed_ += dt;
    phase_timer_ += dt;
    ControllerInput input;
    const auto& car = state.local_car;
    const auto& ball = state.ball;

    switch (phase_) {
    case 0: { // First touch: hit ball toward backboard above goal
        // Target: backboard (opponent's back wall) at a height above the goal
        Vec3 backboard_target = {
            ball.position.x * 0.3f, // slight angle
            target_goal_.y,          // opponent's wall
            rl::GOAL_HEIGHT + 300.f  // above goal so it bounces down
        };

        // Direction to hit ball
        Vec3 hit_dir = (backboard_target - ball.position).normalized();
        // Approach from behind the ball relative to hit direction
        Vec3 approach = ball.position - hit_dir * 200.f;

        Vec3 to_approach = (approach - car.position).normalized();
        Vec3 local = car.orientation.dot(to_approach);

        if (car.on_ground) {
            // Ground approach
            Vec3 car_fwd = car.forward().flat().normalized();
            Vec3 to_ball = (ball.position - car.position).flat().normalized();
            float cross_z = car_fwd.x * to_ball.y - car_fwd.y * to_ball.x;
            input.steer = std::clamp(cross_z * 3.f, -1.f, 1.f);
            input.throttle = 1.f;
            input.boost = car.boost > 20.f;
        } else {
            // Aerial approach
            input.pitch = std::clamp(-local.z * 4.f, -1.f, 1.f);
            input.yaw   = std::clamp(local.y * 4.f, -1.f, 1.f);
            input.boost = car.forward().dot(to_approach) > 0.5f;
        }

        // Check if we hit the ball (ball moving toward backboard)
        float ball_to_wall = target_goal_.y - ball.position.y;
        bool ball_going_to_wall = (ball_to_wall > 0) == (ball.velocity.y > 0);
        if (ball_going_to_wall && ball.velocity.length() > 1000.f &&
            car.position.dist(ball.position) < 300.f) {
            first_touch_done_ = true;

            // Predict where ball bounces off backboard
            auto prediction = PhysicsSim::predict_ball(ball, 3.f);
            for (auto& slice : prediction) {
                // Find where ball is near the backboard and coming back
                float to_wall = target_goal_.y - slice.position.y;
                bool coming_back = (to_wall > 0) != (slice.velocity.y > 0);
                if (coming_back && std::abs(to_wall) < 500.f) {
                    predicted_bounce_ = slice.position;
                    break;
                }
            }

            phase_ = 1;
            phase_timer_ = 0.f;
        }

        if (elapsed_ > 5.f) state_ = MechanicState::Failed;
        break;
    }

    case 1: { // Read the backboard bounce — aerial to predicted position
        // Update prediction each tick for accuracy
        auto prediction = PhysicsSim::predict_ball(ball, 2.f);

        // Find reachable intercept point near the goal
        for (auto& slice : prediction) {
            if (slice.position.z > 200.f && slice.position.z < rl::GOAL_HEIGHT + 500.f) {
                float arrive_time = PhysicsSim::aerial_time(car, slice.position);
                if (arrive_time <= slice.time + 0.1f) {
                    predicted_bounce_ = slice.position;
                    break;
                }
            }
        }

        Vec3 to_target = (predicted_bounce_ - car.position).normalized();
        Vec3 local = car.orientation.dot(to_target);

        input.pitch = std::clamp(-local.z * 5.f, -1.f, 1.f);
        input.yaw   = std::clamp(local.y * 5.f, -1.f, 1.f);
        input.roll  = std::clamp(-local.y * 2.f, -1.f, 1.f);

        float alignment = car.forward().dot(to_target);
        input.boost = alignment > 0.5f && car.boost > 0.f;
        input.throttle = 1.f;

        // Jump if on ground
        if (car.on_ground) {
            input.jump = true;
        }

        // When close, dodge into ball toward goal
        float ball_dist = car.position.dist(ball.position);
        if (ball_dist < 250.f) {
            phase_ = 2;
            phase_timer_ = 0.f;
        }

        if (phase_timer_ > 4.f) state_ = MechanicState::Failed;
        break;
    }

    case 2: { // Second touch: dodge toward goal
        Vec3 goal_dir = (target_goal_ - ball.position).normalized();
        Vec3 local = car.orientation.dot(goal_dir);

        if (car.has_flip) {
            input.jump = true;
            input.pitch = std::clamp(-local.z, -1.f, 1.f);
            input.yaw   = std::clamp(local.y, -1.f, 1.f);
        } else {
            input.boost = car.boost > 0.f;
        }

        if (phase_timer_ > 0.5f) state_ = MechanicState::Finished;
        break;
    }
    }

    return input;
}

} // namespace kumori

#include "mechanics/dribble.h"
#include <cmath>
#include <algorithm>

namespace kumori {

Dribble::Dribble(const Vec3& target)
    : target_(target) {}

bool Dribble::ball_on_car(const GameState& state) const {
    const auto& car = state.local_car;
    const auto& ball = state.ball;

    Vec3 diff = ball.position - car.position;
    // Ball should be roughly on top of car
    return diff.z > 80.f && diff.z < 250.f && diff.flat().length() < 120.f;
}

ControllerInput Dribble::step(const GameState& state, float dt) {
    elapsed_ += dt;
    ControllerInput input;
    const auto& car = state.local_car;
    const auto& ball = state.ball;

    if (!ball_on_car(state)) {
        lost_ball_timer_ += dt;
        if (lost_ball_timer_ > 0.5f) {
            state_ = MechanicState::Failed;
            return input;
        }
    } else {
        lost_ball_timer_ = 0.f;
    }

    // The core of dribbling: match ball position on the car
    // We want the ball centered on the car's roof, slightly forward

    Vec3 car_fwd = car.forward().flat().normalized();

    // Ideal ball position: centered on car, slightly forward
    Vec3 ideal_ball_offset = car_fwd * 15.f; // slightly forward for control
    Vec3 ideal_ball_pos = car.position + Vec3{0, 0, 130.f} + ideal_ball_offset;

    // Ball offset from ideal position
    Vec3 ball_offset = ball.position.flat() - ideal_ball_pos.flat();

    // Direction we want to push the ball (toward target)
    Vec3 to_target = (target_ - ball.position).flat().normalized();

    // Steer: combine correction (keep ball centered) with direction (push toward target)
    Vec3 desired_direction = to_target * 0.6f + (-ball_offset.normalized()) * 0.4f;
    desired_direction = desired_direction.normalized();

    float dot = car_fwd.dot(desired_direction);
    float cross_z = car_fwd.x * desired_direction.y - car_fwd.y * desired_direction.x;

    input.steer = std::clamp(cross_z * 4.f, -1.f, 1.f);

    // Speed matching: match ball speed with slight corrections
    float ball_speed = ball.velocity.flat().length();
    float car_speed = car.velocity.flat().length();
    float ball_offset_len = ball_offset.length();

    // If ball is drifting forward, slow down. If backward, speed up.
    float forward_offset = ball_offset.dot(car_fwd);
    float speed_correction = -forward_offset * 3.f; // P controller

    float desired_speed = ball_speed + speed_correction;

    if (car_speed < desired_speed - 50.f) {
        input.throttle = 1.f;
        // Only boost if ball is well-centered and we need significant speed
        if (ball_offset_len < 40.f && desired_speed - car_speed > 200.f) {
            input.boost = car.boost > 10.f;
        }
    } else if (car_speed > desired_speed + 50.f) {
        input.throttle = -0.3f; // gentle brake
    } else {
        input.throttle = 0.5f; // maintain
    }

    return input;
}

} // namespace kumori

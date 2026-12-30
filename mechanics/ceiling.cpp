#include "mechanics/ceiling.h"
#include <cmath>
#include <algorithm>

namespace kumori {

CeilingShot::CeilingShot(const Vec3& shot_target)
    : shot_target_(shot_target) {}

ControllerInput CeilingShot::step(const GameState& state, float dt) {
    elapsed_ += dt;
    phase_timer_ += dt;
    ControllerInput input;
    const auto& car = state.local_car;
    const auto& ball = state.ball;

    switch (phase_) {
    case 0: { // Drive up the nearest wall toward ball's Y position
        // Determine which wall to use (left or right relative to ball)
        float wall_x = (ball.position.x > 0) ? rl::FIELD_HALF_X : -rl::FIELD_HALF_X;
        Vec3 wall_target = {wall_x, ball.position.y * 0.5f, 500.f};

        Vec3 to_wall = (wall_target - car.position).flat();
        Vec3 car_fwd = car.forward().flat().normalized();
        float cross_z = car_fwd.x * to_wall.normalized().y - car_fwd.y * to_wall.normalized().x;

        input.steer = std::clamp(cross_z * 3.f, -1.f, 1.f);
        input.throttle = 1.f;
        input.boost = car.boost > 20.f;

        // Transition when on wall (high Z, touching surface)
        if (car.position.z > 300.f && car.on_ground) {
            phase_ = 1;
            phase_timer_ = 0.f;
        }
        if (elapsed_ > 5.f) state_ = MechanicState::Failed;
        break;
    }

    case 1: { // Drive up wall toward ceiling
        // Steer toward the ball's Y-position while climbing
        Vec3 car_fwd = car.forward();
        input.throttle = 1.f;
        input.boost = car.boost > 15.f;

        // Once near ceiling height, transition
        if (car.position.z > rl::CEILING_Z - 200.f) {
            phase_ = 2;
            phase_timer_ = 0.f;
        }
        // Fell off wall
        if (!car.on_ground && car.position.z < rl::CEILING_Z - 400.f) {
            phase_ = 3;
            phase_timer_ = 0.f;
        }
        if (phase_timer_ > 4.f) state_ = MechanicState::Failed;
        break;
    }

    case 2: { // On ceiling — drive toward position above ball, then drop
        input.throttle = 1.f;

        // Drive toward a spot above the ball
        Vec3 above_ball = {ball.position.x, ball.position.y, rl::CEILING_Z};
        Vec3 to_ball_flat = (above_ball - car.position);
        float dist = to_ball_flat.length();

        if (dist < 500.f || phase_timer_ > 2.f) {
            // Drop off ceiling by jumping or just driving off
            phase_ = 3;
            phase_timer_ = 0.f;
        }
        break;
    }

    case 3: { // Falling from ceiling — we still have our flip
        // Orient toward ball
        Vec3 to_ball = (ball.position - car.position).normalized();
        Vec3 local = car.orientation.dot(to_ball);

        input.pitch = std::clamp(-local.z * 4.f, -1.f, 1.f);
        input.yaw   = std::clamp(local.y * 4.f, -1.f, 1.f);

        float alignment = car.forward().dot(to_ball);
        input.boost = alignment > 0.5f && car.boost > 0.f;

        // When close to ball, dodge into it
        float ball_dist = car.position.dist(ball.position);
        if (ball_dist < 300.f && alignment > 0.6f) {
            phase_ = 4;
            phase_timer_ = 0.f;
        }

        if (car.on_ground) state_ = MechanicState::Failed;
        if (phase_timer_ > 3.f) state_ = MechanicState::Failed;
        break;
    }

    case 4: { // Dodge into ball toward shot target
        Vec3 shot_dir = (shot_target_ - ball.position).normalized();
        Vec3 local = car.orientation.dot(shot_dir);

        input.jump = true;
        input.pitch = std::clamp(-local.z, -1.f, 1.f);
        input.yaw   = std::clamp(local.y, -1.f, 1.f);

        if (phase_timer_ > 0.5f) {
            state_ = MechanicState::Finished;
        }
        break;
    }
    }

    return input;
}

} // namespace kumori

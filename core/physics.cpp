#include "core/physics.h"
#include <cmath>
#include <algorithm>

namespace kumori {

BallPrediction PhysicsSim::predict_ball(const BallState& ball, float duration, float dt) {
    BallPrediction prediction;
    prediction.reserve(static_cast<size_t>(duration / dt) + 1);

    BallState current = ball;
    float t = 0.f;

    while (t <= duration) {
        prediction.push_back({current.position, current.velocity, t});
        current = step_ball(current, dt);
        t += dt;
    }

    return prediction;
}

BallState PhysicsSim::step_ball(const BallState& ball, float dt) {
    BallState next = ball;

    // Apply gravity
    next.velocity.z += rl::GRAVITY * dt;

    // Apply drag
    next.velocity *= (1.f - rl::BALL_DRAG * dt);

    // Integrate position
    next.position += next.velocity * dt;

    // Speed cap
    float speed = next.velocity.length();
    if (speed > rl::BALL_MAX_SPEED) {
        next.velocity = next.velocity.normalized() * rl::BALL_MAX_SPEED;
    }

    // Bounce off surfaces
    apply_floor_ceiling_bounce(next);
    apply_wall_bounce(next);

    return next;
}

void PhysicsSim::apply_floor_ceiling_bounce(BallState& ball) {
    // Floor
    if (ball.position.z - ball.radius < 0.f) {
        ball.position.z = ball.radius;
        ball.velocity.z = std::abs(ball.velocity.z) * rl::BALL_RESTITUTION;
        ball.velocity.x *= 0.98f; // slight friction
        ball.velocity.y *= 0.98f;
    }
    // Ceiling
    if (ball.position.z + ball.radius > rl::CEILING_Z) {
        ball.position.z = rl::CEILING_Z - ball.radius;
        ball.velocity.z = -std::abs(ball.velocity.z) * rl::BALL_RESTITUTION;
    }
}

void PhysicsSim::apply_wall_bounce(BallState& ball) {
    // Side walls (X axis)
    if (ball.position.x + ball.radius > rl::FIELD_HALF_X) {
        // Check if in goal area
        bool in_goal_y = std::abs(ball.position.y) > rl::FIELD_HALF_Y - 20.f;
        if (!in_goal_y || std::abs(ball.position.x) > rl::GOAL_HALF_WIDTH) {
            ball.position.x = rl::FIELD_HALF_X - ball.radius;
            ball.velocity.x = -std::abs(ball.velocity.x) * rl::BALL_RESTITUTION;
        }
    }
    if (ball.position.x - ball.radius < -rl::FIELD_HALF_X) {
        bool in_goal_y = std::abs(ball.position.y) > rl::FIELD_HALF_Y - 20.f;
        if (!in_goal_y || std::abs(ball.position.x) > rl::GOAL_HALF_WIDTH) {
            ball.position.x = -rl::FIELD_HALF_X + ball.radius;
            ball.velocity.x = std::abs(ball.velocity.x) * rl::BALL_RESTITUTION;
        }
    }

    // Back walls (Y axis) — with goal openings
    float goal_x_check = rl::GOAL_HALF_WIDTH;
    float goal_z_check = rl::GOAL_HEIGHT;

    for (int sign : {-1, 1}) {
        float wall_y = sign * rl::FIELD_HALF_Y;
        bool past_wall = (sign > 0) ? (ball.position.y + ball.radius > wall_y)
                                    : (ball.position.y - ball.radius < wall_y);
        if (!past_wall) continue;

        bool in_goal = (std::abs(ball.position.x) < goal_x_check) &&
                       (ball.position.z < goal_z_check);

        if (!in_goal) {
            ball.position.y = wall_y - sign * ball.radius;
            ball.velocity.y = -ball.velocity.y * rl::BALL_RESTITUTION;
        }
    }
}

void PhysicsSim::apply_goal_check(BallState& ball) {
    // Ball fully inside goal — handled by game, we just track position
}

float PhysicsSim::estimate_arrival_time(const CarState& car, const Vec3& target, bool use_boost) {
    float dist = car.position.dist(target);
    float current_speed = car.speed();

    // Rough estimate: account for acceleration up to max speed
    float accel = use_boost ? (rl::CAR_THROTTLE_ACCEL + rl::CAR_BOOST_ACCEL)
                            : rl::CAR_THROTTLE_ACCEL;

    if (current_speed >= rl::CAR_MAX_SPEED) {
        return dist / rl::CAR_MAX_SPEED;
    }

    // Time to reach max speed
    float time_to_max = (rl::CAR_MAX_SPEED - current_speed) / accel;
    float dist_during_accel = current_speed * time_to_max + 0.5f * accel * time_to_max * time_to_max;

    if (dist_during_accel >= dist) {
        // We reach target before hitting max speed: d = v0*t + 0.5*a*t^2
        float discriminant = current_speed * current_speed + 2.f * accel * dist;
        return (-current_speed + std::sqrt(discriminant)) / accel;
    }

    float remaining = dist - dist_during_accel;
    return time_to_max + remaining / rl::CAR_MAX_SPEED;
}

PredictionSlice PhysicsSim::find_intercept(const CarState& car, const BallPrediction& prediction, bool use_boost) {
    for (auto& slice : prediction) {
        // Only intercept at reachable heights (ground or aerial)
        float arrival = estimate_arrival_time(car, slice.position, use_boost);

        // Can we reach this position in time?
        if (arrival <= slice.time + 0.05f) {
            return slice;
        }
    }

    // Can't intercept — return last slice
    return prediction.back();
}

float PhysicsSim::aerial_time(const CarState& car, const Vec3& target) {
    Vec3 diff = target - car.position;
    float height = diff.z;
    float horizontal = diff.flat().length();

    // Rough aerial time: boost upward + horizontal travel
    // vertical: z = v0*t + 0.5*(boost - gravity)*t^2
    float net_accel = rl::CAR_BOOST_ACCEL + rl::GRAVITY; // boost up minus gravity
    if (net_accel <= 0.f) return 1e9f;

    float t_vertical = std::sqrt(2.f * std::max(0.f, height) / net_accel);
    float t_horizontal = horizontal / rl::CAR_MAX_SPEED;

    return std::max(t_vertical, t_horizontal);
}

bool PhysicsSim::in_field(const Vec3& pos) {
    return std::abs(pos.x) < rl::FIELD_HALF_X &&
           std::abs(pos.y) < rl::FIELD_HALF_Y &&
           pos.z >= 0.f && pos.z < rl::FIELD_HEIGHT;
}

Vec3 PhysicsSim::reflect(const Vec3& vel, const Vec3& normal, float restitution) {
    return vel - normal * (1.f + restitution) * vel.dot(normal);
}

Vec3 PhysicsSim::surface_normal(const Vec3& pos) {
    // Determine closest surface and return its normal
    float dx_pos = rl::FIELD_HALF_X - pos.x;
    float dx_neg = pos.x + rl::FIELD_HALF_X;
    float dy_pos = rl::FIELD_HALF_Y - pos.y;
    float dy_neg = pos.y + rl::FIELD_HALF_Y;
    float dz_floor = pos.z;
    float dz_ceil = rl::CEILING_Z - pos.z;

    float min_d = std::min({dx_pos, dx_neg, dy_pos, dy_neg, dz_floor, dz_ceil});

    if (min_d == dz_floor) return Vec3::up();
    if (min_d == dz_ceil)  return {0, 0, -1};
    if (min_d == dx_pos)   return {-1, 0, 0};
    if (min_d == dx_neg)   return {1, 0, 0};
    if (min_d == dy_pos)   return {0, -1, 0};
    return {0, 1, 0};
}

float PhysicsSim::throttle_accel(float speed) {
    // RL throttle acceleration curve (approximate piecewise)
    speed = std::abs(speed);
    if (speed < 1400.f) return 1600.f;
    if (speed < 1410.f) return 160.f;
    return 0.f; // at max non-boost speed
}

} // namespace kumori

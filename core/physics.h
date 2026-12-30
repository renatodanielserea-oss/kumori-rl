#pragma once
#include "core/game_state.h"
#include <vector>

namespace kumori {

struct PredictionSlice {
    Vec3 position;
    Vec3 velocity;
    float time;
};

using BallPrediction = std::vector<PredictionSlice>;

class PhysicsSim {
public:
    // Predict ball trajectory for the given duration at tick_dt resolution
    static BallPrediction predict_ball(const BallState& ball, float duration, float dt = rl::TICK_DT);

    // Simulate one tick of ball physics
    static BallState step_ball(const BallState& ball, float dt);

    // Simulate car driving toward a point (simplified, for time-to-reach estimates)
    static float estimate_arrival_time(const CarState& car, const Vec3& target, bool use_boost = true);

    // Find the first ball prediction slice we can reach
    static PredictionSlice find_intercept(const CarState& car, const BallPrediction& prediction, bool use_boost = true);

    // Calculate aerial time to reach a point
    static float aerial_time(const CarState& car, const Vec3& target);

    // Check if a point is inside the field
    static bool in_field(const Vec3& pos);

    // Reflect velocity off a surface normal
    static Vec3 reflect(const Vec3& vel, const Vec3& normal, float restitution = rl::BALL_RESTITUTION);

    // Get surface normal at a field position (walls, floor, ceiling)
    static Vec3 surface_normal(const Vec3& pos);

    // Car throttle acceleration at a given speed
    static float throttle_accel(float speed);

private:
    static void apply_wall_bounce(BallState& ball);
    static void apply_floor_ceiling_bounce(BallState& ball);
    static void apply_goal_check(BallState& ball);
};

} // namespace kumori

#include "humanization/humanizer.h"
#include <cmath>
#include <algorithm>
#include <chrono>

namespace kumori {

Humanizer::Humanizer() {
    auto seed = static_cast<unsigned>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    rng_.seed(seed);
}

Humanizer::Humanizer(const HumanizationConfig& config) : config_(config) {
    auto seed = static_cast<unsigned>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    rng_.seed(seed);
}

ControllerInput Humanizer::humanize(const ControllerInput& raw, const GameState& state, float dt) {
    ControllerInput out = raw;

    // Smooth analog inputs — humans ramp up gradually
    smooth_steer_    = smooth(smooth_steer_,    raw.steer,    config_.steer_smoothing, dt);
    smooth_throttle_ = smooth(smooth_throttle_, raw.throttle, 0.2f, dt);
    smooth_pitch_    = smooth(smooth_pitch_,    raw.pitch,    config_.steer_smoothing, dt);
    smooth_yaw_      = smooth(smooth_yaw_,      raw.yaw,      config_.steer_smoothing, dt);
    smooth_roll_     = smooth(smooth_roll_,     raw.roll,     config_.steer_smoothing, dt);

    out.steer    = smooth_steer_;
    out.throttle = smooth_throttle_;
    out.pitch    = smooth_pitch_;
    out.yaw      = smooth_yaw_;
    out.roll     = smooth_roll_;

    // Add subtle noise to analog inputs
    out.steer    = add_noise(out.steer,    config_.input_noise);
    out.throttle = add_noise(out.throttle, config_.input_noise * 0.5f); // less throttle noise
    out.pitch    = add_noise(out.pitch,    config_.input_noise);
    out.yaw      = add_noise(out.yaw,      config_.input_noise);
    out.roll     = add_noise(out.roll,     config_.input_noise);

    // Occasional unnecessary boost tap (humans sometimes tap boost by habit)
    if (!raw.boost && uniform_(rng_) < config_.boost_waste_chance * dt * 60.f) {
        out.boost = true;
    }

    // Occasional small mistake: wrong input for a frame or two
    if (uniform_(rng_) < config_.mistake_chance * dt * 60.f) {
        // Random small input spike
        int channel = static_cast<int>(uniform_(rng_) * 3.f);
        float spike = noise_dist_(rng_) * 0.15f;
        switch (channel) {
        case 0: out.steer += spike; break;
        case 1: out.pitch += spike; break;
        case 2: out.yaw   += spike; break;
        }
    }

    // Deadzone simulation — real controllers have deadzones
    auto apply_deadzone = [](float v, float dz = 0.05f) -> float {
        if (std::abs(v) < dz) return 0.f;
        return v;
    };
    out.steer    = apply_deadzone(out.steer);
    out.pitch    = apply_deadzone(out.pitch);
    out.yaw      = apply_deadzone(out.yaw);
    out.roll     = apply_deadzone(out.roll);

    out.clamp();
    return out;
}

bool Humanizer::should_toggle_camera(const GameState& state, float dt) {
    camera_timer_ += dt;

    float interval = 1.f / config_.camera_toggle_rate;
    // Add variance
    interval += noise_dist_(rng_) * interval * 0.3f;

    if (camera_timer_ < interval) return false;

    camera_timer_ = 0.f;
    const auto& car = state.local_car;
    const auto& ball = state.ball;

    // Heuristics for when humans toggle cam
    float ball_dist = car.position.dist(ball.position);
    bool going_for_boost = car.boost < 30.f;

    if (ball_cam_) {
        // Switch off ball cam when: going for boost, dribbling, or ball behind us
        if (going_for_boost && ball_dist > 2000.f) {
            ball_cam_ = false;
            return true;
        }
        // Dribbling
        Vec3 diff = ball.position - car.position;
        if (diff.z > 80.f && diff.z < 250.f && diff.flat().length() < 200.f) {
            ball_cam_ = false;
            return true;
        }
    } else {
        // Switch back to ball cam when: near ball, defending, or just finished getting boost
        if (ball_dist < 1500.f || car.boost > 80.f) {
            ball_cam_ = true;
            return true;
        }
    }

    return false;
}

bool Humanizer::reaction_ready(float stimulus_time, float current_time) {
    float reaction = random_reaction_time();
    return (current_time - stimulus_time) >= reaction;
}

float Humanizer::random_reaction_time() {
    float rt = config_.reaction_time_base + noise_dist_(rng_) * config_.reaction_time_var;
    return std::max(0.05f, rt); // at least 50ms
}

bool Humanizer::should_whiff() {
    if (!config_.enable_whiffs) return false;
    return uniform_(rng_) < config_.whiff_chance;
}

float Humanizer::smooth(float current, float target, float rate, float dt) {
    float alpha = 1.f - std::exp(-rate * dt * 60.f);
    return current + (target - current) * alpha;
}

float Humanizer::add_noise(float value, float magnitude) {
    return value + noise_dist_(rng_) * magnitude;
}

} // namespace kumori

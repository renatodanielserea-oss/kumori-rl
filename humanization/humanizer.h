#pragma once
#include "core/input_state.h"
#include "core/game_state.h"
#include <random>

namespace kumori {

struct HumanizationConfig {
    float reaction_time_base  = 0.18f;  // base reaction time (seconds)
    float reaction_time_var   = 0.06f;  // variance in reaction time
    float input_noise         = 0.03f;  // noise added to analog inputs
    float steer_smoothing     = 0.15f;  // how quickly steering changes (lower = smoother)
    float aim_error_base      = 0.02f;  // base aiming imprecision
    float aim_error_pressure  = 0.05f;  // extra error under pressure
    float boost_waste_chance  = 0.03f;  // chance of tapping boost unnecessarily
    float mistake_chance      = 0.005f; // chance of a small mistake per tick
    float camera_toggle_rate  = 0.4f;   // average toggles per second
    bool  enable_whiffs       = true;   // occasionally whiff non-critical touches
    float whiff_chance        = 0.008f; // chance per touch opportunity
};

class Humanizer {
public:
    Humanizer();
    explicit Humanizer(const HumanizationConfig& config);

    // Apply humanization to raw bot input
    ControllerInput humanize(const ControllerInput& raw, const GameState& state, float dt);

    // Should we toggle ball cam this tick?
    bool should_toggle_camera(const GameState& state, float dt);

    // Simulate reaction delay — returns true if enough time has passed since stimulus
    bool reaction_ready(float stimulus_time, float current_time);

    // Get a random reaction time
    float random_reaction_time();

    // Should we intentionally whiff this touch?
    bool should_whiff();

    void set_config(const HumanizationConfig& config) { config_ = config; }

private:
    HumanizationConfig config_;
    std::mt19937 rng_;
    std::normal_distribution<float> noise_dist_{0.f, 1.f};
    std::uniform_real_distribution<float> uniform_{0.f, 1.f};

    // Smoothed inputs (for gradual changes)
    float smooth_steer_ = 0.f;
    float smooth_throttle_ = 0.f;
    float smooth_pitch_ = 0.f;
    float smooth_yaw_ = 0.f;
    float smooth_roll_ = 0.f;

    // Camera state
    float camera_timer_ = 0.f;
    bool ball_cam_ = true;

    // Apply input smoothing (humans don't snap to exact values)
    float smooth(float current, float target, float rate, float dt);

    // Add gaussian noise to a value
    float add_noise(float value, float magnitude);
};

} // namespace kumori

#pragma once
#include "config/settings.h"
#include <random>
#include <chrono>

namespace kumori::wz {

class Humanizer {
public:
    Humanizer();

    void process_aim(float raw_dx, float raw_dy, float smooth,
                     float& out_dx, float& out_dy);

    float reaction_delay();
    bool should_flick() const;

private:
    std::mt19937 rng_;
    std::normal_distribution<float> noise_dist_{0.f, 1.f};
    std::uniform_real_distribution<float> chance_dist_{0.f, 1.f};

    HumanizationSettings cfg_;

    // Bezier smoothing state
    float bezier_t_ = 0.f;
    float prev_dx_ = 0.f;
    float prev_dy_ = 0.f;

    float bezier_ease(float t, float power);
    void add_noise(float& dx, float& dy, float magnitude);
    void add_overshoot(float& dx, float& dy, float target_dx, float target_dy);
    void micro_correct(float& dx, float& dy, float dist);
};

} // namespace kumori::wz

#include "humanization/humanizer.h"
#include <cmath>
#include <algorithm>

namespace kumori::wz {

Humanizer::Humanizer() {
    auto seed = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    rng_.seed(static_cast<unsigned>(seed));
}

void Humanizer::process_aim(float raw_dx, float raw_dy, float smooth,
                            float& out_dx, float& out_dy) {
    float dist = std::sqrt(raw_dx * raw_dx + raw_dy * raw_dy);
    if (dist < 0.5f) {
        out_dx = 0.f;
        out_dy = 0.f;
        bezier_t_ = 0.f;
        return;
    }

    // Base smoothing division
    float dx = raw_dx / smooth;
    float dy = raw_dy / smooth;

    // Bezier easing — accelerate then decelerate
    bezier_t_ = std::clamp(bezier_t_ + 0.016f, 0.f, 1.f);
    float ease = bezier_ease(bezier_t_, cfg_.smooth_curve);
    dx *= ease;
    dy *= ease;

    // Add human-like noise
    add_noise(dx, dy, cfg_.aim_noise);

    // Micro-corrections when close to target
    if (dist < cfg_.micro_adjust_range && cfg_.micro_adjustments) {
        micro_correct(dx, dy, dist);
    }

    // Occasional overshoot
    if (chance_dist_(rng_) < cfg_.overshoot_chance && dist > 20.f) {
        add_overshoot(dx, dy, raw_dx, raw_dy);
    }

    // Velocity smoothing with previous frame
    dx = prev_dx_ * 0.3f + dx * 0.7f;
    dy = prev_dy_ * 0.3f + dy * 0.7f;
    prev_dx_ = dx;
    prev_dy_ = dy;

    out_dx = dx;
    out_dy = dy;
}

float Humanizer::reaction_delay() {
    float base = cfg_.reaction_time;
    float var = cfg_.reaction_variance;
    return base + noise_dist_(rng_) * var;
}

bool Humanizer::should_flick() const {
    return false; // Flicking is suspicious in Warzone — keep it off
}

float Humanizer::bezier_ease(float t, float power) {
    // Ease-in-out curve
    if (t < 0.5f) {
        return std::pow(2.f * t, power) * 0.5f;
    }
    return 1.f - std::pow(2.f * (1.f - t), power) * 0.5f;
}

void Humanizer::add_noise(float& dx, float& dy, float magnitude) {
    dx += noise_dist_(rng_) * magnitude;
    dy += noise_dist_(rng_) * magnitude;
}

void Humanizer::add_overshoot(float& dx, float& dy,
                               float target_dx, float target_dy) {
    float dist = std::sqrt(target_dx * target_dx + target_dy * target_dy);
    if (dist < 1.f) return;

    float nx = target_dx / dist;
    float ny = target_dy / dist;
    float amount = cfg_.overshoot_amount * noise_dist_(rng_);

    dx += nx * amount;
    dy += ny * amount;
}

void Humanizer::micro_correct(float& dx, float& dy, float dist) {
    // Smaller movements as we approach target — simulates human fine motor control
    float scale = dist / cfg_.micro_adjust_range;
    scale = std::clamp(scale, 0.2f, 1.f);
    dx *= scale;
    dy *= scale;

    // Tiny random jitter at close range
    dx += noise_dist_(rng_) * 0.1f;
    dy += noise_dist_(rng_) * 0.1f;
}

} // namespace kumori::wz

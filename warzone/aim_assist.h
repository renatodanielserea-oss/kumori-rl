#pragma once
#include "warzone/structs.h"
#include "warzone/reader.h"
#include <vector>
#include <chrono>
#include <random>

namespace warzone {

class AimAssist {
public:
    AimAssist();
    ~AimAssist() = default;

    void set_config(const AimAssistConfig& cfg) { config_ = cfg; }
    const AimAssistConfig& config() const { return config_; }

    // Main tick — returns the mouse delta to apply this frame
    // dx/dy are raw mouse movement values to send via SendInput
    bool tick(GameReader& reader, float dt, int& dx, int& dy);

    void toggle() { config_.enabled = !config_.enabled; }
    bool is_enabled() const { return config_.enabled; }

    const AimTarget& current_target() const { return current_target_; }
    bool has_target() const { return current_target_.index >= 0; }

    // Sticky aim: returns a multiplier (0-1) to slow mouse sensitivity
    // Apply this to raw mouse input externally if using a mouse hook
    float sticky_multiplier() const { return sticky_mult_; }

private:
    AimAssistConfig config_;
    AimTarget current_target_;
    std::mt19937 rng_;

    // Tracking state
    int    tracked_index_    = -1;
    float  track_time_       = 0.f;      // how long we've tracked this target
    float  reaction_timer_   = 0.f;      // delay before starting to correct
    Vec2   velocity_         = {};        // current aim correction velocity (degrees/sec)
    float  correction_pct_   = 0.f;      // 0-1 ramp of current correction (for acceleration)
    float  sticky_mult_      = 1.f;

    // Jitter state
    float  jitter_timer_     = 0.f;
    Vec2   jitter_offset_    = {};

    // Overshoot state
    bool   overshooting_     = false;
    Vec2   overshoot_target_ = {};
    float  overshoot_timer_  = 0.f;

    // Target selection
    AimTarget select_target(const Vec3& view_origin, const Vec2& view_angles,
                            const std::vector<Player>& players, int local_team,
                            GameReader& reader);

    // Predict target position for moving targets
    Vec3 predict_position(const Vec3& pos, const Vec3& vel, float flight_time);

    // Humanized aim correction math
    Vec2 compute_correction(const Vec2& delta, float dt);

    // Bezier ease curve
    float ease_curve(float t) const;

    // Generate micro-jitter
    Vec2 compute_jitter(float dt);

    // Convert angle delta to mouse pixel delta
    void angle_to_mouse(const Vec2& angle_delta, int& mx, int& my);

    // Random helpers
    float rand_float(float min, float max);
    bool  rand_chance(float probability);
};

} // namespace warzone

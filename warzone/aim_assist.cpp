#include "warzone/aim_assist.h"
#include <cmath>
#include <algorithm>
#include <cstdio>

namespace warzone {

AimAssist::AimAssist()
    : rng_(std::random_device{}()) {}

bool AimAssist::tick(GameReader& reader, float dt, int& dx, int& dy) {
    dx = 0;
    dy = 0;
    sticky_mult_ = 1.f;

    if (!config_.enabled) return false;

#ifdef _WIN32
    if (GetAsyncKeyState(config_.toggle_key) & 1) {
        toggle();
        printf("[wz] aim assist %s\n", config_.enabled ? "ON" : "OFF");
        if (!config_.enabled) return false;
    }
#endif

    // Check activation conditions
    bool active = true;
    if (config_.require_ads && !reader.is_ads()) active = false;
    if (config_.require_firing && !reader.is_firing()) active = false;

    if (!active) {
        // Reset tracking when not active
        tracked_index_ = -1;
        reaction_timer_ = 0.f;
        velocity_ = {};
        correction_pct_ = 0.f;
        return false;
    }

    // Read game state
    Vec3 view_origin;
    Vec2 view_angles;
    if (!reader.read_view_origin(view_origin)) return false;
    if (!reader.read_view_angles(view_angles)) return false;

    std::vector<Player> players;
    int local_team = -1;
    if (!reader.read_players(players, local_team)) return false;

    // Find target
    AimTarget target = select_target(view_origin, view_angles, players, local_team, reader);
    current_target_ = target;

    if (target.index < 0) {
        tracked_index_ = -1;
        reaction_timer_ = 0.f;
        velocity_ = {};
        correction_pct_ = 0.f;
        return false;
    }

    // Target switching — apply reaction delay when switching to a new target
    if (target.index != tracked_index_) {
        tracked_index_ = target.index;
        track_time_ = 0.f;
        reaction_timer_ = config_.reaction_delay + rand_float(-0.02f, 0.02f);
        correction_pct_ = 0.f;
        velocity_ = {};
        overshooting_ = false;
    }

    track_time_ += dt;

    // Wait for reaction delay
    if (reaction_timer_ > 0.f) {
        reaction_timer_ -= dt;
        // Still apply sticky aim during reaction delay
        if (config_.sticky_aim && target.fov_dist < config_.sticky_radius) {
            float t = target.fov_dist / config_.sticky_radius;
            sticky_mult_ = 1.f - config_.sticky_strength * (1.f - t * t);
        }
        return false;
    }

    // ---- Compute aim correction ----

    Vec2 delta = target.delta;

    // Apply sticky aim (slow mouse near target)
    if (config_.sticky_aim && target.fov_dist < config_.sticky_radius) {
        float t = target.fov_dist / config_.sticky_radius;
        sticky_mult_ = 1.f - config_.sticky_strength * (1.f - t * t);
    }

    // Ramp correction percentage (acceleration)
    float target_pct = config_.strength;
    if (correction_pct_ < target_pct) {
        correction_pct_ += config_.acceleration * dt;
        correction_pct_ = std::min(correction_pct_, target_pct);
    }

    // Compute the humanized correction for this frame
    Vec2 correction = compute_correction(delta, dt);

    // Add micro-jitter for humanization
    Vec2 jitter = compute_jitter(dt);
    correction = correction + jitter;

    // Handle overshoot
    if (overshooting_) {
        overshoot_timer_ -= dt;
        if (overshoot_timer_ <= 0.f) {
            overshooting_ = false;
        } else {
            // Add small correction back from overshoot
            Vec2 os_correction = overshoot_target_ * (overshoot_timer_ * 2.f);
            correction = correction + os_correction;
        }
    } else if (delta.length() < 1.f && rand_chance(config_.overshoot_chance * dt * 10.f)) {
        // Trigger overshoot when close to target
        overshooting_ = true;
        overshoot_timer_ = rand_float(0.05f, 0.15f);
        float os_mag = rand_float(0.1f, config_.overshoot_amount);
        overshoot_target_ = delta.normalized() * (-os_mag); // opposite direction
    }

    // Convert angle correction to mouse delta
    angle_to_mouse(correction, dx, dy);

    return dx != 0 || dy != 0;
}

AimTarget AimAssist::select_target(const Vec3& view_origin, const Vec2& view_angles,
                                    const std::vector<Player>& players, int local_team,
                                    GameReader& reader) {
    AimTarget best;
    best.index = -1;
    best.fov_dist = config_.fov;

    for (const auto& player : players) {
        if (!player.valid || !player.alive) continue;
        if (player.team == local_team) continue;

        Vec3 bone_pos;
        if (!reader.read_bone_pos(player.index, config_.target_bone, bone_pos)) {
            bone_pos = player.position;
            switch (player.stance) {
                case Stance::Standing:  bone_pos.z += 60.f; break;
                case Stance::Crouching: bone_pos.z += 40.f; break;
                case Stance::Prone:     bone_pos.z += 10.f; break;
            }
        }

        float distance = view_origin.dist(bone_pos);
        if (distance > config_.max_distance || distance < 0.5f) continue;

        // Lead target if moving
        if (config_.lead_targets && player.velocity.length_sq() > 1.f) {
            float flight_time = distance / config_.bullet_velocity;
            bone_pos = predict_position(bone_pos, player.velocity, flight_time);
        }

        Vec2 target_angles = calc_aim_angles(view_origin, bone_pos);
        Vec2 delta = angle_delta(view_angles, target_angles);
        float fov = delta.length();

        if (fov > config_.fov) continue;

        bool is_better = false;

        switch (config_.priority) {
            case AimAssistConfig::Priority::CrosshairNearest:
                is_better = fov < best.fov_dist;
                break;
            case AimAssistConfig::Priority::Nearest:
                is_better = (best.index < 0) || (distance < best.distance);
                break;
            case AimAssistConfig::Priority::Threatened:
                // Prefer enemies who are aiming closest to us
                is_better = fov < best.fov_dist;
                break;
        }

        // Sticky target — bias toward current tracked target to prevent flickering
        if (player.index == tracked_index_ && fov < config_.fov * 0.8f) {
            is_better = true;
        }

        if (is_better) {
            best.index    = player.index;
            best.point    = bone_pos;
            best.angles   = target_angles;
            best.delta    = delta;
            best.fov_dist = fov;
            best.distance = distance;
        }
    }

    return best;
}

Vec3 AimAssist::predict_position(const Vec3& pos, const Vec3& vel, float flight_time) {
    return pos + vel * flight_time;
}

Vec2 AimAssist::compute_correction(const Vec2& delta, float dt) {
    float delta_mag = delta.length();
    if (delta_mag < 0.01f) return {};

    // Normalized direction
    Vec2 dir = delta.normalized();

    // Ease curve: more correction when far, less when close (smooth deceleration)
    float fov_ratio = std::clamp(delta_mag / config_.fov, 0.f, 1.f);
    float ease = ease_curve(fov_ratio);

    // Speed: scales with distance from target, capped by smoothing
    float speed = delta_mag * (1.f / config_.smoothing) * config_.strength;

    // Apply acceleration ramp
    speed *= correction_pct_ / std::max(config_.strength, 0.01f);

    // Deceleration near target — slow down to prevent oscillation
    if (delta_mag < 2.f) {
        float decel_factor = delta_mag / 2.f;
        decel_factor = decel_factor * decel_factor; // quadratic falloff
        speed *= decel_factor;
    }

    // Velocity smoothing — don't change aim direction instantly
    Vec2 target_vel = dir * speed;
    float blend = std::clamp(config_.deceleration * dt, 0.f, 1.f);
    velocity_.x += (target_vel.x - velocity_.x) * blend;
    velocity_.y += (target_vel.y - velocity_.y) * blend;

    // Final correction this frame
    Vec2 correction;
    correction.x = velocity_.x * dt * 60.f; // normalize to ~60fps equivalent
    correction.y = velocity_.y * dt * 60.f;

    // Clamp: never correct more than the actual delta
    float corr_mag = correction.length();
    if (corr_mag > delta_mag * config_.strength) {
        float scale = (delta_mag * config_.strength) / corr_mag;
        correction = correction * scale;
    }

    return correction;
}

float AimAssist::ease_curve(float t) const {
    // Power curve: ease-in gives more natural feel
    // Higher exponent = more gentle start, sharper end
    return std::pow(t, config_.correction_curve);
}

Vec2 AimAssist::compute_jitter(float dt) {
    if (config_.micro_jitter <= 0.f) return {};

    jitter_timer_ += dt;

    // Update jitter target every 30-80ms
    if (jitter_timer_ > rand_float(0.03f, 0.08f)) {
        jitter_timer_ = 0.f;
        jitter_offset_.x = rand_float(-config_.micro_jitter, config_.micro_jitter);
        jitter_offset_.y = rand_float(-config_.micro_jitter, config_.micro_jitter);
    }

    return jitter_offset_ * dt;
}

void AimAssist::angle_to_mouse(const Vec2& angle_correction, int& mx, int& my) {
    // Convert degrees to mouse counts
    // This depends on the game's sensitivity and DPI settings
    // A typical mapping: ~0.022 degrees per mouse count at 400 DPI, default sens
    // The user should tune MOUSE_SCALE to match their setup
    constexpr float MOUSE_SCALE = 45.f; // mouse counts per degree — tune this

    float raw_x = angle_correction.y * MOUSE_SCALE; // yaw → horizontal
    float raw_y = -angle_correction.x * MOUSE_SCALE; // pitch → vertical (inverted)

    // Sub-pixel accumulation for smooth low-speed corrections
    static float accum_x = 0.f, accum_y = 0.f;
    accum_x += raw_x;
    accum_y += raw_y;

    mx = static_cast<int>(accum_x);
    my = static_cast<int>(accum_y);

    accum_x -= mx;
    accum_y -= my;
}

float AimAssist::rand_float(float min, float max) {
    std::uniform_real_distribution<float> dist(min, max);
    return dist(rng_);
}

bool AimAssist::rand_chance(float probability) {
    return rand_float(0.f, 1.f) < probability;
}

} // namespace warzone

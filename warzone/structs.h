#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace warzone {

struct Vec2 {
    float x = 0.f, y = 0.f;

    Vec2() = default;
    Vec2(float x, float y) : x(x), y(y) {}

    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }

    float length() const { return std::sqrt(x * x + y * y); }

    Vec2 normalized() const {
        float len = length();
        if (len < 1e-6f) return {};
        return {x / len, y / len};
    }
};

struct Vec3 {
    float x = 0.f, y = 0.f, z = 0.f;

    Vec3() = default;
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }

    float length() const { return std::sqrt(x * x + y * y + z * z); }
    float length_sq() const { return x * x + y * y + z * z; }
    float dist(const Vec3& o) const { return (*this - o).length(); }

    Vec3 normalized() const {
        float len = length();
        if (len < 1e-6f) return {};
        float inv = 1.f / len;
        return {x * inv, y * inv, z * inv};
    }

    float dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
};

constexpr float PI      = 3.14159265358979323846f;
constexpr float DEG2RAD = PI / 180.f;
constexpr float RAD2DEG = 180.f / PI;

inline float normalize_angle(float angle) {
    while (angle > 180.f)  angle -= 360.f;
    while (angle < -180.f) angle += 360.f;
    return angle;
}

inline Vec2 calc_aim_angles(const Vec3& from, const Vec3& to) {
    Vec3 delta = to - from;
    float hyp = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    return {
        -std::atan2(delta.z, hyp) * RAD2DEG,
        std::atan2(delta.y, delta.x) * RAD2DEG
    };
}

inline Vec2 angle_delta(const Vec2& from, const Vec2& to) {
    return {
        normalize_angle(to.x - from.x),
        normalize_angle(to.y - from.y)
    };
}

inline float angle_fov(const Vec2& view, const Vec2& target) {
    Vec2 d = angle_delta(view, target);
    return d.length();
}

enum class Stance : int32_t {
    Standing  = 0,
    Crouching = 1,
    Prone     = 2
};

struct Player {
    bool   valid      = false;
    bool   alive      = false;
    int    team       = 0;
    int    index      = 0;
    Vec3   position;
    Vec3   head_pos;
    Vec3   velocity;
    Stance stance     = Stance::Standing;
};

struct AimTarget {
    int    index      = -1;
    Vec3   point;
    Vec2   angles;
    Vec2   delta;        // angle delta from crosshair
    float  fov_dist   = 999.f;
    float  distance   = 0.f;
};

// ---- Aim assist configuration ----

struct AimAssistConfig {
    bool   enabled            = true;

    // Activation: when does the assist kick in
    bool   require_ads        = true;   // only while aiming down sights
    bool   require_firing     = false;  // only while holding fire
    // If both false: always active (not recommended)

    // FOV — targets outside this cone are ignored (degrees)
    float  fov                = 20.f;

    // Strength — how much of the correction to apply (0.0 = off, 1.0 = full lock)
    float  strength           = 0.45f;

    // Smoothing — higher = slower/smoother tracking (1.0 = instant, 20.0 = very slow)
    float  smoothing          = 8.f;

    // Bone targeting
    uint32_t target_bone      = 7;  // head

    // Humanization
    float  reaction_delay     = 0.08f;   // seconds before aim starts tracking a new target
    float  acceleration       = 6.f;     // how fast aim correction ramps up
    float  deceleration       = 12.f;    // how fast it slows near target (overshoot prevention)
    float  micro_jitter       = 0.15f;   // random micro-movement amplitude (degrees)
    float  overshoot_chance   = 0.08f;   // probability of slight overshoot per correction
    float  overshoot_amount   = 0.3f;    // max overshoot in degrees
    float  correction_curve   = 2.2f;    // bezier curve exponent (higher = more ease-in)

    // Sticky aim — slow down crosshair when near a target
    bool   sticky_aim         = true;
    float  sticky_radius      = 4.f;     // degrees — slow zone radius
    float  sticky_strength    = 0.35f;   // how much to slow mouse (0=none, 1=full stop)

    // Target leading — predict position for moving targets
    bool   lead_targets       = true;
    float  bullet_velocity    = 800.f;   // m/s — varies by weapon, placeholder

    // Priority
    enum class Priority {
        CrosshairNearest,
        Nearest,
        Threatened    // closest to aiming at us
    } priority = Priority::CrosshairNearest;

    // Max range (game units)
    float  max_distance       = 500.f;   // Warzone uses meters; most engagements < 200m

    // Toggle key (VK code)
    int    toggle_key         = 0x06;    // VK_XBUTTON2 (mouse5)
};

} // namespace warzone

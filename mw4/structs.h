#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace mw4 {

struct Vec2 {
    float x = 0.f, y = 0.f;

    Vec2() = default;
    Vec2(float x, float y) : x(x), y(y) {}

    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }

    float length() const { return std::sqrt(x * x + y * y); }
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

inline Vec2 angle_to_target(const Vec3& from, const Vec3& to) {
    Vec3 delta = to - from;
    float hyp = std::sqrt(delta.x * delta.x + delta.y * delta.y);

    Vec2 angles;
    angles.x = -std::atan2(delta.z, hyp) * RAD2DEG;              // pitch
    angles.y =  std::atan2(delta.y, delta.x) * RAD2DEG;          // yaw
    return angles;
}

inline float angle_fov(const Vec2& view, const Vec2& target) {
    Vec2 delta;
    delta.x = normalize_angle(target.x - view.x);
    delta.y = normalize_angle(target.y - view.y);
    return delta.length();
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
    Stance stance     = Stance::Standing;
};

struct AimTarget {
    int    index      = -1;
    Vec3   point;
    Vec2   angles;
    float  fov        = 999.f;
    float  distance   = 0.f;
};

struct SilentAimConfig {
    bool   enabled         = true;

    // FOV circle radius (screen degrees) — targets outside this are ignored
    float  fov             = 15.f;

    // Which bone to target
    uint32_t target_bone   = 7; // head

    // Only fire-lock: apply aim correction only while fire button is held
    // If false, viewangles update continuously (more visible, not "silent")
    bool   fire_lock_only  = true;

    // Hotkey to toggle (VK code)
    int    toggle_key      = 0x06; // VK_XBUTTON2 (mouse5)

    // Visibility check — requires reading game's visible flags or trace
    // Set false if you don't have vis check offsets
    bool   require_visible = false;

    // Target priority
    enum class Priority { Nearest, LowestHP, CrosshairNearest } priority = Priority::CrosshairNearest;

    // Max distance (game units) — ignore players beyond this
    float  max_distance    = 10000.f;
};

} // namespace mw4

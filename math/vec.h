#pragma once
#include <cmath>
#include <algorithm>

namespace kumori {

struct Vec3 {
    float x = 0.f, y = 0.f, z = 0.f;

    Vec3() = default;
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(float s) const { float inv = 1.f / s; return {x * inv, y * inv, z * inv}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    Vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }

    float dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    Vec3 cross(const Vec3& o) const {
        return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
    }

    float length() const { return std::sqrt(x * x + y * y + z * z); }
    float length_sq() const { return x * x + y * y + z * z; }
    float length_2d() const { return std::sqrt(x * x + y * y); }

    Vec3 normalized() const {
        float len = length();
        if (len < 1e-6f) return {0, 0, 0};
        return *this / len;
    }

    Vec3 flat() const { return {x, y, 0.f}; }
    float dist(const Vec3& o) const { return (*this - o).length(); }

    Vec3 lerp(const Vec3& to, float t) const {
        return *this + (to - *this) * t;
    }

    Vec3 clamped(float max_len) const {
        float len = length();
        if (len <= max_len) return *this;
        return normalized() * max_len;
    }

    static Vec3 zero() { return {0, 0, 0}; }
    static Vec3 up() { return {0, 0, 1}; }
    static Vec3 forward() { return {0, 1, 0}; }
    static Vec3 right() { return {1, 0, 0}; }
};

inline Vec3 operator*(float s, const Vec3& v) { return v * s; }

struct Rotator {
    float pitch = 0.f, yaw = 0.f, roll = 0.f;
};

struct Mat3 {
    Vec3 forward, right, up;

    static Mat3 from_rotator(const Rotator& r) {
        float cp = std::cos(r.pitch), sp = std::sin(r.pitch);
        float cy = std::cos(r.yaw),   sy = std::sin(r.yaw);
        float cr = std::cos(r.roll),   sr = std::sin(r.roll);

        Mat3 m;
        m.forward = {cp * cy, cp * sy, sp};
        m.right   = {cy * sp * sr - sy * cr, sy * sp * sr + cy * cr, -cp * sr};
        m.up      = {-cy * sp * cr - sy * sr, -sy * sp * cr + cy * sr, cp * cr};
        return m;
    }

    Vec3 dot(const Vec3& v) const {
        return {forward.dot(v), right.dot(v), up.dot(v)};
    }
};

struct Quat {
    float w = 1.f, x = 0.f, y = 0.f, z = 0.f;

    Quat() = default;
    Quat(float w, float x, float y, float z) : w(w), x(x), y(y), z(z) {}

    Vec3 rotate(const Vec3& v) const {
        Vec3 q_vec{x, y, z};
        Vec3 t = 2.f * q_vec.cross(v);
        return v + w * t + q_vec.cross(t);
    }

    Quat conjugate() const { return {w, -x, -y, -z}; }

    Vec3 forward() const { return rotate({1, 0, 0}); }
    Vec3 up() const { return rotate({0, 0, 1}); }
    Vec3 right() const { return rotate({0, 1, 0}); }
};

inline float angle_between(const Vec3& a, const Vec3& b) {
    float d = a.normalized().dot(b.normalized());
    return std::acos(std::clamp(d, -1.f, 1.f));
}

inline float lerp(float a, float b, float t) { return a + (b - a) * t; }

constexpr float PI = 3.14159265358979323846f;
constexpr float DEG2RAD = PI / 180.f;
constexpr float RAD2DEG = 180.f / PI;

} // namespace kumori

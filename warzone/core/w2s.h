#pragma once
#include "core/game_state.h"
#include "math/vec.h"

namespace kumori::wz {

struct ScreenPoint {
    float x = 0.f, y = 0.f;
    bool on_screen = false;
};

inline ScreenPoint world_to_screen(const Vec3& world, const RefDef& rd) {
    Vec3 delta = world - rd.view_origin;

    float dot_forward = delta.dot(rd.view_axis[0]);
    if (dot_forward < 0.1f) return {};

    float dot_right = delta.dot(rd.view_axis[1]);
    float dot_up = delta.dot(rd.view_axis[2]);

    float cx = static_cast<float>(rd.width) / 2.f;
    float cy = static_cast<float>(rd.height) / 2.f;

    float x = cx * (1.f - (dot_right / dot_forward * cx / cx));
    float y = cy * (1.f - (dot_up / dot_forward * cy / cy));

    // Proper projection using refdef
    x = cx + (dot_right / dot_forward) * cx;
    y = cy - (dot_up / dot_forward) * cy;

    bool on_screen = (x >= 0.f && x <= rd.width && y >= 0.f && y <= rd.height);
    return {x, y, on_screen};
}

inline Vec2 get_screen_center(const RefDef& rd) {
    return {static_cast<float>(rd.width) / 2.f,
            static_cast<float>(rd.height) / 2.f};
}

inline float screen_distance(const ScreenPoint& a, const Vec2& center) {
    float dx = a.x - center.x;
    float dy = a.y - center.y;
    return std::sqrt(dx * dx + dy * dy);
}

} // namespace kumori::wz

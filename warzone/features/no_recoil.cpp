#include "features/no_recoil.h"
#include <cmath>
#include <algorithm>

namespace kumori::wz {

void NoRecoil::update(const GameState& state, const NoRecoilSettings& cfg) {
    comp_x_ = 0.f;
    comp_y_ = 0.f;

    if (!cfg.enabled || !state.in_game) {
        reset();
        return;
    }

    // Only compensate while firing (LMB held)
    if (!(GetAsyncKeyState(VK_LBUTTON) & 0x8000)) {
        reset();
        return;
    }

    Vec3 current = state.camera.angles;

    if (!tracking_) {
        last_angles_ = current;
        tracking_ = true;
        stable_frames_ = 0;
        return;
    }

    // Calculate angle delta from recoil
    angle_delta_.x = current.x - last_angles_.x;
    angle_delta_.y = current.y - last_angles_.y;

    // Recoil typically moves the view upward (negative pitch in most engines)
    // Only compensate vertical recoil that looks like weapon kick
    float vertical = angle_delta_.x;
    float horizontal = angle_delta_.y;

    // Filter out intentional mouse movement (large deltas)
    if (std::abs(vertical) > 3.f || std::abs(horizontal) > 3.f) {
        last_angles_ = current;
        stable_frames_ = 0;
        return;
    }

    // Need a few frames of consistent upward kick to confirm recoil
    if (vertical < -0.01f) {
        stable_frames_++;
    } else {
        stable_frames_ = std::max(0, stable_frames_ - 1);
    }

    if (stable_frames_ >= 2) {
        comp_y_ = -vertical * cfg.strength;
        comp_x_ = -horizontal * cfg.strength * 0.5f;
    }

    last_angles_ = current;
}

void NoRecoil::get_compensation(float& dx, float& dy) const {
    dx = comp_x_;
    dy = comp_y_;
}

void NoRecoil::reset() {
    tracking_ = false;
    stable_frames_ = 0;
    angle_delta_ = {};
    comp_x_ = 0.f;
    comp_y_ = 0.f;
}

} // namespace kumori::wz

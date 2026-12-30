#pragma once
#include "core/game_state.h"
#include "config/settings.h"

namespace kumori::wz {

class NoRecoil {
public:
    void update(const GameState& state, const NoRecoilSettings& cfg);
    void get_compensation(float& dx, float& dy) const;
    void reset();

private:
    Vec3 last_angles_ = {};
    Vec3 angle_delta_ = {};
    float comp_x_ = 0.f;
    float comp_y_ = 0.f;
    bool tracking_ = false;
    int stable_frames_ = 0;
};

} // namespace kumori::wz

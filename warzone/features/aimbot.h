#pragma once
#include "core/game_state.h"
#include "config/settings.h"
#include "humanization/humanizer.h"
#include <chrono>

namespace kumori::wz {

class Aimbot {
public:
    void update(const GameState& state, const AimbotSettings& cfg,
                Humanizer& humanizer);
    void get_aim_delta(float& dx, float& dy) const;
    bool has_target() const { return current_target_ >= 0; }
    int target_index() const { return current_target_; }

private:
    int current_target_ = -1;
    float aim_dx_ = 0.f;
    float aim_dy_ = 0.f;
    bool active_ = false;

    using Clock = std::chrono::high_resolution_clock;
    Clock::time_point last_target_switch_ = Clock::now();
    int previous_target_ = -1;

    struct TargetInfo {
        int index = -1;
        float screen_dist = 0.f;
        float world_dist = 0.f;
        float score = 0.f;
        Vec2 screen_pos;
    };

    TargetInfo select_target(const GameState& state, const AimbotSettings& cfg);
    float calculate_smooth(float distance, const AimbotSettings& cfg);
    Vec2 get_bone_screen_pos(const Player& player, int bone,
                             const RefDef& refdef);
};

} // namespace kumori::wz

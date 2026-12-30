#pragma once
#include "core/game_state.h"
#include "overlay/overlay.h"
#include "config/settings.h"

namespace kumori::wz {

class Radar {
public:
    void render(const GameState& state, const RadarSettings& cfg,
                Overlay& overlay);

private:
    Vec2 world_to_radar(const Vec3& world, const Vec3& local_pos,
                        float local_yaw, const RadarSettings& cfg);
};

} // namespace kumori::wz

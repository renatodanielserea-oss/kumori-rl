#pragma once
#include "core/game_state.h"
#include "overlay/overlay.h"
#include "config/settings.h"

namespace kumori::wz {

class ESP {
public:
    void render(const GameState& state, const ESPSettings& cfg,
                Overlay& overlay, int aimbot_target = -1);

private:
    void draw_player(const Player& player, const GameState& state,
                     const ESPSettings& cfg, Overlay& overlay,
                     bool is_target);
    void draw_box(const Player& player, const RefDef& rd,
                  const Color& color, Overlay& overlay, float thickness);
    void draw_skeleton(const Player& player, const RefDef& rd,
                       const Color& color, Overlay& overlay, float thickness);
    void draw_snapline(const Player& player, const RefDef& rd,
                       const Color& color, Overlay& overlay);
    void draw_info(const Player& player, const RefDef& rd,
                   const ESPSettings& cfg, const Color& color,
                   Overlay& overlay);
};

} // namespace kumori::wz

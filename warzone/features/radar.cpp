#include "features/radar.h"
#include <cmath>

namespace kumori::wz {

void Radar::render(const GameState& state, const RadarSettings& cfg,
                   Overlay& overlay) {
    if (!cfg.enabled || !state.in_game) return;

    auto local = state.local_player();
    if (!local) return;

    float cx = cfg.x + cfg.size * 0.5f;
    float cy = cfg.y + cfg.size * 0.5f;

    // Background
    overlay.draw_filled_rect(cfg.x, cfg.y, cfg.size, cfg.size, cfg.background);
    overlay.draw_rect(cfg.x, cfg.y, cfg.size, cfg.size, Color::white(), 1.f);

    // Crosshair on radar
    overlay.draw_line(cx - 4.f, cy, cx + 4.f, cy, {1.f, 1.f, 1.f, 0.3f}, 1.f);
    overlay.draw_line(cx, cy - 4.f, cx, cy + 4.f, {1.f, 1.f, 1.f, 0.3f}, 1.f);

    // Range circles
    overlay.draw_circle(cx, cy, cfg.size * 0.25f, {1.f, 1.f, 1.f, 0.1f}, 1.f);
    overlay.draw_circle(cx, cy, cfg.size * 0.5f,  {1.f, 1.f, 1.f, 0.1f}, 1.f);

    float yaw = state.camera.angles.y;

    for (int i = 0; i < 155; i++) {
        const auto& p = state.players[i];
        if (!p.valid || !p.alive) continue;
        if (i == state.local_index) continue;

        bool is_enemy = state.is_enemy(p);
        if (!is_enemy) continue; // Only show enemies on radar

        float dist = local->origin.distance(p.origin) / 39.37f;
        if (dist > cfg.range) continue;

        Vec2 rp = world_to_radar(p.origin, local->origin, yaw, cfg);
        Color dot_color = is_enemy ? cfg.enemy_dot : cfg.team_dot;

        overlay.draw_filled_circle(rp.x, rp.y, cfg.dot_size, dot_color);
    }
}

Vec2 Radar::world_to_radar(const Vec3& world, const Vec3& local_pos,
                            float local_yaw, const RadarSettings& cfg) {
    float dx = world.x - local_pos.x;
    float dy = world.y - local_pos.y;

    // Rotate relative to player yaw
    float rad = local_yaw * 3.14159265f / 180.f;
    float sin_y = sinf(rad);
    float cos_y = cosf(rad);

    float rx = dx * cos_y - dy * sin_y;
    float ry = dx * sin_y + dy * cos_y;

    // Scale to radar
    float scale = cfg.size / (cfg.range * 2.f * 39.37f);
    float cx = cfg.x + cfg.size * 0.5f;
    float cy = cfg.y + cfg.size * 0.5f;

    float px = cx + rx * scale;
    float py = cy - ry * scale;

    // Clamp to radar bounds
    px = std::clamp(px, cfg.x + 2.f, cfg.x + cfg.size - 2.f);
    py = std::clamp(py, cfg.y + 2.f, cfg.y + cfg.size - 2.f);

    return {px, py};
}

} // namespace kumori::wz

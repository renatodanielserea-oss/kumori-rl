#include "features/esp.h"
#include "core/w2s.h"
#include "memory/offsets.h"
#include <cstdio>

namespace kumori::wz {

void ESP::render(const GameState& state, const ESPSettings& cfg,
                 Overlay& overlay, int aimbot_target) {
    if (!cfg.enabled || !state.in_game) return;

    for (int i = 0; i < 155; i++) {
        const auto& p = state.players[i];
        if (!p.valid || !p.alive) continue;
        if (i == state.local_index) continue;

        bool is_enemy = state.is_enemy(p);
        if (!is_enemy && !cfg.team_esp) continue;
        if (p.distance > cfg.max_distance) continue;

        draw_player(p, state, cfg, overlay, i == aimbot_target);
    }
}

void ESP::draw_player(const Player& player, const GameState& state,
                      const ESPSettings& cfg, Overlay& overlay,
                      bool is_target) {
    bool is_enemy = state.is_enemy(player);
    Color color = is_enemy ?
        (player.visible ? cfg.enemy_visible_color : cfg.enemy_color) :
        cfg.team_color;

    if (is_target) color = Color::yellow();

    if (cfg.box)      draw_box(player, state.refdef, color, overlay, cfg.box_thickness);
    if (cfg.skeleton)  draw_skeleton(player, state.refdef, color, overlay, cfg.skeleton_thickness);
    if (cfg.snapline)  draw_snapline(player, state.refdef, color, overlay);
    if (cfg.head_dot) {
        auto head = world_to_screen(player.head_pos, state.refdef);
        if (head.on_screen) {
            overlay.draw_filled_circle(head.x, head.y, 3.f, color);
        }
    }
    if (cfg.name || cfg.distance) draw_info(player, state.refdef, cfg, color, overlay);
}

void ESP::draw_box(const Player& player, const RefDef& rd,
                   const Color& color, Overlay& overlay, float thickness) {
    auto head = world_to_screen(player.head_pos, rd);
    auto feet = world_to_screen(player.origin, rd);
    if (!head.on_screen || !feet.on_screen) return;

    float h = feet.y - head.y;
    if (h < 5.f) return;

    float w = h * 0.4f;
    float x = head.x - w * 0.5f;
    float y = head.y;

    overlay.draw_rect(x, y, w, h, color, thickness);

    // Corner style accents
    float corner = h * 0.15f;
    Color accent = {color.r, color.g, color.b, color.a * 0.6f};
    overlay.draw_line(x, y, x + corner, y, accent, thickness + 0.5f);
    overlay.draw_line(x, y, x, y + corner, accent, thickness + 0.5f);
    overlay.draw_line(x + w, y, x + w - corner, y, accent, thickness + 0.5f);
    overlay.draw_line(x + w, y, x + w, y + corner, accent, thickness + 0.5f);
    overlay.draw_line(x, y + h, x + corner, y + h, accent, thickness + 0.5f);
    overlay.draw_line(x, y + h, x, y + h - corner, accent, thickness + 0.5f);
    overlay.draw_line(x + w, y + h, x + w - corner, y + h, accent, thickness + 0.5f);
    overlay.draw_line(x + w, y + h, x + w, y + h - corner, accent, thickness + 0.5f);
}

void ESP::draw_skeleton(const Player& player, const RefDef& rd,
                        const Color& color, Overlay& overlay, float thickness) {
    if (!player.bones.valid) return;

    using namespace offsets::bone;

    // Define bone connections
    static const int connections[][2] = {
        {HEAD, NECK}, {NECK, CHEST}, {CHEST, MID_SPINE},
        {MID_SPINE, LOW_SPINE}, {LOW_SPINE, PELVIS},
        // Arms
        {NECK, LEFT_SHOULDER}, {LEFT_SHOULDER, LEFT_ELBOW}, {LEFT_ELBOW, LEFT_HAND},
        {NECK, RIGHT_SHOULDER}, {RIGHT_SHOULDER, RIGHT_ELBOW}, {RIGHT_ELBOW, RIGHT_HAND},
        // Legs
        {PELVIS, LEFT_HIP}, {LEFT_HIP, LEFT_KNEE}, {LEFT_KNEE, LEFT_FOOT},
        {PELVIS, RIGHT_HIP}, {RIGHT_HIP, RIGHT_KNEE}, {RIGHT_KNEE, RIGHT_FOOT},
    };

    for (const auto& [a, b] : connections) {
        auto sa = world_to_screen(player.bones.positions[a], rd);
        auto sb = world_to_screen(player.bones.positions[b], rd);
        if (sa.on_screen && sb.on_screen) {
            overlay.draw_line(sa.x, sa.y, sb.x, sb.y, color, thickness);
        }
    }
}

void ESP::draw_snapline(const Player& player, const RefDef& rd,
                        const Color& color, Overlay& overlay) {
    auto target = world_to_screen(player.origin, rd);
    if (!target.on_screen) return;

    float cx = static_cast<float>(rd.width) / 2.f;
    float cy = static_cast<float>(rd.height);
    overlay.draw_line(cx, cy, target.x, target.y,
                     {color.r, color.g, color.b, color.a * 0.4f}, 1.f);
}

void ESP::draw_info(const Player& player, const RefDef& rd,
                    const ESPSettings& cfg, const Color& color,
                    Overlay& overlay) {
    auto head = world_to_screen(player.head_pos, rd);
    if (!head.on_screen) return;

    float y = head.y - 18.f;

    if (cfg.name && !player.name.empty()) {
        overlay.draw_text(head.x - 20.f, y, player.name, color, 12.f);
        y -= 14.f;
    }

    if (cfg.distance) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%.0fm", player.distance);
        overlay.draw_text(head.x - 10.f, y, buf, color, 11.f);
    }
}

} // namespace kumori::wz

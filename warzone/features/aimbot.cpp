#include "features/aimbot.h"
#include "core/w2s.h"
#include <algorithm>
#include <cmath>

namespace kumori::wz {

void Aimbot::update(const GameState& state, const AimbotSettings& cfg,
                    Humanizer& humanizer) {
    aim_dx_ = 0.f;
    aim_dy_ = 0.f;
    active_ = false;

    if (!cfg.enabled) return;
    if (!state.in_game) return;
    if (!(GetAsyncKeyState(cfg.activation_key) & 0x8000)) return;

    auto target = select_target(state, cfg);
    if (target.index < 0) {
        current_target_ = -1;
        return;
    }

    // Target switch delay
    if (target.index != previous_target_) {
        auto now = Clock::now();
        float elapsed = std::chrono::duration<float>(now - last_target_switch_).count();
        if (elapsed < cfg.target_switch_delay && previous_target_ >= 0) {
            // Try to keep previous target if still valid
            if (cfg.sticky_target && previous_target_ >= 0 &&
                previous_target_ < 155 && state.players[previous_target_].alive) {
                target.index = previous_target_;
                auto bone_pos = get_bone_screen_pos(
                    state.players[previous_target_], cfg.bone_target, state.refdef);
                target.screen_pos = bone_pos;
            } else {
                return;
            }
        } else {
            last_target_switch_ = now;
            previous_target_ = target.index;
        }
    }

    current_target_ = target.index;

    Vec2 center = get_screen_center(state.refdef);
    float raw_dx = target.screen_pos.x - center.x;
    float raw_dy = target.screen_pos.y - center.y;

    // Apply smoothing
    float smooth = calculate_smooth(target.world_dist, cfg);

    // Humanize the aim
    float h_dx, h_dy;
    humanizer.process_aim(raw_dx, raw_dy, smooth, h_dx, h_dy);

    aim_dx_ = h_dx;
    aim_dy_ = h_dy;
    active_ = true;
}

void Aimbot::get_aim_delta(float& dx, float& dy) const {
    dx = aim_dx_;
    dy = aim_dy_;
}

Aimbot::TargetInfo Aimbot::select_target(const GameState& state,
                                          const AimbotSettings& cfg) {
    Vec2 center = get_screen_center(state.refdef);
    TargetInfo best;
    best.index = -1;
    best.score = 999999.f;

    for (int i = 0; i < 155; i++) {
        const auto& p = state.players[i];
        if (!state.is_enemy(p)) continue;
        if (p.distance > cfg.max_distance) continue;

        // Get screen position of target bone
        auto screen = get_bone_screen_pos(p, cfg.bone_target, state.refdef);
        if (screen.x == 0.f && screen.y == 0.f) {
            if (!cfg.bone_scan) continue;
            // Try fallback bone
            screen = get_bone_screen_pos(p, cfg.bone_fallback, state.refdef);
            if (screen.x == 0.f && screen.y == 0.f) continue;
        }

        float sdist = (screen - center).length();
        if (sdist > cfg.fov) continue;

        // Score: closer to crosshair = better, weighted by distance
        float score = sdist + (p.distance * 0.01f);

        if (score < best.score) {
            best.index = i;
            best.screen_dist = sdist;
            best.world_dist = p.distance;
            best.score = score;
            best.screen_pos = screen;
        }
    }

    return best;
}

float Aimbot::calculate_smooth(float distance, const AimbotSettings& cfg) {
    if (!cfg.dynamic_smooth) return cfg.smooth;

    // Closer targets = less smoothing, farther = more
    float t = std::clamp(distance / cfg.max_distance, 0.f, 1.f);
    return cfg.smooth_min + t * (cfg.smooth_max - cfg.smooth_min);
}

Vec2 Aimbot::get_bone_screen_pos(const Player& player, int bone,
                                  const RefDef& refdef) {
    Vec3 world_pos;
    if (player.bones.valid && bone < 20) {
        world_pos = player.bones.positions[bone];
    } else {
        world_pos = player.head_pos;
    }

    auto sp = world_to_screen(world_pos, refdef);
    if (!sp.on_screen) return {};
    return {sp.x, sp.y};
}

} // namespace kumori::wz

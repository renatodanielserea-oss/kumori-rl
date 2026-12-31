#include "mw4/silent_aim.h"
#include <cmath>
#include <algorithm>
#include <cstdio>

namespace mw4 {

SilentAim::SilentAim() {}

bool SilentAim::tick(GameReader& reader) {
    if (!config_.enabled) return false;

    // Check toggle hotkey
#ifdef _WIN32
    if (GetAsyncKeyState(config_.toggle_key) & 1) {
        toggle();
        printf("[mw4] silent aim %s\n", config_.enabled ? "ON" : "OFF");
        if (!config_.enabled) return false;
    }
#endif

    // Read current state
    Vec3 view_origin;
    Vec2 view_angles;
    if (!reader.read_view_origin(view_origin)) return false;
    if (!reader.read_view_angles(view_angles)) return false;

    // Read all players
    std::vector<Player> players;
    int local_team = -1;
    if (!reader.read_players(players, local_team)) return false;

    // Find best target
    AimTarget target = select_target(view_origin, view_angles, players, local_team, reader);
    last_target_ = target;

    bool is_firing = reader.is_firing();

    if (config_.fire_lock_only) {
        // Silent aim: only correct angles during the fire frame
        // On fire press: save original angles, write corrected, restore next frame
        if (is_firing && !was_firing_) {
            // Fire button just pressed — this is the frame we correct
            if (target.index >= 0) {
                original_angles_ = view_angles;
                corrected_angles_ = target.angles;
                reader.write_view_angles(clamp_angles(corrected_angles_));
                aim_locked_ = true;
            }
        } else if (!is_firing && was_firing_ && aim_locked_) {
            // Fire button released — restore original angles
            reader.write_view_angles(clamp_angles(original_angles_));
            aim_locked_ = false;
        } else if (is_firing && aim_locked_ && target.index >= 0) {
            // Still holding fire (auto/burst) — keep updating aim to track
            corrected_angles_ = target.angles;
            reader.write_view_angles(clamp_angles(corrected_angles_));
        }
    } else {
        // Continuous correction mode (not truly silent — visible snap)
        if (target.index >= 0) {
            reader.write_view_angles(clamp_angles(target.angles));
        }
    }

    was_firing_ = is_firing;
    return aim_locked_;
}

AimTarget SilentAim::select_target(const Vec3& view_origin, const Vec2& view_angles,
                                    const std::vector<Player>& players, int local_team,
                                    GameReader& reader) {
    AimTarget best;
    best.index = -1;
    best.fov = config_.fov; // only consider targets within our FOV setting

    for (const auto& player : players) {
        if (!player.valid || !player.alive) continue;
        if (player.team == local_team) continue; // skip teammates

        // Read bone position for the target bone
        Vec3 bone_pos;
        if (!reader.read_bone_pos(player.index, config_.target_bone, bone_pos)) {
            // Fallback: use entity position with height offset based on stance
            bone_pos = player.position;
            switch (player.stance) {
                case Stance::Standing:  bone_pos.z += 60.f; break;
                case Stance::Crouching: bone_pos.z += 40.f; break;
                case Stance::Prone:     bone_pos.z += 10.f; break;
            }
        }

        float distance = view_origin.dist(bone_pos);
        if (distance > config_.max_distance || distance < 1.f) continue;

        // Calculate angles to this target
        Vec2 target_angles = angle_to_target(view_origin, bone_pos);

        // Calculate FOV (angular distance from crosshair)
        float fov = angle_fov(view_angles, target_angles);

        if (fov > config_.fov) continue;

        bool is_better = false;

        switch (config_.priority) {
            case SilentAimConfig::Priority::CrosshairNearest:
                is_better = fov < best.fov;
                break;

            case SilentAimConfig::Priority::Nearest:
                is_better = (best.index < 0) || (distance < best.distance);
                break;

            case SilentAimConfig::Priority::LowestHP:
                // Would need HP reading — fallback to crosshair nearest
                is_better = fov < best.fov;
                break;
        }

        if (is_better) {
            best.index    = player.index;
            best.point    = bone_pos;
            best.angles   = target_angles;
            best.fov      = fov;
            best.distance = distance;
        }
    }

    return best;
}

Vec2 SilentAim::clamp_angles(Vec2 angles) {
    angles.x = std::clamp(angles.x, -89.f, 89.f);
    angles.y = normalize_angle(angles.y);
    return angles;
}

} // namespace mw4

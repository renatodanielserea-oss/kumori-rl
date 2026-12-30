#pragma once
#include "math/vec.h"
#include <string>
#include <array>

namespace kumori::wz {

enum class Stance : int {
    STANDING = 0,
    CROUCHING = 1,
    PRONE = 2,
    DOWNED = 3
};

struct BoneData {
    Vec3 positions[20] = {};
    bool valid = false;
};

struct Player {
    int index = -1;
    bool valid = false;
    bool alive = false;
    int team = 0;
    Vec3 origin = {};
    Vec3 head_pos = {};
    Stance stance = Stance::STANDING;
    int weapon_index = 0;
    std::string name;
    BoneData bones;
    float distance = 0.f;
    bool visible = false;
};

struct Camera {
    Vec3 origin = {};
    Vec3 angles = {};
    float fov = 80.f;
};

struct RefDef {
    int width = 1920;
    int height = 1080;
    Vec3 view_origin = {};
    Vec3 view_axis[3] = {};
};

struct GameState {
    bool in_game = false;
    int local_index = -1;
    int player_count = 0;
    Camera camera;
    RefDef refdef;
    std::array<Player, 155> players;

    const Player* local_player() const {
        if (local_index < 0 || local_index >= 155) return nullptr;
        const auto& p = players[local_index];
        return p.valid ? &p : nullptr;
    }

    bool is_enemy(const Player& p) const {
        auto lp = local_player();
        if (!lp) return false;
        return p.team != lp->team && p.alive && p.valid;
    }
};

} // namespace kumori::wz

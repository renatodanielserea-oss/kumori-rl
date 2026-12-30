#include "core/game_reader.h"

namespace kumori::wz {

using namespace offsets;

GameReader::GameReader(std::shared_ptr<MemoryReader> mem)
    : mem_(std::move(mem)) {}

bool GameReader::connect() {
    if (!mem_->attach("cod.exe")) return false;
    connected_ = resolve_bases();
    return connected_;
}

void GameReader::disconnect() {
    mem_->detach();
    connected_ = false;
    client_info_ = 0;
    client_base_ = 0;
    bone_base_ = 0;
}

bool GameReader::resolve_bases() {
    uintptr_t base = mem_->base_address();
    if (!base) return false;

    client_info_ = mem_->read<uintptr_t>(base + CLIENT_INFO);
    if (!client_info_) return false;

    client_base_ = mem_->read<uintptr_t>(client_info_ + CLIENT_INFO_BASE);
    if (!client_base_) return false;

    bone_base_ = mem_->read<uintptr_t>(base + BONE_BASE);
    refdef_ptr_ = base + REFDEF;
    name_array_ = mem_->read<uintptr_t>(base + NAME_ARRAY);

    return client_base_ != 0;
}

bool GameReader::update(GameState& state) {
    if (!connected_) return false;

    // Re-resolve bases each frame (they can change via encryption)
    if (!resolve_bases()) return false;

    state.in_game = mem_->read<int>(mem_->base_address() + MAP_COUNT) > 0;
    if (!state.in_game) return true;

    read_local_index(state);
    read_refdef(state);
    read_camera(state);
    read_players(state);

    return true;
}

bool GameReader::read_local_index(GameState& state) {
    uintptr_t base = mem_->base_address();
    state.local_index = mem_->read<int>(base + LOCAL_INDEX);
    return state.local_index >= 0 && state.local_index < MAX_PLAYERS;
}

bool GameReader::read_refdef(GameState& state) {
    auto& rd = state.refdef;
    rd.width = mem_->read<int>(refdef_ptr_ + REFDEF_WIDTH);
    rd.height = mem_->read<int>(refdef_ptr_ + REFDEF_HEIGHT);

    mem_->read_raw(refdef_ptr_ + REFDEF_VIEW_ORIGIN,
                   &rd.view_origin, sizeof(Vec3));
    mem_->read_raw(refdef_ptr_ + REFDEF_VIEW_AXIS,
                   &rd.view_axis, sizeof(Vec3) * 3);
    return rd.width > 0 && rd.height > 0;
}

bool GameReader::read_camera(GameState& state) {
    uintptr_t base = mem_->base_address();
    uintptr_t cam_ptr = mem_->read<uintptr_t>(base + CAMERA_BASE);
    if (!cam_ptr) return false;

    mem_->read_raw(cam_ptr + CAMERA_POS, &state.camera.origin, sizeof(Vec3));
    mem_->read_raw(cam_ptr + CAMERA_ANGLES, &state.camera.angles, sizeof(Vec3));
    return true;
}

bool GameReader::read_players(GameState& state) {
    state.player_count = 0;
    auto local = state.local_player();
    Vec3 local_pos = local ? local->origin : state.camera.origin;

    for (int i = 0; i < MAX_PLAYERS; i++) {
        auto& p = state.players[i];
        p.index = i;

        if (!read_player(i, p)) {
            p.valid = false;
            continue;
        }

        p.name = read_player_name(i);
        read_bones(i, p.bones);

        if (p.bones.valid) {
            p.head_pos = p.bones.positions[bone::HEAD];
        } else {
            // Estimate head from origin + stance offset
            float z_off = 60.f;
            if (p.stance == Stance::CROUCHING) z_off = 40.f;
            else if (p.stance == Stance::PRONE) z_off = 10.f;
            p.head_pos = {p.origin.x, p.origin.y, p.origin.z + z_off};
        }

        p.distance = local_pos.distance(p.origin) / 39.37f; // units to meters

        state.player_count++;
    }

    return true;
}

bool GameReader::read_player(int index, Player& player) {
    uintptr_t entity = client_base_ + (static_cast<uintptr_t>(index) * ENTITY_STRIDE);

    int valid_flag = mem_->read<int>(entity + ENTITY_VALID);
    if (!valid_flag) {
        player.valid = false;
        return false;
    }

    player.valid = true;
    player.team = mem_->read<int>(entity + ENTITY_TEAM);
    player.stance = static_cast<Stance>(mem_->read<int>(entity + ENTITY_STANCE));
    player.weapon_index = mem_->read<int>(entity + ENTITY_WEAPON_INDEX);

    int dead1 = mem_->read<int>(entity + ENTITY_DEAD_1);
    int dead2 = mem_->read<int>(entity + ENTITY_DEAD_2);
    player.alive = (dead1 == 0) && (dead2 == 0);

    player.origin = decrypt_position(entity);

    return true;
}

Vec3 GameReader::decrypt_position(uintptr_t entity_addr) {
    // IW engine encrypts entity positions
    // The decryption routine changes per patch — this is a placeholder
    // Replace with the actual decryption from your reverse engineering
    Vec3 pos{};
    mem_->read_raw(entity_addr + ENTITY_POS, &pos, sizeof(Vec3));
    return pos;
}

bool GameReader::read_bones(int index, BoneData& bones) {
    if (!bone_base_) {
        bones.valid = false;
        return false;
    }

    uintptr_t bone_ptr = bone_base_ + (static_cast<uintptr_t>(index) * BONE_STRIDE);
    uintptr_t bone_addr = mem_->read<uintptr_t>(bone_ptr);
    if (!bone_addr) {
        bones.valid = false;
        return false;
    }

    struct RawBone { float x, y, z, w; };

    for (int i = 0; i < 20; i++) {
        RawBone raw{};
        mem_->read_raw(bone_addr + BONE_POS_OFFSET + (i * sizeof(RawBone)),
                       &raw, sizeof(RawBone));
        bones.positions[i] = {raw.x, raw.y, raw.z};
    }

    bones.valid = true;
    return true;
}

std::string GameReader::read_player_name(int index) {
    if (!name_array_) return "";
    uintptr_t entry = name_array_ + (static_cast<uintptr_t>(index) * NAME_ENTRY_STRIDE);
    uintptr_t name_ptr = entry + NAME_STRING_OFFSET;
    return mem_->read_string(name_ptr, 32);
}

} // namespace kumori::wz

#pragma once
#include "core/game_state.h"
#include "memory/reader.h"
#include "memory/offsets.h"
#include <memory>

namespace kumori::wz {

class GameReader {
public:
    explicit GameReader(std::shared_ptr<MemoryReader> mem);

    bool connect();
    void disconnect();
    bool is_connected() const { return connected_; }

    bool update(GameState& state);

private:
    std::shared_ptr<MemoryReader> mem_;
    bool connected_ = false;

    uintptr_t client_info_ = 0;
    uintptr_t client_base_ = 0;
    uintptr_t bone_base_ = 0;
    uintptr_t refdef_ptr_ = 0;
    uintptr_t name_array_ = 0;

    bool resolve_bases();
    bool read_local_index(GameState& state);
    bool read_refdef(GameState& state);
    bool read_camera(GameState& state);
    bool read_players(GameState& state);
    bool read_player(int index, Player& player);
    bool read_bones(int index, BoneData& bones);
    std::string read_player_name(int index);

    Vec3 decrypt_position(uintptr_t entity_addr);
};

} // namespace kumori::wz

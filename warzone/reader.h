#pragma once
#include "warzone/structs.h"
#include "warzone/offsets.h"
#include <cstdint>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace warzone {

class GameReader {
public:
    GameReader();
    ~GameReader();

    bool attach(const std::string& process_name = offsets::GAME_EXE);
    void detach();
    bool is_attached() const;

    // State reads
    bool read_view_origin(Vec3& out);
    bool read_view_angles(Vec2& out);
    bool read_players(std::vector<Player>& out, int& local_team);
    bool read_bone_pos(int entity_index, uint32_t bone_id, Vec3& out);

    // Local player state
    bool is_ads();
    bool is_firing();

    // No write_view_angles — aim assist works through mouse input, not angle writes

    uintptr_t base() const { return base_address_; }

private:
#ifdef _WIN32
    HANDLE process_ = nullptr;
    DWORD  pid_     = 0;
#endif
    uintptr_t base_address_ = 0;

    template<typename T> T rpm(uintptr_t address) const;
    template<typename T> bool rpm_safe(uintptr_t address, T& out) const;
    bool read_bytes(uintptr_t address, void* buffer, size_t size) const;

    uintptr_t decrypt_client_info(uintptr_t encrypted) const;
    uintptr_t decrypt_client_base(uintptr_t encrypted) const;
    uintptr_t decrypt_bone_base(uintptr_t encrypted) const;

    bool find_process(const std::string& name);
    uintptr_t get_module_base(const std::string& module_name);
};

template<typename T>
T GameReader::rpm(uintptr_t address) const {
    T value{};
    read_bytes(address, &value, sizeof(T));
    return value;
}

template<typename T>
bool GameReader::rpm_safe(uintptr_t address, T& out) const {
    return read_bytes(address, &out, sizeof(T));
}

} // namespace warzone

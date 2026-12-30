#pragma once
#include "mw4/structs.h"
#include "mw4/offsets.h"
#include <cstdint>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace mw4 {

class GameReader {
public:
    GameReader();
    ~GameReader();

    bool attach(const std::string& process_name = offsets::GAME_EXE);
    void detach();
    bool is_attached() const;

    // Read local player's eye position (camera origin)
    bool read_view_origin(Vec3& out);

    // Read current view angles (pitch, yaw)
    bool read_view_angles(Vec2& out);

    // Write view angles — this is the core of silent aim
    bool write_view_angles(const Vec2& angles);

    // Read all players into the provided vector
    // Returns the local player's team index via out param
    bool read_players(std::vector<Player>& out, int& local_team);

    // Read a specific bone position for a player
    bool read_bone_pos(int entity_index, uint32_t bone_id, Vec3& out);

    // Check if fire button is pressed in-game (via weapon state memory)
    bool is_firing();

    // Pattern scan
    uintptr_t pattern_scan(const char* signature, const char* module_name = nullptr);

private:
#ifdef _WIN32
    HANDLE process_ = nullptr;
    DWORD  pid_     = 0;
#endif
    uintptr_t base_address_ = 0;

    // Read primitives
    template<typename T>
    T rpm(uintptr_t address) const;

    template<typename T>
    bool rpm_safe(uintptr_t address, T& out) const;

    bool read_bytes(uintptr_t address, void* buffer, size_t size) const;
    bool write_bytes(uintptr_t address, const void* buffer, size_t size) const;

    template<typename T>
    bool wpm(uintptr_t address, const T& value) const;

    // Pointer chain resolver
    uintptr_t resolve_chain(uintptr_t base, const std::vector<uint32_t>& chain) const;

    // IW engine pointer decryption stub
    // The actual decrypt logic changes per-patch — fill this in after reversing
    uintptr_t decrypt_client_info(uintptr_t encrypted) const;
    uintptr_t decrypt_client_base(uintptr_t encrypted) const;
    uintptr_t decrypt_bone_base(uintptr_t encrypted) const;

    // Process utilities
    bool find_process(const std::string& name);
    uintptr_t get_module_base(const std::string& module_name);
};

// ---- Template implementations ----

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

template<typename T>
bool GameReader::wpm(uintptr_t address, const T& value) const {
    return write_bytes(address, &value, sizeof(T));
}

} // namespace mw4

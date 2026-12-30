#pragma once
#include "core/game_state.h"
#include <cstdint>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace kumori {

class MemoryReader {
public:
    MemoryReader();
    ~MemoryReader();

    bool attach(const std::string& process_name = "RocketLeague.exe");
    void detach();
    bool is_attached() const;

    // Read the full game state from memory
    bool read_game_state(GameState& out);

    // Pattern scanning
    uintptr_t pattern_scan(const char* signature, const char* module_name = nullptr);

private:
#ifdef _WIN32
    HANDLE process_ = nullptr;
    DWORD pid_ = 0;
#endif
    uintptr_t base_address_ = 0;
    uintptr_t uworld_ptr_ = 0;
    bool offsets_resolved_ = false;

    // Resolved runtime addresses
    struct ResolvedAddresses {
        uintptr_t uworld = 0;
        uintptr_t gnames = 0;
        uintptr_t gobjects = 0;
    } resolved_;

    // Memory read primitives
    template<typename T>
    T read(uintptr_t address) const;

    template<typename T>
    bool read_safe(uintptr_t address, T& out) const;

    bool read_bytes(uintptr_t address, void* buffer, size_t size) const;

    // Chain pointer reads: base → [offset1] → [offset2] → ...
    uintptr_t read_chain(uintptr_t base, const std::vector<uint32_t>& offsets) const;

    // Find process by name
    bool find_process(const std::string& name);

    // Get module base address
    uintptr_t get_module_base(const std::string& module_name);

    // Resolve all offsets via pattern scanning
    bool resolve_offsets();

    // Read individual components
    bool read_ball(uintptr_t ball_ptr, BallState& out);
    bool read_car(uintptr_t car_ptr, CarState& out);
    bool read_boost_pads(uintptr_t game_state_ptr, std::vector<BoostPad>& out);

    // Parse signature string to byte pattern
    static std::vector<std::pair<uint8_t, bool>> parse_signature(const char* sig);
};

// Template implementations
template<typename T>
T MemoryReader::read(uintptr_t address) const {
    T value{};
    read_bytes(address, &value, sizeof(T));
    return value;
}

template<typename T>
bool MemoryReader::read_safe(uintptr_t address, T& out) const {
    return read_bytes(address, &out, sizeof(T));
}

} // namespace kumori

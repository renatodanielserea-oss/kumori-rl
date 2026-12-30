#include "memory/reader.h"
#include "memory/offsets.h"
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#endif

namespace kumori {

MemoryReader::MemoryReader() {}

MemoryReader::~MemoryReader() {
    detach();
}

bool MemoryReader::attach(const std::string& process_name) {
#ifdef _WIN32
    if (!find_process(process_name)) return false;

    process_ = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid_);
    if (!process_) return false;

    base_address_ = get_module_base(process_name);
    if (!base_address_) {
        detach();
        return false;
    }

    if (!resolve_offsets()) {
        detach();
        return false;
    }

    return true;
#else
    return false;
#endif
}

void MemoryReader::detach() {
#ifdef _WIN32
    if (process_) {
        CloseHandle(process_);
        process_ = nullptr;
    }
    pid_ = 0;
#endif
    base_address_ = 0;
    offsets_resolved_ = false;
}

bool MemoryReader::is_attached() const {
#ifdef _WIN32
    if (!process_) return false;
    DWORD exit_code = 0;
    if (!GetExitCodeProcess(process_, &exit_code)) return false;
    return exit_code == STILL_ACTIVE;
#else
    return false;
#endif
}

bool MemoryReader::read_game_state(GameState& out) {
    if (!is_attached() || !offsets_resolved_) return false;

    // Read UWorld pointer
    uintptr_t uworld = read<uintptr_t>(resolved_.uworld);
    if (!uworld) return false;

    // Read GameState from UWorld
    uintptr_t game_state = read<uintptr_t>(uworld + offsets::UWORLD_GAME_STATE);
    if (!game_state) return false;

    // Read ball
    uintptr_t ball_ptr = read<uintptr_t>(game_state + offsets::GS_BALL);
    if (ball_ptr) {
        read_ball(ball_ptr, out.ball);
    }

    // Read cars array
    uintptr_t cars_data = read<uintptr_t>(game_state + offsets::GS_CARS_ARRAY);
    int32_t cars_count = read<int32_t>(game_state + offsets::GS_CARS_ARRAY + 8);

    out.teammates.clear();
    out.opponents.clear();

    // Find local player's car via PlayerController → Pawn
    uintptr_t owning_game = read<uintptr_t>(uworld + offsets::UWORLD_OWNING_GAME);
    uintptr_t local_pawn = 0;
    if (owning_game && offsets::PC_LOCAL_PLAYER != 0) {
        uintptr_t local_pc = read_chain(owning_game, {offsets::PC_LOCAL_PLAYER});
        if (local_pc) {
            local_pawn = read<uintptr_t>(local_pc + offsets::PC_PAWN);
        }
    }

    int local_index = -1;
    for (int i = 0; i < cars_count && i < 8; i++) {
        uintptr_t car_ptr = read<uintptr_t>(cars_data + i * sizeof(uintptr_t));
        if (!car_ptr) continue;

        CarState car;
        if (!read_car(car_ptr, car)) continue;

        bool is_local = false;
        if (local_pawn && car_ptr == local_pawn) {
            is_local = true;
        } else if (offsets::CAR_IS_LOCAL_PLAYER != 0) {
            uintptr_t ps = read<uintptr_t>(car_ptr + offsets::CAR_PLAYER_STATE);
            if (ps) is_local = read<uint8_t>(ps + offsets::CAR_IS_LOCAL_PLAYER) != 0;
        } else {
            is_local = (i == 0); // fallback if offsets not filled
        }

        if (is_local && local_index == -1) {
            out.local_car = car;
            local_index = i;
        } else if (local_index >= 0 && car.team == out.local_car.team) {
            out.teammates.push_back(car);
        } else {
            out.opponents.push_back(car);
        }
    }

    // If no local player found, fail gracefully
    if (local_index == -1 && cars_count > 0) {
        uintptr_t car_ptr = read<uintptr_t>(cars_data);
        if (car_ptr) read_car(car_ptr, out.local_car);
    }

    // Read game info
    out.game_time = read<float>(game_state + offsets::GS_GAME_TIME);
    out.is_overtime = read<uint8_t>(game_state + offsets::GS_IS_OVERTIME) != 0;
    out.our_score = read<int32_t>(game_state + offsets::GS_BLUE_SCORE);
    out.their_score = read<int32_t>(game_state + offsets::GS_ORANGE_SCORE);
    out.is_kickoff = read<uint8_t>(game_state + offsets::GS_IS_KICKOFF) != 0;

    // Set up goal info based on team
    if (out.local_car.team == 0) { // blue team
        out.our_goal = {{0, -rl::FIELD_HALF_Y, rl::GOAL_HEIGHT * 0.5f}, {0, -1, 0}, 0};
        out.their_goal = {{0, rl::FIELD_HALF_Y, rl::GOAL_HEIGHT * 0.5f}, {0, 1, 0}, 1};
    } else {
        out.our_goal = {{0, rl::FIELD_HALF_Y, rl::GOAL_HEIGHT * 0.5f}, {0, 1, 0}, 1};
        out.their_goal = {{0, -rl::FIELD_HALF_Y, rl::GOAL_HEIGHT * 0.5f}, {0, -1, 0}, 0};
    }

    // Swap scores if orange team
    if (out.local_car.team == 1) {
        std::swap(out.our_score, out.their_score);
    }

    // Read boost pads
    read_boost_pads(game_state, out.boost_pads);

    return true;
}

bool MemoryReader::read_ball(uintptr_t ball_ptr, BallState& out) {
    uintptr_t root = read<uintptr_t>(ball_ptr + offsets::BALL_POSITION - 0x10);
    // Position and velocity are typically on the root component
    out.position.x = read<float>(ball_ptr + offsets::BALL_POSITION);
    out.position.y = read<float>(ball_ptr + offsets::BALL_POSITION + 4);
    out.position.z = read<float>(ball_ptr + offsets::BALL_POSITION + 8);
    out.velocity.x = read<float>(ball_ptr + offsets::BALL_VELOCITY);
    out.velocity.y = read<float>(ball_ptr + offsets::BALL_VELOCITY + 4);
    out.velocity.z = read<float>(ball_ptr + offsets::BALL_VELOCITY + 8);
    out.angular_velocity.x = read<float>(ball_ptr + offsets::BALL_ANGULAR_VEL);
    out.angular_velocity.y = read<float>(ball_ptr + offsets::BALL_ANGULAR_VEL + 4);
    out.angular_velocity.z = read<float>(ball_ptr + offsets::BALL_ANGULAR_VEL + 8);
    return true;
}

bool MemoryReader::read_car(uintptr_t car_ptr, CarState& out) {
    out.position.x = read<float>(car_ptr + offsets::CAR_POSITION);
    out.position.y = read<float>(car_ptr + offsets::CAR_POSITION + 4);
    out.position.z = read<float>(car_ptr + offsets::CAR_POSITION + 8);

    out.velocity.x = read<float>(car_ptr + offsets::CAR_VELOCITY);
    out.velocity.y = read<float>(car_ptr + offsets::CAR_VELOCITY + 4);
    out.velocity.z = read<float>(car_ptr + offsets::CAR_VELOCITY + 8);

    out.angular_velocity.x = read<float>(car_ptr + offsets::CAR_ANGULAR_VEL);
    out.angular_velocity.y = read<float>(car_ptr + offsets::CAR_ANGULAR_VEL + 4);
    out.angular_velocity.z = read<float>(car_ptr + offsets::CAR_ANGULAR_VEL + 8);

    out.rotation.pitch = read<float>(car_ptr + offsets::CAR_ROTATION);
    out.rotation.yaw   = read<float>(car_ptr + offsets::CAR_ROTATION + 4);
    out.rotation.roll  = read<float>(car_ptr + offsets::CAR_ROTATION + 8);

    out.orientation = Mat3::from_rotator(out.rotation);

    // Read boost from boost component
    uintptr_t boost_comp = read<uintptr_t>(car_ptr + offsets::CAR_BOOST_COMPONENT);
    if (boost_comp) {
        out.boost = read<float>(boost_comp + offsets::CAR_BOOST_AMOUNT) * 100.f; // 0-1 → 0-100
    }

    out.on_ground     = read<uint8_t>(car_ptr + offsets::CAR_ON_GROUND) != 0;
    out.has_jumped    = read<uint8_t>(car_ptr + offsets::CAR_HAS_JUMPED) != 0;
    out.has_dodged    = read<uint8_t>(car_ptr + offsets::CAR_HAS_DODGED) != 0;
    out.has_flip      = !out.has_dodged && (out.on_ground || read<float>(car_ptr + offsets::CAR_JUMP_TIME) < rl::MAX_DODGE_TIME);
    out.is_demolished = read<uint8_t>(car_ptr + offsets::CAR_IS_DEMOLISHED) != 0;
    out.supersonic    = read<uint8_t>(car_ptr + offsets::CAR_SUPERSONIC) != 0;
    out.team          = read<int32_t>(car_ptr + offsets::CAR_TEAM);
    out.time_since_jump = read<float>(car_ptr + offsets::CAR_JUMP_TIME);

    return true;
}

bool MemoryReader::read_boost_pads(uintptr_t game_state_ptr, std::vector<BoostPad>& out) {
    // RL has 34 boost pads: 6 big, 28 small
    // Their positions are fixed on the standard field
    // We read their active state from memory

    // Standard boost pad positions (hardcoded — these never change)
    static const struct { float x, y, z; bool big; } pad_positions[] = {
        // Big pads
        {-3584, 0, 73, true},
        {3584, 0, 73, true},
        {-3072, -4096, 73, true},
        {3072, -4096, 73, true},
        {-3072, 4096, 73, true},
        {3072, 4096, 73, true},
        // Small pads (approximate positions)
        {0, -4240, 70, false},
        {-1792, -4184, 70, false},
        {1792, -4184, 70, false},
        {-940, -3308, 70, false},
        {940, -3308, 70, false},
        {0, -2816, 70, false},
        {-3584, -2484, 70, false},
        {3584, -2484, 70, false},
        {-1788, -2300, 70, false},
        {1788, -2300, 70, false},
        {-2048, -1036, 70, false},
        {0, -1024, 70, false},
        {2048, -1036, 70, false},
        {-1024, 0, 70, false},
        {1024, 0, 70, false},
        {-2048, 1036, 70, false},
        {0, 1024, 70, false},
        {2048, 1036, 70, false},
        {-1788, 2300, 70, false},
        {1788, 2300, 70, false},
        {-3584, 2484, 70, false},
        {3584, 2484, 70, false},
        {0, 2816, 70, false},
        {-940, 3308, 70, false},
        {940, 3308, 70, false},
        {-1792, 4184, 70, false},
        {1792, 4184, 70, false},
        {0, 4240, 70, false},
    };

    out.clear();
    out.reserve(34);

    for (auto& pp : pad_positions) {
        BoostPad pad;
        pad.position = {pp.x, pp.y, pp.z};
        pad.is_big = pp.big;
        pad.is_active = true; // default; read from memory if offset is known
        pad.timer = 0.f;
        out.push_back(pad);
    }

    // TODO: read actual active/timer state from boost pad actors in memory
    // This requires iterating the boost pad actor array and reading each pad's state

    return true;
}

bool MemoryReader::find_process(const std::string& name) {
#ifdef _WIN32
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;

    PROCESSENTRY32 entry;
    entry.dwSize = sizeof(entry);

    if (Process32First(snap, &entry)) {
        do {
            if (name == entry.szExeFile) {
                pid_ = entry.th32ProcessID;
                CloseHandle(snap);
                return true;
            }
        } while (Process32Next(snap, &entry));
    }

    CloseHandle(snap);
#endif
    return false;
}

uintptr_t MemoryReader::get_module_base(const std::string& module_name) {
#ifdef _WIN32
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid_);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    MODULEENTRY32 entry;
    entry.dwSize = sizeof(entry);

    if (Module32First(snap, &entry)) {
        do {
            if (module_name == entry.szModule) {
                CloseHandle(snap);
                return reinterpret_cast<uintptr_t>(entry.modBaseAddr);
            }
        } while (Module32Next(snap, &entry));
    }

    CloseHandle(snap);
#endif
    return 0;
}

bool MemoryReader::read_bytes(uintptr_t address, void* buffer, size_t size) const {
#ifdef _WIN32
    SIZE_T bytes_read = 0;
    return ReadProcessMemory(process_, reinterpret_cast<LPCVOID>(address),
                            buffer, size, &bytes_read) && bytes_read == size;
#else
    return false;
#endif
}

uintptr_t MemoryReader::read_chain(uintptr_t base, const std::vector<uint32_t>& offsets) const {
    uintptr_t addr = base;
    for (size_t i = 0; i < offsets.size(); i++) {
        addr = read<uintptr_t>(addr + offsets[i]);
        if (!addr) return 0;
    }
    return addr;
}

bool MemoryReader::resolve_offsets() {
    resolved_.uworld = pattern_scan(offsets::sigs::UWORLD_SIG, "RocketLeague.exe");
    if (!resolved_.uworld) return false;

    // Resolve relative address from signature
    int32_t offset = read<int32_t>(resolved_.uworld + 3);
    resolved_.uworld = resolved_.uworld + 7 + offset;

    resolved_.gnames = pattern_scan(offsets::sigs::GNAMES_SIG, "RocketLeague.exe");
    resolved_.gobjects = pattern_scan(offsets::sigs::GOBJECTS_SIG, "RocketLeague.exe");

    offsets_resolved_ = resolved_.uworld != 0;
    return offsets_resolved_;
}

uintptr_t MemoryReader::pattern_scan(const char* signature, const char* module_name) {
#ifdef _WIN32
    auto pattern = parse_signature(signature);
    if (pattern.empty()) return 0;

    // Get module info
    uintptr_t mod_base = module_name ? get_module_base(module_name) : base_address_;
    if (!mod_base) return 0;

    MODULEINFO mod_info{};
    HMODULE hmod = reinterpret_cast<HMODULE>(mod_base);
    if (!GetModuleInformation(process_, hmod, &mod_info, sizeof(mod_info))) {
        // Fallback: scan reasonable range
        mod_info.SizeOfImage = 0x2000000; // 32MB
    }

    // Read module memory in chunks
    constexpr size_t CHUNK_SIZE = 0x10000;
    std::vector<uint8_t> buffer(CHUNK_SIZE);

    for (size_t offset = 0; offset < mod_info.SizeOfImage; offset += CHUNK_SIZE - pattern.size()) {
        size_t read_size = std::min(CHUNK_SIZE, static_cast<size_t>(mod_info.SizeOfImage - offset));
        if (!read_bytes(mod_base + offset, buffer.data(), read_size)) continue;

        for (size_t i = 0; i <= read_size - pattern.size(); i++) {
            bool found = true;
            for (size_t j = 0; j < pattern.size(); j++) {
                if (pattern[j].second && buffer[i + j] != pattern[j].first) {
                    found = false;
                    break;
                }
            }
            if (found) return mod_base + offset + i;
        }
    }
#endif
    return 0;
}

std::vector<std::pair<uint8_t, bool>> MemoryReader::parse_signature(const char* sig) {
    std::vector<std::pair<uint8_t, bool>> result;
    const char* p = sig;

    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;

        if (*p == '?') {
            result.push_back({0, false}); // wildcard
            while (*p == '?') p++;
        } else {
            char hex[3] = {p[0], p[1], 0};
            uint8_t byte = static_cast<uint8_t>(strtoul(hex, nullptr, 16));
            result.push_back({byte, true});
            p += 2;
        }
    }

    return result;
}

} // namespace kumori

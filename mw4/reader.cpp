#include "mw4/reader.h"
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#endif

namespace mw4 {

GameReader::GameReader() {}

GameReader::~GameReader() {
    detach();
}

bool GameReader::attach(const std::string& process_name) {
#ifdef _WIN32
    if (!find_process(process_name)) return false;

    process_ = OpenProcess(
        PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION,
        FALSE, pid_);
    if (!process_) return false;

    base_address_ = get_module_base(process_name);
    if (!base_address_) {
        detach();
        return false;
    }

    return true;
#else
    return false;
#endif
}

void GameReader::detach() {
#ifdef _WIN32
    if (process_) {
        CloseHandle(process_);
        process_ = nullptr;
    }
    pid_ = 0;
#endif
    base_address_ = 0;
}

bool GameReader::is_attached() const {
#ifdef _WIN32
    if (!process_) return false;
    DWORD exit_code = 0;
    if (!GetExitCodeProcess(process_, &exit_code)) return false;
    return exit_code == STILL_ACTIVE;
#else
    return false;
#endif
}

bool GameReader::read_view_origin(Vec3& out) {
    uintptr_t refdef = base_address_ + offsets::REFDEF;
    uintptr_t refdef_ptr = rpm<uintptr_t>(refdef);
    if (!refdef_ptr) return false;

    return rpm_safe(refdef_ptr + offsets::REFDEF_VIEW_ORIGIN, out);
}

bool GameReader::read_view_angles(Vec2& out) {
    uintptr_t va_addr = base_address_ + offsets::VIEW_ANGLES;
    return rpm_safe(va_addr, out);
}

bool GameReader::write_view_angles(const Vec2& angles) {
    uintptr_t va_addr = base_address_ + offsets::VIEW_ANGLES;
    return wpm(va_addr, angles);
}

bool GameReader::read_players(std::vector<Player>& out, int& local_team) {
    out.clear();
    local_team = -1;

    // Read client info to get local player team
    uintptr_t client_info_enc = rpm<uintptr_t>(base_address_ + offsets::CLIENT_INFO);
    uintptr_t client_info = decrypt_client_info(client_info_enc);
    if (!client_info) return false;

    // Local player base
    uintptr_t client_base_enc = rpm<uintptr_t>(client_info + offsets::CLIENT_INFO_BASE);
    uintptr_t client_base = decrypt_client_base(client_base_enc);
    if (client_base) {
        local_team = rpm<int32_t>(client_base + offsets::ENTITY_TEAM);
    }

    // Read entity array
    uintptr_t entity_array = base_address_ + offsets::CLIENT_INFO_ARRAY;

    for (int i = 0; i < 155; i++) { // MW supports up to 155 players in ground war
        uintptr_t entity_base = rpm<uintptr_t>(entity_array + i * offsets::CLIENT_STRIDE);
        if (!entity_base) continue;

        Player p;
        p.index = i;

        int32_t valid = rpm<int32_t>(entity_base + offsets::ENTITY_VALID);
        if (!valid) continue;
        p.valid = true;

        int32_t alive = rpm<int32_t>(entity_base + offsets::ENTITY_ALIVE);
        p.alive = alive > 0;
        if (!p.alive) continue;

        p.team = rpm<int32_t>(entity_base + offsets::ENTITY_TEAM);

        rpm_safe(entity_base + offsets::ENTITY_POSITION, p.position);
        p.stance = static_cast<Stance>(rpm<int32_t>(entity_base + offsets::ENTITY_STANCE));

        out.push_back(p);
    }

    return true;
}

bool GameReader::read_bone_pos(int entity_index, uint32_t bone_id, Vec3& out) {
    uintptr_t bone_base_enc = rpm<uintptr_t>(base_address_ + offsets::BONE_BASE);
    uintptr_t bone_base = decrypt_bone_base(bone_base_enc);
    if (!bone_base) return false;

    // Each entity has a bone array; index into it
    uintptr_t entity_bones = bone_base + entity_index * offsets::BONE_STRIDE;

    // Bone position is stored as a 4x4 or 3x4 matrix per bone
    // Position is at columns [3][0..2] of each bone's matrix
    // Layout: { m[0][0..3], m[1][0..3], m[2][0..3] } where position = { m[0][3], m[1][3], m[2][3] }
    constexpr size_t BONE_SIZE = 0x20; // 32 bytes per bone (3x4 matrix packed)

    uintptr_t bone_addr = entity_bones + bone_id * BONE_SIZE;

    // Read the 3x4 matrix
    float matrix[3][4];
    if (!read_bytes(bone_addr, matrix, sizeof(matrix))) return false;

    out.x = matrix[0][3];
    out.y = matrix[1][3];
    out.z = matrix[2][3];

    return true;
}

bool GameReader::is_firing() {
    // External check: read weapon firing state from memory
    if (offsets::WEAPON_FIRING != 0) {
        uintptr_t addr = base_address_ + offsets::WEAPON_FIRING;
        int32_t state = rpm<int32_t>(addr);
        return state != 0;
    }

    // Fallback: check mouse button directly (works for external)
#ifdef _WIN32
    return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
#else
    return false;
#endif
}

// ---- IW engine pointer decryption ----
// These are STUBS. The actual decryption changes with every game patch.
// You must reverse the current patch's decrypt functions and fill these in.
// Typical pattern: XOR chain with PEB base, rotations, and per-index keys.

uintptr_t GameReader::decrypt_client_info(uintptr_t encrypted) const {
    if (!encrypted) return 0;

    // PLACEHOLDER — replace with reversed decrypt logic
    // Example pattern (varies per patch):
    //   uintptr_t peb = __readgsqword(0x60);
    //   encrypted ^= peb;
    //   encrypted = _rotr64(encrypted, KEY_ROTATION);
    //   encrypted ^= offsets::ENCRYPT_KEY_1;
    //   encrypted ^= base_address_;
    return encrypted;
}

uintptr_t GameReader::decrypt_client_base(uintptr_t encrypted) const {
    if (!encrypted) return 0;
    // PLACEHOLDER — same deal as above
    return encrypted;
}

uintptr_t GameReader::decrypt_bone_base(uintptr_t encrypted) const {
    if (!encrypted) return 0;
    // PLACEHOLDER — reverse from the bone access function
    return encrypted;
}

// ---- Process utilities ----

bool GameReader::find_process(const std::string& name) {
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

uintptr_t GameReader::get_module_base(const std::string& module_name) {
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

bool GameReader::read_bytes(uintptr_t address, void* buffer, size_t size) const {
#ifdef _WIN32
    SIZE_T bytes_read = 0;
    return ReadProcessMemory(process_, reinterpret_cast<LPCVOID>(address),
                            buffer, size, &bytes_read) && bytes_read == size;
#else
    return false;
#endif
}

bool GameReader::write_bytes(uintptr_t address, const void* buffer, size_t size) const {
#ifdef _WIN32
    SIZE_T bytes_written = 0;
    return WriteProcessMemory(process_, reinterpret_cast<LPVOID>(address),
                             buffer, size, &bytes_written) && bytes_written == size;
#else
    return false;
#endif
}

uintptr_t GameReader::resolve_chain(uintptr_t base, const std::vector<uint32_t>& chain) const {
    uintptr_t addr = base;
    for (auto off : chain) {
        addr = rpm<uintptr_t>(addr + off);
        if (!addr) return 0;
    }
    return addr;
}

uintptr_t GameReader::pattern_scan(const char* signature, const char* module_name) {
#ifdef _WIN32
    uintptr_t mod_base = module_name ? get_module_base(module_name) : base_address_;
    if (!mod_base) return 0;

    MODULEINFO mod_info{};
    HMODULE hmod = reinterpret_cast<HMODULE>(mod_base);
    if (!GetModuleInformation(process_, hmod, &mod_info, sizeof(mod_info))) {
        mod_info.SizeOfImage = 0x8000000; // 128MB fallback — MW4 is big
    }

    // Parse signature
    std::vector<std::pair<uint8_t, bool>> pattern;
    const char* p = signature;
    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;
        if (*p == '?') {
            pattern.push_back({0, false});
            while (*p == '?') p++;
        } else {
            char hex[3] = {p[0], p[1], 0};
            pattern.push_back({static_cast<uint8_t>(strtoul(hex, nullptr, 16)), true});
            p += 2;
        }
    }

    if (pattern.empty()) return 0;

    constexpr size_t CHUNK = 0x10000;
    std::vector<uint8_t> buffer(CHUNK);

    for (size_t off = 0; off < mod_info.SizeOfImage; off += CHUNK - pattern.size()) {
        size_t read_sz = std::min(CHUNK, static_cast<size_t>(mod_info.SizeOfImage - off));
        if (!read_bytes(mod_base + off, buffer.data(), read_sz)) continue;

        for (size_t i = 0; i <= read_sz - pattern.size(); i++) {
            bool found = true;
            for (size_t j = 0; j < pattern.size(); j++) {
                if (pattern[j].second && buffer[i + j] != pattern[j].first) {
                    found = false;
                    break;
                }
            }
            if (found) return mod_base + off + i;
        }
    }
#endif
    return 0;
}

} // namespace mw4

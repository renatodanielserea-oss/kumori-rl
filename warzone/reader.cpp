#include "warzone/reader.h"
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#endif

namespace warzone {

GameReader::GameReader() {}
GameReader::~GameReader() { detach(); }

bool GameReader::attach(const std::string& process_name) {
#ifdef _WIN32
    if (!find_process(process_name)) return false;

    process_ = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid_);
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
    uintptr_t refdef_ptr = rpm<uintptr_t>(base_address_ + offsets::REFDEF);
    if (!refdef_ptr) return false;
    return rpm_safe(refdef_ptr + offsets::REFDEF_VIEW_ORIGIN, out);
}

bool GameReader::read_view_angles(Vec2& out) {
    return rpm_safe(base_address_ + offsets::VIEW_ANGLES, out);
}

bool GameReader::read_players(std::vector<Player>& out, int& local_team) {
    out.clear();
    local_team = -1;

    uintptr_t ci_enc = rpm<uintptr_t>(base_address_ + offsets::CLIENT_INFO);
    uintptr_t ci = decrypt_client_info(ci_enc);
    if (!ci) return false;

    uintptr_t cb_enc = rpm<uintptr_t>(ci + offsets::CLIENT_INFO_BASE);
    uintptr_t cb = decrypt_client_base(cb_enc);
    if (cb) {
        local_team = rpm<int32_t>(cb + offsets::ENTITY_TEAM);
    }

    uintptr_t entity_array = base_address_ + offsets::CLIENT_INFO_ARRAY;

    for (int i = 0; i < offsets::MAX_PLAYERS; i++) {
        uintptr_t ent = rpm<uintptr_t>(entity_array + i * offsets::CLIENT_STRIDE);
        if (!ent) continue;

        int32_t valid = rpm<int32_t>(ent + offsets::ENTITY_VALID);
        if (!valid) continue;

        int32_t alive = rpm<int32_t>(ent + offsets::ENTITY_ALIVE);
        if (alive <= 0) continue;

        Player p;
        p.index = i;
        p.valid = true;
        p.alive = true;
        p.team  = rpm<int32_t>(ent + offsets::ENTITY_TEAM);

        rpm_safe(ent + offsets::ENTITY_POSITION, p.position);
        p.stance = static_cast<Stance>(rpm<int32_t>(ent + offsets::ENTITY_STANCE));

        out.push_back(p);
    }

    return true;
}

bool GameReader::read_bone_pos(int entity_index, uint32_t bone_id, Vec3& out) {
    uintptr_t bone_enc = rpm<uintptr_t>(base_address_ + offsets::BONE_BASE);
    uintptr_t bone_base = decrypt_bone_base(bone_enc);
    if (!bone_base) return false;

    uintptr_t entity_bones = bone_base + entity_index * offsets::BONE_STRIDE;
    constexpr size_t BONE_SIZE = 0x20;
    uintptr_t bone_addr = entity_bones + bone_id * BONE_SIZE;

    float matrix[3][4];
    if (!read_bytes(bone_addr, matrix, sizeof(matrix))) return false;

    out.x = matrix[0][3];
    out.y = matrix[1][3];
    out.z = matrix[2][3];
    return true;
}

bool GameReader::is_ads() {
    if (offsets::LOCAL_IS_ADS != 0) {
        return rpm<int32_t>(base_address_ + offsets::LOCAL_IS_ADS) != 0;
    }
#ifdef _WIN32
    return (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
#else
    return false;
#endif
}

bool GameReader::is_firing() {
    if (offsets::LOCAL_IS_FIRING != 0) {
        return rpm<int32_t>(base_address_ + offsets::LOCAL_IS_FIRING) != 0;
    }
#ifdef _WIN32
    return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
#else
    return false;
#endif
}

// ---- IW pointer decryption stubs ----
// PLACEHOLDER — reverse these per-patch

uintptr_t GameReader::decrypt_client_info(uintptr_t encrypted) const {
    if (!encrypted) return 0;
    return encrypted;
}

uintptr_t GameReader::decrypt_client_base(uintptr_t encrypted) const {
    if (!encrypted) return 0;
    return encrypted;
}

uintptr_t GameReader::decrypt_bone_base(uintptr_t encrypted) const {
    if (!encrypted) return 0;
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

} // namespace warzone

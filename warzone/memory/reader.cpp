#include "memory/reader.h"
#include <tlhelp32.h>
#include <psapi.h>
#include <winternl.h>

namespace kumori::wz {

bool RPMReader::attach(const std::string& process_name) {
    detach();

    pid_ = find_pid(process_name);
    if (!pid_) return false;

    process_ = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE |
                           PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION,
                           FALSE, pid_);
    if (!process_) return false;

    base_ = find_module_base(pid_, process_name);
    if (!base_) {
        detach();
        return false;
    }

    // Read PEB address
    PROCESS_BASIC_INFORMATION pbi{};
    ULONG len = 0;
    using NtQueryFn = NTSTATUS(WINAPI*)(HANDLE, PROCESSINFOCLASS, PVOID, ULONG, PULONG);
    auto NtQueryInformationProcess = reinterpret_cast<NtQueryFn>(
        GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationProcess"));

    if (NtQueryInformationProcess &&
        NtQueryInformationProcess(process_, ProcessBasicInformation,
                                  &pbi, sizeof(pbi), &len) == 0) {
        peb_ = reinterpret_cast<uintptr_t>(pbi.PebBaseAddress);
    }

    return true;
}

void RPMReader::detach() {
    if (process_) {
        CloseHandle(process_);
        process_ = nullptr;
    }
    pid_ = 0;
    base_ = 0;
    peb_ = 0;
}

bool RPMReader::read_raw(uintptr_t addr, void* buf, size_t size) const {
    if (!process_) return false;
    SIZE_T bytes_read = 0;
    return ReadProcessMemory(process_, reinterpret_cast<LPCVOID>(addr),
                             buf, size, &bytes_read) && bytes_read == size;
}

bool RPMReader::write_raw(uintptr_t addr, const void* buf, size_t size) const {
    if (!process_) return false;
    SIZE_T bytes_written = 0;
    return WriteProcessMemory(process_, reinterpret_cast<LPVOID>(addr),
                              buf, size, &bytes_written) && bytes_written == size;
}

uintptr_t RPMReader::pattern_scan(const char* pattern, const char* mask,
                                   uintptr_t start, size_t size) const {
    std::vector<uint8_t> buf(size);
    if (!read_raw(start, buf.data(), size)) return 0;

    size_t mask_len = strlen(mask);
    for (size_t i = 0; i <= size - mask_len; i++) {
        bool found = true;
        for (size_t j = 0; j < mask_len; j++) {
            if (mask[j] == 'x' && buf[i + j] != static_cast<uint8_t>(pattern[j])) {
                found = false;
                break;
            }
        }
        if (found) return start + i;
    }
    return 0;
}

DWORD RPMReader::find_pid(const std::string& name) const {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32 pe{};
    pe.dwSize = sizeof(pe);

    if (Process32First(snap, &pe)) {
        do {
            if (name == pe.szExeFile) {
                CloseHandle(snap);
                return pe.th32ProcessID;
            }
        } while (Process32Next(snap, &pe));
    }

    CloseHandle(snap);
    return 0;
}

uintptr_t RPMReader::find_module_base(DWORD pid, const std::string& name) const {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    MODULEENTRY32 me{};
    me.dwSize = sizeof(me);

    if (Module32First(snap, &me)) {
        do {
            if (name == me.szModule) {
                CloseHandle(snap);
                return reinterpret_cast<uintptr_t>(me.modBaseAddr);
            }
        } while (Module32Next(snap, &me));
    }

    CloseHandle(snap);
    return 0;
}

} // namespace kumori::wz

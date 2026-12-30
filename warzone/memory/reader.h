#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <windows.h>

namespace kumori::wz {

class MemoryReader {
public:
    virtual ~MemoryReader() = default;

    virtual bool attach(const std::string& process_name) = 0;
    virtual void detach() = 0;
    virtual bool is_attached() const = 0;

    virtual uintptr_t base_address() const = 0;
    virtual uintptr_t peb_address() const = 0;

    virtual bool read_raw(uintptr_t addr, void* buf, size_t size) const = 0;
    virtual bool write_raw(uintptr_t addr, const void* buf, size_t size) const = 0;

    template<typename T>
    T read(uintptr_t addr) const {
        T val{};
        read_raw(addr, &val, sizeof(T));
        return val;
    }

    template<typename T>
    bool write(uintptr_t addr, const T& val) const {
        return write_raw(addr, &val, sizeof(T));
    }

    std::string read_string(uintptr_t addr, size_t max_len = 64) const {
        std::vector<char> buf(max_len + 1, 0);
        read_raw(addr, buf.data(), max_len);
        return std::string(buf.data());
    }

    uintptr_t resolve_chain(uintptr_t base, const std::vector<uintptr_t>& chain) const {
        uintptr_t addr = base;
        for (size_t i = 0; i < chain.size(); i++) {
            addr = read<uintptr_t>(addr + chain[i]);
            if (!addr) return 0;
        }
        return addr;
    }

    virtual uintptr_t pattern_scan(const char* pattern, const char* mask,
                                   uintptr_t start, size_t size) const = 0;
};

class RPMReader : public MemoryReader {
public:
    bool attach(const std::string& process_name) override;
    void detach() override;
    bool is_attached() const override { return process_ != nullptr; }

    uintptr_t base_address() const override { return base_; }
    uintptr_t peb_address() const override { return peb_; }

    bool read_raw(uintptr_t addr, void* buf, size_t size) const override;
    bool write_raw(uintptr_t addr, const void* buf, size_t size) const override;

    uintptr_t pattern_scan(const char* pattern, const char* mask,
                           uintptr_t start, size_t size) const override;

private:
    HANDLE process_ = nullptr;
    DWORD pid_ = 0;
    uintptr_t base_ = 0;
    uintptr_t peb_ = 0;

    DWORD find_pid(const std::string& name) const;
    uintptr_t find_module_base(DWORD pid, const std::string& name) const;
};

} // namespace kumori::wz

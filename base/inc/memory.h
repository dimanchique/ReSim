#pragma once

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <vector>

#include "core/compilers_macro.h"
#include "core/types.h"
#include "io_device.h"

/**
 * @class Memory
 * @brief Contiguous byte-addressable memory device.
 * @details The size is expressed in bytes. Reads/writes outside the allocated
 * range are ignored (reads return 0xFF) instead of touching foreign memory.
 * The class owns its storage and is therefore move-only.
 */
template<typename BusWidth>
class Memory : public IO_Device<BusWidth> {
private:
    std::vector<BYTE> mem;
    BYTE outOfRange = 0xFF;

public:
    explicit Memory(const std::size_t bytes = 1024) : mem(bytes) {}

    Memory(const Memory&) = delete;
    Memory& operator=(const Memory&) = delete;
    Memory(Memory&&) noexcept = default;
    Memory& operator=(Memory&&) noexcept = default;

    ~Memory() override = default;

    std::size_t Size() const noexcept override { return mem.size(); }

    void Reset() {
        std::fill(mem.begin(), mem.end(), 0xFF);
    }

    bool SetMemory(const char *data, std::size_t &numBytes, const std::size_t startAddress = 0) {
        if (!data || startAddress >= mem.size())
            return false;

        const std::size_t available = mem.size() - startAddress;
        if (numBytes > available)
            numBytes = available;
        if (numBytes == 0)
            return false;

        std::memcpy(mem.data() + startAddress, data, numBytes);
        return true;
    }

    FORCE_INLINE BYTE &operator[](BusWidth address) override {
        const std::size_t index = static_cast<std::size_t>(address);
        if (index >= mem.size())
            return outOfRange;
        return mem[index];
    }

    FORCE_INLINE BYTE Read(BusWidth address) const override {
        const std::size_t index = static_cast<std::size_t>(address);
        return index < mem.size() ? mem[index] : 0xFF;
    }

    FORCE_INLINE void Write(BusWidth address, BYTE value) override {
        const std::size_t index = static_cast<std::size_t>(address);
        if (index < mem.size())
            mem[index] = value;
    }
};

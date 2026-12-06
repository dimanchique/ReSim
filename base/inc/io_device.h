#pragma once

#include <cstddef>

#include "core/types.h"

template<typename BusWidth>
class IO_Device {
public:
    virtual ~IO_Device() = default;

    virtual BYTE Read(BusWidth address) const = 0;
    virtual void Write(BusWidth address, BYTE value) = 0;

    // Optional addressable span in bytes. Zero means "not specified" (e.g. a
    // port device or a register window). Memory-like devices override this so
    // Bus::Attach can reject mappings past the end of the backing storage.
    virtual std::size_t Size() const noexcept { return 0; }

    // Default indexer for devices without their own storage.
    virtual BYTE &operator[](BusWidth address) { (void)address; return dummy; };

private:
    BYTE dummy{};
};

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/types.h"
#include "io_device.h"

// Routes each address to at most one IO device.
//
// The address space is kept as a sorted vector of non-overlapping intervals
//   [start, end) -> device
// where the absence of an interval denotes an unmapped gap. Keys are uint64_t
// so the exclusive end of the widest supported range (0xFFFFFFFF + 1) never
// wraps.
//
// Lookups use a binary search over contiguous storage, which is friendlier to
// the hot path than a node-based std::map. Attach/Detach rebuild the (small)
// region list and coalesce adjacent intervals that share a device.
template<typename BusWidth>
class Bus {
public:
    using Key = uint64_t;

    struct Region {
        Key start;                  // inclusive
        Key end;                    // exclusive
        IO_Device<BusWidth>* dev;   // never null in this container
    };

    // Map [startAddr, endAddr] (inclusive endpoints) to io_device. Any part of
    // an older range that overlaps is trimmed/split, so a device never serves
    // addresses outside the range it was attached to. An invalid (reversed)
    // range is ignored. Passing nullptr detaches the range.
    // @return False when the range is reversed or exceeds a device that
    //         reports an addressable Size(); regions are left unchanged then.
    bool Attach(IO_Device<BusWidth>* io_device, BusWidth startAddr, BusWidth endAddr) {
        if (startAddr > endAddr)
            return false;

        const Key start = static_cast<Key>(startAddr);
        const Key end = static_cast<Key>(endAddr) + 1;  // exclusive, no wrap

        if (io_device != nullptr && io_device->Size() != 0 &&
            end > static_cast<Key>(io_device->Size()))
            return false;

        std::vector<Region> next;
        next.reserve(regions.size() + 2);

        for (const Region& region : regions) {
            if (region.end <= start || region.start >= end) {
                next.push_back(region);
                continue;
            }

            // Preserve the left fragment, if any.
            if (region.start < start)
                next.push_back(Region{region.start, start, region.dev});
            // Preserve the right fragment, if any.
            if (region.end > end)
                next.push_back(Region{end, region.end, region.dev});
        }

        if (io_device != nullptr)
            next.push_back(Region{start, end, io_device});

        Normalize(next);
        regions.swap(next);
        return true;
    }

    // Make [startAddr, endAddr] (inclusive) unmapped again.
    void Detach(BusWidth startAddr, BusWidth endAddr) {
        (void) Attach(nullptr, startAddr, endAddr);
    }

    // Devices are non-owning: every attached IO_Device must outlive this Bus.
    void Write(BusWidth address, BYTE value) {
        if (auto dev = FindDevice(address))
            dev->Write(address, value);
    }

    BYTE Read(BusWidth address) const {
        if (auto dev = FindDevice(address))
            return dev->Read(address);
        return 0xFF;
    }

    // Diagnostics: number of non-overlapping mapped intervals. Adjacent
    // intervals with the same device are coalesced by Attach/Detach.
    std::size_t RegionCount() const noexcept { return regions.size(); }

private:
    static void Normalize(std::vector<Region>& list) {
        std::sort(list.begin(), list.end(),
                  [](const Region& a, const Region& b) { return a.start < b.start; });

        std::vector<Region> merged;
        merged.reserve(list.size());
        for (const Region& region : list) {
            if (!merged.empty() &&
                merged.back().dev == region.dev &&
                merged.back().end >= region.start) {
                if (region.end > merged.back().end)
                    merged.back().end = region.end;
            } else {
                merged.push_back(region);
            }
        }
        list.swap(merged);
    }

    IO_Device<BusWidth>* FindDevice(BusWidth address) const {
        const Key key = static_cast<Key>(address);

        // First region whose start is greater than key; the candidate is the
        // one immediately before it.
        auto it = std::upper_bound(
            regions.begin(), regions.end(), key,
            [](const Key value, const Region& region) { return value < region.start; });

        if (it == regions.begin())
            return nullptr;
        --it;

        if (key < it->end)
            return it->dev;
        return nullptr;
    }

    std::vector<Region> regions;
};

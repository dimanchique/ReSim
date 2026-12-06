#include <gtest/gtest.h>
#include <type_traits>

#include "bus.h"
#include "memory.h"

static_assert(std::has_virtual_destructor_v<IO_Device<WORD>>);
static_assert(!std::is_copy_constructible_v<Memory<WORD>>);
static_assert(std::is_move_constructible_v<Memory<WORD>>);

class FakeIO : public IO_Device<WORD> {
public:
    BYTE Read(WORD address) const override { return lastRead = 0xA5; }
    void Write(WORD address, BYTE value) override { lastWrite = value; writtenAt = address; }

    mutable BYTE lastRead = 0;
    BYTE lastWrite = 0;
    WORD writtenAt = 0;
};

// Mock with call counters and a distinct return value per instance.
template<typename W>
class CountingIO : public IO_Device<W> {
public:
    explicit CountingIO(BYTE value) : value(value) {}

    BYTE Read(W address) const override {
        ++readCalls;
        lastReadAddress = address;
        return value;
    }

    void Write(W address, BYTE byte) override {
        ++writeCalls;
        lastWriteAddress = address;
        lastWriteValue = byte;
    }

    BYTE value;
    mutable int readCalls = 0;
    int writeCalls = 0;
    mutable W lastReadAddress = 0;
    W lastWriteAddress = 0;
    BYTE lastWriteValue = 0;
};

// A device that deliberately uses the default (base-class) operator[].
class DefaultIndexIO : public IO_Device<WORD> {
public:
    BYTE Read(WORD) const override { return 0; }
    void Write(WORD, BYTE) override {}
};

TEST(BusMemoryUnit, MemoryReadsAndWritesBytes) {
    Memory<WORD> mem(1024);
    mem.Reset();
    mem.Write(0x0010, 0x42);
    EXPECT_EQ(mem.Read(0x0010), 0x42);
    EXPECT_EQ(mem.Size(), 1024u);
}

TEST(BusMemoryUnit, AttachRejectsRangeBeyondDeviceSize) {
    Memory<WORD> mem(1024);
    mem.Reset();
    Bus<WORD> bus;

    EXPECT_FALSE(bus.Attach(&mem, 0x0000, 0xFFFF));
    EXPECT_EQ(bus.RegionCount(), 0u);

    EXPECT_TRUE(bus.Attach(&mem, 0x0000, 0x03FF));
    EXPECT_EQ(bus.RegionCount(), 1u);
}

TEST(BusMemoryUnit, MemoryOutOfRangeAccessIsSafe) {
    Memory<WORD> mem(1024);
    mem.Reset();

    EXPECT_EQ(mem.Read(1024), 0xFF);
    EXPECT_NO_THROW(mem.Write(1024, 0x42));
    EXPECT_EQ(mem.Read(0), 0xFF);

    // The default operator[] returns a per-instance scratch byte for OOB
    // indices; it must not corrupt the backing store.
    mem[1024] = 0x11;
    EXPECT_EQ(mem.Read(1024), 0xFF);
}

TEST(BusMemoryUnit, SetMemoryRejectsOutOfRangeStart) {
    Memory<WORD> mem(64);
    mem.Reset();

    char byte = 0x42;
    std::size_t one = 1;
    EXPECT_FALSE(mem.SetMemory(&byte, one, 64));
    EXPECT_EQ(one, 1u);

    one = 1;
    EXPECT_TRUE(mem.SetMemory(&byte, one, 63));
}

TEST(BusMemoryUnit, UnmappedBusReadReturnsFF) {
    Bus<WORD> bus;
    EXPECT_EQ(bus.Read(0x1234), 0xFF);
    EXPECT_NO_THROW(bus.Write(0x1234, 0x42));
}

TEST(BusMemoryUnit, DeviceWindowOverridesMemory) {
    Memory<WORD> mem(1024);
    mem.Reset();
    mem.Write(0x0100, 0x11);

    FakeIO io;
    Bus<WORD> bus;
    bus.Attach(&mem, 0x0000, 0x03FF);
    bus.Attach(&io, 0x0100, 0x0100);

    EXPECT_EQ(bus.Read(0x0100), 0xA5);  // device, not RAM
    EXPECT_EQ(mem.Read(0x0100), 0x11);  // RAM keeps its own value

    bus.Write(0x0100, 0x77);
    EXPECT_EQ(io.lastWrite, 0x77);
    EXPECT_EQ(io.writtenAt, 0x0100);
}

TEST(BusMemoryUnit, MultiByteDeviceDoesNotLeakPastEnd) {
    Memory<WORD> mem(1024);
    mem.Reset();
    mem.Write(0x0102, 0x33);

    CountingIO<WORD> io(0xA5);
    Bus<WORD> bus;
    bus.Attach(&mem, 0x0000, 0x03FF);
    bus.Attach(&io, 0x0100, 0x0101);

    EXPECT_EQ(bus.Read(0x0100), 0xA5);
    EXPECT_EQ(bus.Read(0x0101), 0xA5);
    const int callsBefore = io.readCalls;
    EXPECT_EQ(bus.Read(0x0102), 0x33);  // back to memory, not the device
    EXPECT_EQ(io.readCalls, callsBefore);
    EXPECT_EQ(bus.Read(0x03FF), 0xFF);  // memory was reset
}

TEST(BusMemoryUnit, AdjacentRangesWithSameDeviceAreCoalesced) {
    CountingIO<WORD> io(0x11);
    Bus<WORD> bus;
    bus.Attach(&io, 0x0100, 0x01FF);
    bus.Attach(&io, 0x0200, 0x02FF);

    EXPECT_EQ(bus.RegionCount(), 1u);
    EXPECT_EQ(bus.Read(0x0100), 0x11);
    EXPECT_EQ(bus.Read(0x02FF), 0x11);
}

TEST(BusMemoryUnit, DetachSplitsCoalescedRegion) {
    CountingIO<WORD> io(0x11);
    Bus<WORD> bus;
    bus.Attach(&io, 0x0100, 0x02FF);

    bus.Detach(0x0180, 0x01FF);

    EXPECT_EQ(bus.RegionCount(), 2u);
    EXPECT_EQ(bus.Read(0x017F), 0x11);
    EXPECT_EQ(bus.Read(0x0180), 0xFF);
    EXPECT_EQ(bus.Read(0x01FF), 0xFF);
    EXPECT_EQ(bus.Read(0x0200), 0x11);
}

TEST(BusMemoryUnit, GapBetweenDevicesIsUnmapped) {
    CountingIO<WORD> io1(0x11);
    CountingIO<WORD> io2(0x22);
    Bus<WORD> bus;
    bus.Attach(&io1, 0x0010, 0x0010);
    bus.Attach(&io2, 0x0020, 0x0020);

    EXPECT_EQ(bus.Read(0x0015), 0xFF);
    EXPECT_EQ(io1.readCalls, 0);
    EXPECT_EQ(io2.readCalls, 0);

    EXPECT_NO_THROW(bus.Write(0x0015, 0x42));
    EXPECT_EQ(io1.writeCalls, 0);
    EXPECT_EQ(io2.writeCalls, 0);

    EXPECT_EQ(bus.Read(0x0010), 0x11);
    EXPECT_EQ(bus.Read(0x0020), 0x22);
}

TEST(BusMemoryUnit, AttachAtZeroDoesNotAliasHighAddresses) {
    Memory<WORD> mem(1024);
    mem.Reset();
    CountingIO<WORD> io(0x5A);
    Bus<WORD> bus;
    bus.Attach(&mem, 0x0000, 0x03FF);
    bus.Attach(&io, 0x0000, 0x0000);

    EXPECT_EQ(bus.Read(0x0000), 0x5A);
    EXPECT_EQ(bus.Read(0x0400), 0xFF);
    EXPECT_EQ(bus.Read(0x0500), 0xFF);
    EXPECT_EQ(bus.Read(0xFFFF), 0xFF);
}

TEST(BusMemoryUnit, DeviceEndingAtMaxDoesNotAliasZero) {
    // WORD: a device ending at 0xFFFF must not touch address 0.
    CountingIO<WORD> high(0x77);
    Bus<WORD> bus16;
    bus16.Attach(&high, 0x1000, 0xFFFF);
    EXPECT_EQ(bus16.Read(0x0000), 0xFF);
    EXPECT_EQ(bus16.Read(0xFFFF), 0x77);

    // Then a full-space RAM plus a top-of-space device still leaves 0 to RAM.
    Memory<WORD> mem16(64 * 1024);
    mem16.Reset();
    mem16.Write(0x0000, 0x3C);
    CountingIO<WORD> io16(0x88);
    Bus<WORD> bus16b;
    bus16b.Attach(&mem16, 0x0000, 0xFFFF);
    bus16b.Attach(&io16, 0xFF00, 0xFFFF);
    EXPECT_EQ(bus16b.Read(0x0000), 0x3C);
    EXPECT_EQ(bus16b.Read(0xFF00), 0x88);

    // DWORD: same story at the 32-bit boundary (0xFFFFFFFF + 1 must not wrap).
    CountingIO<DWORD> high32(0x77);
    Bus<DWORD> bus32;
    bus32.Attach(&high32, 0xFFFF0000u, 0xFFFFFFFFu);
    EXPECT_EQ(bus32.Read(0u), 0xFF);
    EXPECT_EQ(bus32.Read(0xFFFFFFFFu), 0x77);

    Memory<DWORD> mem32(1024);
    mem32.Reset();
    mem32.Write(0, 0x3C);
    CountingIO<DWORD> io32(0x88);
    Bus<DWORD> bus32b;
    bus32b.Attach(&mem32, 0u, 0x3FFu);
    bus32b.Attach(&io32, 0xFFFF0000u, 0xFFFFFFFFu);
    EXPECT_EQ(bus32b.Read(0u), 0x3C);
    EXPECT_EQ(bus32b.Read(0xFFFFFFFFu), 0x88);
}

TEST(BusMemoryUnit, OverlappingAttachFullyOverrides) {
    CountingIO<WORD> io1(0x11);
    CountingIO<WORD> io2(0x22);
    Bus<WORD> bus;
    bus.Attach(&io1, 0x0100, 0x0100);
    bus.Attach(&io2, 0x00F0, 0x0110);

    for (WORD address = 0x00F0; address <= 0x0110; ++address)
        EXPECT_EQ(bus.Read(address), 0x22) << "address " << address;
    EXPECT_EQ(io1.readCalls, 0);
    EXPECT_EQ(bus.Read(0x0111), 0xFF);
}

TEST(BusMemoryUnit, NestedRangeRestoresOuterDevice) {
    Memory<WORD> mem(1024);
    mem.Reset();
    mem.Write(0x0201, 0x33);
    CountingIO<WORD> io1(0x11);
    CountingIO<WORD> io2(0x22);
    Bus<WORD> bus;
    bus.Attach(&mem, 0x0000, 0x03FF);
    bus.Attach(&io1, 0x0100, 0x0200);
    bus.Attach(&io2, 0x0120, 0x0180);

    for (WORD address = 0x0181; address <= 0x0200; ++address)
        EXPECT_EQ(bus.Read(address), 0x11) << "address " << address;
    for (WORD address = 0x0120; address <= 0x0180; ++address)
        EXPECT_EQ(bus.Read(address), 0x22) << "address " << address;
    EXPECT_EQ(bus.Read(0x0201), 0x33);  // back to the outer RAM
    EXPECT_EQ(io1.readCalls, 128);
}

TEST(BusMemoryUnit, AdjacentRangesAtExactEnd) {
    CountingIO<WORD> io1(0x11);
    CountingIO<WORD> io2(0x22);
    Bus<WORD> bus;
    bus.Attach(&io1, 0x0010, 0x001F);
    bus.Attach(&io2, 0x0020, 0x002F);

    EXPECT_EQ(bus.Read(0x000F), 0xFF);
    EXPECT_EQ(bus.Read(0x0010), 0x11);
    EXPECT_EQ(bus.Read(0x001F), 0x11);
    EXPECT_EQ(bus.Read(0x0020), 0x22);
    EXPECT_EQ(bus.Read(0x002F), 0x22);
    EXPECT_EQ(bus.Read(0x0030), 0xFF);
    EXPECT_EQ(io1.readCalls, 2);
    EXPECT_EQ(io2.readCalls, 2);
}

TEST(BusMemoryUnit, DeviceIndexerIsPerInstance) {
    DefaultIndexIO a;
    DefaultIndexIO b;
    a[0x0010] = 0x77;
    EXPECT_EQ(a[0x0010], 0x77);
    EXPECT_EQ(b[0x0010], 0x00);  // must not see a's dummy
}

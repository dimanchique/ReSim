#include <gtest/gtest.h>

#include "I8086.h"
#include "bus.h"
#include "memory.h"

namespace {

// Counts accesses to the instruction-stream byte it is mapped over.
class CountingDevice : public IO_Device<DWORD> {
public:
    explicit CountingDevice(BYTE value) : value(value) {}

    BYTE Read(DWORD) const override {
        ++reads;
        return value;
    }

    void Write(DWORD, BYTE) override {}

    BYTE value;
    mutable int reads = 0;
};

}  // namespace

TEST(I8086ModRMUnit, ModRMByteIsFetchedOnlyOnce) {
    Memory<DWORD> mem(1024 * 1024);
    mem.Reset();

    Bus<DWORD> bus;
    bus.Attach(&mem, 0, 0xFFFFF);

    I8086 cpu;
    cpu.SetBusInstance(&bus);
    cpu.Reset();
    cpu.CS = 0x1000;
    cpu.DS = 0x0000;
    cpu.PC = 0x1000;

    const DWORD opcodeAddress = EFFECTIVE_ADDRESS(cpu.PC, cpu.CS);
    const DWORD modRMAddress = opcodeAddress + 1;
    const DWORD immediateAddress = opcodeAddress + 2;

    // C6 /0: MOV Eb, Ib. ModRM 0xC0 selects AL, and the immediate is 0x42.
    mem.Write(opcodeAddress, 0xC6);
    mem.Write(immediateAddress, 0x42);

    CountingDevice modRM(0xC0);
    bus.Attach(&modRM, modRMAddress, modRMAddress);

    ASSERT_TRUE(cpu.Step() == StepResult::Ok);

    EXPECT_EQ(modRM.reads, 1) << "the ModRM byte must be read exactly once";
    EXPECT_EQ(cpu.AL, 0x42);
    EXPECT_EQ(cpu.PC, 0x1003);
}

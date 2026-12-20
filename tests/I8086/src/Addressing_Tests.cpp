#include <gtest/gtest.h>
#include <initializer_list>

#include "I8086.h"
#include "I8086_TestHelpers.h"
#include "bus.h"
#include "memory.h"
#include "io_device.h"

// Physical-address conformance for the 8086's 20-bit bus.
//
// A segment:offset pair resolves as (offset + segment * 16) mod 2^20, while the
// offset itself is only 16 bits. Both wraps are real hardware behaviour and
// must not leak outside the 1 MiB address space: before this was fixed the
// macro returned plain integers, so segment 0xFFFF:0x0010 read address 0x100000
// (out of range -> 0xFF) instead of wrapping to 0x00000.
namespace {

// Catches any bus cycle that escapes the 8086's 1 MiB physical address space.
class OutOfRangeProbe : public IO_Device<DWORD> {
public:
    mutable U32 reads = 0;
    U32 writes = 0;

    BYTE Read(DWORD) const override {
        ++reads;
        return 0x5A;
    }

    void Write(DWORD, BYTE) override { ++writes; }
};

}  // namespace

class I8086_AddressingFixture : public testing::Test {
protected:
    Memory<DWORD> mem{1024 * 1024};
    I8086 cpu{};
    Bus<DWORD> bus{};

    static constexpr WORD CODE_OFFSET = 0x1000;

    void SetUp() override {
        mem.Reset();
        cpu.Reset();
        cpu.SetStopPredicate(&I8086_StopAtHlt);
        bus.Attach(&mem, 0x0000, 0x000FFFFF);
        cpu.SetBusInstance(&bus);
    }

    void load(const DWORD address, std::initializer_list<BYTE> bytes) {
        DWORD cursor = address;
        for (BYTE b : bytes)
            mem[cursor & I8086_PHYSICAL_ADDRESS_MASK] = b, ++cursor;
    }
};

TEST_F(I8086_AddressingFixture, PhysicalAddressUses20BitWrap) {
    EXPECT_EQ(EFFECTIVE_ADDRESS(0x0010, 0xFFFF), 0x00000u);
    EXPECT_EQ(EFFECTIVE_ADDRESS(0x0020, 0xFFFF), 0x00010u);
    EXPECT_EQ(EFFECTIVE_ADDRESS(0xFFFF, 0xFFFF), 0x0FFEFu);

    // The offset operand is 16-bit: 0x10010 + 0x1000 == 0x00010 + 0x1000.
    EXPECT_EQ(EFFECTIVE_ADDRESS(0x10010, 0x1000), EFFECTIVE_ADDRESS(0x0010, 0x1000));
}

TEST_F(I8086_AddressingFixture, InstructionFetchWrapsAt21stBit) {
    // CS:IP = FFFF:0010 aliases physical 0x00000.
    load(0x00000, {0xB0, 0x42});  // MOV AL, 0x42
    cpu.CS = 0xFFFF;
    cpu.PC = 0x0010;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.AL, 0x42);
    EXPECT_EQ(cpu.PC, 0x0012);
}

TEST_F(I8086_AddressingFixture, DirectMemoryOperandWrapsWithDataSegment) {
    // A0 20 00 = MOV AL, [0x0020] through DS=0xFFFF -> physical 0x00010.
    load(EFFECTIVE_ADDRESS(CODE_OFFSET, 0x1000), {0xA0, 0x20, 0x00});
    cpu.CS = 0x1000;
    cpu.PC = CODE_OFFSET;
    cpu.DS = 0xFFFF;
    mem[0x00010] = 0x5A;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.AL, 0x5A);
}

TEST_F(I8086_AddressingFixture, WordReadWrapsFromTopOfMemoryToZero) {
    mem[0xFFFFF] = 0x34;
    mem[0x00000] = 0x12;

    EXPECT_EQ(cpu.Read<WORD>(0xFFFFF), 0x1234);
}

TEST_F(I8086_AddressingFixture, WordWriteWrapsFromTopOfMemoryToZero) {
    mem[0xFFFFF] = 0xFF;
    mem[0x00000] = 0xFF;

    cpu.Write<WORD>(0xFFFFF, 0xBEEF);
    EXPECT_EQ(mem[0xFFFFF], 0xEF);
    EXPECT_EQ(mem[0x00000], 0xBE);
}

TEST_F(I8086_AddressingFixture, PushWrapsStackPointerAndPhysicalAddress) {
    // SS:SP = 1000:0000. The first half goes to FFFF, which is physical
    // 0x1FFFF -- not 0x0FFFF as a naive decrement of the physical address does.
    cpu.SS = 0x1000;
    cpu.SP = 0x0000;

    cpu.PushDataToStack(0xBEEF);

    EXPECT_EQ(cpu.SP, 0xFFFE);
    EXPECT_EQ(mem[0x1FFFF], 0xBE);
    EXPECT_EQ(mem[0x1FFFE], 0xEF);

    EXPECT_EQ(cpu.PopDataFromStack(), 0xBEEF);
    EXPECT_EQ(cpu.SP, 0x0000);
}

TEST_F(I8086_AddressingFixture, PushWrapsSegmentBaseToo) {
    // SS:SP = FFFF:0020 aliases 0x00000: the first SP decrement reaches
    // 0x001F, so offset 0x001F + 0xFFFF0 wraps to physical 0x0000F.
    cpu.SS = 0xFFFF;
    cpu.SP = 0x0020;

    cpu.PushDataToStack(0x1234);

    EXPECT_EQ(cpu.SP, 0x001E);
    EXPECT_EQ(mem[0x0000F], 0x12);
    EXPECT_EQ(mem[0x0000E], 0x34);
}

TEST_F(I8086_AddressingFixture, PopWrapsAtTopOfMemory) {
    cpu.SS = 0x1000;
    cpu.SP = 0xFFFE;

    cpu.PushDataToStack(0xCAFE);

    EXPECT_EQ(cpu.SP, 0xFFFC);
    EXPECT_EQ(cpu.PopDataFromStack(), 0xCAFE);
    EXPECT_EQ(cpu.SP, 0xFFFE);
}

TEST_F(I8086_AddressingFixture, LeaReturnsWrapped16BitOffset) {
    // 8D 87 20 00: LEA AX, [BX + 0x0020]. BX + disp wraps in 16 bits, while
    // the memory operand itself is only used to pick the EA mode.
    load(EFFECTIVE_ADDRESS(CODE_OFFSET, 0x1000), {0x8D, 0x87, 0x20, 0x00});
    cpu.CS = 0x1000;
    cpu.PC = CODE_OFFSET;
    cpu.DS = 0x1000;
    cpu.BX = 0xFFF0;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.AX, 0x0010);
}

TEST_F(I8086_AddressingFixture, IndirectFarPointerWrapsAtTopOfMemory) {
    // FF 2F = JMP FAR [BX]. The four-byte pointer starts at 0xFFFFF, so the
    // segment half lives at 0x00001..0x00002.
    load(EFFECTIVE_ADDRESS(CODE_OFFSET, 0x1000), {0xFF, 0x2F});
    cpu.CS = 0x1000;
    cpu.PC = CODE_OFFSET;
    cpu.DS = 0xF000;
    cpu.BX = 0xFFFF;
    mem[0xFFFFF] = 0x40;  // offset low (offset 0xFFFF)
    mem[0xF0000] = 0x00;  // offset high (offset wrapped to 0x0000)
    mem[0xF0001] = 0x00;  // segment low (offset 0x0001)
    mem[0xF0002] = 0x20;  // segment high (offset 0x0002)

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x0040);
    EXPECT_EQ(cpu.CS, 0x2000);
}

TEST_F(I8086_AddressingFixture, NoBusCycleEscapesOneMegabyte) {
    OutOfRangeProbe probe;
    ASSERT_TRUE(bus.Attach(&probe, 0x100000, 0x10001F));

    // Every path that used to compute a 21-bit address.
    cpu.Read<WORD>(0xFFFFF);
    cpu.Write<WORD>(0xFFFFF, 0x1234);
    cpu.ReadSegmented<WORD>(0xFFFF, 0xFFFF);
    cpu.WriteSegmented<WORD>(0xFFFF, 0xFFFF, 0x1234);

    cpu.SS = 0xFFFF;
    cpu.SP = 0x0000;
    cpu.PushDataToStack(0x1234);
    cpu.SS = 0xFFFF;
    cpu.SP = 0x0000;
    cpu.PopDataFromStack();

    EXPECT_EQ(probe.reads, 0u);
    EXPECT_EQ(probe.writes, 0u);
}

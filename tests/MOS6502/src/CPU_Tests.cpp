#include "MOS6502_TestingSuite.h"

class UtilsTests : public testing::Test {};

namespace {

// Stops the CPU as soon as the instruction reads this device. Used to verify
// that an externally requested Stop() does not rewind a completed instruction.
class StopOnReadDevice : public IO_Device<WORD> {
public:
    explicit StopOnReadDevice(MOS6502 &cpu) : cpu(cpu) {}

    BYTE Read(WORD) const override {
        cpu.Stop();
        return 0x42;
    }

    void Write(WORD, BYTE) override {}

private:
    MOS6502 &cpu;
};

}  // namespace

TEST_F(UtilsTests, ResetWithoutBusSetsPcToZero) {
    MOS6502 cpu;
    cpu.PC = 0xFFFF;
    cpu.Reset();
    EXPECT_EQ(cpu.PC, 0u);
}

TEST_F(UtilsTests, PageCrossingTest) {
    EXPECT_TRUE(IsPageCrossed(0x4001, 0x3ffe));
    EXPECT_TRUE(IsPageCrossed(0x4001, 0x4101));
    EXPECT_FALSE(IsPageCrossed(0x4001, 0x4005));
    EXPECT_FALSE(IsPageCrossed(0x3333, 0x3335));
    EXPECT_FALSE(IsPageCrossed(0x12FF, 0x1200));
    EXPECT_TRUE(IsPageCrossed(0x1300, 0x12FF));
}

TEST_F(MOS6502_TestFixture, PageCrossingBoundaryDoesNotAddCycle) {
    // LDA $1200,X with X=0xFF -> effective address $12FF. Both addresses are
    // in page $12, so no page-cross cycle may be charged.
    cpu.X = 0xFF;
    mem[0xFF00] = LDA_ABSX;
    mem[0xFF01] = 0x00;
    mem[0xFF02] = 0x12;
    mem[0xFF03] = RTS_IMPL;
    mem[0x12FF] = 0x37;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 4;

    EXPECT_EQ(cpu.A, 0x37);
    CheckCyclesCount();
}

TEST_F(MOS6502_TestFixture, PageCrossingAddsCycleForAbsoluteX) {
    // LDA $12FF,X with X=0x01 -> effective address $1300, a new page.
    cpu.X = 0x01;
    mem[0xFF00] = LDA_ABSX;
    mem[0xFF01] = 0xFF;
    mem[0xFF02] = 0x12;
    mem[0xFF03] = RTS_IMPL;
    mem[0x1300] = 0x37;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 5;

    EXPECT_EQ(cpu.A, 0x37);
    CheckCyclesCount();
}

TEST_F(MOS6502_TestFixture, PageCrossingBoundaryForAbsoluteYDoesNotAddCycle) {
    // LDA $1200,Y with Y=0xFF -> effective address $12FF, same page.
    cpu.Y = 0xFF;
    mem[0xFF00] = LDA_ABSY;
    mem[0xFF01] = 0x00;
    mem[0xFF02] = 0x12;
    mem[0xFF03] = RTS_IMPL;
    mem[0x12FF] = 0x37;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 4;

    EXPECT_EQ(cpu.A, 0x37);
    CheckCyclesCount();
}

TEST_F(MOS6502_TestFixture, PageCrossingAddsCycleForAbsoluteY) {
    // LDA $12FF,Y with Y=0x01 -> effective address $1300, a new page.
    cpu.Y = 0x01;
    mem[0xFF00] = LDA_ABSY;
    mem[0xFF01] = 0xFF;
    mem[0xFF02] = 0x12;
    mem[0xFF03] = RTS_IMPL;
    mem[0x1300] = 0x37;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 5;

    EXPECT_EQ(cpu.A, 0x37);
    CheckCyclesCount();
}

TEST_F(MOS6502_TestFixture, PageCrossingBoundaryForIndirectYDoesNotAddCycle) {
    // Pointer $10/$11 = $1200, Y=0xFF -> effective $12FF, same page.
    // LDA (indirect),Y is 5 cycles; a page cross adds one more.
    cpu.Y = 0xFF;
    mem[0x0010] = 0x00;
    mem[0x0011] = 0x12;
    mem[0xFF00] = LDA_INDY;
    mem[0xFF01] = 0x10;
    mem[0xFF02] = RTS_IMPL;
    mem[0x12FF] = 0x37;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 5;

    EXPECT_EQ(cpu.A, 0x37);
    CheckCyclesCount();
}

TEST_F(MOS6502_TestFixture, PageCrossingAddsCycleForIndirectY) {
    // Pointer $10/$11 = $12FF, Y=0x01 -> effective $1300, a new page.
    cpu.Y = 0x01;
    mem[0x0010] = 0xFF;
    mem[0x0011] = 0x12;
    mem[0xFF00] = LDA_INDY;
    mem[0xFF01] = 0x10;
    mem[0xFF02] = RTS_IMPL;
    mem[0x1300] = 0x37;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 6;

    EXPECT_EQ(cpu.A, 0x37);
    CheckCyclesCount();
}

TEST_F(MOS6502_TestFixture, JMPIndirectUsesPageWrappedHighByte) {
    // JMP ($12FF) must read the high byte from $1200, not $1300.
    cpu.PC = 0xFF00;
    cpu.SP = 0xFF;
    mem[0xFF00] = JMP_IND;
    mem[0xFF01] = 0xFF;
    mem[0xFF02] = 0x12;
    mem[0x12FF] = 0x00;
    mem[0x1200] = 0x80;
    mem[0x1300] = 0x99;  // decoy: old implementation would jump to $9900

    const U32 before = cpu.cycles;
    EXPECT_TRUE(cpu.Step() == StepResult::Ok);

    cyclesPassed = cpu.cycles - before;
    cyclesExpected = 5;
    EXPECT_EQ(cpu.PC, 0x8000);
    CheckCyclesCount();
}

TEST_F(MOS6502_TestFixture, IndirectXPointerWrapsInsideZeroPage) {
    cpu.PC = 0xFF00;
    cpu.SP = 0xFF;
    cpu.X = 0x00;

    mem[0xFF00] = LDA_INDX;
    mem[0xFF01] = 0xFF;
    mem[0x00FF] = 0x00;  // target low byte
    mem[0x0000] = 0x80;  // target high byte: wraps from $FF to $00
    mem[0x8000] = 0x37;
    mem[0x0100] = 0x99;  // decoy high byte for the non-wrapping implementation

    const U32 before = cpu.cycles;
    EXPECT_TRUE(cpu.Step() == StepResult::Ok);

    cyclesPassed = cpu.cycles - before;
    cyclesExpected = 6;
    EXPECT_EQ(cpu.A, 0x37);
    CheckCyclesCount();
}

TEST_F(MOS6502_TestFixture, IndirectYPointerWrapsInsideZeroPage) {
    cpu.PC = 0xFF00;
    cpu.SP = 0xFF;
    cpu.Y = 0x00;

    mem[0xFF00] = LDA_INDY;
    mem[0xFF01] = 0xFF;
    mem[0x00FF] = 0x00;  // target low byte
    mem[0x0000] = 0x80;  // target high byte: wraps from $FF to $00
    mem[0x8000] = 0x37;
    mem[0x0100] = 0x99;  // decoy high byte

    const U32 before = cpu.cycles;
    EXPECT_TRUE(cpu.Step() == StepResult::Ok);

    cyclesPassed = cpu.cycles - before;
    cyclesExpected = 5;
    EXPECT_EQ(cpu.A, 0x37);
    CheckCyclesCount();
}

TEST_F(MOS6502_TestFixture, ResetLoadsPCFromVectorWhenBusIsAttached) {
    // SetUp already attached the bus and wrote $FF00 to $FFFC/$FFFD.
    cpu.Reset();
    EXPECT_EQ(cpu.PC, 0xFF00);
}

TEST_F(MOS6502_TestFixture, StopBeforeRunDoesNotExecuteInstruction) {
    mem[0xFF00] = LDA_IM;
    mem[0xFF01] = 0x42;
    mem[0xFF02] = RTS_IMPL;

    cpu.Stop();
    const WORD pcBefore = cpu.PC;
    const U32 cyclesBefore = cpu.cycles;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 0;

    EXPECT_EQ(cyclesPassed, 0u);
    EXPECT_EQ(cpu.A, 0x00);
    EXPECT_EQ(cpu.PC, pcBefore);
    EXPECT_EQ(cpu.cycles, cyclesBefore);
}

TEST_F(MOS6502_TestFixture, ResetClearsStopRequest) {
    cpu.Stop();
    cpu.Reset();

    mem[0xFF00] = LDA_IM;
    mem[0xFF01] = 0x42;
    mem[0xFF02] = RTS_IMPL;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 2;

    EXPECT_EQ(cpu.A, 0x42);
    CheckCyclesCount();
}

TEST_F(MOS6502_TestFixture, StopDuringInstructionKeepsCompletedState) {
    // LDA $0020 reads the device, which stops the CPU. The instruction has
    // completed normally, so Run() must keep its cycles and leave PC at the
    // following RTS (0xFF03), not rewind either of them.
    mem[0xFF00] = LDA_ABS;
    mem[0xFF01] = 0x20;
    mem[0xFF02] = 0x00;
    mem[0xFF03] = RTS_IMPL;

    StopOnReadDevice device(cpu);
    bus.Attach(&device, 0x0020, 0x0020);

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 4;

    EXPECT_EQ(cpu.A, 0x42);
    EXPECT_EQ(cpu.PC, 0xFF03);
    CheckCyclesCount();
}

TEST_F(UtilsTests, DataConversionTest) {
    EXPECT_EQ((BYTE) 45, (SBYTE) 45);
    EXPECT_NE((BYTE) 250, (SBYTE) 250);
    EXPECT_EQ((BYTE) 258, 0x2);
    EXPECT_EQ((SBYTE) 253, -3);
}

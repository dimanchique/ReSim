#include "I8086_TestingSuite.h"

class I8086_ErrorModelFixture : public I8086_TestFixture {};

TEST_F(I8086_ErrorModelFixture, StepWithoutBusReturnsTrap) {
    cpu.SetBusInstance(nullptr);

    EXPECT_EQ(cpu.Step(), StepResult::Trap);
}

TEST_F(I8086_ErrorModelFixture, RunUnpacedWithoutBusReturnsZero) {
    cpu.SetBusInstance(nullptr);

    EXPECT_EQ(cpu.RunUnpaced(), 0u);
}

TEST_F(I8086_ErrorModelFixture, InvalidOpcodeReturnsInvalidAndStops) {
    mem[effectiveAddress] = 0xF1;  // INVALID_OP, no handler in the 8086 table

    EXPECT_EQ(cpu.Step(), StepResult::InvalidOpcode);
    EXPECT_EQ(cpu.PC, static_cast<WORD>(0x1000 + 1));

    // InvalidOpcode latches Stop(): a subsequent Run() does nothing.
    EXPECT_EQ(cpu.RunUnpaced(), 0u);
    EXPECT_EQ(cpu.PC, static_cast<WORD>(0x1000 + 1));
}

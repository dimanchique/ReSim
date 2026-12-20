#include "I8080_TestingSuite.h"

class I8080_ErrorModelFixture : public I8080_TestFixture {};

TEST_F(I8080_ErrorModelFixture, StepWithoutBusReturnsTrap) {
    cpu.SetBusInstance(nullptr);

    EXPECT_EQ(cpu.Step(), StepResult::Trap);
}

TEST_F(I8080_ErrorModelFixture, RunUnpacedWithoutBusReturnsZero) {
    cpu.SetBusInstance(nullptr);

    EXPECT_EQ(cpu.RunUnpaced(), 0u);
}

TEST_F(I8080_ErrorModelFixture, RunUnpacedAfterStopReturnsZero) {
    cpu.Stop();

    EXPECT_EQ(cpu.RunUnpaced(), 0u);
}

TEST_F(I8080_ErrorModelFixture, RetRunsNormallyWithoutStopPredicate) {
    cpu.SetStopPredicate(nullptr);
    cpu.PC = 0x0100;
    cpu.SP = 0xFFFF;
    mem[0x0100] = RET;
    mem[0xFFFF] = 0x00;
    mem[0x0000] = 0x20;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x2000u);
    EXPECT_EQ(cpu.SP, 0x0001u);
}

// I8080 has no invalid opcodes: every 8-bit slot is mapped (undocumented NOPs
// and aliases). The Stop() call in the invalid path is therefore defensive and
// keeps the contract identical if the generated table ever gains a hole.

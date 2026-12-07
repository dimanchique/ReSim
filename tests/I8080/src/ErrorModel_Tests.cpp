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

// I8080 has no invalid opcodes: every 8-bit slot is mapped (undocumented NOPs
// and aliases). The Stop() call in the invalid path is therefore defensive and
// keeps the contract identical if the generated table ever gains a hole.

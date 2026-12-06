#include "MOS6502_T_Tests.h"

class MOS6502_TXSFixture : public MOS6502_TFixture {};

TEST_F(MOS6502_TXSFixture, TXS_IMPL_CanTransferValue) {
    cpu.PC = effectiveAddress;
    cpu.X = 0x42;
    mem[effectiveAddress] = TXS_IMPL;

    const U32 before = cpu.cycles;
    EXPECT_TRUE(cpu.Step() == StepResult::Ok);

    EXPECT_EQ(cpu.SP, 0x42);
    EXPECT_EQ(cpu.cycles - before, 2u);
}

TEST_F(MOS6502_TXSFixture, TXS_IMPL_DoesNotAffectFlags) {
    cpu.PC = effectiveAddress;
    cpu.X = 0x01;
    cpu.Status.Value = 0xFF;
    mem[effectiveAddress] = TXS_IMPL;

    EXPECT_TRUE(cpu.Step() == StepResult::Ok);

    EXPECT_EQ(cpu.SP, 0x01);
    EXPECT_EQ(cpu.Status.Value, 0xFF);
}

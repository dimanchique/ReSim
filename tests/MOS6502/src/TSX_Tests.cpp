#include "MOS6502_T_Tests.h"

class MOS6502_TSXFixture : public MOS6502_TFixture {};

TEST_F(MOS6502_TSXFixture, TSX_IMPL_CanTransferValue) {
    cpu.PC = effectiveAddress;
    cpu.SP = 0x42;
    mem[effectiveAddress] = TSX_IMPL;

    const U32 before = cpu.cycles;
    EXPECT_TRUE(cpu.Step() == StepResult::Ok);

    EXPECT_EQ(cpu.X, 0x42);
    EXPECT_EQ(cpu.cycles - before, 2u);
}

TEST_F(MOS6502_TSXFixture, TSX_IMPL_CanAffectNegativeFlag) {
    cpu.PC = effectiveAddress;
    cpu.SP = 0x80;
    mem[effectiveAddress] = TSX_IMPL;

    EXPECT_TRUE(cpu.Step() == StepResult::Ok);

    EXPECT_EQ(cpu.X, 0x80);
    EXPECT_TRUE(cpu.Status.N());
    EXPECT_FALSE(cpu.Status.Z());
}

TEST_F(MOS6502_TSXFixture, TSX_IMPL_CanAffectZeroFlag) {
    cpu.PC = effectiveAddress;
    cpu.SP = 0x00;
    mem[effectiveAddress] = TSX_IMPL;

    EXPECT_TRUE(cpu.Step() == StepResult::Ok);

    EXPECT_EQ(cpu.X, 0x00);
    EXPECT_TRUE(cpu.Status.Z());
    EXPECT_FALSE(cpu.Status.N());
}

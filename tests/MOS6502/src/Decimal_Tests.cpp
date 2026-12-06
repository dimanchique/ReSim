#include "MOS6502_TestingSuite.h"

class MOS6502_DecimalFixture : public MOS6502_TestFixture {};

TEST_F(MOS6502_DecimalFixture, ADC_Decimal_AddsWithoutCarry) {
    cpu.Status.D(true);
    cpu.Status.C(false);
    cpu.A = 0x19;

    mem[0xFF00] = ADC_IM;
    mem[0xFF01] = 0x01;
    mem[0xFF02] = RTS_IMPL;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 2;

    EXPECT_EQ(cpu.A, 0x20);
    EXPECT_FALSE(cpu.Status.C());
    CheckCyclesCount();
}

TEST_F(MOS6502_DecimalFixture, ADC_Decimal_SetsCarryOnOverflow) {
    cpu.Status.D(true);
    cpu.Status.C(false);
    cpu.A = 0x99;

    mem[0xFF00] = ADC_IM;
    mem[0xFF01] = 0x01;
    mem[0xFF02] = RTS_IMPL;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 2;

    EXPECT_EQ(cpu.A, 0x00);
    EXPECT_TRUE(cpu.Status.C());
    CheckCyclesCount();
}

TEST_F(MOS6502_DecimalFixture, ADC_Decimal_HandlesNibbleCarry) {
    cpu.Status.D(true);
    cpu.Status.C(true);
    cpu.A = 0x45;

    mem[0xFF00] = ADC_IM;
    mem[0xFF01] = 0x55;
    mem[0xFF02] = RTS_IMPL;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 2;

    EXPECT_EQ(cpu.A, 0x01);
    EXPECT_TRUE(cpu.Status.C());
    CheckCyclesCount();
}

TEST_F(MOS6502_DecimalFixture, SBC_Decimal_SubtractsWithoutBorrow) {
    cpu.Status.D(true);
    cpu.Status.C(true);
    cpu.A = 0x20;

    mem[0xFF00] = SBC_IM;
    mem[0xFF01] = 0x01;
    mem[0xFF02] = RTS_IMPL;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 2;

    EXPECT_EQ(cpu.A, 0x19);
    EXPECT_TRUE(cpu.Status.C());
    CheckCyclesCount();
}

TEST_F(MOS6502_DecimalFixture, SBC_Decimal_SetsBorrowOnUnderflow) {
    cpu.Status.D(true);
    cpu.Status.C(true);
    cpu.A = 0x00;

    mem[0xFF00] = SBC_IM;
    mem[0xFF01] = 0x01;
    mem[0xFF02] = RTS_IMPL;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 2;

    EXPECT_EQ(cpu.A, 0x99);
    EXPECT_FALSE(cpu.Status.C());
    CheckCyclesCount();
}

TEST_F(MOS6502_DecimalFixture, SBC_Decimal_HandlesNibbleBorrow) {
    cpu.Status.D(true);
    cpu.Status.C(true);
    cpu.A = 0x10;

    mem[0xFF00] = SBC_IM;
    mem[0xFF01] = 0x01;
    mem[0xFF02] = RTS_IMPL;

    cyclesPassed = cpu.RunUnpaced();
    cyclesExpected = 2;

    EXPECT_EQ(cpu.A, 0x09);
    EXPECT_TRUE(cpu.Status.C());
    CheckCyclesCount();
}

#include "MOS6502_T_Tests.h"

void MOS6502_TFixture::T_IMPL_CanTransferValue(MOS6502_OpCodes_Main opcode, BYTE &sourceRegister, BYTE &destinationRegister) {
    //given:
    destinationRegister = 0x0;
    mem[effectiveAddress++] = opcode;
    mem[effectiveAddress++] = RTS_IMPL;

    cyclesExpected = 2;

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(destinationRegister, sourceRegister);
    CheckCyclesCount();
}

void MOS6502_TFixture::T_IMPL_CanAffectNegativeFlag(MOS6502_OpCodes_Main opcode, BYTE &sourceRegister, BYTE &destinationRegister) {
    sourceRegister = 0x80;
    T_IMPL_CanTransferValue(opcode, sourceRegister, destinationRegister);
    EXPECT_TRUE(cpu.Status.N());
}

void MOS6502_TFixture::T_IMPL_CanAffectZeroFlag(MOS6502_OpCodes_Main opcode, BYTE &sourceRegister, BYTE &destinationRegister) {
    sourceRegister = 0x0;
    T_IMPL_CanTransferValue(opcode, sourceRegister, destinationRegister);
    EXPECT_TRUE(cpu.Status.Z());
}

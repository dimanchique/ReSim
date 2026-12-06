#include "MOS6502_ST_Tests.h"

void MOS6502_STFixture::ST_ZP_CanStoreValue(MOS6502_OpCodes_Main opcode, BYTE &sourceRegister) {
    //given:
    sourceRegister = 0x2F;
    mem[effectiveAddress++] = opcode;
    mem[effectiveAddress++] = 0x80;
    mem[effectiveAddress++] = RTS_IMPL;
    mem[0x0080] = 0x00;

    cyclesExpected = 3;

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(mem[0x0080], sourceRegister);
    CheckCyclesCount();
}

void MOS6502_STFixture::ST_ZP_CanStoreValue(MOS6502_OpCodes_Main opcode, BYTE &sourceRegister, BYTE affectingRegister) {
    //given:
    sourceRegister = 0x2F;
    mem[effectiveAddress++] = opcode;
    mem[effectiveAddress++] = 0x42;
    mem[effectiveAddress++] = RTS_IMPL;
    BYTE TargetAddress = (0x42 + affectingRegister) & 0xFF;
    mem[TargetAddress] = 0x00;

    cyclesExpected = 4;

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(mem[TargetAddress], sourceRegister);
    CheckCyclesCount();
}

void MOS6502_STFixture::ST_ABS_CanStoreValue(MOS6502_OpCodes_Main opcode, BYTE &sourceRegister) {
    //given:
    sourceRegister = 0x2F;
    mem[effectiveAddress++] = opcode;
    mem[effectiveAddress++] = 0x00;
    mem[effectiveAddress++] = 0x80;
    mem[effectiveAddress++] = RTS_IMPL;
    mem[0x8000] = 0x00;

    cyclesExpected = 4;

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(mem[0x8000], sourceRegister);
    CheckCyclesCount();
}

void MOS6502_STFixture::ST_ABS_CanStoreValue(MOS6502_OpCodes_Main opcode, BYTE &sourceRegister, BYTE affectingRegister) {
    //given:
    WORD targetAddress = 0x8000;
    WORD displacedAddress = targetAddress + affectingRegister;

    sourceRegister = 0x2F;
    mem[effectiveAddress++] = opcode;
    mem[effectiveAddress++] = targetAddress & 0xFF;
    mem[effectiveAddress++] = (targetAddress >> 8) & 0xFF;
    mem[effectiveAddress++] = RTS_IMPL;
    mem[displacedAddress] = 0x00;

    cyclesExpected = 5;

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(mem[displacedAddress], sourceRegister);
    CheckCyclesCount();
}

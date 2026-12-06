#include "MOS6502_TestingSuite.h"

class MOS6502_ROLFixture : public MOS6502_TestFixture {
public:
    void ROL_ACC_CanRollLeft(BYTE value) {
        // given:
        cpu.A = value;
        mem[effectiveAddress++] = ROL_ACC;
        mem[effectiveAddress++] = RTS_IMPL;

        cyclesExpected = 2;
        BYTE OldCarry = cpu.Status.C();
        BYTE NewCarry = (value >> 7) & 1;
        BYTE NewA = BYTE(value << 1) | OldCarry;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(cpu.A, NewA);
        EXPECT_EQ(cpu.Status.C(), NewCarry);
        CheckCyclesCount();
    }

    void ROL_ZP_CanRollLeft(BYTE value) {
        // given:
        mem[effectiveAddress++] = ROL_ZP;
        mem[effectiveAddress++] = 0x42;
        mem[effectiveAddress++] = RTS_IMPL;
        mem[0x0042] = value;

        cyclesExpected = 5;
        BYTE OldCarry = cpu.Status.C();
        BYTE NewCarry = (value >> 7) & 1;
        BYTE NewA = BYTE(value << 1) | OldCarry;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(mem[0x0042], NewA);
        EXPECT_EQ(cpu.Status.C(), NewCarry);
        CheckCyclesCount();
    }

    void ROL_ZPX_CanRollLeft(BYTE value) {
        // given:
        cpu.X = 0x10;
        mem[effectiveAddress++] = ROL_ZPX;
        mem[effectiveAddress++] = 0x42;
        mem[effectiveAddress++] = RTS_IMPL;
        mem[(0x42 + cpu.X) & 0xFF] = value;

        cyclesExpected = 6;
        BYTE OldCarry = cpu.Status.C();
        BYTE NewCarry = (value >> 7) & 1;
        BYTE NewA = BYTE(value << 1) | OldCarry;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(mem[(0x42 + cpu.X) & 0xFF], NewA);
        EXPECT_EQ(cpu.Status.C(), NewCarry);
        CheckCyclesCount();
    }

    void ROL_ABS_CanRollLeft(BYTE value) {
        // given:
        mem[effectiveAddress++] = ROL_ABS;
        mem[effectiveAddress++] = 0x01;
        mem[effectiveAddress++] = 0x44;
        mem[effectiveAddress++] = RTS_IMPL;
        mem[0x4401] = value;

        cyclesExpected = 6;
        BYTE OldCarry = cpu.Status.C();
        BYTE NewCarry = (value >> 7) & 1;
        BYTE NewA = BYTE(value << 1) | OldCarry;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(mem[0x4401], NewA);
        EXPECT_EQ(cpu.Status.C(), NewCarry);
        CheckCyclesCount();
    }

    void ROL_ABS_CanRollLeft(MOS6502_OpCodes_Main opcode, BYTE value, BYTE affectingRegister) {
        // given:
        WORD targetAddress = 0x4200;
        WORD displacedAddress = targetAddress + affectingRegister;

        mem[effectiveAddress++] = opcode;
        mem[effectiveAddress++] = targetAddress & 0xFF;
        mem[effectiveAddress++] = (targetAddress >> 8) & 0xFF;
        mem[effectiveAddress++] = RTS_IMPL;
        mem[displacedAddress] = value;

        cyclesExpected = 7;
        BYTE OldCarry = cpu.Status.C();
        BYTE NewCarry = (value >> 7) & 1;
        BYTE NewA = BYTE(value << 1) | OldCarry;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(mem[displacedAddress], NewA);
        EXPECT_EQ(cpu.Status.C(), NewCarry);
        CheckCyclesCount();
    }
};

TEST_F(MOS6502_ROLFixture, ROL_ACC_CanRollLeft) {
    cpu.Status.C(true);
    ROL_ACC_CanRollLeft(0xFF);
}

TEST_F(MOS6502_ROLFixture, ROL_ACC_CanAffectZeroFlag) {
    cpu.Status.C(false);
    ROL_ACC_CanRollLeft(0x80);
    EXPECT_TRUE(cpu.Status.Z());
}

TEST_F(MOS6502_ROLFixture, ROL_ZP_CanRollLeft) {
    cpu.Status.C(true);
    ROL_ZP_CanRollLeft(0xFF);
}

TEST_F(MOS6502_ROLFixture, ROL_ZP_CanAffectZeroFlag) {
    cpu.Status.C(false);
    ROL_ZP_CanRollLeft(0x80);
    EXPECT_TRUE(cpu.Status.Z());
}

TEST_F(MOS6502_ROLFixture, ROL_ZPX_CanRollLeft) {
    cpu.Status.C(true);
    ROL_ZPX_CanRollLeft(0xFF);
}

TEST_F(MOS6502_ROLFixture, ROL_ZPX_CanAffectZeroFlag) {
    cpu.Status.C(false);
    ROL_ZPX_CanRollLeft(0x80);
    EXPECT_TRUE(cpu.Status.Z());
}

TEST_F(MOS6502_ROLFixture, ROL_ABS_CanRollLeft) {
    cpu.Status.C(true);
    ROL_ABS_CanRollLeft(0xFF);
}

TEST_F(MOS6502_ROLFixture, ROL_ABS_CanAffectZeroFlag) {
    cpu.Status.C(false);
    ROL_ABS_CanRollLeft(0x80);
    EXPECT_TRUE(cpu.Status.Z());
}

TEST_F(MOS6502_ROLFixture, ROL_ABSX_CanRollLeft) {
    cpu.Status.C(true);
    cpu.X = 0x05;
    ROL_ABS_CanRollLeft(ROL_ABSX, 0xFF, cpu.X);
}

TEST_F(MOS6502_ROLFixture, ROL_ABSX_CanAffectZeroFlag) {
    cpu.Status.C(false);
    cpu.X = 0x05;
    ROL_ABS_CanRollLeft(ROL_ABSX, 0x80, cpu.X);
    EXPECT_TRUE(cpu.Status.Z());
}

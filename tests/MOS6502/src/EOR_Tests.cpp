#include "MOS6502_TestingSuite.h"

class MOS6502_EORFixture : public MOS6502_TestFixture {
public:
    void EOR_IM_CanDoExclusiveOR(BYTE initialValue, BYTE memoryValue) {
        // given:
        cpu.A = initialValue;
        mem[effectiveAddress++] = EOR_IM;
        mem[effectiveAddress++] = memoryValue;
        mem[effectiveAddress++] = RTS_IMPL;

        cyclesExpected = 2;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(cpu.A, memoryValue ^ initialValue);
        CheckCyclesCount();
    }

    void EOR_ZP_CanDoExclusiveOR(BYTE initialValue, BYTE memoryValue) {
        // given:
        cpu.A = initialValue;
        mem[effectiveAddress++] = EOR_ZP;
        mem[effectiveAddress++] = 0x42;
        mem[effectiveAddress++] = RTS_IMPL;
        mem[0x0042] = memoryValue;

        cyclesExpected = 3;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(cpu.A, memoryValue ^ initialValue);
        CheckCyclesCount();
    }

    void EOR_ZPX_CanDoExclusiveOR(BYTE initialValue, BYTE memoryValue) {
        // given:
        cpu.A = initialValue;
        cpu.X = 0x10;
        mem[effectiveAddress++] = EOR_ZPX;
        mem[effectiveAddress++] = 0x42;
        mem[effectiveAddress++] = RTS_IMPL;
        mem[(0x42 + cpu.X) & 0xFF] = memoryValue;

        cyclesExpected = 4;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(cpu.A, memoryValue ^ initialValue);
        CheckCyclesCount();
    }

    void EOR_ABS_CanDoExclusiveOR(BYTE initialValue, BYTE memoryValue) {
        // given:
        cpu.A = initialValue;
        mem[effectiveAddress++] = EOR_ABS;
        mem[effectiveAddress++] = 0x80;
        mem[effectiveAddress++] = 0x44;
        mem[effectiveAddress++] = RTS_IMPL;
        mem[0x4480] = memoryValue;

        cyclesExpected = 4;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(cpu.A, memoryValue ^ initialValue);
        CheckCyclesCount();
    }

    void EOR_ABS_CanDoExclusiveOR(MOS6502_OpCodes_Main opcode, BYTE initialValue, BYTE memoryValue, BYTE affectingRegister) {
        // given:
        cpu.A = initialValue;
        mem[effectiveAddress++] = opcode;
        mem[effectiveAddress++] = 0x02;
        mem[effectiveAddress++] = 0x44;
        mem[effectiveAddress++] = RTS_IMPL;
        mem[0x4402 + affectingRegister] = memoryValue;

        cyclesExpected = MOS6502TestReference::AbsIndexedCycles(opcode, 0x4402, affectingRegister);

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(cpu.A, memoryValue ^ initialValue);
        CheckCyclesCount();
    }
};

TEST_F(MOS6502_EORFixture, EOR_IM_CanDoExclusiveOR) {
    EOR_IM_CanDoExclusiveOR(0xFF, 0xF);
}

TEST_F(MOS6502_EORFixture, EOR_IM_CanAffectZeroFlag) {
    EOR_IM_CanDoExclusiveOR(0xF, 0xF);
    EXPECT_TRUE(cpu.Status.Z());
}

TEST_F(MOS6502_EORFixture, EOR_IM_CanAffectNegativeFlag) {
    EOR_IM_CanDoExclusiveOR(0xFF, 0x0);
    EXPECT_TRUE(cpu.Status.N());
}

TEST_F(MOS6502_EORFixture, EOR_ZP_CanDoExclusiveOR) {
    EOR_ZP_CanDoExclusiveOR(0xFF, 0xF);
}

TEST_F(MOS6502_EORFixture, EOR_ZP_CanAffectZeroFlag) {
    EOR_ZP_CanDoExclusiveOR(0xF, 0xF);
    EXPECT_TRUE(cpu.Status.Z());
}

TEST_F(MOS6502_EORFixture, EOR_ZP_CanAffectNegativeFlag) {
    EOR_ZP_CanDoExclusiveOR(0xFF, 0x0);
    EXPECT_TRUE(cpu.Status.N());
}

TEST_F(MOS6502_EORFixture, EOR_ZPX_CanDoExclusiveOR) {
    EOR_ZPX_CanDoExclusiveOR(0xFF, 0xF);
}

TEST_F(MOS6502_EORFixture, EOR_ZPX_CanAffectZeroFlag) {
    EOR_ZPX_CanDoExclusiveOR(0xF, 0xF);
    EXPECT_TRUE(cpu.Status.Z());
}

TEST_F(MOS6502_EORFixture, EOR_ZPX_CanAffectNegativeFlag) {
    EOR_ZPX_CanDoExclusiveOR(0xFF, 0x0);
    EXPECT_TRUE(cpu.Status.N());
}

TEST_F(MOS6502_EORFixture, EOR_ABS_CanDoExclusiveOR) {
    EOR_ABS_CanDoExclusiveOR(0xFF, 0xF);
}

TEST_F(MOS6502_EORFixture, EOR_ABS_CanAffectZeroFlag) {
    EOR_ABS_CanDoExclusiveOR(0xF, 0xF);
    EXPECT_TRUE(cpu.Status.Z());
}

TEST_F(MOS6502_EORFixture, EOR_ABS_CanAffectNegativeFlag) {
    EOR_ABS_CanDoExclusiveOR(0xFF, 0x0);
    EXPECT_TRUE(cpu.Status.N());
}

TEST_F(MOS6502_EORFixture, EOR_ABSX_CanDoExclusiveOR) {
    cpu.X = 0x05;
    EOR_ABS_CanDoExclusiveOR(EOR_ABSX, 0xFF, 0xF, cpu.X);
}

TEST_F(MOS6502_EORFixture, EOR_ABSX_CanDoExclusiveOR_WithExtraCycleOnPageCrossing) {
    cpu.X = 0xFF;
    EOR_ABS_CanDoExclusiveOR(EOR_ABSX, 0xFF, 0xF, cpu.X);
}

TEST_F(MOS6502_EORFixture, EOR_ABSX_CanAffectZeroFlag) {
    cpu.X = 0x05;
    EOR_ABS_CanDoExclusiveOR(EOR_ABSX, 0xF, 0xF, cpu.X);
    EXPECT_TRUE(cpu.Status.Z());
}

TEST_F(MOS6502_EORFixture, EOR_ABSX_CanAffectNegativeFlag) {
    cpu.X = 0x05;
    EOR_ABS_CanDoExclusiveOR(EOR_ABSX, 0xFF, 0x0, cpu.X);
    EXPECT_TRUE(cpu.Status.N());
}

TEST_F(MOS6502_EORFixture, EOR_ABSY_CanDoExclusiveOR) {
    cpu.Y = 0x05;
    EOR_ABS_CanDoExclusiveOR(EOR_ABSY, 0xFF, 0xF, cpu.Y);
}

TEST_F(MOS6502_EORFixture, EOR_ABSY_CanDoExclusiveOR_WithExtraCycleOnPageCrossing) {
    cpu.Y = 0xFF;
    EOR_ABS_CanDoExclusiveOR(EOR_ABSY, 0xFF, 0xF, cpu.Y);
}

TEST_F(MOS6502_EORFixture, EOR_ABSY_CanAffectZeroFlag) {
    cpu.Y = 0x05;
    EOR_ABS_CanDoExclusiveOR(EOR_ABSY, 0xF, 0xF, cpu.Y);
    EXPECT_TRUE(cpu.Status.Z());
}

TEST_F(MOS6502_EORFixture, EOR_ABSY_CanAffectNegativeFlag) {
    cpu.Y = 0x05;
    EOR_ABS_CanDoExclusiveOR(EOR_ABSY, 0xFF, 0x0, cpu.Y);
    EXPECT_TRUE(cpu.Status.N());
}

TEST_F(MOS6502_EORFixture, EOR_INDX_CanDoExclusiveOR) {
    // given:
    cpu.A = 0x42;
    cpu.X = 0x04;                               // preload 0x04 to X to add it to value we read
    mem[effectiveAddress++] = EOR_INDX;         // read the 8 bit value from the next mem cell and add X
    mem[effectiveAddress++] = 0x02;             // 0x2 + 0x4 = 0x6
    mem[effectiveAddress++] = RTS_IMPL;         //
    mem[0x0006] = 0x00;                         // read the 16 bit Little Endian address from 0x0006-0x0007
    mem[0x0007] = 0x80;                         // read from the address we've got
    mem[0x8000] = 0x37;                         // do EOR with this value

    cyclesExpected = 6;

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(cpu.A, 0x37 ^ 0x42);
    EXPECT_FALSE(cpu.Status.Z());
    EXPECT_FALSE(cpu.Status.N());
    CheckCyclesCount();
}

TEST_F(MOS6502_EORFixture, EOR_INDY_AddsCycleOnPageCross) {
    // Pointer $12FF + Y=1 -> $1300, a page crossing.
    cpu.A = 0x00;
    cpu.Y = 0x01;
    mem[effectiveAddress++] = EOR_INDY;
    mem[effectiveAddress++] = 0x02;
    mem[effectiveAddress++] = RTS_IMPL;
    mem[0x0002] = 0xFF;
    mem[0x0003] = 0x12;
    mem[0x1300] = 0x42;

    cyclesExpected = 6;

    cyclesPassed = cpu.RunUnpaced();

    EXPECT_EQ(cpu.A, 0x42);
    CheckCyclesCount();
}

TEST_F(MOS6502_EORFixture, EOR_INDY_CanDoExclusiveOR) {
    // given:
    cpu.A = 0x42;
    cpu.Y = 0x04;                               // preload 0x04 to Y to add it to value we read
    mem[effectiveAddress++] = EOR_INDY;         // read the 8 bit value from the next mem cell
    mem[effectiveAddress++] = 0x02;             // read the 16 bit Little Endian address from 0x0002-0x0003
    mem[effectiveAddress++] = RTS_IMPL;         //
    mem[0x0002] = 0x00;                         //
    mem[0x0003] = 0x80;                         // 0x8000 + 0x0004 (add Y) = 0x8004
    mem[0x8004] = 0x37;                         // do EOR with this value

    cyclesExpected = 5;

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(cpu.A, 0x37 ^ 0x42);
    EXPECT_FALSE(cpu.Status.Z());
    EXPECT_FALSE(cpu.Status.N());
    CheckCyclesCount();
}

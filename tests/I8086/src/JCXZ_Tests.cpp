#include "I8086_TestingSuite.h"

class I8086_JCXZ_Fixture : public I8086_TestFixture{};

TEST_F(I8086_JCXZ_Fixture, JCXZ_JumpTaken) {
    cpu.CX = 0;

    mem[effectiveAddress++] = JCXZ_Jb;
    mem[effectiveAddress++] = 0x10;
    mem[effectiveAddress + 0x10] = I8086_OpCodes_Main::HLT;

    cyclesPassed = cpu.RunUnpaced();
    // PC points past the HLT byte: Run() no longer rewinds it at stop.
    EXPECT_EQ(cpu.PC, 0x1013);
}

TEST_F(I8086_JCXZ_Fixture, JCXZ_JumpNotTaken) {
    cpu.CX = 0x0001;

    mem[effectiveAddress++] = JCXZ_Jb;
    mem[effectiveAddress++] = 0x10;
    mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

    cyclesPassed = cpu.RunUnpaced();
    EXPECT_EQ(cpu.PC, 0x1003);
}

TEST_F(I8086_JCXZ_Fixture, JCXZ_JumpBackwards) {
    cpu.CX = 0;

    mem[effectiveAddress++] = JCXZ_Jb;
    mem[effectiveAddress++] = 0xFD; // -3 → target PC = 0x0FFF
    mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

    mem[EFFECTIVE_ADDRESS(0x0FFF, cpu.CS)] = I8086_OpCodes_Main::HLT;

    cyclesPassed = cpu.RunUnpaced();
    EXPECT_EQ(cpu.PC, 0x1000);
}

#include "I8086_TestingSuite.h"

class I8086_XLAT_Fixture : public I8086_TestFixture {};

TEST_F(I8086_XLAT_Fixture, XLAT) {
    // given:
    cpu.PC = 0x1000;

    cpu.DS = 0xF000;
    cpu.BX = 0x0040;
    cpu.AL = 0x0F;

    mem[effectiveAddress++] = XLAT;
    mem[effectiveAddress++] = I8086_OpCodes_Main::HLT;

    mem[0xF004F] = 0xDD;

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(cpu.AL, 0xDD);
}

// XLAT honours a segment override prefix
TEST_F(I8086_XLAT_Fixture, XLAT_SegmentOverride) {
    cpu.DS = 0xF000;
    cpu.ES = 0x3000;
    cpu.BX = 0x0040;
    cpu.AL = 0x0F;

    mem[EFFECTIVE_ADDRESS(0x004F, cpu.DS)] = 0xEE;
    mem[EFFECTIVE_ADDRESS(0x004F, cpu.ES)] = 0xDD;

    mem[effectiveAddress++] = ES;
    mem[effectiveAddress++] = XLAT;
    mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

    cyclesPassed = cpu.RunUnpaced();

    EXPECT_EQ(cpu.AL, 0xDD);
}

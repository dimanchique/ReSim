#include "I8080_TestingSuite.h"

class I8080_RST_Fixture : public I8080_TestFixture {
public:
    void RST_CanReset(const I8080_OpCodes_Main resetVectorOpCode, const BYTE address) {
        // given:
        WORD resetVecAddr = (WORD)(address << 3);
        cpu.PC = 0x1000;
        mem[0x1000] = resetVectorOpCode;
        mem[resetVecAddr++] = INX_SP;
        mem[resetVecAddr++] = INX_SP;
        mem[resetVecAddr] = RET;
        cyclesExpected = 21;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(cpu.PC, resetVecAddr);
        CheckCyclesCount();
    }
};

TEST_F(I8080_RST_Fixture, RST_CanReset0) {
    RST_CanReset(RST_0, 0b000);
}

TEST_F(I8080_RST_Fixture, RST_CanReset1) {
    RST_CanReset(RST_1, 0b001);
}

TEST_F(I8080_RST_Fixture, RST_CanReset2) {
    RST_CanReset(RST_2, 0b010);
}

TEST_F(I8080_RST_Fixture, RST_CanReset3) {
    RST_CanReset(RST_3, 0b011);
}

TEST_F(I8080_RST_Fixture, RST_CanReset4) {
    RST_CanReset(RST_4, 0b100);
}

TEST_F(I8080_RST_Fixture, RST_CanReset5) {
    RST_CanReset(RST_5, 0b101);
}

TEST_F(I8080_RST_Fixture, RST_CanReset6) {
    RST_CanReset(RST_6, 0b110);
}

TEST_F(I8080_RST_Fixture, RST_CanReset7) {
    RST_CanReset(RST_7, 0b111);
}

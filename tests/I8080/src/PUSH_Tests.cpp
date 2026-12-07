#include "I8080_TestingSuite.h"

class I8080_PUSHFixture : public I8080_TestFixture {
public:
    void PUSH_CanPush(const I8080_OpCodes_Main opcode, const BYTE lsb, const BYTE msb) {
        // given:
        mem[0x0000] = opcode;
        mem[0x0001] = INX_SP;
        mem[0x0002] = INX_SP;
        mem[0x0003] = RET;

        cyclesExpected = 21;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(mem[cpu.SP - 2], msb);
        EXPECT_EQ(mem[cpu.SP - 1], lsb);
        CheckCyclesCount();
    }
};

TEST_F(I8080_PUSHFixture, PUSH_CanPushB) {
    cpu.B = 0xAA;
    cpu.C = 0xBB;
    PUSH_CanPush(PUSH_B, cpu.B, cpu.C);
}

TEST_F(I8080_PUSHFixture, PUSH_CanPushD) {
    cpu.D = 0x12;
    cpu.E = 0x34;
    PUSH_CanPush(PUSH_D, cpu.D, cpu.E);
}

TEST_F(I8080_PUSHFixture, PUSH_CanPushH) {
    cpu.H = 0xDE;
    cpu.L = 0xAD;
    PUSH_CanPush(PUSH_H, cpu.H, cpu.L);
}

TEST_F(I8080_PUSHFixture, PUSH_CanPushPSW) {
    cpu.A = 0xDD;
    cpu.Status.Value = 0xEE;
    // Bit 1 is hard-wired to one and bits 3/5 read back as zero in the F byte.
    PUSH_CanPush(PUSH_PSW, cpu.A, 0xC6);
}

TEST_F(I8080_PUSHFixture, PUSH_POP_RoundTripPreservesByteOrder) {
    cpu.SP = 0x8000;
    BYTE high = 0;
    BYTE low = 0;

    cpu.PushDataToStack(0x12, 0x34);
    EXPECT_EQ(mem[0x7FFF], 0x12);
    EXPECT_EQ(mem[0x7FFE], 0x34);

    cpu.PopDataFromStack(&high, &low);
    EXPECT_EQ(high, 0x12);
    EXPECT_EQ(low, 0x34);
    EXPECT_EQ(cpu.SP, 0x8000);
}

#include "I8080_TestingSuite.h"

class I8080_DAAFixture : public I8080_TestFixture {
public:
    void DAA_CanDecimalAdjustAccumulator(const BYTE initialAccumulator,
                                         const BYTE expectedAccumulator,
                                         const bool expectedAC,
                                         const bool initialAC,
                                         const bool initialCarry) {
        cpu.A = initialAccumulator;
        cpu.Status.AC(initialAC);
        cpu.Status.C(initialCarry);
        mem[0x0000] = DAA;
        mem[0x0001] = RET;

        cyclesExpected = 4;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then: DAA updates S/Z/P from the adjusted value. AC reflects the
        // carry out of bit 3 of the BCD correction add; CY keeps the incoming
        // carry or the carry produced by the 0x60 correction.
        I8080_Status expectedStatus{};
        expectedStatus.Value = 0;
        expectedStatus.S((expectedAccumulator & 0x80) != 0);
        expectedStatus.Z(expectedAccumulator == 0);
        expectedStatus.P(true);
        for (BYTE bit = 0; bit < 8; ++bit) {
            if ((expectedAccumulator >> bit) & 0x1)
                expectedStatus.P(!expectedStatus.P());
        }
        expectedStatus.AC(expectedAC);
        expectedStatus.C(initialCarry);

        EXPECT_EQ(cpu.A, expectedAccumulator);
        CheckStatus(expectedStatus);
        CheckCyclesCount();
    }
};

TEST_F(I8080_DAAFixture, DAA_1) {
    DAA_CanDecimalAdjustAccumulator(0x9B, 0x01, true, true, true);
}

TEST_F(I8080_DAAFixture, DAA_2) {
    DAA_CanDecimalAdjustAccumulator(0x9A, 0x00, true, true, true);
}

TEST_F(I8080_DAAFixture, DAA_3) {
    DAA_CanDecimalAdjustAccumulator(0x03, 0x09, false, true, false);
}

TEST_F(I8080_DAAFixture, DAA_4) {
    DAA_CanDecimalAdjustAccumulator(0x25, 0x8B, false, true, true);
}

TEST_F(I8080_DAAFixture, DAA_5) {
    DAA_CanDecimalAdjustAccumulator(0x28, 0x2E, false, true, false);
}

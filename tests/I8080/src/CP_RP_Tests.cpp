#include "I8080_TestingSuite.h"

class I8080_CP_RPFixture : public I8080_TestFixture {
public:
    void CP_CanCall(const bool canCall, const bool canReturn) {
        // given:
        cpu.A = 0xFF;
        cpu.Status.S = !canCall;
        mem[0x0000] = CP;
        mem[0x0001] = 0x3C;
        mem[0x0002] = 0x00;
        // Hack to simulate Z flag change in runtime
        mem[0x003C] = ANI;
        mem[0x003D] = canReturn ? 0x00 : 0xFF;
        mem[0x003E] = RP;

        cyclesExpected = 0;
        cyclesExpected += canCall ? 17 : 11;                        // CP
        cyclesExpected += canCall ? 7 : 0;                          // ANI
        cyclesExpected += canCall ? (canReturn ? 11 : 5) : 0;       // RP

        const WORD targetPC = canCall ? (canReturn ? 0x0003 : 0x003E) : 0x0003;
        mem[targetPC] = RET;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(cpu.PC, targetPC);
        CheckCyclesCount();
    }
};

TEST_F(I8080_CP_RPFixture, CP_CanCallAndCanReturn) {
    CP_CanCall(true, true);
}

TEST_F(I8080_CP_RPFixture, CP_CannotCall) {
    CP_CanCall(false, false);
}

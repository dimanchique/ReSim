#include "I8080_TestingSuite.h"

class I8080_CNC_RNCFixture : public I8080_TestFixture {
public:
    void CNC_CanCall(const bool canCall, const bool canReturn) {
        // given:
        cpu.Status.C = !canCall;
        mem[0x0000] = CNC;
        mem[0x0001] = 0x3C;
        mem[0x0002] = 0x00;
        // Hack to simulate C flag change in runtime
        mem[0x003C] = canCall == canReturn ? NOP : CMC;
        mem[0x003D] = RNC;

        cyclesExpected = 0;
        cyclesExpected += canCall ? 17 : 11;                        // CNC
        cyclesExpected += canCall ? 4 : 0;                          // NOP/CMC
        cyclesExpected += canCall ? (canReturn ? 11 : 5) : 0;       // RNC

        const WORD targetPC = canCall ? (canReturn ? 0x0003 : 0x003E) : 0x0003;
        mem[targetPC] = RET;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(cpu.PC, targetPC);
        CheckCyclesCount();
    }
};

TEST_F(I8080_CNC_RNCFixture, CNC_CanCallAndCanReturn) {
    CNC_CanCall(true, true);
}

TEST_F(I8080_CNC_RNCFixture, CNC_CannotCall) {
    CNC_CanCall(false, false);
}

#include "I8080_TestingSuite.h"

class I8080_CC_RCFixture : public I8080_TestFixture {
public:
    void CC_CanCall(const bool canCall, const bool canReturn) {
        // given:
        cpu.Status.C = canCall;
        mem[0x0000] = CC;
        mem[0x0001] = 0x3C;
        mem[0x0002] = 0x00;
        // Hack to simulate C flag change in runtime
        mem[0x003C] = canCall == canReturn ? NOP : CMC;
        mem[0x003D] = RC;

        const WORD targetPC = canCall ? (canReturn ? 0x0003 : 0x003E) : 0x0003;
        mem[targetPC] = RET;

        // when/then: check cycles after every instruction. Checking only the
        // total would let a wrong CALL count be cancelled out by a wrong RET
        // count (17+11 and 18+10 both add up to 28).
        U32 cyclesBefore = cpu.cycles;
        cpu.Step();  // CC
        EXPECT_EQ(cpu.cycles - cyclesBefore, canCall ? 17U : 11U);
        EXPECT_EQ(cpu.PC, canCall ? 0x003C : 0x0003);

        if (!canCall)
            return;

        cyclesBefore = cpu.cycles;
        cpu.Step();  // NOP/CMC
        EXPECT_EQ(cpu.cycles - cyclesBefore, 4U);
        EXPECT_EQ(cpu.PC, 0x003D);

        cyclesBefore = cpu.cycles;
        cpu.Step();  // RC
        EXPECT_EQ(cpu.cycles - cyclesBefore, canReturn ? 11U : 5U);
        EXPECT_EQ(cpu.PC, targetPC);
    }
};

TEST_F(I8080_CC_RCFixture, CC_CanCallAndCanReturn) {
    CC_CanCall(true, true);
}

TEST_F(I8080_CC_RCFixture, CC_CannotCall) {
    CC_CanCall(false, false);
}

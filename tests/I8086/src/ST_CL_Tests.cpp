#include "I8086_ImpliedOpTests.h"

class I8086_ST_CL_CM_Fixture : public I8086_ImpliedOpFixture {
public:
    void ST_CanSetFlag(I8086_OpCodes_Main opCode, const WORD statusFieldMask) {
        // given:
        cpu.Status.Value &= ~statusFieldMask;

        // when:
        TestImpliedInstruction(opCode);

        // then:
        EXPECT_EQ(cpu.Status.Value & statusFieldMask, statusFieldMask);
    }

    void CL_CanClearFlag(I8086_OpCodes_Main opCode, const WORD statusFieldMask) {
        // given:
        cpu.Status.Value |= statusFieldMask;

        // when:
        TestImpliedInstruction(opCode);

        // then:
        EXPECT_EQ(cpu.Status.Value & statusFieldMask, 0);
    }

    void CM_CanComplimentCarry(bool initialCarry) {
        // given:
        cpu.Status.C(initialCarry);

        // when:
        TestImpliedInstruction(CMC);

        // then:
        EXPECT_EQ(cpu.Status.C(), !initialCarry);
    }
};

TEST_F(I8086_ST_CL_CM_Fixture, STC_CanSetCarry) {
    ST_CanSetFlag(STC, I8086_Status_C);
}

TEST_F(I8086_ST_CL_CM_Fixture, STD_CanSetDirection) {
    ST_CanSetFlag(STD, I8086_Status_D);
}

TEST_F(I8086_ST_CL_CM_Fixture, STI_CanSetInterrupt) {
    ST_CanSetFlag(STI, I8086_Status_I);
}

TEST_F(I8086_ST_CL_CM_Fixture, CLC_CanClearCarry) {
    CL_CanClearFlag(CLC, I8086_Status_C);
}

TEST_F(I8086_ST_CL_CM_Fixture, CLD_CanClearDirection) {
    CL_CanClearFlag(CLD, I8086_Status_D);
}

TEST_F(I8086_ST_CL_CM_Fixture, CL_CanClearInterrupt) {
    CL_CanClearFlag(CLI, I8086_Status_I);
}

TEST_F(I8086_ST_CL_CM_Fixture, CM_CanComplementCarry_1) {
    CM_CanComplimentCarry(true);
}

TEST_F(I8086_ST_CL_CM_Fixture, CM_CanComplementCarry_2) {
    CM_CanComplimentCarry(false);
}

// ---- Run / Stop / Reset lifecycle ------------------------------------------
// HLT lives in MISC_Ops.h with the flag instructions above. It must end Run()
// cleanly: no unsigned cycle underflow and no PC rewind off the stop opcode.

TEST_F(I8086_ST_CL_CM_Fixture, HLT_StopsRunWithoutCycleUnderflow) {
    mem[effectiveAddress++] = NOP;
    mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

    const U32 cycles = cpu.RunUnpaced();
    EXPECT_LT(cycles, 64u);
    EXPECT_EQ(cpu.PC, 0x1002);

    // A second Run() must not execute anything else, so it reports no cycles.
    const U32 cyclesAgain = cpu.RunUnpaced();
    EXPECT_EQ(cyclesAgain, 0u);
    EXPECT_EQ(cpu.PC, 0x1002);
}

TEST_F(I8086_ST_CL_CM_Fixture, StopPreventsExecution) {
    mem[effectiveAddress] = NOP;

    cpu.Stop();
    const U32 cycles = cpu.RunUnpaced();
    EXPECT_EQ(cycles, 0u);
    EXPECT_EQ(cpu.PC, 0x1000);
}

TEST_F(I8086_ST_CL_CM_Fixture, ResetClearsStopRequest) {
    cpu.Stop();
    cpu.Reset();

    // Reset restores the architectural reset state; set up a small program.
    cpu.CS = 0x1000;
    cpu.PC = 0x1000;
    mem[effectiveAddress++] = NOP;
    mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

    const U32 cycles = cpu.RunUnpaced();
    EXPECT_LT(cycles, 64u);
    EXPECT_GT(cycles, 0u);
    EXPECT_EQ(cpu.PC, 0x1002);
}

TEST_F(I8086_ST_CL_CM_Fixture, HltWithoutPredicateWaitsForInterrupt) {
    cpu.SetStopPredicate(nullptr);
    mem[effectiveAddress++] = NOP;
    mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x1001);

    const U32 beforeHlt = cpu.cycles;
    ASSERT_EQ(cpu.Step(), StepResult::Ok) << "HLT itself executes and retires";
    EXPECT_TRUE(cpu.IsHalted());
    EXPECT_EQ(cpu.PC, 0x1002);
    EXPECT_EQ(cpu.cycles - beforeHlt, 2u);

    const U32 beforeWait = cpu.cycles;
    EXPECT_EQ(cpu.Step(), StepResult::Halted);
    EXPECT_TRUE(cpu.IsHalted());
    EXPECT_EQ(cpu.PC, 0x1002);
    EXPECT_EQ(cpu.cycles, beforeWait) << "waiting consumes no cycles";
}

TEST_F(I8086_ST_CL_CM_Fixture, StopPredicateSurvivesResetAndSeesCpuState) {
    cpu.SetStopPredicate([](const I8086 &state, const BYTE opCode) {
        return opCode == I8086_OpCodes_Main::NOP && state.AX == 0x1234;
    });
    cpu.Reset();
    cpu.CS = 0x1000;
    cpu.PC = 0x1000;
    mem[EFFECTIVE_ADDRESS(0x1000, 0x1000)] = I8086_OpCodes_Main::NOP;
    cpu.AX = 0x1234;

    EXPECT_EQ(cpu.Step(), StepResult::Stopped);
    EXPECT_EQ(cpu.PC, 0x1001);
    EXPECT_TRUE(cpu.IsHalted() == false);
}

TEST_F(I8086_ST_CL_CM_Fixture, ResetClearsHaltedState) {
    cpu.SetStopPredicate(nullptr);
    mem[effectiveAddress] = I8086_OpCodes_Main::HLT;
    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    ASSERT_TRUE(cpu.IsHalted());

    cpu.Reset();
    EXPECT_FALSE(cpu.IsHalted());

    cpu.CS = 0x1000;
    cpu.PC = 0x1000;
    mem[EFFECTIVE_ADDRESS(0x1000, 0x1000)] = I8086_OpCodes_Main::NOP;
    EXPECT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x1001);
}

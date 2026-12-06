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
        cpu.Status.C = initialCarry;

        // when:
        TestImpliedInstruction(CMC);

        // then:
        EXPECT_EQ(cpu.Status.C, !initialCarry);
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
    mem[effectiveAddress] = I8086_STOP_OPCODE;

    const U32 cycles = cpu.RunUnpaced();
    EXPECT_LT(cycles, 64u);
    EXPECT_EQ(cpu.PC, 0x1002);

    // A second Run() must not execute anything else.
    const U32 cyclesAgain = cpu.RunUnpaced();
    EXPECT_EQ(cyclesAgain, cycles);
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
    cpu.currentSegment = &cpu.DS;
    mem[effectiveAddress++] = NOP;
    mem[effectiveAddress] = I8086_STOP_OPCODE;

    const U32 cycles = cpu.RunUnpaced();
    EXPECT_LT(cycles, 64u);
    EXPECT_GT(cycles, 0u);
    EXPECT_EQ(cpu.PC, 0x1002);
}

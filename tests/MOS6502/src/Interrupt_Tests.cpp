#include "MOS6502_TestingSuite.h"

class MOS6502_InterruptFixture : public MOS6502_TestFixture {
public:
    // The base fixture prints the cycle counters in TearDown; interrupt tests
    // assert them explicitly instead.
    void TearDown() override {}

    void SetIRQVector(const WORD address) {
        mem[0xFFFE] = static_cast<BYTE>(address & 0xFF);
        mem[0xFFFF] = static_cast<BYTE>(address >> 8);
    }

    void SetNMIVector(const WORD address) {
        mem[0xFFFA] = static_cast<BYTE>(address & 0xFF);
        mem[0xFFFB] = static_cast<BYTE>(address >> 8);
    }

    U32 StepAndGetCycles() {
        const U32 before = cpu.cycles;
        EXPECT_TRUE(cpu.Step() == StepResult::Ok);
        return cpu.cycles - before;
    }
};

TEST_F(MOS6502_InterruptFixture, ResetSetsIAndClearsPendingInterrupts) {
    cpu.AssertIRQ();
    cpu.AssertNMI();
    ASSERT_TRUE(cpu.IsNMIPending());

    cpu.Reset();

    EXPECT_TRUE(cpu.Status.I());
    EXPECT_FALSE(cpu.IsIRQPending());
    EXPECT_FALSE(cpu.IsNMIPending());
}

TEST_F(MOS6502_InterruptFixture, IRQ_IsMaskedByI) {
    cpu.Status.I(true);
    cpu.PC = 0xFF00;
    cpu.SP = 0xFF;
    mem[0xFF00] = NOP_IMPL;
    cpu.AssertIRQ();

    const U32 stepCycles = StepAndGetCycles();

    EXPECT_EQ(cpu.PC, 0xFF01);
    EXPECT_EQ(cpu.SP, 0xFF);
    EXPECT_EQ(stepCycles, 2u);
    EXPECT_TRUE(cpu.IsIRQPending() == false);
}

TEST_F(MOS6502_InterruptFixture, IRQ_IsServicedWhenIclear) {
    cpu.Status.Value = 0;  // I = 0
    cpu.PC = 0x1234;
    cpu.SP = 0xFF;
    SetIRQVector(0x8000);
    cpu.AssertIRQ();

    const U32 stepCycles = StepAndGetCycles();

    EXPECT_EQ(cpu.PC, 0x8000);
    EXPECT_EQ(cpu.SP, 0xFC);
    EXPECT_EQ(stepCycles, 7u);
    EXPECT_TRUE(cpu.Status.I());

    // PCH, PCL, status: B=0, bit5=1.
    EXPECT_EQ(mem[0x1FF], 0x12);
    EXPECT_EQ(mem[0x1FE], 0x34);
    EXPECT_EQ(mem[0x1FD] & MOS6502_Status_B, 0);
    EXPECT_EQ(mem[0x1FD] & MOS6502_Status_UNUSED, MOS6502_Status_UNUSED);
}

TEST_F(MOS6502_InterruptFixture, IRQ_IsLevelSensitive) {
    cpu.Status.Value = 0;  // I = 0
    cpu.PC = 0x1234;
    cpu.SP = 0xFF;
    SetIRQVector(0x8000);
    mem[0x8000] = RTI_IMPL;
    cpu.AssertIRQ();

    EXPECT_EQ(StepAndGetCycles(), 7u);   // enter IRQ
    EXPECT_EQ(cpu.PC, 0x8000);

    EXPECT_EQ(StepAndGetCycles(), 6u);   // RTI restores PC and I
    EXPECT_EQ(cpu.PC, 0x1234);
    EXPECT_FALSE(cpu.Status.I());

    // The line is still asserted, so the next instruction boundary services
    // the IRQ again.
    EXPECT_EQ(StepAndGetCycles(), 7u);
    EXPECT_EQ(cpu.PC, 0x8000);
}

TEST_F(MOS6502_InterruptFixture, NMI_IgnoresI) {
    cpu.Status.Value = MOS6502_Status_I;
    cpu.PC = 0x1234;
    cpu.SP = 0xFF;
    SetNMIVector(0x8000);
    cpu.AssertNMI();

    const U32 stepCycles = StepAndGetCycles();

    EXPECT_EQ(cpu.PC, 0x8000);
    EXPECT_EQ(cpu.SP, 0xFC);
    EXPECT_EQ(stepCycles, 7u);
    EXPECT_TRUE(cpu.Status.I());
    EXPECT_FALSE(cpu.IsNMIPending());

    EXPECT_EQ(mem[0x1FF], 0x12);
    EXPECT_EQ(mem[0x1FE], 0x34);
    EXPECT_EQ(mem[0x1FD] & MOS6502_Status_B, 0);
    EXPECT_EQ(mem[0x1FD] & MOS6502_Status_UNUSED, MOS6502_Status_UNUSED);
}

TEST_F(MOS6502_InterruptFixture, NMI_IsEdgeTriggered) {
    cpu.Status.Value = MOS6502_Status_I;
    cpu.PC = 0x1234;
    cpu.SP = 0xFF;
    SetNMIVector(0x8000);
    mem[0x8000] = NOP_IMPL;

    cpu.AssertNMI();
    EXPECT_EQ(StepAndGetCycles(), 7u);  // first NMI
    EXPECT_EQ(cpu.PC, 0x8000);
    EXPECT_EQ(cpu.SP, 0xFC);

    // Holding the line asserted does not create a second NMI.
    cpu.AssertNMI();
    EXPECT_EQ(StepAndGetCycles(), 2u);  // NOP executes normally
    EXPECT_EQ(cpu.PC, 0x8001);
    EXPECT_EQ(cpu.SP, 0xFC);

    // A new falling edge creates a new pending NMI.
    cpu.ClearNMI();
    cpu.AssertNMI();
    EXPECT_EQ(StepAndGetCycles(), 7u);
    EXPECT_EQ(cpu.PC, 0x8000);
    EXPECT_EQ(cpu.SP, 0xF9);
}

TEST_F(MOS6502_InterruptFixture, NMI_HasPriorityOverIRQ) {
    cpu.Status.Value = 0;  // IRQ unmasked
    cpu.PC = 0x1234;
    cpu.SP = 0xFF;
    SetIRQVector(0x9000);
    SetNMIVector(0x8000);
    cpu.AssertIRQ();
    cpu.AssertNMI();

    EXPECT_EQ(StepAndGetCycles(), 7u);
    EXPECT_EQ(cpu.PC, 0x8000);
    EXPECT_FALSE(cpu.IsNMIPending());
}

TEST_F(MOS6502_InterruptFixture, RTI_RestoresIAndPC) {
    cpu.Status.Value = 0;
    cpu.PC = 0x1234;
    cpu.SP = 0xFF;
    SetIRQVector(0x8000);
    mem[0x8000] = RTI_IMPL;
    cpu.AssertIRQ();

    EXPECT_EQ(StepAndGetCycles(), 7u);
    EXPECT_EQ(cpu.PC, 0x8000);
    EXPECT_TRUE(cpu.Status.I());

    EXPECT_EQ(StepAndGetCycles(), 6u);
    EXPECT_EQ(cpu.PC, 0x1234);
    EXPECT_EQ(cpu.SP, 0xFF);
    EXPECT_FALSE(cpu.Status.I());
}

TEST_F(MOS6502_InterruptFixture, BRK_PushesBAndSkipsSignatureByte) {
    cpu.Status.Value = 0;
    cpu.PC = 0x1234;
    cpu.SP = 0xFF;
    SetIRQVector(0x8000);
    mem[0x1234] = BRK_IMPL;
    mem[0x1235] = 0xEA;  // signature/padding byte
    mem[0x8000] = RTI_IMPL;

    EXPECT_EQ(StepAndGetCycles(), 7u);
    EXPECT_EQ(cpu.PC, 0x8000);
    EXPECT_EQ(cpu.SP, 0xFC);
    EXPECT_TRUE(cpu.Status.I());

    // Return address is BRK + 2 (0x1236), and B is set in the pushed status.
    EXPECT_EQ(mem[0x1FF], 0x12);
    EXPECT_EQ(mem[0x1FE], 0x36);
    EXPECT_EQ(mem[0x1FD] & MOS6502_Status_B, MOS6502_Status_B);
    EXPECT_EQ(mem[0x1FD] & MOS6502_Status_UNUSED, MOS6502_Status_UNUSED);

    EXPECT_EQ(StepAndGetCycles(), 6u);
    EXPECT_EQ(cpu.PC, 0x1236);
}

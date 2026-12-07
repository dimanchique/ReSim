#include "I8080_TestingSuite.h"

class I8080_INTFixture : public I8080_TestFixture {
public:
    void PrepareInterruptProgram(const BYTE first, const BYTE second) {
        cpu.PC = 0x0000;
        mem[0x0000] = first;
        mem[0x0001] = second;
        mem[0x0002] = NOP;
        mem[0x0003] = NOP;
        cyclesPassed = 0;
        cyclesExpected = 0;
    }
};

TEST_F(I8080_INTFixture, EI_DI_ToggleInterruptEnable) {
    PrepareInterruptProgram(EI, DI);

    EXPECT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_TRUE(cpu.GetInterruptEnable());

    EXPECT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_FALSE(cpu.GetInterruptEnable());
}

TEST_F(I8080_INTFixture, InterruptIsNotAcknowledgedWhenDisabled) {
    PrepareInterruptProgram(NOP, NOP);
    cpu.RequestInterrupt(1);

    EXPECT_EQ(cpu.Step(), StepResult::Ok);

    EXPECT_EQ(cpu.PC, 0x0001);
    EXPECT_EQ(cpu.SP, 0xFFFF);
    EXPECT_TRUE(cpu.GetInterruptLine());
    EXPECT_FALSE(cpu.GetInterruptEnable());
}

TEST_F(I8080_INTFixture, EI_DelaysInterruptByOneInstruction) {
    PrepareInterruptProgram(EI, NOP);
    cpu.RequestInterrupt(1);

    // EI: INTE becomes true, but interrupt recognition is delayed.
    EXPECT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_TRUE(cpu.GetInterruptEnable());
    EXPECT_EQ(cpu.PC, 0x0001);
    EXPECT_EQ(cpu.SP, 0xFFFF);

    // The instruction after EI executes without servicing the interrupt.
    EXPECT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x0002);
    EXPECT_EQ(cpu.SP, 0xFFFF);
    EXPECT_TRUE(cpu.GetInterruptLine());

    // Next instruction boundary acknowledges INT and jumps to RST 1 (0x0008).
    cpu.cycles = 0;
    EXPECT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x0008);
    EXPECT_EQ(cpu.SP, 0xFFFD);
    EXPECT_EQ(cpu.cycles, 11u);
    EXPECT_FALSE(cpu.GetInterruptLine());
    EXPECT_FALSE(cpu.GetInterruptEnable());

    // Pushed return address is the instruction after the delayed NOP.
    // SP starts at 0xFFFF: high byte lands at 0xFFFE, low byte at 0xFFFD.
    EXPECT_EQ(mem[0xFFFE], 0x00);
    EXPECT_EQ(mem[0xFFFD], 0x02);
}

TEST_F(I8080_INTFixture, InterruptVectorSelectsRstAddress) {
    PrepareInterruptProgram(EI, NOP);
    cpu.RequestInterrupt(7);

    EXPECT_EQ(cpu.Step(), StepResult::Ok);  // EI
    EXPECT_EQ(cpu.Step(), StepResult::Ok);  // delayed instruction
    EXPECT_EQ(cpu.Step(), StepResult::Ok);  // INTA

    EXPECT_EQ(cpu.PC, 0x0038);
}

TEST_F(I8080_INTFixture, DI_CancelsPendingInterruptService) {
    PrepareInterruptProgram(EI, DI);
    cpu.RequestInterrupt(3);

    EXPECT_EQ(cpu.Step(), StepResult::Ok);  // EI
    EXPECT_EQ(cpu.Step(), StepResult::Ok);  // delayed instruction: DI
    EXPECT_EQ(cpu.Step(), StepResult::Ok);  // NOP, must not service

    EXPECT_EQ(cpu.PC, 0x0003);
    EXPECT_EQ(cpu.SP, 0xFFFF);
    EXPECT_FALSE(cpu.GetInterruptEnable());
    EXPECT_TRUE(cpu.GetInterruptLine());
}

TEST_F(I8080_INTFixture, ClearInterruptReleasesLine) {
    cpu.RequestInterrupt(0);
    EXPECT_TRUE(cpu.GetInterruptLine());

    cpu.ClearInterrupt();
    EXPECT_FALSE(cpu.GetInterruptLine());
}

TEST_F(I8080_INTFixture, RequestInterruptMasksVector) {
    PrepareInterruptProgram(EI, NOP);
    cpu.RequestInterrupt(0x0A);  // masked to vector 2 -> 0x0010

    EXPECT_EQ(cpu.Step(), StepResult::Ok);  // EI
    EXPECT_EQ(cpu.Step(), StepResult::Ok);  // delayed instruction
    EXPECT_EQ(cpu.Step(), StepResult::Ok);  // INTA

    EXPECT_EQ(cpu.PC, 0x0010);
}

#include <gtest/gtest.h>
#include <initializer_list>

#include "I8086.h"
#include "I8086_TestHelpers.h"
#include "bus.h"
#include "memory.h"

// Interrupt-vector-table behaviour: push order, IF/TF masking, vector fetch,
// IRET, external INTR/NMI lines and divide-error traps.
class I8086_InterruptFixture : public testing::Test {
protected:
    Memory<DWORD> mem{1024 * 1024};
    I8086 cpu{};
    Bus<DWORD> bus{};

    static constexpr WORD CODE_SEG = 0x1000;
    static constexpr WORD CODE_OFF = 0x0100;
    static constexpr WORD STACK_SEG = 0x2000;
    static constexpr WORD STACK_OFF = 0x1000;

    void SetUp() override {
        mem.Reset();
        cpu.Reset();
        cpu.SetStopPredicate(&I8086_StopAtHlt);
        bus.Attach(&mem, 0x0000, 0x000FFFFF);
        cpu.SetBusInstance(&bus);
        cpu.CS = CODE_SEG;
        cpu.PC = CODE_OFF;
        cpu.SS = STACK_SEG;
        cpu.SP = STACK_OFF;
        cpu.DS = 0x0000;
        cpu.ES = 0x0000;
    }

    void load(std::initializer_list<BYTE> bytes, WORD offset = CODE_OFF) {
        DWORD address = EFFECTIVE_ADDRESS(offset, CODE_SEG);
        for (BYTE b : bytes)
            mem[address++] = b;
    }

    void setVector(const BYTE vector, const WORD ip, const WORD cs) {
        const DWORD address = static_cast<DWORD>(vector) * 4u;
        mem[address] = ip & 0xFF;
        mem[address + 1] = (ip >> 8) & 0xFF;
        mem[address + 2] = cs & 0xFF;
        mem[address + 3] = (cs >> 8) & 0xFF;
    }

    WORD stackWord(const WORD offset) const {
        const DWORD address = EFFECTIVE_ADDRESS(offset, STACK_SEG);
        return static_cast<WORD>(mem.Read(address) | (mem.Read(address + 1) << 8));
    }
};

TEST_F(I8086_InterruptFixture, IntImmediatePushesFrameAndJumpsToVector) {
    load({0xCD, 0x21, 0xF4});  // INT 0x21 ; HLT
    setVector(0x21, 0x1234, 0x5678);
    cpu.Status.Value = I8086_Status_C | I8086_Status_Z | I8086_Status_T | I8086_Status_I;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);

    EXPECT_EQ(cpu.PC, 0x1234);
    EXPECT_EQ(cpu.CS, 0x5678);
    EXPECT_EQ(cpu.SP, STACK_OFF - 6);
    // Pushed FLAGS, then CS, then IP (IP ends up at the lowest address).
    EXPECT_EQ(stackWord(STACK_OFF - 2), 0xF343);  // Normalize(C|Z|T|I)
    EXPECT_EQ(stackWord(STACK_OFF - 4), CODE_SEG);
    EXPECT_EQ(stackWord(STACK_OFF - 6), CODE_OFF + 2);
    EXPECT_EQ(cpu.lastTrapVector, 0x21);
    EXPECT_TRUE(cpu.trapOccurred);

    // IF and TF are cleared by the interrupt sequence; other flags survive.
    EXPECT_EQ(cpu.Status.I(), 0);
    EXPECT_EQ(cpu.Status.T(), 0);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.Z(), 1);
}

TEST_F(I8086_InterruptFixture, Int3UsesFixedVector3) {
    load({0xCC});
    setVector(3, 0x2345, 0x3456);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x2345);
    EXPECT_EQ(cpu.CS, 0x3456);
    EXPECT_EQ(cpu.lastTrapVector, 3);
}

TEST_F(I8086_InterruptFixture, IntoWithoutOverflowDoesNothing) {
    load({0xCE});
    setVector(4, 0x1111, 0x2222);
    cpu.Status.O(0);
    cpu.SP = STACK_OFF;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, CODE_OFF + 1);
    EXPECT_EQ(cpu.CS, CODE_SEG);
    EXPECT_EQ(cpu.SP, STACK_OFF);
    EXPECT_FALSE(cpu.trapOccurred);
}

TEST_F(I8086_InterruptFixture, IntoWithOverflowUsesVector4) {
    load({0xCE});
    setVector(4, 0x1111, 0x2222);
    cpu.Status.O(1);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x1111);
    EXPECT_EQ(cpu.CS, 0x2222);
    EXPECT_EQ(cpu.lastTrapVector, 4);
}

TEST_F(I8086_InterruptFixture, IretRestoresIpCsAndFlags) {
    load({0xCF});
    // Frame laid out by an interrupt: IP, CS, FLAGS at ascending addresses.
    const WORD frame = STACK_OFF;
    const auto put = [&](const WORD offset, const WORD value) {
        const DWORD address = EFFECTIVE_ADDRESS(offset, STACK_SEG);
        mem[address] = value & 0xFF;
        mem[address + 1] = (value >> 8) & 0xFF;
    };
    put(frame, 0x4567);
    put(frame + 2, 0x6789);
    put(frame + 4, I8086_Status_C | I8086_Status_I | I8086_Status_T);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x4567);
    EXPECT_EQ(cpu.CS, 0x6789);
    EXPECT_EQ(cpu.SP, frame + 6);
    EXPECT_EQ(cpu.Status.Value,
              I8086_Status_C | I8086_Status_I | I8086_Status_T | I8086_Status::FixedBits);
}

TEST_F(I8086_InterruptFixture, IntrLineIsMaskedWhenIfIsClear) {
    load({0x90});  // NOP
    cpu.Status.I(0);
    cpu.RequestInterrupt(0x08);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, CODE_OFF + 1);
    EXPECT_EQ(cpu.CS, CODE_SEG);
    EXPECT_FALSE(cpu.trapOccurred);
    EXPECT_TRUE(cpu.intrPending);
}

TEST_F(I8086_InterruptFixture, IntrLineIsTakenWhenIfIsSet) {
    setVector(0x08, 0x0100, 0x3000);
    cpu.Status.I(1);
    cpu.RequestInterrupt(0x08);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x0100);
    EXPECT_EQ(cpu.CS, 0x3000);
    EXPECT_EQ(cpu.lastTrapVector, 0x08);
    EXPECT_FALSE(cpu.intrPending);
}

TEST_F(I8086_InterruptFixture, NmiIsTakenWithIfClearAndUsesVector2) {
    setVector(2, 0x0077, 0x4000);
    cpu.Status.I(0);
    cpu.RequestNmi();

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x0077);
    EXPECT_EQ(cpu.CS, 0x4000);
    EXPECT_EQ(cpu.lastTrapVector, 2);
    EXPECT_FALSE(cpu.nmiPending);
}

TEST_F(I8086_InterruptFixture, NmiHasPriorityOverIntr) {
    setVector(2, 0x0200, 0x5000);
    setVector(0x09, 0x0300, 0x6000);
    cpu.Status.I(1);
    cpu.RequestNmi();
    cpu.RequestInterrupt(0x09);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.lastTrapVector, 2);
    EXPECT_TRUE(cpu.intrPending);
    EXPECT_FALSE(cpu.nmiPending);
}

TEST_F(I8086_InterruptFixture, StiDelaysIntrByOneInstruction) {
    load({0xFB, 0x90, 0xF4});  // STI ; NOP ; HLT
    setVector(0x0A, 0x1234, 0x3456);
    cpu.Status.I(0);
    cpu.RequestInterrupt(0x0A);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // STI: IF=1, one-instruction inhibit
    EXPECT_EQ(cpu.PC, CODE_OFF + 1);
    EXPECT_EQ(cpu.Status.I(), 1);
    EXPECT_FALSE(cpu.trapOccurred);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // NOP executes before INTR is taken
    EXPECT_EQ(cpu.PC, CODE_OFF + 2);
    EXPECT_FALSE(cpu.trapOccurred);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // now the interrupt is serviced
    EXPECT_EQ(cpu.PC, 0x1234);
    EXPECT_EQ(cpu.CS, 0x3456);
    EXPECT_EQ(cpu.lastTrapVector, 0x0A);
}

TEST_F(I8086_InterruptFixture, DivideByZeroRaisesVector0) {
    load({0xF6, 0xF0});  // DIV AL
    setVector(0, 0x0BAD, 0x0F00);
    cpu.AL = 0;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x0BAD);
    EXPECT_EQ(cpu.CS, 0x0F00);
    EXPECT_EQ(cpu.lastTrapVector, 0);
    EXPECT_EQ(stackWord(STACK_OFF - 6), CODE_OFF + 2);
}

TEST_F(I8086_InterruptFixture, DivideQuotientOverflowRaisesVector0) {
    load({0xF6, 0xF3});  // DIV BL
    setVector(0, 0x0BAD, 0x0F00);
    cpu.AX = 0x1000;
    cpu.BL = 1;  // quotient 0x1000 does not fit in AL

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.lastTrapVector, 0);
    EXPECT_EQ(cpu.AX, 0x1000);  // the faulting instruction writes no result
}

TEST_F(I8086_InterruptFixture, IdivByZeroRaisesVector0) {
    load({0xF6, 0xF8});  // IDIV AL
    setVector(0, 0x0BAD, 0x0F00);
    cpu.AL = 0;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.lastTrapVector, 0);
    EXPECT_EQ(cpu.PC, 0x0BAD);
}

TEST_F(I8086_InterruptFixture, TrapFlagServicesVector1AfterInstruction) {
    load({0x90, 0xF4});  // NOP ; HLT
    setVector(1, 0x1234, 0x5678);
    cpu.SP = STACK_OFF;
    cpu.Status.T(1);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // NOP retires; trap is latched
    EXPECT_EQ(cpu.PC, CODE_OFF + 1);
    EXPECT_EQ(cpu.SP, STACK_OFF);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // trap before the next instruction
    EXPECT_EQ(cpu.PC, 0x1234);
    EXPECT_EQ(cpu.CS, 0x5678);
    EXPECT_EQ(cpu.SP, STACK_OFF - 6);
    EXPECT_EQ(stackWord(STACK_OFF - 2),
              static_cast<WORD>(I8086_Status_T | I8086_Status::FixedBits));
    EXPECT_EQ(stackWord(STACK_OFF - 4), CODE_SEG);
    EXPECT_EQ(stackWord(STACK_OFF - 6), CODE_OFF + 1);
    EXPECT_EQ(cpu.lastTrapVector, 1);
}

TEST_F(I8086_InterruptFixture, PopSregDelaysNmiByOneInstruction) {
    load({0x07, 0x90, 0x90});  // POP ES ; NOP ; NOP
    setVector(2, 0x2345, 0x6789);
    cpu.SP = STACK_OFF;
    cpu.Write<WORD>(EFFECTIVE_ADDRESS(STACK_OFF, STACK_SEG), 0x1234);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // POP ES
    EXPECT_EQ(cpu.ES, 0x1234);
    EXPECT_EQ(cpu.SP, STACK_OFF + 2);

    // A pin asserted at POP ES retirement is delayed by the next instruction.
    cpu.RequestNmi();
    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // NOP executes, NMI still pending
    EXPECT_EQ(cpu.PC, CODE_OFF + 2);
    EXPECT_EQ(cpu.SP, STACK_OFF + 2);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // NMI now serviced
    EXPECT_EQ(cpu.PC, 0x2345);
    EXPECT_EQ(cpu.CS, 0x6789);
    EXPECT_EQ(cpu.SP, STACK_OFF - 4);
    EXPECT_EQ(cpu.lastTrapVector, 2);
}

// ---- HLT wait mode ---------------------------------------------------------
// With no stop predicate installed, HLT is a real wait-for-interrupt
// instruction: PC moves past it, Step() returns Halted while waiting, and an
// NMI or unmasked INTR wakes the CPU by servicing its vector at the address
// after HLT.

TEST_F(I8086_InterruptFixture, StiHltCliWakesOnPendingIntrAndReturnsToCli) {
    cpu.SetStopPredicate(nullptr);
    load({0xFB, 0xF4, 0xFA, 0x90});  // STI ; HLT ; CLI ; NOP
    setVector(0x08, 0x0200, CODE_SEG);
    mem[EFFECTIVE_ADDRESS(0x0200, CODE_SEG)] = 0xCF;  // IRET

    cpu.Status.I(0);
    cpu.RequestInterrupt(0x08);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // STI: IF=1, one-instruction delay
    EXPECT_EQ(cpu.PC, CODE_OFF + 1);
    EXPECT_TRUE(cpu.Status.I());
    EXPECT_FALSE(cpu.trapOccurred);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // HLT executes despite pending INTR
    EXPECT_TRUE(cpu.IsHalted());
    EXPECT_EQ(cpu.PC, CODE_OFF + 2);
    EXPECT_FALSE(cpu.trapOccurred);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // INTR wakes and vectors
    EXPECT_FALSE(cpu.IsHalted());
    EXPECT_EQ(cpu.PC, 0x0200);
    EXPECT_EQ(cpu.CS, CODE_SEG);
    EXPECT_EQ(cpu.lastTrapVector, 0x08);
    EXPECT_FALSE(cpu.Status.I());
    EXPECT_EQ(stackWord(STACK_OFF - 6), CODE_OFF + 2)
        << "IRET must resume on the instruction after HLT";

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // IRET
    EXPECT_EQ(cpu.PC, CODE_OFF + 2);
    EXPECT_EQ(cpu.CS, CODE_SEG);
    EXPECT_TRUE(cpu.Status.I());

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // CLI
    EXPECT_EQ(cpu.PC, CODE_OFF + 3);
    EXPECT_FALSE(cpu.Status.I());

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // NOP
    EXPECT_EQ(cpu.PC, CODE_OFF + 4);
}

TEST_F(I8086_InterruptFixture, HltStaysHaltedWhileIfIsClear) {
    cpu.SetStopPredicate(nullptr);
    load({0xF4, 0x90});  // HLT ; NOP
    setVector(0x08, 0x0200, CODE_SEG);
    cpu.Status.I(0);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_TRUE(cpu.IsHalted());

    cpu.RequestInterrupt(0x08);
    EXPECT_EQ(cpu.Step(), StepResult::Halted);
    EXPECT_TRUE(cpu.IsHalted());
    EXPECT_TRUE(cpu.intrPending);
    EXPECT_EQ(cpu.PC, CODE_OFF + 1);

    cpu.Status.I(1);
    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_FALSE(cpu.IsHalted());
    EXPECT_EQ(cpu.PC, 0x0200);
    EXPECT_EQ(cpu.lastTrapVector, 0x08);
    EXPECT_FALSE(cpu.intrPending);
}

TEST_F(I8086_InterruptFixture, NmiWakesHaltedCpuEvenWithIfClear) {
    cpu.SetStopPredicate(nullptr);
    load({0xF4, 0x90});  // HLT ; NOP
    setVector(2, 0x0088, 0x4000);
    cpu.Status.I(0);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    ASSERT_TRUE(cpu.IsHalted());

    cpu.RequestNmi();
    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_FALSE(cpu.IsHalted());
    EXPECT_EQ(cpu.PC, 0x0088);
    EXPECT_EQ(cpu.CS, 0x4000);
    EXPECT_EQ(cpu.lastTrapVector, 2);
    EXPECT_EQ(stackWord(STACK_OFF - 6), CODE_OFF + 1);
}

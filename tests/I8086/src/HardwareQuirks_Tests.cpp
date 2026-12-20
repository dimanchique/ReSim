#include <gtest/gtest.h>
#include <initializer_list>

#include "I8086.h"
#include "I8086_TestHelpers.h"
#include "bus.h"
#include "memory.h"

// Regression tests for 8086 behaviours that the instruction-by-instruction
// documentation does not spell out, found by the SingleStepTests/8086 corpus:
// segment-relative word wrap, BP segment override, decimal-adjust quirks,
// REP-prefixed IMUL/IDIV, PUSH SP, SETMO, AAM 0 and opcode aliases.
class I8086_HardwareQuirksFixture : public testing::Test {
protected:
    Memory<DWORD> mem{1024 * 1024};
    I8086 cpu{};
    Bus<DWORD> bus{};

    static constexpr WORD CODE_SEG = 0x1000;
    static constexpr WORD CODE_OFF = 0x0100;

    void SetUp() override {
        mem.Reset();
        cpu.Reset();
        cpu.SetStopPredicate(&I8086_StopAtHlt);
        bus.Attach(&mem, 0x0000, 0x000FFFFF);
        cpu.SetBusInstance(&bus);
        cpu.CS = CODE_SEG;
        cpu.PC = CODE_OFF;
        cpu.SS = 0x2000;
        cpu.SP = 0x8000;
        cpu.DS = 0x0000;
        cpu.ES = 0x0000;
    }

    void load(std::initializer_list<BYTE> bytes) {
        DWORD address = EFFECTIVE_ADDRESS(CODE_OFF, CODE_SEG);
        for (BYTE byte : bytes)
            mem[address++] = byte;
    }

    void setVector(const BYTE vector, const WORD ip, const WORD cs) {
        const DWORD address = static_cast<DWORD>(vector) * 4u;
        mem[address] = ip & 0xFF;
        mem[address + 1] = (ip >> 8) & 0xFF;
        mem[address + 2] = cs & 0xFF;
        mem[address + 3] = (cs >> 8) & 0xFF;
    }
};

TEST_F(I8086_HardwareQuirksFixture, WordAccessWrapsAt16BitOffsetNotPhysicalAddress) {
    // Segment 0x1000: offset 0xFFFF is physical 0x1FFFF, but the second byte
    // comes from offset 0x0000 (physical 0x10000), inside the same segment.
    mem[0x1FFFF] = 0x34;
    mem[0x10000] = 0x12;

    EXPECT_EQ(cpu.ReadSegmented<WORD>(0xFFFF, 0x1000), 0x1234);

    cpu.WriteSegmented<WORD>(0xFFFF, 0x1000, 0xBEEF);
    EXPECT_EQ(mem[0x1FFFF], 0xEF);
    EXPECT_EQ(mem[0x10000], 0xBE);
}

TEST_F(I8086_HardwareQuirksFixture, ExplicitDsOverrideAppliesToBpOperand) {
    // 3E 8B 42 10 = MOV AX, DS:[BP+0x10]. Without the override this would use
    // SS, but an explicit DS override must win even though currentSegment
    // points at the default DS.
    load({0x3E, 0x8B, 0x42, 0x10, 0xF4});
    cpu.DS = 0x1000;
    cpu.SS = 0x2000;
    cpu.BP = 0x0100;
    const DWORD dsAddress = EFFECTIVE_ADDRESS(0x0110, cpu.DS);
    const DWORD ssAddress = EFFECTIVE_ADDRESS(0x0110, cpu.SS);
    cpu.Write<WORD>(dsAddress, 0x1234);
    cpu.Write<WORD>(ssAddress, 0xFFFF);

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.AX, 0x1234);
}

TEST_F(I8086_HardwareQuirksFixture, DaaOf9AWithAuxCarrySkipsHighCorrection) {
    // With AF=1, 0x9A receives only the +6 low correction: 0xA0.
    load({0x27, 0x27, 0xF4});  // DAA ; DAA ; HLT
    cpu.AL = 0x9A;
    cpu.Status.A(1);
    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.AL, 0xA0);

    // Re-run with AF=0: the 8086 then also applies the 0x60 correction.
    cpu.Reset();
    cpu.CS = CODE_SEG;
    cpu.PC = CODE_OFF;
    cpu.AL = 0x9A;
    cpu.Status.A(0);
    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.AL, 0x00);
    EXPECT_EQ(cpu.Status.C(), 1);
}

TEST_F(I8086_HardwareQuirksFixture, RepPrefixNegatesImulProduct) {
    // F3 F6 EB = REP IMUL BL. AL=3, BL=5 normally gives 0x000F.
    load({0xF3, 0xF6, 0xEB, 0xF4});
    cpu.AL = 0x03;
    cpu.BL = 0x05;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.AX, 0xFFF1);
}

TEST_F(I8086_HardwareQuirksFixture, RepPrefixNegatesIdivQuotient) {
    // F3 F6 FB = REP IDIV BL. AX=0x037B (891) / 0x7B (123) = 7 rem 30;
    // the 8086 negates only the quotient: AL=0xF9 (-7), AH=0x1E (30).
    load({0xF3, 0xF6, 0xFB, 0xF4});
    cpu.AX = 0x037B;
    cpu.BL = 0x7B;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.AH, 0x1E);
    EXPECT_EQ(cpu.AL, 0xF9);
}

TEST_F(I8086_HardwareQuirksFixture, IdivMostNegativeQuotientTraps) {
    // IDIV BL with AX=-128 and BL=1 produces -128, which the 8086 treats as
    // a divide error (valid byte quotients are -127..127).
    load({0xF6, 0xFB});
    setVector(0, 0x1234, 0x3000);
    cpu.AX = 0xFF80;
    cpu.BL = 0x01;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x1234);
    EXPECT_EQ(cpu.CS, 0x3000);
    EXPECT_EQ(cpu.lastTrapVector, 0);
}

TEST_F(I8086_HardwareQuirksFixture, PushSpStoresDecrementedValue) {
    // 54 = PUSH SP. The 8086 stores SP-2, not the value before the push.
    load({0x54, 0xF4});
    cpu.SP = 0x8000;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.SP, 0x7FFE);
    EXPECT_EQ(cpu.Read<WORD>(EFFECTIVE_ADDRESS(0x7FFE, cpu.SS)), 0x7FFE);
}

TEST_F(I8086_HardwareQuirksFixture, SetmoStoresAllOnes) {
    // D0 F2 = group-2 /6 (SETMO) on DL. The undocumented instruction stores
    // all ones regardless of the encoded count.
    load({0xD0, 0xF2, 0xF4});
    cpu.DL = 0x00;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.DL, 0xFF);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.A(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
    EXPECT_EQ(cpu.Status.S(), 1);
    EXPECT_EQ(cpu.Status.Z(), 0);
}

TEST_F(I8086_HardwareQuirksFixture, AamZeroRaisesDivideError) {
    // D4 00 = AAM 0, a divide error on the 8086.
    load({0xD4, 0x00});
    setVector(0, 0x4321, 0x5000);
    cpu.SP = 0x8000;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x4321);
    EXPECT_EQ(cpu.CS, 0x5000);
    EXPECT_EQ(cpu.SP, 0x7FFA);
    EXPECT_EQ(cpu.lastTrapVector, 0);
}

TEST_F(I8086_HardwareQuirksFixture, Opcode60AliasesConditionalJump70) {
    // 60 is an 8086 alias of JO (0x70). OF=1, disp=0x02.
    load({0x60, 0x02, 0xF4});
    cpu.Status.O(1);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, CODE_OFF + 4);
}

TEST_F(I8086_HardwareQuirksFixture, OpcodeC1AliasesRet) {
    // C1 is an 8086 alias of RET (0xC3). The stack holds the return address.
    load({0xC1});
    cpu.SP = 0x8000;
    cpu.Write<WORD>(EFFECTIVE_ADDRESS(0x8000, cpu.SS), 0x4567);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x4567);
    EXPECT_EQ(cpu.SP, 0x8002);
}

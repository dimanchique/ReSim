#include "I8086_GroupTests.h"
#include "I8086_OpCodes_Groups.h"

class I8086_NOT_NEG_Fixture : public I8086_GroupFixture {};

TEST_F(I8086_NOT_NEG_Fixture, NOT_BX_Addressed_Mem) {
    ModRegByteConstructor modReg;

    modReg.leftOp.archetype = OperandArchetype::Mem;
    modReg.leftOp.memData.dispSize = 0;
    modReg.leftOp.memData.mode = modeBX;

    cpu.Status.C(0);
    cpu.AX = 0x0060;
    cpu.BX = 0x009A;
    cpu.DS = 0x4000;

    const BYTE memValue = 0b01010101;
    const DWORD memAddress = cpu.BX + (cpu.DS << 4);
    const BYTE refValue = 0b10101010;

    TestMemoryInstruction(memAddress, memValue, GRP3a_Eb, modReg, GRP3a_NOT);

    WORD result = mem[memAddress];
    EXPECT_EQ(result, refValue);
    EXPECT_EQ(cpu.Status.C(), 0);
}

TEST_F(I8086_NOT_NEG_Fixture, NEG_BX_Addressed_Mem) {
    ModRegByteConstructor modReg;

    modReg.leftOp.archetype = OperandArchetype::Mem;
    modReg.leftOp.memData.dispSize = 0;
    modReg.leftOp.memData.mode = modeBX;

    cpu.Status.C(0);
    cpu.AX = 0x0060;
    cpu.BX = 0x009A;
    cpu.DS = 0x4000;

    const WORD memValue = 0b01010101'01010101;
    const DWORD memAddress = cpu.BX + (cpu.DS << 4);
    const WORD refValue = 0b10101010'10101011;

    TestMemoryInstruction(memAddress, memValue, GRP3b_Ev, modReg, GRP3b_NEG);

    WORD result = mem[memAddress];
    result |= (mem[memAddress + 1] << 8);
    EXPECT_EQ(result, refValue);
    EXPECT_EQ(cpu.Status.C(), 1);
}

TEST_F(I8086_NOT_NEG_Fixture, NOT_BH_Reg) {
    const BYTE reg = bBH;
    cpu.Status.C(0);
    cpu.BH = 0b00000000;
    const BYTE refValue = 0b11111111;

    TestRegisterInstruction(&cpu.BH, refValue, GRP3a_Eb, &reg, GRP3a_NOT);
    EXPECT_EQ(cpu.Status.C(), 0);
}

TEST_F(I8086_NOT_NEG_Fixture, NEG_CX_Reg) {
    const BYTE reg = wCX;
    cpu.Status.C(0);
    cpu.CX = 0b11001100'11001100;
    const WORD refValue = 0b00110011'00110100;

    TestRegisterInstruction(&cpu.CX, refValue, GRP3b_Ev, &reg, GRP3b_NEG);
    EXPECT_EQ(cpu.Status.C(), 1);
}

// NEG sets OF only for the most-negative operand (0x80 / 0x8000) and sets AF
// whenever the low nibble borrows.
TEST_F(I8086_NOT_NEG_Fixture, NEG_Byte_OverflowAndAuxCarry) {
    const BYTE reg = bBH;
    cpu.BH = 0x80;
    cpu.Status.O(0);
    cpu.Status.A(0);
    const BYTE refValue = 0x80;

    TestRegisterInstruction(&cpu.BH, refValue, GRP3a_Eb, &reg, GRP3a_NEG);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_TRUE(cpu.Status.O());
    EXPECT_FALSE(cpu.Status.A());
}

TEST_F(I8086_NOT_NEG_Fixture, NEG_Byte_AuxCarry) {
    const BYTE reg = bBH;
    cpu.BH = 0x01;
    cpu.Status.O(0);
    cpu.Status.A(0);
    const BYTE refValue = 0xFF;

    TestRegisterInstruction(&cpu.BH, refValue, GRP3a_Eb, &reg, GRP3a_NEG);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_FALSE(cpu.Status.O());
    EXPECT_TRUE(cpu.Status.A());
}

TEST_F(I8086_NOT_NEG_Fixture, NEG_Word_Overflow) {
    const BYTE reg = wDX;
    cpu.DX = 0x8000;
    cpu.Status.O(0);
    cpu.Status.A(0);
    const WORD refValue = 0x8000;

    TestRegisterInstruction(&cpu.DX, refValue, GRP3b_Ev, &reg, GRP3b_NEG);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_TRUE(cpu.Status.O());
    EXPECT_FALSE(cpu.Status.A());
}

// GRP3 /0 (F6/F7 TEST) is flags-only: the AND result must not be stored.
TEST_F(I8086_NOT_NEG_Fixture, TEST_Ex_Ib_DoesNotWriteBack) {
    mem[effectiveAddress++] = GRP3a_Eb;
    mem[effectiveAddress++] = 0xC0; // reg=/0 TEST, rm=AL
    mem[effectiveAddress++] = 0xF0;
    mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

    cpu.AL = 0x0A;
    cpu.Status.C(0);
    cpu.Status.O(0);

    cpu.RunUnpaced();
    EXPECT_EQ(cpu.AL, 0x0A);
    EXPECT_EQ(cpu.Status.Z(), 1);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_NOT_NEG_Fixture, NOT_PreservesFlags) {
    const BYTE reg = bBH;
    cpu.BH = 0x5A;
    cpu.Status.Value = I8086_Status_C | I8086_Status_P | I8086_Status_A |
                       I8086_Status_Z | I8086_Status_S | I8086_Status_O;
    const BYTE refValue = 0xA5;

    TestRegisterInstruction(&cpu.BH, refValue, GRP3a_Eb, &reg, GRP3a_NOT);
    EXPECT_TRUE(cpu.Status.C());
    EXPECT_TRUE(cpu.Status.P());
    EXPECT_TRUE(cpu.Status.A());
    EXPECT_TRUE(cpu.Status.Z());
    EXPECT_TRUE(cpu.Status.S());
    EXPECT_TRUE(cpu.Status.O());
}

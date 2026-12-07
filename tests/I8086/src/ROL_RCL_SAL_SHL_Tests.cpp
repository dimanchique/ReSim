#include "I8086_GroupTests.h"
#include "I8086_OpCodes_Groups.h"

class I8086_ROL_RCL_SAL_SHL_Fixture : public I8086_GroupFixture {};

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, ROL_1_BX_Addressed_Mem) {
    ModRegByteConstructor modReg;

    modReg.leftOp.archetype = OperandArchetype::Mem;
    modReg.leftOp.memData.dispSize = 0;
    modReg.leftOp.memData.mode = modeBX;

    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.AX = 0x0060;
    cpu.BX = 0x009A;
    cpu.DS = 0x4000;

    const BYTE memValue = 0b01010101;
    const DWORD memAddress = cpu.BX + (cpu.DS << 4);
    const BYTE refValue = 0b10101010;

    TestMemoryInstruction(memAddress, memValue, GRP2_Eb_1, modReg, GRP2_ROL);

    WORD result = mem[memAddress];
    EXPECT_EQ(result, refValue);

    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 1);
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, ROL_1_BH_Reg) {
    const BYTE reg = bBH;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.BH = 0b01010101;
    const BYTE refValue = 0b10101010;

    TestRegisterInstruction(&cpu.BH, refValue, GRP2_Eb_1, &reg, GRP2_ROL);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 1);
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, ROL_1_AH_Reg) {
    const BYTE reg = bAH;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.AH = 0b10000000;
    const BYTE refValue = 0b00000001;

    TestRegisterInstruction(&cpu.AH, refValue, GRP2_Eb_1, &reg, GRP2_ROL);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.O(), 1);
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, ROL_CL_AX_Reg) {
    const BYTE reg = wAX;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.AX = 0b00000000'00000001;
    cpu.CL = 0x0F;
    const WORD refValue = 0b10000000'00000000;

    TestRegisterInstruction(&cpu.AX, refValue, GRP2_Ev_CL, &reg, GRP2_ROL);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, RCL_1_AL_Reg) {
    const BYTE reg = bAL;
    cpu.Status.C(1);
    cpu.Status.O(0);
    cpu.AL = 0b00000000;
    const BYTE refValue = 0b00000001;

    TestRegisterInstruction(&cpu.AL, refValue, GRP2_Eb_1, &reg, GRP2_RCL);
    EXPECT_EQ(cpu.Status.C(), 0);
    // OF = new MSB XOR old MSB (which is the resulting CF), not XOR of LSB.
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, RCL_1_BH_Reg) {
    const BYTE reg = bBH;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.BH = 0b00101010;
    const BYTE refValue = 0b01010100;

    TestRegisterInstruction(&cpu.BH, refValue, GRP2_Eb_1, &reg, GRP2_RCL);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, RCL_CL_DX_Reg) {
    const BYTE reg = wDX;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.DX = 0b00101010;
    cpu.CL = 0x10; // 17-bit rotate by 16
    const WORD refValue = 0b00010101;

    TestRegisterInstruction(&cpu.DX, refValue, GRP2_Ev_CL, &reg, GRP2_RCL);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, SAL_SHL_1_BL_Reg) {
    const BYTE reg = bBL;
    cpu.Status.C(1);
    cpu.Status.O(0);
    cpu.BL = 0b00000001;
    const BYTE refValue = 0b00000010;

    TestRegisterInstruction(&cpu.BL, refValue, GRP2_Eb_1, &reg, GRP2_SHL);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, SAL_SHL_1_CL_Reg) {
    const BYTE reg = bCL;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.CL = 0b00101010;
    const BYTE refValue = 0b01010100;

    TestRegisterInstruction(&cpu.CL, refValue, GRP2_Eb_1, &reg, GRP2_SHL);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, SAL_SHL_CL_AX_Reg) {
    const BYTE reg = wAX;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.AX = 0b00000000'00101010;
    cpu.CL = 0x08;
    const WORD refValue = 0b00101010'00000000;

    TestRegisterInstruction(&cpu.AX, refValue, GRP2_Ev_CL, &reg, GRP2_SHL);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

// A zero CL count is a no-op for both the operand and every flag.
TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, SHL_CL_ZeroCountChangesNothing) {
    const BYTE reg = wAX;
    cpu.AX = 0x0001;
    cpu.CL = 0;
    cpu.Status.Value = I8086_Status_C | I8086_Status_P | I8086_Status_A |
                       I8086_Status_Z | I8086_Status_O;

    const WORD refValue = 0x0001;
    TestRegisterInstruction(&cpu.AX, refValue, GRP2_Ev_CL, &reg, GRP2_SHL);
    EXPECT_TRUE(cpu.Status.C());
    EXPECT_TRUE(cpu.Status.P());
    EXPECT_TRUE(cpu.Status.A());
    EXPECT_TRUE(cpu.Status.Z());
    EXPECT_TRUE(cpu.Status.O());
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, ROL_CL_ZeroCountChangesNothing) {
    const BYTE reg = wAX;
    cpu.AX = 0x1234;
    cpu.CL = 0;
    cpu.Status.Value = I8086_Status_C | I8086_Status_P | I8086_Status_A |
                       I8086_Status_Z | I8086_Status_O;

    const WORD refValue = 0x1234;
    TestRegisterInstruction(&cpu.AX, refValue, GRP2_Ev_CL, &reg, GRP2_ROL);
    EXPECT_TRUE(cpu.Status.C());
    EXPECT_TRUE(cpu.Status.P());
    EXPECT_TRUE(cpu.Status.A());
    EXPECT_TRUE(cpu.Status.Z());
    EXPECT_TRUE(cpu.Status.O());
}

// CL is masked to five bits, so 0x21 rotates/shifts by one, not by 33.
// A real 8086 does not mask CL: 33 rotates of a word = 33 % 16 = 1 rotate.
TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, ROL_CL_CountIsNotMasked_WrapsModuloWidth) {
    const BYTE reg = wAX;
    cpu.AX = 0x1234;
    cpu.CL = 0x21;
    const WORD refValue = 0x2468;

    TestRegisterInstruction(&cpu.AX, refValue, GRP2_Ev_CL, &reg, GRP2_ROL);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

// Unmasked counts on a real 8086: shifts past the operand width zero it.
TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, SHL_CL_CountAboveWidth_ZeroesByte) {
    const BYTE reg = bBH;
    cpu.BH = 0x01;
    cpu.CL = 9;
    TestRegisterInstruction(&cpu.BH, BYTE(0x00), GRP2_Eb_CL, &reg, GRP2_SHL);
    EXPECT_EQ(cpu.Status.C(), 0);
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, SHL_CL_Count17_ZeroesWord) {
    const BYTE reg = wAX;
    cpu.AX = 0x0001;
    cpu.CL = 17;
    TestRegisterInstruction(&cpu.AX, WORD(0x0000), GRP2_Ev_CL, &reg, GRP2_SHL);
    EXPECT_EQ(cpu.Status.C(), 0);
}

// Rotates wrap by themselves: ROL by the operand width restores the value
// but leaves CF equal to the original MSB (the last bit rotated out).
TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, ROL_CL_CountEqualsWidth_RestoresValue) {
    const BYTE reg = bBH;
    cpu.BH = 0x81;
    cpu.CL = 8;
    TestRegisterInstruction(&cpu.BH, BYTE(0x81), GRP2_Eb_CL, &reg, GRP2_ROL);
    EXPECT_EQ(cpu.Status.C(), 1);
}

// RCL rotates a ring one bit wider than the operand, so 9 steps on a byte
// restore both the value and CF.
TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, RCL_CL_CountNine_RestoresByteAndCarry) {
    const BYTE reg = bBH;
    cpu.BH = 0x81;
    cpu.CL = 9;
    cpu.Status.C(0);
    TestRegisterInstruction(&cpu.BH, BYTE(0x81), GRP2_Eb_CL, &reg, GRP2_RCL);
    EXPECT_EQ(cpu.Status.C(), 0);
}

// SHL OF = MSB(result) XOR CF: 0x80 << 1 wraps to 0 with CF=1, so OF=1.
TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, SHL_1_Overflow) {
    const BYTE reg = bBH;
    cpu.BH = 0x80;
    const BYTE refValue = 0x00;

    TestRegisterInstruction(&cpu.BH, refValue, GRP2_Eb_1, &reg, GRP2_SHL);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.O(), 1);
}

TEST_F(I8086_ROL_RCL_SAL_SHL_Fixture, RCL_1_OverflowUsesOldMsb) {
    const BYTE reg = bBH;
    cpu.BH = 0x80;
    cpu.Status.C(0);
    const BYTE refValue = 0x00;

    TestRegisterInstruction(&cpu.BH, refValue, GRP2_Eb_1, &reg, GRP2_RCL);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.O(), 1);
}

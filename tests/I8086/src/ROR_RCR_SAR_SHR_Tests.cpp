#include "I8086_GroupTests.h"
#include "I8086_OpCodes_Groups.h"

class I8086_ROR_RCR_SAR_SHR_Fixture : public I8086_GroupFixture {};

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, ROR_1_BX_Addressed_Mem) {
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

    TestMemoryInstruction(memAddress, memValue, GRP2_Eb_1, modReg, GRP2_ROR);

    WORD result = mem[memAddress];
    EXPECT_EQ(result, refValue);

    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.O(), 1);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, ROR_1_BH_Reg) {
    const BYTE reg = bBH;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.BH = 0b01010101;
    const BYTE refValue = 0b10101010;

    TestRegisterInstruction(&cpu.BH, refValue, GRP2_Eb_1, &reg, GRP2_ROR);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.O(), 1);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, ROR_1_AH_Reg) {
    const BYTE reg = bAH;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.AH = 0b10000000;
    const BYTE refValue = 0b01000000;

    TestRegisterInstruction(&cpu.AH, refValue, GRP2_Eb_1, &reg, GRP2_ROR);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 1);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, ROR_CL_AX_Reg) {
    const BYTE reg = wAX;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.AX = 0b00000000'00000001;
    cpu.CL = 0x10;
    const WORD refValue = 0b00000000'00000001;

    TestRegisterInstruction(&cpu.AX, refValue, GRP2_Ev_CL, &reg, GRP2_ROR);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, RCR_1_AL_Reg) {
    const BYTE reg = bAL;
    cpu.Status.C(1);
    cpu.Status.O(0);
    cpu.AL = 0b00000000;
    const BYTE refValue = 0b10000000;

    TestRegisterInstruction(&cpu.AL, refValue, GRP2_Eb_1, &reg, GRP2_RCR);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 1);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, RCR_1_BH_Reg) {
    const BYTE reg = bBH;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.BH = 0b00101010;
    const BYTE refValue = 0b00010101;

    TestRegisterInstruction(&cpu.BH, refValue, GRP2_Eb_1, &reg, GRP2_RCR);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, RCR_CL_DX_Reg) {
    const BYTE reg = wDX;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.DX = 0b00101010;
    cpu.CL = 0x10;
    const WORD refValue = 0b01010100;

    TestRegisterInstruction(&cpu.DX, refValue, GRP2_Ev_CL, &reg, GRP2_RCR);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, SHR_1_BL_Reg) {
    const BYTE reg = bBL;
    cpu.Status.C(1);
    cpu.Status.O(0);
    cpu.BL = 0b00000001;
    const BYTE refValue = 0b00000000;

    TestRegisterInstruction(&cpu.BL, refValue, GRP2_Eb_1, &reg, GRP2_SHR);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, SHR_1_CL_Reg) {
    const BYTE reg = bCL;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.CL = 0b00101010;
    const BYTE refValue = 0b00010101;

    TestRegisterInstruction(&cpu.CL, refValue, GRP2_Eb_1, &reg, GRP2_SHR);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, SHR_CL_AX_Reg) {
    const BYTE reg = wAX;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.AX = 0b00000000'00101010;
    cpu.CL = 0x08;
    const WORD refValue = 0b00000000'00000000;

    TestRegisterInstruction(&cpu.AX, refValue, GRP2_Ev_CL, &reg, GRP2_SHR);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, SAR_1_BL_Reg) {
    const BYTE reg = bBL;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.BL = 0b00000001;
    const BYTE refValue = 0b00000000;

    TestRegisterInstruction(&cpu.BL, refValue, GRP2_Eb_1, &reg, GRP2_SAR);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, SAR_1_CL_Reg) {
    const BYTE reg = bCL;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.CL = 0b00101010;
    const BYTE refValue = 0b00010101;

    TestRegisterInstruction(&cpu.CL, refValue, GRP2_Eb_1, &reg, GRP2_SAR);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, SAR_CL_AX_Reg) {
    const BYTE reg = wAX;
    cpu.Status.C(0);
    cpu.Status.O(0);
    cpu.AX = 0b00000000'00101010;
    cpu.CL = 0x08;
    const WORD refValue = 0b00000000'00000000;

    TestRegisterInstruction(&cpu.AX, refValue, GRP2_Ev_CL, &reg, GRP2_SAR);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 0);
}

// A zero CL count is a no-op for both the operand and every flag.
TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, SHR_CL_ZeroCountChangesNothing) {
    const BYTE reg = wAX;
    cpu.AX = 0x0080;
    cpu.CL = 0;
    cpu.Status.Value = I8086_Status_C | I8086_Status_P | I8086_Status_A |
                       I8086_Status_Z | I8086_Status_S | I8086_Status_O;

    const WORD refValue = 0x0080;
    TestRegisterInstruction(&cpu.AX, refValue, GRP2_Ev_CL, &reg, GRP2_SHR);
    EXPECT_TRUE(cpu.Status.C());
    EXPECT_TRUE(cpu.Status.P());
    EXPECT_TRUE(cpu.Status.A());
    EXPECT_TRUE(cpu.Status.Z());
    EXPECT_TRUE(cpu.Status.S());
    EXPECT_TRUE(cpu.Status.O());
}

// CL is masked to five bits, so 0x21 rotates by one, not by 33.
// 8086: CL is not masked. 33 right rotates of a word = 33 % 16 = 1 rotate,
// so the value/CF match a one-bit ROR, but OF is *undefined* for count != 1
// and this implementation deliberately leaves it untouched.
TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, ROR_CL_CountIsNotMasked_WrapsModuloWidth) {
    const BYTE reg = wAX;
    cpu.AX = 0x0001;
    cpu.CL = 0x21;
    const WORD refValue = 0x8000;

    TestRegisterInstruction(&cpu.AX, refValue, GRP2_Ev_CL, &reg, GRP2_ROR);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.O(), 0);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, SHR_CL_CountEqualsWidth_ZeroesWord) {
    const BYTE reg = wAX;
    cpu.AX = 0x8000;
    cpu.CL = 16;
    // The last bit shifted out is the original MSB.
    TestRegisterInstruction(&cpu.AX, WORD(0x0000), GRP2_Ev_CL, &reg, GRP2_SHR);
    EXPECT_EQ(cpu.Status.C(), 1);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, SAR_CL_CountAboveWidth_SignFillsByte) {
    const BYTE reg = bBH;
    cpu.BH = 0x80;
    cpu.CL = 9;
    TestRegisterInstruction(&cpu.BH, BYTE(0xFF), GRP2_Eb_CL, &reg, GRP2_SAR);
    EXPECT_EQ(cpu.Status.C(), 1);
}

TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, ROR_CL_CountEqualsWidth_RestoresWord) {
    const BYTE reg = wAX;
    cpu.AX = 0x1234;
    cpu.CL = 16;
    TestRegisterInstruction(&cpu.AX, WORD(0x1234), GRP2_Ev_CL, &reg, GRP2_ROR);
    EXPECT_EQ(cpu.Status.C(), 0);  // original LSB was the last bit rotated out
}

// For right rotates OF (count == 1) is the XOR of the two high-order result
// bits. RCR used to compare against the old MSB and got this case wrong.
TEST_F(I8086_ROR_RCR_SAR_SHR_Fixture, RCR_1_Overflow) {
    const BYTE reg = bBH;
    cpu.BH = 0x80;
    cpu.Status.C(0);
    const BYTE refValue = 0x40;

    TestRegisterInstruction(&cpu.BH, refValue, GRP2_Eb_1, &reg, GRP2_RCR);
    EXPECT_EQ(cpu.Status.C(), 0);
    EXPECT_EQ(cpu.Status.O(), 1);
}

#include "I8086_ImpliedOpTests.h"

class I8086_DAA_DAS_Fixture : public I8086_ImpliedOpFixture {};

TEST_F(I8086_DAA_DAS_Fixture, DAA_CanAdjust) {
    // mock 0x28 + 0x68 ADD operation
    cpu.AL = 0x90;
    cpu.Status.A(1);
    TestImpliedInstruction(DAA);
    EXPECT_EQ(cpu.AL, 0x96);
}

TEST_F(I8086_DAA_DAS_Fixture, DAS_CanAdjust) {
    // mock 0x86 - 0x07 SUB operation
    cpu.AL = 0x7F;
    TestImpliedInstruction(DAS);
    EXPECT_EQ(cpu.AL, 0x79);
    EXPECT_EQ(cpu.Status.A(), 1);
}

// The high-nibble test must use the ORIGINAL AL and OR in the carry of the
// first adjustment: 0xFA + 6 wraps to 0x00 (carry), then + 0x60 gives 0x60.
TEST_F(I8086_DAA_DAS_Fixture, DAA_FA_Produces60AndCarry) {
    cpu.AL = 0xFA;
    cpu.Status.C(0);
    cpu.Status.A(0);
    TestImpliedInstruction(DAA);
    EXPECT_EQ(cpu.AL, 0x60);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.A(), 1);
}

TEST_F(I8086_DAA_DAS_Fixture, DAA_HighNibbleUsesOldAl) {
    cpu.AL = 0x9A;
    cpu.Status.C(0);
    cpu.Status.A(0);
    TestImpliedInstruction(DAA);
    EXPECT_EQ(cpu.AL, 0x00);
    EXPECT_EQ(cpu.Status.C(), 1);
}

TEST_F(I8086_DAA_DAS_Fixture, DAS_HighNibbleUsesOldAl) {
    cpu.AL = 0x9A;
    cpu.Status.C(0);
    cpu.Status.A(0);
    TestImpliedInstruction(DAS);
    EXPECT_EQ(cpu.AL, 0x34);
    EXPECT_EQ(cpu.Status.C(), 1);
}

// A borrow out of the first adjustment sets CF even when old AL <= 0x99.
TEST_F(I8086_DAA_DAS_Fixture, DAS_FirstAdjustmentBorrowSetsCarry) {
    cpu.AL = 0x00;
    cpu.Status.C(0);
    cpu.Status.A(1);
    TestImpliedInstruction(DAS);
    EXPECT_EQ(cpu.AL, 0xFA);
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.A(), 1);
}

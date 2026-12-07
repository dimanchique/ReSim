#include "MOS6502_TestingSuite.h"
#include "MOS6502_CycleReferenceTable.h"

#include <initializer_list>

namespace CycleTable = MOS6502CycleReferenceTable;

// These tests consume MOS6502_CycleReferenceTable.h, which is generated from
// the CSV independently of the CPU implementation. The implementation keeps
// its cycle counts inside the handlers and addressing helpers, so a table
// lookup is a real cross-check rather than a copy of the production code.

class MOS6502_CycleReferenceFixture : public MOS6502_TestFixture {
protected:
    void SetUp() override {
        MOS6502_TestFixture::SetUp();
        ResetState();
    }

    void ResetState() {
        mem.Reset();
        cpu.Reset();
        cpu.PC = 0x0200;
        cpu.SP = 0xFD;
        cpu.A = 0;
        cpu.X = 0;
        cpu.Y = 0;
        cpu.Status.Value = 0;
    }

    U32 RunOpcode(const BYTE opcode, std::initializer_list<BYTE> operands = {}) {
        cpu.PC = 0x0200;
        cpu.cycles = 0;
        mem[0x0200] = opcode;

        WORD address = 0x0201;
        for (const BYTE operand : operands)
            mem[address++] = operand;

        EXPECT_EQ(cpu.Step(), StepResult::Ok);
        return cpu.cycles;
    }

    U32 RunOpcodeWithZeroOperands(const BYTE opcode) {
        cpu.PC = 0x0200;
        cpu.cycles = 0;
        mem[0x0200] = opcode;

        const BYTE length = CycleTable::Bytes[opcode];
        for (BYTE index = 1; index < length; ++index)
            mem[0x0200 + index] = 0x00;

        EXPECT_EQ(cpu.Step(), StepResult::Ok);
        return cpu.cycles;
    }
};

TEST(MOS6502CycleReferenceUnit, TablesCoverAllOpcodesAndPenaltiesAreBinary) {
    for (int opcode = 0; opcode <= 0xFF; ++opcode) {
        const BYTE base = CycleTable::BaseCycles[opcode];
        const BYTE page = CycleTable::PageCrossCycles[opcode];
        const BYTE branch = CycleTable::BranchTakenCycles[opcode];
        const BYTE bytes = CycleTable::Bytes[opcode];

        EXPECT_LE(page, 1u) << "opcode " << opcode;
        EXPECT_LE(branch, 1u) << "opcode " << opcode;

        if (base == 0) {
            EXPECT_EQ(page, 0u) << "opcode " << opcode;
            EXPECT_EQ(branch, 0u) << "opcode " << opcode;
            EXPECT_EQ(bytes, 0u) << "opcode " << opcode;
        } else {
            EXPECT_GE(bytes, 1u) << "opcode " << opcode;
            EXPECT_LE(bytes, 3u) << "opcode " << opcode;
        }
    }
}

TEST_F(MOS6502_CycleReferenceFixture, NonBranchNonPageCrossOpcodesMatchIndependentTable) {
    for (int opcode = 0; opcode <= 0xFF; ++opcode) {
        if (CycleTable::BaseCycles[opcode] == 0)
            continue;
        if (CycleTable::PageCrossCycles[opcode] != 0)
            continue;
        if (CycleTable::BranchTakenCycles[opcode] != 0)
            continue;

        SCOPED_TRACE(testing::Message() << "opcode " << opcode);
        ResetState();
        EXPECT_EQ(RunOpcodeWithZeroOperands(static_cast<BYTE>(opcode)),
                  CycleTable::BaseCycles[opcode]);
    }
}

TEST_F(MOS6502_CycleReferenceFixture, LDAAbsoluteXWithoutPageCrossUsesBase) {
    cpu.X = 0x01;
    EXPECT_EQ(RunOpcode(LDA_ABSX, {0x00, 0x12}), CycleTable::BaseCycles[LDA_ABSX]);
}

TEST_F(MOS6502_CycleReferenceFixture, LDAAbsoluteXWithPageCrossAddsPenalty) {
    cpu.X = 0x01;
    EXPECT_EQ(RunOpcode(LDA_ABSX, {0xFF, 0x12}),
              CycleTable::BaseCycles[LDA_ABSX] +
              CycleTable::PageCrossCycles[LDA_ABSX]);
}

TEST_F(MOS6502_CycleReferenceFixture, STAAbsoluteXDoesNotAddPageCrossPenalty) {
    cpu.X = 0x01;
    EXPECT_EQ(RunOpcode(STA_ABSX, {0xFF, 0x12}), CycleTable::BaseCycles[STA_ABSX]);
}

TEST_F(MOS6502_CycleReferenceFixture, BNENotTakenUsesBaseCycles) {
    cpu.Status.Z(true);
    EXPECT_EQ(RunOpcode(BNE_REL, {0x00}), CycleTable::BaseCycles[BNE_REL]);
}

TEST_F(MOS6502_CycleReferenceFixture, BNETakenAddsBranchPenalty) {
    cpu.Status.Z(false);
    EXPECT_EQ(RunOpcode(BNE_REL, {0x00}),
              CycleTable::BaseCycles[BNE_REL] +
              CycleTable::BranchTakenCycles[BNE_REL]);
}

TEST_F(MOS6502_CycleReferenceFixture, BEQTakenAddsBranchPenalty) {
    cpu.Status.Z(true);
    EXPECT_EQ(RunOpcode(BEQ_REL, {0x00}),
              CycleTable::BaseCycles[BEQ_REL] +
              CycleTable::BranchTakenCycles[BEQ_REL]);
}

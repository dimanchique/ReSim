#include "I8080_TestingSuite.h"
#include "I8080_CycleReferenceTable.h"

#include <initializer_list>

namespace CycleTable = I8080CycleReferenceTable;

// These tests consume I8080_CycleReferenceTable.h, which is generated from the
// CSV independently of the CPU implementation. The implementation has no
// central cycle table, so this is a real cross-check of the handler timings.

class I8080_CycleReferenceFixture : public I8080_TestFixture {
protected:
    void SetUp() override {
        I8080_TestFixture::SetUp();
        ResetState();
    }

    void ResetState() {
        mem.Reset();
        cpu.Reset();
        cpu.PC = 0x0100;
        cpu.SP = 0xFD00;
        cpu.A = 0x00;
        cpu.B = 0x00;
        cpu.C = 0x00;
        cpu.D = 0x00;
        cpu.E = 0x00;
        cpu.H = 0x02;
        cpu.L = 0x00;
    }

    U32 RunOpcode(const BYTE opcode, std::initializer_list<BYTE> operands = {}) {
        cpu.PC = 0x0100;
        cpu.cycles = 0;
        mem[0x0100] = opcode;

        WORD address = 0x0101;
        for (const BYTE operand : operands)
            mem[address++] = operand;

        EXPECT_EQ(cpu.Step(), StepResult::Ok);
        return cpu.cycles;
    }

    U32 RunOpcodeWithZeroOperands(const BYTE opcode) {
        cpu.PC = 0x0100;
        cpu.cycles = 0;
        mem[0x0100] = opcode;

        const BYTE length = CycleTable::Bytes[opcode];
        for (BYTE index = 1; index < length; ++index)
            mem[0x0100 + index] = 0x00;

        EXPECT_EQ(cpu.Step(), StepResult::Ok);
        return cpu.cycles;
    }
};

TEST(I8080CycleReferenceUnit, TablesCoverAllOpcodes) {
    for (int opcode = 0; opcode <= 0xFF; ++opcode) {
        const BYTE cycles = CycleTable::Cycles[opcode];
        const BYTE taken = CycleTable::CyclesTaken[opcode];
        const BYTE bytes = CycleTable::Bytes[opcode];

        EXPECT_GT(cycles, 0u) << "opcode " << opcode;
        EXPECT_GE(bytes, 1u) << "opcode " << opcode;
        EXPECT_LE(bytes, 3u) << "opcode " << opcode;
        if (taken != 0)
            EXPECT_GE(taken, cycles) << "opcode " << opcode;
    }
}

TEST_F(I8080_CycleReferenceFixture, UnconditionalOpcodesMatchIndependentTable) {
    for (int opcode = 0; opcode <= 0xFF; ++opcode) {
        if (CycleTable::CyclesTaken[opcode] != 0)
            continue;

        SCOPED_TRACE(testing::Message() << "opcode " << opcode);
        ResetState();
        EXPECT_EQ(RunOpcodeWithZeroOperands(static_cast<BYTE>(opcode)),
                  CycleTable::Cycles[opcode]);
    }
}

TEST_F(I8080_CycleReferenceFixture, CZTakenUsesTakenCycles) {
    cpu.Status.Value = I8080_Status::FixedBits | I8080_Status_Z;
    EXPECT_EQ(RunOpcode(CZ, {0x00, 0x02}), CycleTable::CyclesTaken[CZ]);
}

TEST_F(I8080_CycleReferenceFixture, CZNotTakenUsesBaseCycles) {
    cpu.Status.Value = I8080_Status::FixedBits;
    EXPECT_EQ(RunOpcode(CZ, {0x00, 0x02}), CycleTable::Cycles[CZ]);
}

TEST_F(I8080_CycleReferenceFixture, RZTakenUsesTakenCycles) {
    cpu.Status.Value = I8080_Status::FixedBits | I8080_Status_Z;
    EXPECT_EQ(RunOpcode(RZ), CycleTable::CyclesTaken[RZ]);
}

TEST_F(I8080_CycleReferenceFixture, RZNotTakenUsesBaseCycles) {
    cpu.Status.Value = I8080_Status::FixedBits;
    EXPECT_EQ(RunOpcode(RZ), CycleTable::Cycles[RZ]);
}

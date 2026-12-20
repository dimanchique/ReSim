#include "MOS6502_TestingSuite.h"

namespace {

struct ErrorRecorder {
    static int invalidCount;
    static BYTE invalidOpcode;
    static int trapCount;
};

int ErrorRecorder::invalidCount = 0;
BYTE ErrorRecorder::invalidOpcode = 0;
int ErrorRecorder::trapCount = 0;

void RecordInvalidOpcode(MOS6502 &, const BYTE opcode) {
    ++ErrorRecorder::invalidCount;
    ErrorRecorder::invalidOpcode = opcode;
}

void RecordTrap(MOS6502 &) {
    ++ErrorRecorder::trapCount;
}

}  // namespace

class MOS6502_ErrorModelFixture : public MOS6502_TestFixture {
public:
    void SetUp() override {
        MOS6502_TestFixture::SetUp();
        ErrorRecorder::invalidCount = 0;
        ErrorRecorder::invalidOpcode = 0;
        ErrorRecorder::trapCount = 0;
        cpu.SetInvalidOpcodeHandler(RecordInvalidOpcode);
        cpu.SetTrapHandler(RecordTrap);
    }
};

TEST_F(MOS6502_ErrorModelFixture, StepWithoutBusReturnsTrap) {
    cpu.SetBusInstance(nullptr);

    EXPECT_EQ(cpu.Step(), StepResult::Trap);
    EXPECT_EQ(ErrorRecorder::invalidCount, 0);
    EXPECT_EQ(ErrorRecorder::trapCount, 0);
}

TEST_F(MOS6502_ErrorModelFixture, RunUnpacedWithoutBusReturnsZero) {
    cpu.SetBusInstance(nullptr);

    EXPECT_EQ(cpu.RunUnpaced(), 0u);
}

TEST_F(MOS6502_ErrorModelFixture, ValidInstructionReturnsOk) {
    cpu.PC = effectiveAddress;
    mem[effectiveAddress] = NOP_IMPL;

    EXPECT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, effectiveAddress + 1);
}

TEST_F(MOS6502_ErrorModelFixture, InvalidOpcodeReturnsInvalidAndInvokesHandler) {
    cpu.PC = effectiveAddress;
    mem[effectiveAddress] = 0x02;  // undocumented JAM/KIL, not implemented

    EXPECT_EQ(cpu.Step(), StepResult::InvalidOpcode);

    EXPECT_EQ(ErrorRecorder::invalidCount, 1);
    EXPECT_EQ(ErrorRecorder::invalidOpcode, 0x02);
    EXPECT_EQ(cpu.PC, effectiveAddress + 1);
    EXPECT_EQ(cpu.cycles, 1u);
}

TEST_F(MOS6502_ErrorModelFixture, SentinelRtsReturnsStopped) {
    cpu.PC = effectiveAddress;
    cpu.SP = 0xFF;
    mem[effectiveAddress] = RTS_IMPL;

    EXPECT_EQ(cpu.Step(), StepResult::Stopped);

    EXPECT_EQ(ErrorRecorder::invalidCount, 0);
    EXPECT_EQ(ErrorRecorder::trapCount, 0);
    EXPECT_EQ(cpu.PC, effectiveAddress + 1);
    EXPECT_EQ(cpu.cycles, 1u);
}

TEST_F(MOS6502_ErrorModelFixture, RequestTrapDoesNotFetchOrExecute) {
    cpu.PC = effectiveAddress;
    cpu.cycles = 0;
    mem[effectiveAddress] = NOP_IMPL;

    cpu.RequestTrap();
    EXPECT_EQ(cpu.Step(), StepResult::Trap);

    EXPECT_EQ(ErrorRecorder::trapCount, 1);
    EXPECT_EQ(cpu.PC, effectiveAddress);
    EXPECT_EQ(cpu.cycles, 0u);
}

TEST_F(MOS6502_ErrorModelFixture, TrapIsOneShot) {
    cpu.PC = effectiveAddress;
    mem[effectiveAddress] = NOP_IMPL;

    cpu.RequestTrap();
    EXPECT_EQ(cpu.Step(), StepResult::Trap);
    EXPECT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, effectiveAddress + 1);
    EXPECT_EQ(ErrorRecorder::trapCount, 1);
}

TEST_F(MOS6502_ErrorModelFixture, ResetClearsPendingTrap) {
    mem[effectiveAddress] = NOP_IMPL;
    cpu.RequestTrap();
    cpu.Reset();

    EXPECT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(ErrorRecorder::trapCount, 0);
}

TEST_F(MOS6502_ErrorModelFixture, RunUnpacedStopsOnInvalidOpcode) {
    mem[effectiveAddress] = 0x02;

    EXPECT_EQ(cpu.RunUnpaced(), 0u);
    EXPECT_EQ(cpu.PC, effectiveAddress);
    EXPECT_EQ(ErrorRecorder::invalidCount, 1);

    // InvalidOpcode latches Stop(): a second Run() must not retry the byte.
    EXPECT_EQ(cpu.RunUnpaced(), 0u);
    EXPECT_EQ(cpu.PC, effectiveAddress);
    EXPECT_EQ(ErrorRecorder::invalidCount, 1);
}

TEST_F(MOS6502_ErrorModelFixture, RunUnpacedStopsOnSentinelRts) {
    cpu.SP = 0xFF;
    mem[effectiveAddress] = RTS_IMPL;

    EXPECT_EQ(cpu.RunUnpaced(), 0u);
    EXPECT_EQ(cpu.PC, effectiveAddress);
}

TEST_F(MOS6502_ErrorModelFixture, RunUnpacedStopsOnTrap) {
    mem[effectiveAddress] = NOP_IMPL;
    cpu.RequestTrap();

    EXPECT_EQ(cpu.RunUnpaced(), 0u);
    EXPECT_EQ(cpu.PC, effectiveAddress);
    EXPECT_EQ(ErrorRecorder::trapCount, 1);
}

TEST_F(MOS6502_ErrorModelFixture, RtsRunsNormallyWithoutStopPredicate) {
    cpu.SetStopPredicate(nullptr);
    cpu.PC = effectiveAddress;
    cpu.SP = 0xFF;
    mem[effectiveAddress] = RTS_IMPL;
    mem[0x0200] = 0x00;
    mem[0x0201] = 0x20;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x2001u);
    EXPECT_EQ(cpu.SP, 0x01u);
}

TEST(MOS6502ErrorModelUnit, StepResultNamesAreStable) {
    EXPECT_STREQ(StepResultToString(StepResult::Ok), "Ok");
    EXPECT_STREQ(StepResultToString(StepResult::InvalidOpcode), "InvalidOpcode");
    EXPECT_STREQ(StepResultToString(StepResult::Trap), "Trap");
    EXPECT_STREQ(StepResultToString(StepResult::Stopped), "Stopped");
    EXPECT_STREQ(StepResultToString(StepResult::Halted), "Halted");
}

#include "MOS6502_OpHelpers.h"
#include "MOS6502_OpCodes_Main.h"
#include "MOS6502_OpHandlers_Main.h"

StepResult DecodeInstruction(const BYTE opcode, MOS6502 &cpu) {
    if (opcode == MOS6502_OpCodes_Main::RTS_IMPL && cpu.SP == 0xFF)
        return StepResult::Stopped;

    const MOS6502_OpHandler instruction = MOS6502_OpHandlers_Main[opcode];
    if (instruction == nullptr) {
        cpu.NotifyInvalidOpcode(opcode);
        return StepResult::InvalidOpcode;
    }

    instruction(cpu);
    return StepResult::Ok;
}

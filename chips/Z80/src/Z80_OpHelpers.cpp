#include <iterator>
#include "Z80.h"
#include "Z80_OpCodes_Main.h"
#include "Z80_OpHelpers.h"

static void Z80_INVALID_OP(Z80&) {}

using OpSignature = void (*)(Z80&);

/** Instructions lookup table */
constexpr static OpSignature Ops[] =
        {
#ifndef ADD_CALL
#define ADD_CALL(call) Z80_##call
#include "Z80_OpCodesList_Main.h"
#undef ADD_CALL
#endif
        };

static_assert(std::size(Ops) == 256, "opcode table must cover the whole 8-bit space");

StepResult DecodeInstruction(const BYTE opcode, Z80 &cpu) {
    if (opcode == Z80_STOP_OPCODE)
        return StepResult::Stopped;

    const OpSignature instruction = Ops[opcode];
    if (instruction == Z80_INVALID_OP)
        return StepResult::InvalidOpcode;

    instruction(cpu);
    cpu.cycles++; // additional decode cycle
    return StepResult::Ok;
}

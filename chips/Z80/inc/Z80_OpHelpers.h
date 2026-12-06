#pragma once

#include "core/types.h"
#include "step_result.h"

class Z80;

/**
 * @brief Instruction decoder.
 * @details Looking for instruction in the instruction table using given OpCode.
 * Returns Stopped for Z80_STOP_OPCODE, InvalidOpcode for an unimplemented
 * opcode, and Ok after a handler has executed.
 * @param opcode Instruction opcode to look for.
 * @param memory Memory struct instance.
 * @param cpu Z80 struct instance.
 * @return Execution result.
 */
StepResult DecodeInstruction(BYTE opcode, Z80 &cpu);

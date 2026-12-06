#pragma once

#include "core/types.h"
#include "step_result.h"

class I8086;

/**
 * @brief Instruction decoder.
 * @details Looking for instruction in the instruction table using given OpCode.
 * @details Returns Stopped for I8086_STOP_OPCODE (HLT), InvalidOpcode for an
 * unimplemented opcode, and Ok after a handler has executed.
 * @param opcode Instruction opcode to look for.
 * @param memory Memory struct instance.
 * @param cpu I8086 struct instance.
 * @return Execution result.
 */
StepResult DecodeInstruction(BYTE opcode, I8086 &cpu);

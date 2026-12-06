#pragma once

#include "core/types.h"
#include "step_result.h"

class I8086;

/**
 * @brief Instruction decoder.
 * @details Returns Stopped for HLT, InvalidOpcode for an unimplemented
 * instruction, and Ok after a handler has executed.
 * @param opcode Instruction opcode to look for.
 * @param cpu I8086 struct instance.
 * @return Execution result.
 */
StepResult DecodeInstruction(BYTE opcode, I8086 &cpu);

#pragma once

#include "core/types.h"
#include "step_result.h"

class Z80;

/**
 * @brief Instruction decoder.
 * @details Returns Stopped for Z80_STOP_OPCODE, InvalidOpcode for an
 * unimplemented instruction, and Ok after execution.
 * @param opcode Instruction opcode to look for.
 * @param cpu Z80 struct instance.
 * @return Execution result.
 */
StepResult DecodeInstruction(BYTE opcode, Z80 &cpu);

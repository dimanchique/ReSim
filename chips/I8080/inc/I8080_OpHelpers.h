#pragma once

#include "core/types.h"
#include "step_result.h"

class I8080;

/**
 * @brief Instruction decoder.
 * @details Returns Stopped for the RET sentinel (SP == 0xFFFF),
 * InvalidOpcode for an unimplemented opcode, and Ok after execution.
 * @param opcode Instruction opcode to look for.
 * @param cpu I8080 struct instance.
 * @return Execution result.
 */
StepResult DecodeInstruction(BYTE opcode, I8080 &cpu);

#pragma once

#include "core/types.h"
#include "step_result.h"

class MOS6502;

/**
 * @brief Instruction decoder.
 * @details Looking for instruction in the instruction table using given OpCode.
 * Returns:
 * - Stopped for the RTS sentinel (SP == 0xFF);
 * - InvalidOpcode for an unimplemented opcode;
 * - Ok after a handler has executed.
 * @param opcode Instruction opcode to look for.
 * @param cpu MOS6502 struct instance.
 * @return Execution result.
 */
StepResult DecodeInstruction(BYTE opcode, MOS6502 &cpu);

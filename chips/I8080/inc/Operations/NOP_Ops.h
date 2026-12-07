#pragma once

#include "I8080.h"

/**
 * @brief No Operation Implementation
 * @details The NOP instruction causes no changes to the processor
 * other than the normal incrementing of the program counter to the next instruction.
 * @param cpu I8080 struct instance.
 */
void I8080_NOP(I8080&) {}

// HLT is treated as a 7-cycle NOP: a real 8080 would halt until an interrupt,
// but there is no interrupt controller here and silently stopping Run() would
// look exactly like an invalid opcode.
void I8080_HLT(I8080 &cpu) { cpu.cycles += 3; }  // 7 T-states total with fetch+decode

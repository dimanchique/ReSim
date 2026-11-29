#pragma once
#include "I8080.h"

/**
 * @brief No Operation Implementation
 * @details The NOP instruction causes no changes to the processor
 * other than the normal incrementing of the program counter to the next instruction.
 * @param cpu I8080 struct instance.
 */
void I8080_NOP(I8080&) {}

/**
 * @brief Undocumented 8080 opcodes 0x20 and 0x30 behave as NOPs.
 * @details These became RIM/SIM only on the Intel 8085; the original 8080
 * does not implement them and simply ignores the byte.
 */
void I8080_NOP_20(I8080&) {}

// The whole 0x?8 family is an undocumented NOP on the original 8080.
void I8080_NOP_08(I8080&) {}
void I8080_NOP_10(I8080&) {}
void I8080_NOP_18(I8080&) {}
void I8080_NOP_28(I8080&) {}
void I8080_NOP_38(I8080&) {}

void I8080_NOP_30(I8080&) {}

// HLT is treated as a 7-cycle NOP: a real 8080 would halt until an interrupt,
// but there is no interrupt controller here and silently stopping Run() would
// look exactly like an invalid opcode.
void I8080_HLT(I8080 &cpu) { cpu.cycles += 6; }

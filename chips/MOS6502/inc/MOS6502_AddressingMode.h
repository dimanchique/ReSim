#pragma once

/**
 * @enum MOS6502_AddressingMode
 * @brief Addressing modes that select an operand fetch or accumulator target.
 * @details Used by PerformX(cpu, mode) helpers and OpX<Mode> templates.
 * Implied and Relative instructions use dedicated handlers instead.
 */
enum class MOS6502_AddressingMode {
    Immediate,
    ZeroPage,
    ZeroPage_X,
    ZeroPage_Y,
    Absolute,
    Absolute_X,
    Absolute_Y,
    Indirect_X,
    Indirect_Y,
    Accumulator
};

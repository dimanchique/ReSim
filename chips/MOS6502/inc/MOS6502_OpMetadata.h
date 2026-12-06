#pragma once

#include "core/types.h"

/**
 * @enum MOS6502_OpMode
 * @brief Full 6502 instruction mode, including modes that are not memory
 * operand addressing modes (Implied, Accumulator, Relative).
 */
enum class MOS6502_OpMode : BYTE {
    Invalid,
    Implied,
    Accumulator,
    Immediate,
    ZeroPage,
    ZeroPage_X,
    ZeroPage_Y,
    Absolute,
    Absolute_X,
    Absolute_Y,
    Indirect,
    Indirect_X,
    Indirect_Y,
    Relative,
};

/**
 * @struct MOS6502_OpMetadata
 * @brief Cold opcode metadata used by tests, documentation and diagnostics.
 * @details Never read from the hot Step()/DecodeInstruction() path.
 */
struct MOS6502_OpMetadata {
    MOS6502_OpMode mode;      /**< Full addressing mode, or Invalid. */
    BYTE bytes;               /**< Instruction length in bytes. */
    BYTE baseCycles;          /**< Base cycles without penalties. */
    BYTE pageCrossCycles;     /**< Extra cycles on a page crossing (0/1). */
    BYTE branchTakenCycles;   /**< Extra cycles when a branch is taken (0/1). */
    const char *mnemonic;     /**< Mnemonic, or nullptr for invalid slots. */
};

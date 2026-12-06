#pragma once
#include "MOS6502.h"

/**
 * @brief Logical Inclusive OR Implementation
 * @details An inclusive OR is performed, bit by bit, on the accumulator contents using the contents of a byte of memory.
 * @short A,Z,N = A|M
 * @param cpu MOS6502 struct instance.
 * @param addressing MOS6502 Addressing mode.
 */
FORCE_INLINE void PerformORA(MOS6502 &cpu, const MOS6502_AddressingMode addressing) {
    const BYTE value = cpu.GetAddressingModeValue(addressing);

    cpu.A |= value;
    cpu.Status.UpdateZN(cpu.A);
}

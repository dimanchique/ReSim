#pragma once
#include "MOS6502.h"

/**
 * @brief Exclusive OR Implementation
 * @details An exclusive OR is performed, bit by bit, on the accumulator contents using the contents of a byte of memory.
 * @short A,Z,N = A^M
 * @param cpu MOS6502 struct instance.
 * @param addressing MOS6502 Addressing mode.
 * @param shouldCheckPageCross Whether this operation should check page crossing while target address is calculating.
 */
FORCE_INLINE void PerformEOR(MOS6502 &cpu, const MOS6502_AddressingMode addressing, bool shouldCheckPageCross = true) {
    const BYTE value = cpu.GetAddressingModeValue(addressing, shouldCheckPageCross);

    cpu.A ^= value;
    cpu.Status.UpdateZN(cpu.A);
}

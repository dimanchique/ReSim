#pragma once
#include "MOS6502.h"

/**
 * @brief Logical Shift Right Implementation
 * @details Each of the bits in A or M is shifted one place to the right.
 * The bit that was in bit 0 is shifted into the carry flag. Bit 7 is set to zero.
 * @short A,C,Z,N = A/2 or M,C,Z,N = M/2
 * @param cpu MOS6502 struct instance.
 * @param addressing MOS6502 Addressing mode.
 * @param shouldCheckPageCross Whether this operation should check page crossing while target address is calculating.
 */
FORCE_INLINE void PerformLSR(MOS6502 &cpu, const MOS6502_AddressingMode addressing, bool shouldCheckPageCross = true) {
    const WORD address = cpu.GetAddressingModeAddress(addressing, shouldCheckPageCross);

    BYTE memoryValue = cpu.ReadByte(address);
    const bool carry = memoryValue & 1;
    memoryValue >>= 1;
    ++cpu.cycles;
    cpu.WriteByte(memoryValue, address);
    cpu.Status.UpdateZN(memoryValue);
    cpu.Status.C(carry);
}

/**
 * @brief Logical Shift Right Accumulator
 * @details Same as PerformLSR, but with Accumulator as target.
 * @param cpu MOS6502 struct instance.
 */
FORCE_INLINE void PerformLSR_ACC(MOS6502 &cpu) {
    const bool carry = cpu.A & 1;
    cpu.A >>= 1;
    ++cpu.cycles;
    cpu.Status.UpdateZN(cpu.A);
    cpu.Status.C(carry);
}

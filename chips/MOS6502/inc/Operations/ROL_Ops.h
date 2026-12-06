#pragma once
#include "MOS6502.h"

/**
 * @brief Rotate Left Implementation
 * @details Move each of the bits in either A or M one place to the left.
 * Bit 0 is filled with the current value of the carry flag whilst the old bit 7 becomes the new carry flag value.
 * @short A,C,Z,N = (A<<1)|C or M,C,Z,N = (M<<1)|C
 * @param cpu MOS6502 struct instance.
 * @param addressing MOS6502 Addressing mode.
 * @param shouldCheckPageCross Whether this operation should check page crossing while target address is calculating.
 */
FORCE_INLINE void PerformROL(MOS6502 &cpu, const MOS6502_AddressingMode addressing, bool shouldCheckPageCross = true) {
    const WORD address = cpu.GetAddressingModeAddress(addressing, shouldCheckPageCross);

    BYTE memoryValue = cpu.ReadByte(address);
    const bool carry = memoryValue & (1 << 7);
    memoryValue <<= 1;
    memoryValue |= cpu.Status.C();
    ++cpu.cycles;
    cpu.WriteByte(memoryValue, address);
    cpu.Status.UpdateZN(memoryValue);
    cpu.Status.C(carry);
}

/**
 * @brief Rotate Left Accumulator
 * @details Same as PerformROL, but with Accumulator as target.
 * @param cpu MOS6502 struct instance.
 */
FORCE_INLINE void PerformROL_ACC(MOS6502 &cpu) {
    const bool carry = cpu.A & (1 << 7);
    cpu.A <<= 1;
    cpu.A |= cpu.Status.C();
    ++cpu.cycles;
    cpu.Status.UpdateZN(cpu.A);
    cpu.Status.C(carry);
}

#pragma once
#include "MOS6502.h"

/**
 * @brief Rotate Right Implementation
 * @details Move each of the bits in either A or M one place to the right.
 * Bit 7 is filled with the current value of the carry flag whilst the old bit 0 becomes the new carry flag value.
 * @short A,C,Z,N = (C<<7)|(A>>1) or M,C,Z,N = (C<<7)|(M>>1)
 * @param cpu MOS6502 struct instance.
 * @param addressing MOS6502 Addressing mode.
 * @param shouldCheckPageCross Whether this operation should check page crossing while target address is calculating.
 */
FORCE_INLINE void PerformROR(MOS6502 &cpu, const MOS6502_AddressingMode addressing, bool shouldCheckPageCross = true) {
    const WORD address = cpu.GetAddressingModeAddress(addressing, shouldCheckPageCross);

    BYTE memoryValue = cpu.ReadByte(address);
    const bool carry = memoryValue & 1;
    memoryValue >>= 1;
    memoryValue |= cpu.Status.C() << 7;
    ++cpu.cycles;
    cpu.WriteByte(memoryValue, address);
    cpu.Status.UpdateZN(memoryValue);
    cpu.Status.C(carry);
}

/**
 * @brief Rotate Right Accumulator
 * @details Same as PerformROR, but with Accumulator as target.
 * @param cpu MOS6502 struct instance.
 */
FORCE_INLINE void PerformROR_ACC(MOS6502 &cpu) {
    const bool carry = cpu.A & 1;
    cpu.A >>= 1;
    cpu.A |= cpu.Status.C() << 7;
    ++cpu.cycles;
    cpu.Status.UpdateZN(cpu.A);
    cpu.Status.C(carry);
}

#pragma once
#include "MOS6502.h"

/**
 * @brief Arithmetic Shift Left Implementation
 * @details This operation shifts all the bits of the accumulator or memory contents one bit left.
 * Bit 0 is set to 0 and bit 7 is placed in the carry flag.
 * The effect of this operation is to multiply the memory contents by 2 (ignoring 2's complement considerations),
 * setting the carry if the result will not fit in 8 bits.
 * @short A,Z,C,N = A*2 or M,Z,C,N = M*2
 * @param cpu MOS6502 struct instance.
 * @param addressing MOS6502 Addressing mode.
 * @param shouldCheckPageCross Whether this operation should check page crossing while target address is calculating.
 */
FORCE_INLINE void PerformASL(MOS6502 &cpu, const MOS6502_AddressingMode addressing, bool shouldCheckPageCross = true) {
    const WORD address = cpu.GetAddressingModeAddress(addressing, shouldCheckPageCross);

    BYTE memoryValue = cpu.ReadByte(address);
    const bool carry = memoryValue & (1 << 7);
    memoryValue <<= 1;
    ++cpu.cycles;
    cpu.WriteByte(memoryValue, address);
    cpu.Status.UpdateZN(memoryValue);
    cpu.Status.C(carry);
}

/**
 * @brief Arithmetic Shift Left Accumulator
 * @details Same as PerformASL, but with Accumulator as target.
 * @param cpu MOS6502 struct instance.
 */
FORCE_INLINE void PerformASL_ACC(MOS6502 &cpu) {
    const bool carry = cpu.A & (1 << 7);
    cpu.A <<= 1;
    ++cpu.cycles;
    cpu.Status.UpdateZN(cpu.A);
    cpu.Status.C(carry);
}

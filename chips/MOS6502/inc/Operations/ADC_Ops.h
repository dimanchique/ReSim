#pragma once
#include "MOS6502.h"

/**
 * @brief Add with Carry Implementation
 * @details This instruction adds the contents of a memory location to the accumulator together with the carry bit.
 * If overflow occurs the carry bit is set, this enables multiple byte addition to be performed.
 * @short A,Z,C,N = A+M+C
 * @param cpu MOS6502 struct instance.
 * @param addressing MOS6502 Addressing mode.
 */
FORCE_INLINE void PerformADC(MOS6502 &cpu, const MOS6502_AddressingMode addressing) {
    const BYTE value = cpu.GetAddressingModeValue(addressing);
    const BYTE accumulator = cpu.A;
    const BYTE carryIn = cpu.Status.C();

    if (cpu.Status.D()) {
        // Binary-coded decimal add. The low nibble is corrected first, then the
        // high nibble; the final carry is set when the BCD result exceeds $99.
        WORD adjusted = static_cast<WORD>(accumulator) + value + carryIn;
        if (((accumulator & 0x0F) + (value & 0x0F) + carryIn) > 9)
            adjusted += 0x06;
        if (adjusted > 0x99)
            adjusted += 0x60;

        const BYTE result = static_cast<BYTE>(adjusted);
        cpu.Status.UpdateZN(result);
        cpu.Status.C(adjusted > 0x99);
        cpu.Status.V(((accumulator ^ result) & (value ^ result) & 0x80) != 0);
        cpu.A = result;
        return;
    }

    const WORD sum = accumulator + value + carryIn;
    const BYTE result = static_cast<BYTE>(sum);

    cpu.Status.UpdateZN(result);
    cpu.Status.C(sum > 0xFF);
    cpu.Status.V(((accumulator ^ result) & (value ^ result) & 0x80) != 0);

    cpu.A = result;
}

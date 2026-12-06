#pragma once
#include "MOS6502.h"

/**
 * @brief Subtract with Carry Implementation
 * @details This instruction subtracts the contents of a memory location from the accumulator
 * together with the not of the carry bit.
 * If overflow occurs the carry bit is clear, this enables multiple byte subtraction to be performed.
 * @short A,Z,C,N = A-M-(1-C)
 * @param cpu MOS6502 struct instance.
 * @param addressing MOS6502 Addressing mode.
 */
FORCE_INLINE void PerformSBC(MOS6502 &cpu, const MOS6502_AddressingMode addressing) {
    const BYTE value = cpu.GetAddressingModeValue(addressing);
    const BYTE originalValue = cpu.A;
    const int borrow = cpu.Status.C() ? 0 : 1;

    if (cpu.Status.D()) {
        // Binary-coded decimal subtract. Correct the low nibble first, then
        // the high nibble; C is cleared when a borrow was needed.
        int adjusted = static_cast<int>(originalValue) - value - borrow;
        if (((originalValue & 0x0F) - borrow - (value & 0x0F)) < 0)
            adjusted -= 0x06;
        if (adjusted < 0)
            adjusted -= 0x60;

        const BYTE result = static_cast<BYTE>(adjusted);
        cpu.A = result;
        cpu.Status.UpdateZN(result);
        cpu.Status.C(adjusted >= 0);
        cpu.Status.V(((originalValue ^ value) & (originalValue ^ result) & MOS6502_Status_N) != 0);
        return;
    }

    const WORD subRes = static_cast<WORD>(originalValue) - value - borrow;
    cpu.A = static_cast<BYTE>(subRes);
    cpu.Status.UpdateZN(cpu.A);
    cpu.Status.C(subRes <= 0xFF);
    cpu.Status.V(((originalValue ^ value) & (originalValue ^ cpu.A) & MOS6502_Status_N) != 0);
}

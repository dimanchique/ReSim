#pragma once
#include "I8080.h"

FORCE_INLINE void PerformSUB(I8080 &cpu, const BYTE targetRegister) {
    // 8080 subtraction is A + ~operand + 1. AC is the carry out of bit 3 of that
    // addition (not the borrow), and CY is set when the addition does not carry.
    const BYTE initialAccumulator = cpu.A;
    const BYTE onesComplement = static_cast<BYTE>(~targetRegister);
    const WORD sum = static_cast<WORD>(initialAccumulator) + onesComplement + 1;
    cpu.Status.SetAuxiliaryCarryFlag(initialAccumulator, onesComplement, 1);
    cpu.Status.C(((sum & 0x0100) == 0));
    cpu.A = static_cast<BYTE>(sum & 0x00FF);
    cpu.Status.UpdateStatusByValue(cpu.A, I8080_Status_Z | I8080_Status_S | I8080_Status_P);
}

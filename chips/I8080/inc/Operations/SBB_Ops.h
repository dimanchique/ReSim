#pragma once
#include "I8080.h"

FORCE_INLINE void PerformSBB(I8080 &cpu, const BYTE targetRegister) {
    // A + ~operand + (1 - borrow-in); AC is the carry out of bit 3.
    const BYTE initialAccumulator = cpu.A;
    const BYTE onesComplement = static_cast<BYTE>(~targetRegister);
    const BYTE carryIn = cpu.Status.C() ? 0 : 1;
    const WORD sum = static_cast<WORD>(initialAccumulator) + onesComplement + carryIn;
    cpu.Status.SetAuxiliaryCarryFlag(initialAccumulator, onesComplement, carryIn);
    cpu.Status.C(((sum & 0x0100) == 0));
    cpu.A = static_cast<BYTE>(sum & 0x00FF);
    cpu.Status.UpdateStatusByValue(cpu.A, I8080_Status_S | I8080_Status_Z | I8080_Status_P);
}

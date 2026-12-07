#pragma once
#include "I8080.h"

FORCE_INLINE void PerformComparison(I8080 &cpu, const BYTE targetRegister) {
    // CMP performs the same A + ~operand + 1 subtraction as SUB but discards the
    // result, so AC/CY follow the same 8080 rules.
    const BYTE onesComplement = static_cast<BYTE>(~targetRegister);
    const WORD sum = static_cast<WORD>(cpu.A) + onesComplement + 1;
    cpu.Status.SetAuxiliaryCarryFlag(cpu.A, onesComplement, 1);
    cpu.Status.C(((sum & 0x0100) == 0));
    const BYTE comparisonResult = static_cast<BYTE>(sum & 0x00FF);
    cpu.Status.UpdateStatusByValue(comparisonResult, I8080_Status_Z | I8080_Status_S | I8080_Status_P);
}

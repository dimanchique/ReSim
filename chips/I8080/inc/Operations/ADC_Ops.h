#pragma once
#include "I8080.h"

FORCE_INLINE void PerformAddWithCarry(I8080 &cpu, const BYTE &targetRegister) {
    const BYTE initialAccumulator = cpu.A;
    const WORD addResult = cpu.A + targetRegister + cpu.Status.C();
    const BYTE cachedCarry = cpu.Status.C();
    cpu.Status.C(addResult > 0xFF);
    cpu.A = addResult;
    cpu.Status.UpdateStatusByValue(cpu.A, I8080_Status_Z | I8080_Status_S | I8080_Status_P);
    cpu.Status.SetAuxiliaryCarryFlag(initialAccumulator, targetRegister, cachedCarry);
}

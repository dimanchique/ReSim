#pragma once
#include "I8080.h"

FORCE_INLINE void PerformAdd(I8080 &cpu, const BYTE &targetRegister) {
    const BYTE initialAccumulator = cpu.A;
    const WORD addResult = cpu.A + targetRegister;
    cpu.Status.C(addResult > 0xFF);
    cpu.A = addResult;
    cpu.Status.UpdateStatusByValue(cpu.A, I8080_Status_Z | I8080_Status_S | I8080_Status_P);
    cpu.Status.SetAuxiliaryCarryFlag(initialAccumulator, targetRegister);
}

#pragma once
#include "I8080.h"

FORCE_INLINE void PerformANA(I8080 &cpu, const BYTE value) {
    // The 8080 sets AC on ANA from the OR of bit 3 of both operands.
    cpu.Status.AC(((cpu.A | value) & 0x08) != 0);
    cpu.A &= value;
    cpu.Status.C(0);
    cpu.Status.UpdateStatusByValue(cpu.A, I8080_Status_S | I8080_Status_P | I8080_Status_Z);
}

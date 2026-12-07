#pragma once
#include "I8080.h"

FORCE_INLINE void PerformXRA(I8080 &cpu, const BYTE value) {
    cpu.A ^= value;
    cpu.Status.C(0);
    cpu.Status.AC(0);
    cpu.Status.UpdateStatusByValue(cpu.A, I8080_Status_S | I8080_Status_P | I8080_Status_Z);
}

#pragma once
#include "I8080.h"

/** @brief Enable Interrupts (EI). */
void I8080_EI(I8080 &cpu) {
    cpu.EnableInterrupts();
}

/** @brief Disable Interrupts (DI). */
void I8080_DI(I8080 &cpu) {
    cpu.DisableInterrupts();
}

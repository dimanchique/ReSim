#pragma once
#include "I8080.h"

/**
 * @brief Decimal Adjust Accumulator
 * @details Description: The eight-bit hexadecimal number in the Accumulator is adjusted to form two four bit binary-coded
 * decimal digits by the following two step process:
 * 1) If the least significant four bits of the Accumulator represents a number greater than 9, or if the Auxiliary
 * Carry bit is equal to one, the Accumulator is incremented by six. Otherwise, no incrementing occurs.
 * 2) If the most significant four bits of the Accumulator now represent a number greater than 9, or if the normal
 * carry bit is equal to one, the most significant four bits of the Accumulator are incremented by six.
 * Otherwise, no incrementing occurs.
 * @param cpu I8080 struct instance.
 */
void I8080_DAA(I8080 &cpu) {
    const bool incomingAC = cpu.Status.AC;
    const bool incomingC = cpu.Status.C;

    BYTE slice = cpu.A & 0xF;
    cpu.Status.AC = (slice > 9) || incomingAC;
    if (cpu.Status.AC)
        cpu.A += 6;

    slice = (cpu.A >> 4) & 0xF;
    cpu.Status.C = (slice > 9) || incomingC;
    if (cpu.Status.C)
        cpu.A += 0x60;

    cpu.Status.UpdateStatusByValue(cpu.A, I8080_Status_Z | I8080_Status_S | I8080_Status_P);
}

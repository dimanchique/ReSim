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
    const BYTE initialAccumulator = cpu.A;
    const bool incomingAC = cpu.Status.AC();
    const bool incomingC = cpu.Status.C();

    BYTE correction = 0;
    if (((initialAccumulator & 0x0F) > 9) || incomingAC)
        correction |= 0x06;

    // The upper-nibble correction also depends on whether adding 6 to the lower
    // nibble would carry into (and past) 0x9?.
    bool resultingCarry = incomingC;
    if (((initialAccumulator & 0xF0) > 0x90) ||
        (((initialAccumulator & 0xF0) >= 0x90) && ((initialAccumulator & 0x0F) > 9)) ||
        incomingC) {
        correction |= 0x60;
        resultingCarry = true;
    }

    const WORD sum = static_cast<WORD>(initialAccumulator) + correction;
    cpu.Status.SetAuxiliaryCarryFlag(initialAccumulator, correction, 0);
    cpu.A = static_cast<BYTE>(sum & 0x00FF);
    cpu.Status.UpdateStatusByValue(cpu.A, I8080_Status_Z | I8080_Status_S | I8080_Status_P);
    cpu.Status.C(resultingCarry);
}

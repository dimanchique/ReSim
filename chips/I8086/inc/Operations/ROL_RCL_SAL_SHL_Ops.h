#pragma once

#include "I8086.h"

namespace ROL_RCL_SAL_SHL {
    template<typename T>
    using CallbackSignature = T(I8086 &, T, const BYTE *);

    template<typename T>
    FORCE_INLINE void
    RXL_ByX(I8086 &cpu, const ModRegByte &modReg, CallbackSignature<T> *callback, BYTE *countPtr = nullptr) {
        InstructionResult<T> instructionResult{};
        const OperandSize opSize = std::is_same_v<T, BYTE> ? OperandSize::BYTE : OperandSize::WORD;
        const InstructionData instructionData = cpu.GetInstructionDataNoFetch<T>(opSize,
                                                                                 InstructionDirection::MemReg_Imm,
                                                                                 modReg);

        const T operand = instructionData.leftOp.get(cpu);
        T opRes = callback(cpu, operand, countPtr);
        instructionData.leftOp.set(cpu, opRes);
    }
}

// The original 8086 does NOT mask the CL count (that started with the 80186).
// The full byte is used, so a shift of 16/17 or more zeroes the operand while
// a rotate naturally wraps (ROL/ROR mod 8/16, RCL/RCR mod 9/17 because CF is
// part of the ring). A zero count is a true no-op: no operand or flag changes.
// OF is only defined for count == 1; leave it unchanged otherwise.
template<typename T>
static inline BYTE CountL(const BYTE *countPtr) {
    return countPtr ? *countPtr : 1;
}

template<typename T>
static inline BYTE MsbL(const T value) {
    return (value >> ((sizeof(T) * 8) - 1)) & 0x01;
}

template<typename T>
T PerformROL(I8086 &cpu, T value, const BYTE *countPtr = nullptr) {
    const BYTE count = CountL<T>(countPtr);
    if (count == 0)
        return value;

    for (BYTE idx = 0; idx < count; ++idx) {
        cpu.Status.C(MsbL<T>(value));
        value = static_cast<T>((value << 1) | cpu.Status.C());
    }

    // For a 1-bit rotate CF is the bit rotated into the LSB.
    if (count == 1)
        cpu.Status.O(MsbL<T>(value) != cpu.Status.C());

    return value;
}

template<typename T>
T PerformRCL(I8086 &cpu, T value, const BYTE *countPtr = nullptr) {
    const BYTE count = CountL<T>(countPtr);
    if (count == 0)
        return value;

    // RCL rotates through CF, so OF must compare the new MSB with the *old*
    // MSB (which is also the resulting CF for a 1-bit rotate).
    const BYTE oldMsbL = MsbL<T>(value);
    for (BYTE idx = 0; idx < count; ++idx) {
        const BYTE oldCarry = cpu.Status.C();
        cpu.Status.C(MsbL<T>(value));
        value = static_cast<T>((value << 1) | oldCarry);
    }

    if (count == 1)
        cpu.Status.O(MsbL<T>(value) != oldMsbL);

    return value;
}

template<typename T>
T PerformSAL_SHL(I8086 &cpu, T value, const BYTE *countPtr = nullptr) {
    const BYTE count = CountL<T>(countPtr);
    if (count == 0)
        return value;

    for (BYTE idx = 0; idx < count; ++idx) {
        cpu.Status.C(MsbL<T>(value));
        value = static_cast<T>(value << 1);
    }

    if (count == 1)
        cpu.Status.O(MsbL<T>(value) != cpu.Status.C());

    cpu.Status.UpdateStatusByValue<T>(value, I8086_Status_S | I8086_Status_Z | I8086_Status_P);
    return value;
}

template<typename T>
void ROL_ByOne(I8086 &cpu, const ModRegByte &modReg) {
    ROL_RCL_SAL_SHL::RXL_ByX<T>(cpu, modReg, &PerformROL);
}

template<typename T>
void ROL_ByCL(I8086 &cpu, const ModRegByte &modReg) {
    ROL_RCL_SAL_SHL::RXL_ByX<T>(cpu, modReg, &PerformROL, &cpu.CL);
}

template<typename T>
void RCL_ByOne(I8086 &cpu, const ModRegByte &modReg) {
    ROL_RCL_SAL_SHL::RXL_ByX<T>(cpu, modReg, &PerformRCL);
}

template<typename T>
void RCL_ByCL(I8086 &cpu, const ModRegByte &modReg) {
    ROL_RCL_SAL_SHL::RXL_ByX<T>(cpu, modReg, &PerformRCL, &cpu.CL);
}

template<typename T>
void SAL_SHL_ByOne(I8086 &cpu, const ModRegByte &modReg) {
    ROL_RCL_SAL_SHL::RXL_ByX<T>(cpu, modReg, &PerformSAL_SHL);
}

template<typename T>
void SAL_SHL_ByCL(I8086 &cpu, const ModRegByte &modReg) {
    ROL_RCL_SAL_SHL::RXL_ByX<T>(cpu, modReg, &PerformSAL_SHL, &cpu.CL);
}

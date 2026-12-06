#pragma once

#include "I8086.h"

namespace ROR_RCR_SAR_SHR {
    template<typename T>
    using CallbackSignature = T(I8086 &, T, const BYTE *);

    template<typename T>
    FORCE_INLINE void
    RXR_ByX(I8086 &cpu, const ModRegByte &modReg, CallbackSignature<T> *callback, BYTE *countPtr = nullptr) {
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

// Same unmasked-count rule as the left-shifting group: this is a real 8086,
// not an 80186+. Counts >= the operand width zero (SHR) or sign-fill (SAR)
// the destination and clear CF; rotates wrap naturally through the full loop.
// OF is defined only for count == 1.
template<typename T>
static inline BYTE CountR(const BYTE *countPtr) {
    return countPtr ? *countPtr : 1;
}

template<typename T>
static inline BYTE MsbR(const T value) {
    return (value >> ((sizeof(T) * 8) - 1)) & 0x01;
}

template<typename T>
static inline BYTE NextMsbR(const T value) {
    return (value >> ((sizeof(T) * 8) - 2)) & 0x01;
}

template<typename T>
T PerformROR(I8086 &cpu, T value, const BYTE *countPtr = nullptr) {
    const BYTE count = CountR<T>(countPtr);
    if (count == 0)
        return value;

    const BYTE highOrderBitPosition = (sizeof(T) * 8) - 1;
    for (BYTE idx = 0; idx < count; ++idx) {
        cpu.Status.C = value & 0x01;
        value = static_cast<T>(value >> 1);
        value = static_cast<T>(value | (cpu.Status.C << highOrderBitPosition));
    }

    if (count == 1)
        cpu.Status.O = MsbR<T>(value) != NextMsbR<T>(value);

    return value;
}

template<typename T>
T PerformRCR(I8086 &cpu, T value, const BYTE *countPtr = nullptr) {
    const BYTE count = CountR<T>(countPtr);
    if (count == 0)
        return value;

    const BYTE highOrderBitPosition = (sizeof(T) * 8) - 1;
    for (BYTE idx = 0; idx < count; ++idx) {
        const BYTE oldCarry = cpu.Status.C;
        cpu.Status.C = value & 0x01;
        value = static_cast<T>(value >> 1);
        value = static_cast<T>(value | (oldCarry << highOrderBitPosition));
    }

    if (count == 1)
        cpu.Status.O = MsbR<T>(value) != NextMsbR<T>(value);

    return value;
}

template<typename T>
T PerformSAR(I8086 &cpu, T value, const BYTE *countPtr = nullptr) {
    const BYTE count = CountR<T>(countPtr);
    if (count == 0)
        return value;

    const BYTE highOrderBitPosition = (sizeof(T) * 8) - 1;
    for (BYTE idx = 0; idx < count; ++idx) {
        const BYTE highOrderBit = MsbR<T>(value);
        cpu.Status.C = value & 0x01;
        value = static_cast<T>(value >> 1);
        value = static_cast<T>(value | (highOrderBit << highOrderBitPosition));
    }

    if (count == 1)
        cpu.Status.O = 0;

    cpu.Status.UpdateStatusByValue<T>(value, I8086_Status_S | I8086_Status_Z | I8086_Status_P);
    return value;
}

template<typename T>
T PerformSHR(I8086 &cpu, T value, const BYTE *countPtr = nullptr) {
    const BYTE count = CountR<T>(countPtr);
    if (count == 0)
        return value;

    const BYTE oldMsbR = MsbR<T>(value);
    for (BYTE idx = 0; idx < count; ++idx) {
        cpu.Status.C = value & 0x01;
        value = static_cast<T>(value >> 1);
    }

    if (count == 1)
        cpu.Status.O = oldMsbR;

    cpu.Status.UpdateStatusByValue<T>(value, I8086_Status_S | I8086_Status_Z | I8086_Status_P);
    return value;
}

template<typename T>
void ROR_ByOne(I8086 &cpu, const ModRegByte &modReg) {
    ROR_RCR_SAR_SHR::RXR_ByX<T>(cpu, modReg, &PerformROR);
}

template<typename T>
void ROR_ByCL(I8086 &cpu, const ModRegByte &modReg) {
    ROR_RCR_SAR_SHR::RXR_ByX<T>(cpu, modReg, &PerformROR, &cpu.CL);
}

template<typename T>
void RCR_ByOne(I8086 &cpu, const ModRegByte &modReg) {
    ROR_RCR_SAR_SHR::RXR_ByX<T>(cpu, modReg, &PerformRCR);
}

template<typename T>
void RCR_ByCL(I8086 &cpu, const ModRegByte &modReg) {
    ROR_RCR_SAR_SHR::RXR_ByX<T>(cpu, modReg, &PerformRCR, &cpu.CL);
}

template<typename T>
void SAR_ByOne(I8086 &cpu, const ModRegByte &modReg) {
    ROR_RCR_SAR_SHR::RXR_ByX<T>(cpu, modReg, &PerformSAR);
}

template<typename T>
void SAR_ByCL(I8086 &cpu, const ModRegByte &modReg) {
    ROR_RCR_SAR_SHR::RXR_ByX<T>(cpu, modReg, &PerformSAR, &cpu.CL);
}

template<typename T>
void SHR_ByOne(I8086 &cpu, const ModRegByte &modReg) {
    ROR_RCR_SAR_SHR::RXR_ByX<T>(cpu, modReg, &PerformSHR);
}

template<typename T>
void SHR_ByCL(I8086 &cpu, const ModRegByte &modReg) {
    ROR_RCR_SAR_SHR::RXR_ByX<T>(cpu, modReg, &PerformSHR, &cpu.CL);
}

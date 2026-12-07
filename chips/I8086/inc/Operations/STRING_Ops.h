#pragma once

#include "I8086.h"

// Primitive string operations (CMPS/SCAS/LODS/STOS). MOVSB/MOVSW already live
// in MOV_Ops.h and are intentionally not duplicated here.
//
// Source is DS:SI, destination is ES:DI. SI/DI move by 1 (byte) or 2 (word),
// upwards when DF=0 and downwards when DF=1. Only CMPS/SCAS touch the flags.

// Subtract without writing the result back, with the same flag semantics as
// the regular CMP helper: C = unsigned borrow, A = bit-3 borrow,
// O = signed overflow, Z/S/P from the truncated result (PF uses the low byte).
template<typename T>
FORCE_INLINE void PerformStringSubtract(I8086 &cpu, const T left, const T right) {
    const T result = static_cast<T>(static_cast<DWORD>(left) - static_cast<DWORD>(right));
    const DWORD signBit = 1u << (sizeof(T) * 8 - 1);

    cpu.Status.C(left < right);
    cpu.Status.A((left & 0xF) < (right & 0xF));
    cpu.Status.O((((left ^ right) & (left ^ result)) & signBit) != 0);
    cpu.Status.UpdateStatusByValue(result, I8086_Status_S | I8086_Status_Z | I8086_Status_P);
}

template<typename T>
FORCE_INLINE int StringStep(const I8086 &cpu) {
    const int width = static_cast<int>(sizeof(T));
    return cpu.Status.D() == 0 ? width : -width;
}

// DS:[SI] - ES:[DI], flags only
template<typename T>
FORCE_INLINE void I8086_CMPSX(I8086 &cpu) {
    // 8086 allows a segment override on the string source; destination is
    // always ES. currentSegment is DS unless a prefix changed it. Both word
    // accesses wrap at their 16-bit offset boundary (SI/DI 0xFFFF -> 0x0000).
    PerformStringSubtract<T>(cpu,
                             cpu.ReadSegmented<T>(cpu.SI, cpu.GetSegmentValue(cpu.currentSegment)),
                             cpu.ReadSegmented<T>(cpu.DI, cpu.ES));
    const int step = StringStep<T>(cpu);
    cpu.SI += step;
    cpu.DI += step;
}

void I8086_CMPSB(BYTE, I8086 &cpu) { I8086_CMPSX<BYTE>(cpu); }
void I8086_CMPSW(BYTE, I8086 &cpu) { I8086_CMPSX<WORD>(cpu); }

// ES:[DI] <- AL/AX, no flags
template<typename T>
FORCE_INLINE void I8086_STOSX(I8086 &cpu, const T value) {
    cpu.WriteSegmented<T>(cpu.DI, cpu.ES, value);
    cpu.DI += StringStep<T>(cpu);
}

void I8086_STOSB(BYTE, I8086 &cpu) { I8086_STOSX<BYTE>(cpu, cpu.AL); }
void I8086_STOSW(BYTE, I8086 &cpu) { I8086_STOSX<WORD>(cpu, cpu.AX); }

// AL/AX <- DS:[SI], no flags
template<typename T>
FORCE_INLINE void I8086_LODSX(I8086 &cpu, T &accumulator) {
    // 8086 allows a segment override on the string source; destination is
    // always ES. currentSegment is DS unless a prefix changed it.
    accumulator = cpu.ReadSegmented<T>(cpu.SI, cpu.GetSegmentValue(cpu.currentSegment));
    cpu.SI += StringStep<T>(cpu);
}

void I8086_LODSB(BYTE, I8086 &cpu) { I8086_LODSX<BYTE>(cpu, cpu.AL); }
void I8086_LODSW(BYTE, I8086 &cpu) { I8086_LODSX<WORD>(cpu, cpu.AX); }

// AL/AX - ES:[DI], flags only
template<typename T>
FORCE_INLINE void I8086_SCASX(I8086 &cpu, const T accumulator) {
    PerformStringSubtract<T>(cpu, accumulator, cpu.ReadSegmented<T>(cpu.DI, cpu.ES));
    cpu.DI += StringStep<T>(cpu);
}

void I8086_SCASB(BYTE, I8086 &cpu) { I8086_SCASX<BYTE>(cpu, cpu.AL); }
void I8086_SCASW(BYTE, I8086 &cpu) { I8086_SCASX<WORD>(cpu, cpu.AX); }

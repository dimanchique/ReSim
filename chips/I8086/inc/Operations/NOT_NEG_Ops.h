#pragma once

#include "I8086.h"

namespace NOT_NEG {
    template<typename T>
    using CallbackSignature = T(I8086 &, T);

    template<typename T>
    FORCE_INLINE void NOT_NEG(I8086 &cpu, const ModRegByte &modReg, CallbackSignature<T> *callback) {
        InstructionResult<T> instructionResult{};
        const OperandSize opSize = std::is_same_v<T, BYTE> ? OperandSize::BYTE : OperandSize::WORD;
        const InstructionData instructionData = cpu.GetInstructionDataNoFetch<T>(opSize,
                                                                                 InstructionDirection::MemReg_Imm,
                                                                                 modReg);

        const T operand = instructionData.leftOp.get(cpu);
        T opRes = callback(cpu, operand);
        instructionData.leftOp.set(cpu, opRes);
    }
}

// NEG is 0 - operand: CF is set unless the operand was zero, OF is set only
// for the most-negative operand (0x80 / 0x8000), and AF is the borrow out of
// bit 3. PF/SF/ZF are updated from the result as usual.
template<typename T>
T PerformNEG(I8086 &cpu, T value) {
    const T cached = value;
    value = static_cast<T>(-static_cast<int>(value));

    cpu.Status.UpdateStatusByValue<T>(value, I8086_Status_S | I8086_Status_Z | I8086_Status_P);
    const T signBit = static_cast<T>(1u << ((sizeof(T) * 8) - 1));
    cpu.Status.C = (cached != 0);
    cpu.Status.O = (cached == signBit);
    cpu.Status.A = ((cached ^ value) & 0x10) != 0;
    return value;
}

template<typename T>
T PerformNOT(I8086 &, T value) {
    value = ~value;
    return value;
}

template<typename T>
void I8086_NEG(I8086 &cpu, const ModRegByte &modReg) {
    NOT_NEG::NOT_NEG<T>(cpu, modReg, &PerformNEG);
}

template<typename T>
void I8086_NOT(I8086 &cpu, const ModRegByte &modReg) {
    NOT_NEG::NOT_NEG<T>(cpu, modReg, &PerformNOT);
}

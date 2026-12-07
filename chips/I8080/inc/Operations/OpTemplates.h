#pragma once

#include "I8080.h"

#include "Operations/ADD_Ops.h"
#include "Operations/ADC_Ops.h"
#include "Operations/ANA_Ops.h"
#include "Operations/CM_Ops.h"
#include "Operations/CMP_Ops.h"
#include "Operations/DAA_Ops.h"
#include "Operations/DAD_Ops.h"
#include "Operations/INT_Ops.h"
#include "Operations/IO_Ops.h"
#include "Operations/LDA_Ops.h"
#include "Operations/LHLD_Ops.h"
#include "Operations/NOP_Ops.h"
#include "Operations/ORA_Ops.h"
#include "Operations/PCHL_Ops.h"
#include "Operations/ROT_Ops.h"
#include "Operations/SBB_Ops.h"
#include "Operations/SHLD_Ops.h"
#include "Operations/SPHL_Ops.h"
#include "Operations/STA_Ops.h"
#include "Operations/STC_Ops.h"
#include "Operations/SUB_Ops.h"
#include "Operations/XCHG_Ops.h"
#include "Operations/XTHL_Ops.h"
#include "Operations/XR_Ops.h"

/** Handler signature used by the generated hot opcode table. */
using I8080_OpHandler = void (*)(I8080 &);

/** 8-bit register operand, including M (memory at HL). */
enum class I8080_Reg : BYTE { B, C, D, E, H, L, M, A };

/** 16-bit register pair operand. */
enum class I8080_Pair : BYTE { B, D, H, SP };

/** ALU operation kind shared by register and immediate forms. */
enum class I8080_AluOp : BYTE { Add, Adc, Sub, Sbb, Ana, Xra, Ora, Cmp };

/** Conditional instruction code. */
enum class I8080_Condition : BYTE { NZ, Z, NC, C, PO, PE, P, M };

template <I8080_Reg R>
FORCE_INLINE BYTE &RegisterRef(I8080 &cpu) {
    static_assert(R != I8080_Reg::M, "M has no direct register reference");
    if constexpr (R == I8080_Reg::B)
        return cpu.B;
    else if constexpr (R == I8080_Reg::C)
        return cpu.C;
    else if constexpr (R == I8080_Reg::D)
        return cpu.D;
    else if constexpr (R == I8080_Reg::E)
        return cpu.E;
    else if constexpr (R == I8080_Reg::H)
        return cpu.H;
    else if constexpr (R == I8080_Reg::L)
        return cpu.L;
    else
        return cpu.A;
}

template <I8080_Reg R>
FORCE_INLINE BYTE ReadReg(I8080 &cpu) {
    if constexpr (R == I8080_Reg::M) {
        const WORD address = ReSimFunctionLibrary::DataManipulation::putTwoBytesToLIWord(cpu.H, cpu.L);
        return cpu.ReadByte(address);
    } else {
        return RegisterRef<R>(cpu);
    }
}

template <I8080_Reg R>
FORCE_INLINE void WriteReg(I8080 &cpu, const BYTE value) {
    if constexpr (R == I8080_Reg::M) {
        const WORD address = ReSimFunctionLibrary::DataManipulation::putTwoBytesToLIWord(cpu.H, cpu.L);
        cpu.WriteByte(value, address);
    } else {
        RegisterRef<R>(cpu) = value;
    }
}

template <I8080_Pair P>
FORCE_INLINE WORD &PairRef(I8080 &cpu) {
    if constexpr (P == I8080_Pair::B)
        return cpu.BC;
    else if constexpr (P == I8080_Pair::D)
        return cpu.DE;
    else if constexpr (P == I8080_Pair::H)
        return cpu.HL;
    else
        return cpu.SP;
}

template <I8080_Condition C>
FORCE_INLINE bool EvaluateCondition(const I8080 &cpu) {
    if constexpr (C == I8080_Condition::NZ)
        return !cpu.Status.Z();
    else if constexpr (C == I8080_Condition::Z)
        return cpu.Status.Z();
    else if constexpr (C == I8080_Condition::NC)
        return !cpu.Status.C();
    else if constexpr (C == I8080_Condition::C)
        return cpu.Status.C();
    else if constexpr (C == I8080_Condition::PO)
        return !cpu.Status.P();
    else if constexpr (C == I8080_Condition::PE)
        return cpu.Status.P();
    else if constexpr (C == I8080_Condition::P)
        return !cpu.Status.S();
    else
        return cpu.Status.S();
}

template <I8080_AluOp Op>
FORCE_INLINE void PerformAlu(I8080 &cpu, const BYTE value) {
    if constexpr (Op == I8080_AluOp::Add)
        PerformAdd(cpu, value);
    else if constexpr (Op == I8080_AluOp::Adc)
        PerformAddWithCarry(cpu, value);
    else if constexpr (Op == I8080_AluOp::Sub)
        PerformSUB(cpu, value);
    else if constexpr (Op == I8080_AluOp::Sbb)
        PerformSBB(cpu, value);
    else if constexpr (Op == I8080_AluOp::Ana)
        PerformANA(cpu, value);
    else if constexpr (Op == I8080_AluOp::Xra)
        PerformXRA(cpu, value);
    else if constexpr (Op == I8080_AluOp::Ora)
        PerformORA(cpu, value);
    else
        PerformComparison(cpu, value);
}

template <I8080_Reg D, I8080_Reg S>
inline void OpMOV(I8080 &cpu) {
    const BYTE value = ReadReg<S>(cpu);
    WriteReg<D>(cpu, value);
    if constexpr (D != I8080_Reg::M && S != I8080_Reg::M)
        ++cpu.cycles;
}

template <I8080_AluOp Op, I8080_Reg R>
inline void OpALU(I8080 &cpu) {
    const BYTE value = ReadReg<R>(cpu);
    PerformAlu<Op>(cpu, value);
}

template <I8080_AluOp Op>
inline void OpALUImmediate(I8080 &cpu) {
    const BYTE value = cpu.FetchByte();
    PerformAlu<Op>(cpu, value);
}

template <I8080_Reg R>
inline void OpINR(I8080 &cpu) {
    const BYTE oldValue = ReadReg<R>(cpu);
    const BYTE newValue = static_cast<BYTE>(oldValue + 1);
    WriteReg<R>(cpu, newValue);
    if constexpr (R != I8080_Reg::M)
        ++cpu.cycles;
    cpu.Status.UpdateStatusByValue(newValue, I8080_Status_S | I8080_Status_P | I8080_Status_Z);
    cpu.Status.SetAuxiliaryCarryFlag(oldValue, 0x01);
}

template <I8080_Reg R>
inline void OpDCR(I8080 &cpu) {
    const BYTE oldValue = ReadReg<R>(cpu);
    const BYTE newValue = static_cast<BYTE>(oldValue + 0xFF);
    WriteReg<R>(cpu, newValue);
    if constexpr (R != I8080_Reg::M)
        ++cpu.cycles;
    cpu.Status.UpdateStatusByValue(newValue, I8080_Status_S | I8080_Status_P | I8080_Status_Z);
    cpu.Status.SetAuxiliaryCarryFlag(oldValue, 0xFF);
}

template <I8080_Reg R>
inline void OpMVI(I8080 &cpu) {
    const BYTE value = cpu.FetchByte();
    WriteReg<R>(cpu, value);
}

template <I8080_Pair P>
inline void OpLXI(I8080 &cpu) {
    PairRef<P>(cpu) = cpu.FetchWord();
}

template <I8080_Pair P>
inline void OpINX(I8080 &cpu) {
    ++PairRef<P>(cpu);
    ++cpu.cycles;
}

template <I8080_Pair P>
inline void OpDCX(I8080 &cpu) {
    PairRef<P>(cpu) = static_cast<WORD>(PairRef<P>(cpu) + 0xFFFF);
    ++cpu.cycles;
}

template <I8080_Pair P>
inline void OpDAD(I8080 &cpu) {
    PerformDAD(cpu, PairRef<P>(cpu));
}

template <I8080_Pair P>
inline void OpPUSH(I8080 &cpu) {
    static_assert(P != I8080_Pair::SP, "PUSH SP is not an 8080 instruction");
    if constexpr (P == I8080_Pair::B)
        cpu.PushDataToStack(cpu.B, cpu.C);
    else if constexpr (P == I8080_Pair::D)
        cpu.PushDataToStack(cpu.D, cpu.E);
    else
        cpu.PushDataToStack(cpu.H, cpu.L);
}

inline void OpPUSH_PSW(I8080 &cpu) {
    cpu.PushDataToStack(cpu.A, cpu.Status.Normalized());
}

template <I8080_Pair P>
inline void OpPOP(I8080 &cpu) {
    static_assert(P != I8080_Pair::SP, "POP SP is not an 8080 instruction");
    if constexpr (P == I8080_Pair::B)
        cpu.PopDataFromStack(&cpu.B, &cpu.C);
    else if constexpr (P == I8080_Pair::D)
        cpu.PopDataFromStack(&cpu.D, &cpu.E);
    else
        cpu.PopDataFromStack(&cpu.H, &cpu.L);
}

inline void OpPOP_PSW(I8080 &cpu) {
    BYTE pushedStatus = 0;
    cpu.PopDataFromStack(&cpu.A, &pushedStatus);
    cpu.Status.Value = static_cast<BYTE>(
        (pushedStatus & I8080_Status::DefinedMask) | I8080_Status::FixedBits);
}

inline void OpJMP(I8080 &cpu) {
    const WORD target = cpu.FetchWord();
    cpu.PC = target;
}

template <I8080_Condition C>
inline void OpJump(I8080 &cpu) {
    const WORD target = cpu.FetchWord();
    if (EvaluateCondition<C>(cpu))
        cpu.PC = target;
}

inline void OpCALL(I8080 &cpu) {
    const WORD target = cpu.FetchWord();
    cpu.PushProgramCounterToStack();
    cpu.PC = target;
}

template <I8080_Condition C>
inline void OpCall(I8080 &cpu) {
    const WORD target = cpu.FetchWord();
    if (EvaluateCondition<C>(cpu)) {
        cpu.PushProgramCounterToStack();
        cpu.PC = target;
    } else {
        ++cpu.cycles;  // not-taken conditional CALL: 11 T-states
    }
}

inline void OpRET(I8080 &cpu) {
    cpu.PopProgramCounterFromStack();
}

template <I8080_Condition C>
inline void OpReturn(I8080 &cpu) {
    if (EvaluateCondition<C>(cpu))
        cpu.PopProgramCounterFromStack();
    ++cpu.cycles;
}

template <BYTE Vector>
inline void OpRST(I8080 &cpu) {
    static_assert(Vector <= 7, "RST vector must be 0..7");
    cpu.PushProgramCounterToStack();
    cpu.PC = static_cast<WORD>(Vector << 3);
}

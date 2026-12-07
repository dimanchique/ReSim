#pragma once

#include "I8086.h"
#include "OR_Ops.h"
#include "AND_Ops.h"
#include "SUB_Ops.h"
#include "XOR_Ops.h"
#include "ROR_RCR_SAR_SHR_Ops.h"
#include "SETMO_Ops.h"
#include "ROL_RCL_SAL_SHL_Ops.h"
#include "NOT_NEG_Ops.h"
#include "INC_DEC_Ops.h"
#include "PUSH_POP_Ops.h"
#include "TEST_Ops.h"
#include "CALL_Ops.h"
#include "JMP_Ops.h"
#include "ADC_Ops.h"
#include "SBB_Ops.h"
#include "ADD_Ops.h"
#include "CMP_Ops.h"
#include "INT_Ops.h"

template<typename T>
using GRP_CallbackSignature = void (*)(I8086 &, const ModRegByte &);

// Undefined group slots used to call RESIM_THROW, which let malformed guest
// code escape as an uncaught C++ exception. They are harmless no-ops now: the
// ModRM byte has already been consumed by the caller, so execution continues
// at the following instruction.
template<typename T>
void GRP_InvalidCall(I8086 &, const ModRegByte &) {}

template<typename T>
FORCE_INLINE void I8086_GRP1_Ex_Ix(I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg = ModRegByte(modByte);

    static constexpr GRP_CallbackSignature<T> callMap[] = {
            &I8086_ADD_Ex_Ix<T>,    // 000 -> ADD
            &I8086_OR_Ex_Ix<T>,     // 001 -> OR
            &I8086_ADC_Ex_Ix<T>,    // 010 -> ADC
            &I8086_SBB_Ex_Ix<T>,    // 011 -> SBB
            &I8086_AND_Ex_Ix<T>,    // 100 -> AND
            &I8086_SUB_Ex_Ix<T>,    // 101 -> SUB
            &I8086_XOR_Ex_Ix<T>,    // 110 -> XOR
            &I8086_CMP_Ex_Ix<T>     // 111 -> CMP (flags only)
    };

    callMap[modReg.reg](cpu, modReg);
}

void I8086_GRP1_Eb_Ib(BYTE, I8086 &cpu) {
    I8086_GRP1_Ex_Ix<BYTE>(cpu);
}

void I8086_GRP1_Ev_Iv(BYTE, I8086 &cpu) {
    I8086_GRP1_Ex_Ix<WORD>(cpu);
}

// 0x83 is the word form with an 8-bit immediate: the immediate must be
// sign-extended to 16 bits before the operation, so it cannot reuse
// I8086_GRP1_Ex_Ix<WORD>() (which fetches a full word immediate).
using GRP1_IbCallback = void (*)(I8086 &, InstructionResult<WORD> &);

inline void GRP1_Ev_Ib_Apply(I8086 &cpu, const ModRegByte &modReg,
                                   const GRP1_IbCallback callback, const bool storeResult) {
    const InstructionData<WORD> data = cpu.GetInstructionDataNoFetch<WORD>(
            OperandSize::WORD, InstructionDirection::MemReg_Imm, modReg);
    const SWORD signExtendedImm = static_cast<SWORD>(static_cast<SBYTE>(cpu.Fetch<BYTE>()));

    InstructionResult<WORD> result{};
    result.leftOp.before = data.leftOp.get(cpu);
    result.rightOp.before = static_cast<WORD>(signExtendedImm);
    callback(cpu, result);
    if (storeResult)
        data.leftOp.set(cpu, result.leftOp.after);
}

inline void GRP1_ADD_Ev_Ib(I8086 &cpu, const ModRegByte &modReg) {
    GRP1_Ev_Ib_Apply(cpu, modReg, &PerformADD<WORD>, true);
}
inline void GRP1_OR_Ev_Ib(I8086 &cpu, const ModRegByte &modReg) {
    GRP1_Ev_Ib_Apply(cpu, modReg, &PerformOR<WORD>, true);
}
inline void GRP1_ADC_Ev_Ib(I8086 &cpu, const ModRegByte &modReg) {
    GRP1_Ev_Ib_Apply(cpu, modReg, &PerformADC<WORD>, true);
}
inline void GRP1_SBB_Ev_Ib(I8086 &cpu, const ModRegByte &modReg) {
    GRP1_Ev_Ib_Apply(cpu, modReg, &PerformSBB<WORD>, true);
}
inline void GRP1_AND_Ev_Ib(I8086 &cpu, const ModRegByte &modReg) {
    GRP1_Ev_Ib_Apply(cpu, modReg, &PerformAND<WORD>, true);
}
inline void GRP1_SUB_Ev_Ib(I8086 &cpu, const ModRegByte &modReg) {
    GRP1_Ev_Ib_Apply(cpu, modReg, &PerformSUB<WORD>, true);
}
inline void GRP1_XOR_Ev_Ib(I8086 &cpu, const ModRegByte &modReg) {
    GRP1_Ev_Ib_Apply(cpu, modReg, &PerformXOR<WORD>, true);
}
inline void GRP1_CMP_Ev_Ib(I8086 &cpu, const ModRegByte &modReg) {
    GRP1_Ev_Ib_Apply(cpu, modReg, &PerformCMP<WORD>, false);
}

FORCE_INLINE void I8086_GRP1_Ex_Ib(I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg = ModRegByte(modByte);

    static constexpr GRP_CallbackSignature<WORD> callMap[] = {
            &GRP1_ADD_Ev_Ib,    // 000 -> ADD
            &GRP1_OR_Ev_Ib,     // 001 -> OR
            &GRP1_ADC_Ev_Ib,    // 010 -> ADC
            &GRP1_SBB_Ev_Ib,    // 011 -> SBB
            &GRP1_AND_Ev_Ib,    // 100 -> AND
            &GRP1_SUB_Ev_Ib,    // 101 -> SUB
            &GRP1_XOR_Ev_Ib,    // 110 -> XOR
            &GRP1_CMP_Ev_Ib     // 111 -> CMP (flags only)
    };

    callMap[modReg.reg](cpu, modReg);
}

void I8086_GRP1_Ev_Ib(BYTE, I8086 &cpu) {
    I8086_GRP1_Ex_Ib(cpu);
}

template<typename T>
FORCE_INLINE void I8086_GRP2_Ex_1(I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg = ModRegByte(modByte);

    static constexpr GRP_CallbackSignature<T> callMap[] = {
            &ROL_ByOne<T>,          // 000 -> ROL
            &ROR_ByOne<T>,          // 001 -> ROR
            &RCL_ByOne<T>,          // 010 -> RCL
            &RCR_ByOne<T>,          // 011 -> RCR
            &SAL_SHL_ByOne<T>,      // 100 -> SAL/SHL
            &SHR_ByOne<T>,          // 101 -> SHR
            &SETMO<T>,              // 110 -> SETMO (undocumented)
            &SAR_ByOne<T>           // 111 -> SAR
    };

    callMap[modReg.reg](cpu, modReg);
}

void I8086_GRP2_Eb_1(BYTE, I8086 &cpu) {
    I8086_GRP2_Ex_1<BYTE>(cpu);
}

void I8086_GRP2_Ev_1(BYTE, I8086 &cpu) {
    I8086_GRP2_Ex_1<WORD>(cpu);
}

template<typename T>
FORCE_INLINE void I8086_GRP2_Ex_CL(I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg = ModRegByte(modByte);

    static constexpr GRP_CallbackSignature<T> callMap[] = {
            &ROL_ByCL<T>,           // 000 -> ROL
            &ROR_ByCL<T>,           // 001 -> ROR
            &RCL_ByCL<T>,           // 010 -> RCL
            &RCR_ByCL<T>,           // 011 -> RCR
            &SAL_SHL_ByCL<T>,       // 100 -> SAL/SHL
            &SHR_ByCL<T>,           // 101 -> SHR
            &SETMO_ByCL<T>,         // 110 -> SETMO (undocumented, CL count)
            &SAR_ByCL<T>            // 111 -> SAR
    };

    callMap[modReg.reg](cpu, modReg);
}

void I8086_GRP2_Eb_CL(BYTE, I8086 &cpu) {
    I8086_GRP2_Ex_CL<BYTE>(cpu);
}

void I8086_GRP2_Ev_CL(BYTE, I8086 &cpu) {
    I8086_GRP2_Ex_CL<WORD>(cpu);
}

// -----------------------------------------------------------------------------
// GRP3 /4-/7: MUL, IMUL, DIV, IDIV (byte F6 and word F7 forms)
// -----------------------------------------------------------------------------
// On the 8086, AF/SF/ZF/PF are undefined after all four instructions, and
// CF/OF are undefined after DIV/IDIV. For reproducibility this implementation
// clears all six flags first, then sets CF/OF for MUL/IMUL as documented:
//   MUL  -> CF=OF=1 if the high half of the double-width product is non-zero.
//   IMUL -> CF=OF=1 if the high half is not the sign extension of the low half.
// Divide errors (divide by zero, or a quotient too large for the destination)
// are routed through the real INT 0 vector instead of an uncaught C++ exception.
template<typename T>
FORCE_INLINE void GRP_ClearArithmeticFlags(I8086 &cpu) {
    cpu.Status.C = 0;
    cpu.Status.O = 0;
    cpu.Status.A = 0;
    cpu.Status.S = 0;
    cpu.Status.Z = 0;
    cpu.Status.P = 0;
}

FORCE_INLINE void GRP_SetMultiplyOverflow(I8086 &cpu, const bool overflow) {
    cpu.Status.C = overflow;
    cpu.Status.O = overflow;
}

// Sign extension helpers avoid relying on unsigned -> signed conversions of
// values that do not fit in the signed type.
FORCE_INLINE int64_t GRP_SignedByte(const BYTE value) {
    return (value & 0x80u) ? static_cast<int64_t>(value) - 0x100 : static_cast<int64_t>(value);
}

FORCE_INLINE int64_t GRP_SignedWord(const WORD value) {
    return (value & 0x8000u) ? static_cast<int64_t>(value) - 0x10000 : static_cast<int64_t>(value);
}

// DX:AX interpreted as a signed 32-bit dividend.
FORCE_INLINE int64_t GRP_SignedWordPair(const WORD high, const WORD low) {
    int64_t value = (static_cast<int64_t>(high) << 16) | static_cast<int64_t>(low);
    if (high & 0x8000u)
        value -= (int64_t{1} << 32);
    return value;
}

template<typename T>
inline void GRP_MUL(I8086 &cpu, const ModRegByte &modReg) {
    const OperandSize opSize = std::is_same_v<T, BYTE> ? OperandSize::BYTE : OperandSize::WORD;
    const InstructionData<T> data = cpu.GetInstructionDataNoFetch<T>(opSize, InstructionDirection::MemReg_Imm, modReg);
    const T operand = data.leftOp.get(cpu);

    GRP_ClearArithmeticFlags<T>(cpu);

    if constexpr (std::is_same_v<T, BYTE>) {
        const WORD product = static_cast<WORD>(static_cast<DWORD>(cpu.AL) * static_cast<DWORD>(operand));
        cpu.AX = product;
        GRP_SetMultiplyOverflow(cpu, cpu.AH != 0);
    } else {
        const DWORD product = static_cast<DWORD>(cpu.AX) * static_cast<DWORD>(operand);
        cpu.AX = static_cast<WORD>(product & 0xFFFFu);
        cpu.DX = static_cast<WORD>((product >> 16) & 0xFFFFu);
        GRP_SetMultiplyOverflow(cpu, cpu.DX != 0);
    }
}

template<typename T>
inline void GRP_IMUL(I8086 &cpu, const ModRegByte &modReg) {
    const OperandSize opSize = std::is_same_v<T, BYTE> ? OperandSize::BYTE : OperandSize::WORD;
    const InstructionData<T> data = cpu.GetInstructionDataNoFetch<T>(opSize, InstructionDirection::MemReg_Imm, modReg);
    const T operand = data.leftOp.get(cpu);

    GRP_ClearArithmeticFlags<T>(cpu);

    if constexpr (std::is_same_v<T, BYTE>) {
        int64_t product = GRP_SignedByte(cpu.AL) * GRP_SignedByte(operand);
        // A REP/REPNE prefix before IMUL negates the product on the 8086.
        if (cpu.repeatPrefix != 0)
            product = -product;
        const WORD bits = static_cast<WORD>(static_cast<U32>(product) & 0xFFFFu);
        cpu.AX = bits;
        const BYTE expectedHigh = (cpu.AL & 0x80u) ? 0xFFu : 0x00u;
        GRP_SetMultiplyOverflow(cpu, cpu.AH != expectedHigh);
    } else {
        int64_t product = GRP_SignedWord(cpu.AX) * GRP_SignedWord(operand);
        // A REP/REPNE prefix before IMUL negates the product on the 8086.
        if (cpu.repeatPrefix != 0)
            product = -product;
        const U32 bits = static_cast<U32>(product);
        cpu.AX = static_cast<WORD>(bits & 0xFFFFu);
        cpu.DX = static_cast<WORD>((bits >> 16) & 0xFFFFu);
        const WORD expectedHigh = (cpu.AX & 0x8000u) ? 0xFFFFu : 0x0000u;
        GRP_SetMultiplyOverflow(cpu, cpu.DX != expectedHigh);
    }
}

template<typename T>
inline void GRP_DIV(I8086 &cpu, const ModRegByte &modReg) {
    const OperandSize opSize = std::is_same_v<T, BYTE> ? OperandSize::BYTE : OperandSize::WORD;
    const InstructionData<T> data = cpu.GetInstructionDataNoFetch<T>(opSize, InstructionDirection::MemReg_Imm, modReg);
    const T operand = data.leftOp.get(cpu);

    GRP_ClearArithmeticFlags<T>(cpu);

    if constexpr (std::is_same_v<T, BYTE>) {
        if (operand == 0) {
            I8086_Interrupt(cpu, 0);  // divide error -> INT 0
            return;
        }
        const WORD dividend = cpu.AX;
        const DWORD divisor = static_cast<DWORD>(operand);
        const DWORD quotient = static_cast<DWORD>(dividend) / divisor;
        if (quotient > 0xFFu) {
            I8086_Interrupt(cpu, 0);
            return;
        }
        cpu.AL = static_cast<BYTE>(quotient);
        cpu.AH = static_cast<BYTE>(static_cast<DWORD>(dividend) % divisor);
    } else {
        if (operand == 0) {
            I8086_Interrupt(cpu, 0);
            return;
        }
        const DWORD dividend = (static_cast<DWORD>(cpu.DX) << 16) | static_cast<DWORD>(cpu.AX);
        const DWORD divisor = static_cast<DWORD>(operand);
        const DWORD quotient = dividend / divisor;
        if (quotient > 0xFFFFu) {
            I8086_Interrupt(cpu, 0);
            return;
        }
        cpu.AX = static_cast<WORD>(quotient);
        cpu.DX = static_cast<WORD>(dividend % divisor);
    }
}

template<typename T>
inline void GRP_IDIV(I8086 &cpu, const ModRegByte &modReg) {
    const OperandSize opSize = std::is_same_v<T, BYTE> ? OperandSize::BYTE : OperandSize::WORD;
    const InstructionData<T> data = cpu.GetInstructionDataNoFetch<T>(opSize, InstructionDirection::MemReg_Imm, modReg);
    const T operand = data.leftOp.get(cpu);

    GRP_ClearArithmeticFlags<T>(cpu);

    if constexpr (std::is_same_v<T, BYTE>) {
        const int64_t divisor = GRP_SignedByte(operand);
        if (divisor == 0) {
            I8086_Interrupt(cpu, 0);  // divide error -> INT 0
            return;
        }
        const int64_t dividend = GRP_SignedWord(cpu.AX);
        int64_t quotient = dividend / divisor;  // truncated toward zero
        // A REP/REPNE prefix before IDIV negates the quotient (the remainder
        // keeps the dividend's sign). This is an 8086 microcode quirk.
        if (cpu.repeatPrefix != 0)
            quotient = -quotient;
        if (quotient <= -128 || quotient > 127) {
            I8086_Interrupt(cpu, 0);
            return;
        }
        cpu.AL = static_cast<BYTE>(static_cast<U32>(quotient) & 0xFFu);
        cpu.AH = static_cast<BYTE>(static_cast<U32>(dividend % divisor) & 0xFFu);
    } else {
        const int64_t divisor = GRP_SignedWord(operand);
        if (divisor == 0) {
            I8086_Interrupt(cpu, 0);
            return;
        }
        const int64_t dividend = GRP_SignedWordPair(cpu.DX, cpu.AX);
        int64_t quotient = dividend / divisor;
        // A REP/REPNE prefix before IDIV negates the quotient on the 8086.
        if (cpu.repeatPrefix != 0)
            quotient = -quotient;
        if (quotient <= -32768 || quotient > 32767) {
            I8086_Interrupt(cpu, 0);
            return;
        }
        cpu.AX = static_cast<WORD>(static_cast<U32>(quotient) & 0xFFFFu);
        cpu.DX = static_cast<WORD>(static_cast<U32>(dividend % divisor) & 0xFFFFu);
    }
}

template<typename T>
FORCE_INLINE void I8086_GRP3x_Ex(I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg = ModRegByte(modByte);

    static constexpr GRP_CallbackSignature<T> callMap[] = {
            &I8086_TEST_Ex_Ix<T>,   // 000 -> TEST
            &I8086_TEST_Ex_Ix<T>,   // 001 -> TEST (8086 alias of /0)
            &I8086_NOT<T>,          // 010 -> NOT
            &I8086_NEG<T>,          // 011 -> NEG
            &GRP_MUL<T>,            // 100 -> MUL
            &GRP_IMUL<T>,           // 101 -> IMUL
            &GRP_DIV<T>,            // 110 -> DIV
            &GRP_IDIV<T>            // 111 -> IDIV
    };

    callMap[modReg.reg](cpu, modReg);
}

void I8086_GRP3a_Eb(BYTE, I8086 &cpu) {
    I8086_GRP3x_Ex<BYTE>(cpu);
}

void I8086_GRP3b_Ev(BYTE, I8086 &cpu) {
    I8086_GRP3x_Ex<WORD>(cpu);
}

FORCE_INLINE void I8086_GRP4_Eb(I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg = ModRegByte(modByte);

    static constexpr GRP_CallbackSignature<BYTE> callMap[] = {
            &INC_GRP4_Eb,               // 000 -> INC
            &DEC_GRP4_Eb,               // 001 -> DEC
            &GRP_InvalidCall<BYTE>,     // 010 -> INVALID
            &GRP_InvalidCall<BYTE>,     // 011 -> INVALID
            &GRP_InvalidCall<BYTE>,     // 100 -> INVALID
            &GRP_InvalidCall<BYTE>,     // 101 -> INVALID
            &GRP_InvalidCall<BYTE>,     // 110 -> INVALID
            &GRP_InvalidCall<BYTE>,     // 111 -> INVALID
    };

    callMap[modReg.reg](cpu, modReg);
}

void I8086_GRP4_Eb(BYTE, I8086 &cpu) {
    I8086_GRP4_Eb(cpu);
}

FORCE_INLINE void I8086_GRP5_Ev(I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg = ModRegByte(modByte);

    static constexpr GRP_CallbackSignature<WORD> callMap[] = {
            &INC_GRP5_Ev,               // 000 -> INC
            &DEC_GRP5_Ev,               // 001 -> DEC
            &CALL_GRP5,                 // 010 -> CALL
            &CALL_GRP5_MP,              // 011 -> CALL Mp
            &JMP_GRP5,                  // 100 -> JMP
            &JMP_GRP5_MP,               // 101 -> JMP Mp
            &PUSH_Ev,                   // 110 -> PUSH
            &PUSH_Ev,                   // 111 -> PUSH (8086 alias of /6)
    };

    callMap[modReg.reg](cpu, modReg);
}

void I8086_GRP5_Ev(BYTE, I8086 &cpu) {
    I8086_GRP5_Ev(cpu);
}

#pragma once

#include "MOS6502.h"

/** Handler signature used by the generated hot opcode table. */
using MOS6502_OpHandler = void (*)(MOS6502 &);

#include "Operations/ADC_Ops.h"
#include "Operations/AND_Ops.h"
#include "Operations/ASL_Ops.h"
#include "Operations/BIT_Ops.h"
#include "Operations/B_Ops.h"
#include "Operations/CL_Ops.h"
#include "Operations/CM_Ops.h"
#include "Operations/DEC_Ops.h"
#include "Operations/EOR_Ops.h"
#include "Operations/INC_Ops.h"
#include "Operations/JMP_JSR_RTS_RTI_Ops.h"
#include "Operations/LD_Ops.h"
#include "Operations/LSR_Ops.h"
#include "Operations/NOP_Ops.h"
#include "Operations/ORA_Ops.h"
#include "Operations/P_Ops.h"
#include "Operations/ROL_Ops.h"
#include "Operations/ROR_Ops.h"
#include "Operations/SBC_Ops.h"
#include "Operations/SE_Ops.h"
#include "Operations/ST_Ops.h"
#include "Operations/T_Ops.h"

/**
 * @brief Per-mode handlers for the generated dispatch table.
 *
 * Each specialization passes a compile-time addressing mode to the generic
 * operation body. This is equivalent to the hand-written wrappers it replaces,
 * but the wrapper source is a single template instead of one function per
 * opcode. Address-taken specializations are emitted once, just like wrappers.
 */
template<MOS6502_AddressingMode Mode>
inline void OpADC(MOS6502 &cpu) { PerformADC(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpAND(MOS6502 &cpu) { PerformAND(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpBIT(MOS6502 &cpu) { PerformBIT(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpCMP(MOS6502 &cpu) { PerformCMP(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpCPX(MOS6502 &cpu) { PerformCPX(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpCPY(MOS6502 &cpu) { PerformCPY(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpEOR(MOS6502 &cpu) { PerformEOR(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpLDA(MOS6502 &cpu) { PerformLDA(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpLDX(MOS6502 &cpu) { PerformLDX(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpLDY(MOS6502 &cpu) { PerformLDY(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpORA(MOS6502 &cpu) { PerformORA(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpSBC(MOS6502 &cpu) { PerformSBC(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpSTA(MOS6502 &cpu) {
    constexpr bool checkPageCross =
            Mode != MOS6502_AddressingMode::Absolute_X &&
            Mode != MOS6502_AddressingMode::Absolute_Y &&
            Mode != MOS6502_AddressingMode::Indirect_Y;
    PerformSTA(cpu, Mode, checkPageCross);
    if constexpr (Mode == MOS6502_AddressingMode::Indirect_Y)
        ++cpu.cycles;  // STA (Indirect),Y is always 6 cycles
}

template<MOS6502_AddressingMode Mode>
inline void OpSTX(MOS6502 &cpu) { PerformSTX(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpSTY(MOS6502 &cpu) { PerformSTY(cpu, Mode); }

template<MOS6502_AddressingMode Mode>
inline void OpASL(MOS6502 &cpu) {
    if constexpr (Mode == MOS6502_AddressingMode::Accumulator) {
        PerformASL_ACC(cpu);
    } else {
        PerformASL(cpu, Mode, Mode != MOS6502_AddressingMode::Absolute_X);
    }
}

template<MOS6502_AddressingMode Mode>
inline void OpLSR(MOS6502 &cpu) {
    if constexpr (Mode == MOS6502_AddressingMode::Accumulator) {
        PerformLSR_ACC(cpu);
    } else {
        PerformLSR(cpu, Mode, Mode != MOS6502_AddressingMode::Absolute_X);
    }
}

template<MOS6502_AddressingMode Mode>
inline void OpROL(MOS6502 &cpu) {
    if constexpr (Mode == MOS6502_AddressingMode::Accumulator) {
        PerformROL_ACC(cpu);
    } else {
        PerformROL(cpu, Mode, Mode != MOS6502_AddressingMode::Absolute_X);
    }
}

template<MOS6502_AddressingMode Mode>
inline void OpROR(MOS6502 &cpu) {
    if constexpr (Mode == MOS6502_AddressingMode::Accumulator) {
        PerformROR_ACC(cpu);
    } else {
        PerformROR(cpu, Mode, Mode != MOS6502_AddressingMode::Absolute_X);
    }
}

template<MOS6502_AddressingMode Mode>
inline void OpINC(MOS6502 &cpu) {
    PerformINC(cpu, Mode, Mode != MOS6502_AddressingMode::Absolute_X);
}

template<MOS6502_AddressingMode Mode>
inline void OpDEC(MOS6502 &cpu) {
    PerformDEC(cpu, Mode, Mode != MOS6502_AddressingMode::Absolute_X);
}

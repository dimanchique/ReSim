#pragma once

#include "I8086.h"

// Observability counter: incremented once per executed 8087 escape opcode.
// It lives on the CPU instance; there is no 8087 state to emulate.

// No 8087 is present. An ESC consumes exactly the bytes its ModRM describes
// (the ModRM byte itself, then any direct address word or displacement) and
// does nothing else. GetInstructionDataNoFetch with MemReg_Imm performs just
// that address decode without reading or writing the addressed memory.
static FORCE_INLINE void I8086_ESC(I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg(modByte);
    cpu.GetInstructionDataNoFetch<WORD>(OperandSize::WORD,
                                        InstructionDirection::MemReg_Imm,
                                        modReg);
    ++cpu.escCount;
}

// static (not extern) so tests can include this header just to observe the
// counter without clashing with the dispatch table's translation unit.
static void I8086_ESC_D8(BYTE, I8086 &cpu) { I8086_ESC(cpu); }
static void I8086_ESC_D9(BYTE, I8086 &cpu) { I8086_ESC(cpu); }
static void I8086_ESC_DA(BYTE, I8086 &cpu) { I8086_ESC(cpu); }
static void I8086_ESC_DB(BYTE, I8086 &cpu) { I8086_ESC(cpu); }
static void I8086_ESC_DC(BYTE, I8086 &cpu) { I8086_ESC(cpu); }
static void I8086_ESC_DD(BYTE, I8086 &cpu) { I8086_ESC(cpu); }
static void I8086_ESC_DE(BYTE, I8086 &cpu) { I8086_ESC(cpu); }
static void I8086_ESC_DF(BYTE, I8086 &cpu) { I8086_ESC(cpu); }

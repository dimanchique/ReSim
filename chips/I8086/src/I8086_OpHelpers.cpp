#include <iterator>
#include "I8086.h"
#include "I8086_OpCodes_Main.h"
#include "Operations/ADD_Ops.h"
#include "Operations/SBB_Ops.h"
#include "Operations/CMP_Ops.h"
#include "Operations/SUB_Ops.h"
#include "Operations/NOP_Ops.h"
#include "Operations/GRP_Ops.h"
#include "Operations/CALL_Ops.h"
#include "Operations/OR_Ops.h"
#include "Operations/AND_Ops.h"
#include "Operations/XCHG_Ops.h"
#include "Operations/ST_CL_Ops.h"
#include "Operations/LAHF_SAHF_Ops.h"
#include "Operations/CBW_CWD_Ops.h"
#include "Operations/PUSH_POP_Ops.h"
#include "Operations/MOV_Ops.h"
#include "Operations/MOV_Imm_Ops.h"
#include "Operations/MOV_Direct_Ops.h"
#include "Operations/LOAD_Ops.h"
#include "Operations/XLAT_Ops.h"
#include "Operations/JMP_Ops.h"
#include "Operations/LOOP_Ops.h"
#include "Operations/TEST_Ops.h"
#include "Operations/DAA_DAS_Ops.h"
#include "Operations/AA_Ops.h"
#include "Operations/MISC_Ops.h"
#include "Operations/RET_Ops.h"
#include "Operations/INT_Ops.h"
#include "Operations/STRING_Ops.h"
#include "Operations/PORT_Ops.h"
#include "Operations/ESC_Ops.h"

static void I8086_INVALID_OP(BYTE, I8086&) {}

using OpSignature = void (*)(BYTE, I8086&);

/** Instructions lookup table */
constexpr static OpSignature Ops[] =
        {
#ifndef ADD_CALL
#define ADD_CALL(call) I8086_##call
#include "I8086_OpCodesList_Main.h"
#undef ADD_CALL
#endif
        };

static_assert(std::size(Ops) == 256, "opcode table must cover the whole 8-bit space");

StepResult DecodeInstruction(const BYTE opcode, I8086 &cpu) {
    if (opcode == I8086_STOP_OPCODE) {
        // HLT is a deliberate stop, not an invalid opcode.
        cpu.Stop();
        return StepResult::Stopped;
    }

    const OpSignature instruction = Ops[opcode];
    if (instruction == I8086_INVALID_OP) {
        // Invalid opcodes stop the run loop as well, but are reported
        // separately so a host can log/diagnose them.
        cpu.Stop();
        return StepResult::InvalidOpcode;
    }

    instruction(opcode, cpu);
    return StepResult::Ok;
}

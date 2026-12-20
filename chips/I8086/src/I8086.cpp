#include "I8086.h"
#include "I8086_Condition.h"
#include "I8086_Cycles.h"
#include "I8086_OpCodes_Main.h"
#include "Operations/INT_Ops.h"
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
#include "Operations/STRING_Ops.h"
#include "Operations/PORT_Ops.h"
#include "Operations/ESC_Ops.h"
#include "I8086_OpCodesList_Main.h"

namespace {

StepResult DecodeInstruction(const BYTE opcode, I8086 &cpu) {
    const I8086_OpSignature instruction = I8086_OpCodesList_Main[opcode];
    if (instruction == nullptr) {
        // Invalid opcodes stop the run loop as well, but are reported
        // separately so a host can log/diagnose them.
        return StepResult::InvalidOpcode;
    }

    instruction(opcode, cpu);
    return StepResult::Ok;
}

}  // namespace

void I8086::Reset() noexcept {
    PC = 0x0000;
    CS = 0xFFFF;
    DS = 0x0000;
    SS = 0x0000;
    ES = 0x0000;
    Status.Value = 0;

    // A previous Stop() must not leak into the next Run() after Reset().
    stop_requested = false;
    halted = false;

    ResetTrapRecord();
    escCount = 0;
    ClearInterruptRequests();
    pendingTrap = false;
    inhibitAllSources = false;
    inhibitIntr = false;
    currentSegment = I8086_SegmentRegister::DS;
    segmentOverrideActive = false;

    // Accumulator and general-purpose registers are not defined after reset and may contain arbitrary values.
    cycles = 0;
}

namespace {

// Approximate 8086 interrupt response (interrupt acknowledge bus cycles plus
// the flag/CS/IP pushes). Kept deterministic; instruction-level tests compare
// final state, not per-cycle timing of externally requested interrupts.
constexpr U32 InterruptResponseCycles = 61;

// String opcodes are the only ones that can be repeated by F2/F3. They carry
// no ModRM/immediate bytes, so a REP iteration can re-dispatch the same opcode
// without fetching it again.
bool IsStringOpcode(const BYTE opCode) {
    switch (opCode) {
        case I8086_OpCodes_Main::MOVSB:
        case I8086_OpCodes_Main::MOVSW:
        case I8086_OpCodes_Main::CMPSB:
        case I8086_OpCodes_Main::CMPSW:
        case I8086_OpCodes_Main::STOSB:
        case I8086_OpCodes_Main::STOSW:
        case I8086_OpCodes_Main::LODSB:
        case I8086_OpCodes_Main::LODSW:
        case I8086_OpCodes_Main::SCASB:
        case I8086_OpCodes_Main::SCASW:
            return true;
        default:
            return false;
    }
}

// POP sreg and MOV sreg delay NMI, INTR and trap by one instruction on the
// Intel P80C86A-2. (PUSH sreg is only inhibited on the Harris variant.)
bool IsInterruptInhibitingOpcode(const BYTE opCode) {
    switch (opCode) {
        case I8086_OpCodes_Main::POP_ES:
        case I8086_OpCodes_Main::POP_CS:
        case I8086_OpCodes_Main::POP_SS:
        case I8086_OpCodes_Main::POP_DS:
        case I8086_OpCodes_Main::MOV_Sw_Ew:
            return true;
        default:
            return false;
    }
}

// Only CMPS/SCAS update ZF, so only those two families honour the REPZ/REPNZ
// condition. MOVS/STOS/LODS repeat purely on CX.
bool IsConditionalStringOpcode(const BYTE opCode) {
    return opCode == I8086_OpCodes_Main::CMPSB ||
           opCode == I8086_OpCodes_Main::CMPSW ||
           opCode == I8086_OpCodes_Main::SCASB ||
           opCode == I8086_OpCodes_Main::SCASW;
}

// Extra cycles beyond the (not-taken) base for control transfers. Must run
// before DecodeInstruction() because LOOP decrements CX and Jcc/LOOP read
// flags that later instructions in this step could change.
U32 BranchExtra(const BYTE opCode, const I8086 &cpu) {
    using namespace I8086Cycles;
    if (opCode >= JO_Jb && opCode <= JG_Jb)
        return I8086_ConditionHolds(static_cast<I8086_OpCodes_Main>(opCode), cpu.Status)
               ? JccTakenExtra : 0;

    // PerformLoop() jumps when the decremented CX is non-zero and its
    // condition holds; CX==1 is therefore the only non-taken case (besides a
    // false condition). This matches the documented 17/5, 18/6 and 19/5 rows.
    const bool cxRemains = cpu.CX != 1;
    switch (opCode) {
        case LOOPNZ_Jb: return (cxRemains && cpu.Status.Z() == 0) ? LoopnzTakenExtra : 0;
        case LOOPZ_Jb:  return (cxRemains && cpu.Status.Z() != 0) ? LoopzTakenExtra  : 0;
        case LOOP_Jb:   return cxRemains ? LoopTakenExtra : 0;
        case JCXZ_Jb:   return (cpu.CX == 0) ? JcxzTakenExtra : 0;
        default:   return 0;
    }
}

// Group opcodes use the ModRM.reg extension to select the real instruction;
// their 8086 timings differ per extension (see I8086_Cycles.h / CSV).
U32 GroupBase(const BYTE opCode, const BYTE extension, const bool memoryForm) {
    using namespace I8086Cycles;
    switch (opCode) {
        case 0xF6: return memoryForm ? Group3Mem[0][extension] : Group3Reg[0][extension];
        case 0xF7: return memoryForm ? Group3Mem[1][extension] : Group3Reg[1][extension];
        case 0xFE: return memoryForm ? Group4Mem[extension] : Group4Reg[extension];
        case 0xFF: return memoryForm ? Group5Mem[extension] : Group5Reg[extension];
        default:   return memoryForm ? BaseMem[opCode] : Base[opCode];
    }
}

}  // namespace

StepResult I8086::Step() {
    // Without a memory bus there is nothing to fetch. Report the same Trap
    // result as the other cores instead of dereferencing a null pointer.
    if (bus == nullptr)
        return StepResult::Trap;

    // While halted the CPU does not fetch or charge cycles. NMI wakes it
    // unconditionally, INTR only when IF is set, and a pending trap also
    // wakes it; otherwise the host gets Halted and can advance time until a
    // device asserts a line.
    if (halted) {
        if (nmiPending) {
            nmiPending = false;
            I8086_Interrupt(*this, 2);
            halted = false;
            AddCycles(InterruptResponseCycles);
            return StepResult::Ok;
        }
        if (intrPending && Status.I()) {
            intrPending = false;
            I8086_Interrupt(*this, intrVector);
            halted = false;
            AddCycles(InterruptResponseCycles);
            return StepResult::Ok;
        }
        if (pendingTrap) {
            pendingTrap = false;
            I8086_Interrupt(*this, 1);
            halted = false;
            AddCycles(InterruptResponseCycles);
            return StepResult::Ok;
        }
        return StepResult::Halted;
    }

    const WORD instructionPC = PC;

    // Reset segment to default (DS) before each instruction fetch.
    // Segment override prefixes (ES/CS/SS/DS at 0x26/0x2E/0x36/0x3E)
    // will change this for the following instruction only.
    currentSegment = I8086_SegmentRegister::DS;
    segmentOverrideActive = false;
    repeatPrefix = 0;
    modRMReady = false;

    // ---- instruction prefixes ------------------------------------------------
    // Each prefix costs 2 clocks (Intel 8086 Family User's Manual, Table 2-21).
    // Table 97 excludes prefix bytes, so those clocks are added here. The cost
    // is accumulated and charged only once the instruction actually executes;
    // an interrupt taken before dispatch does not pay for fetched prefixes.
    U32 prefixCycles = 0;
    BYTE opCode;
    do {
        opCode = Fetch<BYTE>();
        // segment override opCodes has pattern 001xx110
        // so we're using value 11100111 as a filter mask for fast search
        // if opCode & 11100111 equals I8086_OpCodes_Main::ES (which is 00100110)
        // then we detect segment override opCode
        if (((opCode & 0b11100111) == I8086_OpCodes_Main::ES)) {
            PerformSegmentOverriding(opCode);
            prefixCycles += I8086Cycles::PrefixCycles;
        }
        else if (opCode == I8086_OpCodes_Main::LOCK) {
            prefixCycles += I8086Cycles::PrefixCycles;  // harmless prefix: no bus-locking model
        }
        else if (opCode == I8086_OpCodes_Main::REPNZ ||
                 opCode == I8086_OpCodes_Main::REPZ) {
            repeatPrefix = opCode;
            prefixCycles += I8086Cycles::PrefixCycles;
        }
        else break;
    } while (true);

    // 8086 opcode aliases. The CPU decodes 0x60-0x6F as the conditional jumps
    // 0x70-0x7F, 0x82 as the 0x80 group-1 byte form, and C0/C1/C8/C9 as the
    // near/far RETURN forms at C2/C3/CA/CB. Later x86 models use these
    // encodings for other instructions (or trap), but the 8086 executes them.
    if (opCode >= 0x60 && opCode <= 0x6F)
        opCode = static_cast<BYTE>(opCode + 0x10);
    else if (opCode == 0x82)
        opCode = I8086_OpCodes_Main::GRP1_Eb_Ib;
    else if (opCode == 0xC0)
        opCode = I8086_OpCodes_Main::RET_Iw;
    else if (opCode == 0xC1)
        opCode = I8086_OpCodes_Main::RET;
    else if (opCode == 0xC8)
        opCode = I8086_OpCodes_Main::RETF_Iw;
    else if (opCode == 0xC9)
        opCode = I8086_OpCodes_Main::RETF;

    // ---- first-clock interrupt/trap sampling --------------------------------
    // The 8086 samples NMI, INTR and TF at instruction retirement (first
    // clock). NMI has priority, then INTR when IF=1, then the pending trap.
    // POP sreg / MOV sreg delay all three sources by one instruction; STI and
    // POPF delay INTR by one instruction when IF changes 0 -> 1.
    const bool sampledTF = Status.T();
    const bool sampledIF = Status.I();
    const bool inhibitAll = inhibitAllSources;
    const bool inhibitIntrNow = inhibitIntr;
    // An inhibiting opcode only suppresses sources sampled at its own
    // retirement (handled in finishInterruptState). A source that is already
    // pending at its first clock must still be serviced first.
    const bool deferInterrupts = inhibitAll;

    if (!deferInterrupts) {
        if (nmiPending) {
            nmiPending = false;
            PC = instructionPC;
            // TF was sampled before the interrupt; it remains pending and is
            // serviced at the next first clock, after the NMI frame.
            pendingTrap = pendingTrap || sampledTF;
            I8086_Interrupt(*this, 2);
            AddCycles(InterruptResponseCycles);
            return StepResult::Ok;
        }
        if (intrPending && sampledIF && !inhibitIntrNow) {
            intrPending = false;
            PC = instructionPC;
            // Same two-stage trap latch as NMI.
            pendingTrap = pendingTrap || sampledTF;
            I8086_Interrupt(*this, intrVector);
            AddCycles(InterruptResponseCycles);
            return StepResult::Ok;
        }
        if (pendingTrap) {
            pendingTrap = false;
            PC = instructionPC;
            I8086_Interrupt(*this, 1);
            AddCycles(InterruptResponseCycles);
            return StepResult::Ok;
        }
    }

    // The instruction is about to execute; consume the one-shot inhibits that
    // were meant for it.
    if (inhibitAll)
        inhibitAllSources = false;
    if (inhibitIntrNow)
        inhibitIntr = false;

    // Program-level stop sentinel (finite-program tests install one). It runs
    // before ModRM/dispatch; the fetched opcode is not executed and no base
    // cycles are charged, matching the old HLT sentinel contract. A match
    // latches Stop() so a following Run() starts stopped.
    if (stopPredicate != nullptr && stopPredicate(*this, opCode)) {
        AddCycles(prefixCycles);
        stop_requested = true;
        return StepResult::Stopped;
    }

    const auto finishInterruptState = [&]() {
        pendingTrap = sampledTF;
        if (IsInterruptInhibitingOpcode(opCode))
            inhibitAllSources = true;
        if ((opCode == I8086_OpCodes_Main::STI || opCode == I8086_OpCodes_Main::POPF) &&
            !sampledIF && Status.I())
            inhibitIntr = true;
    };

    // Fetch the ModRM byte once. It is needed here to choose the documented
    // register/memory timing, and handlers consume the same cached byte via
    // FetchModRM() instead of reading the instruction stream a second time.
    // EA cycles are charged by the addressing helpers in I8086.h, never by
    // Fetch/Read/Write.
    const bool hasModRM = I8086Cycles::HasModRM[opCode];
    const BYTE modByte = hasModRM ? Fetch<BYTE>() : 0;
    fetchedModRM = modByte;
    modRMReady = hasModRM;
    const ModRegByte modReg(modByte);
    const bool memoryForm = hasModRM && modReg.mod != 3;

    // opCode is now a regular (non-prefix) instruction -> dispatch.
    // InvalidOpcode fetched the opcode (so PC already points past it) but must
    // not be executed again, and no base cycles are charged.
    //
    // A REP prefix in front of a string opcode executes ONE iteration per
    // Step(). While repetitions remain, PC is rewound to the instruction start
    // (including any prefixes); interrupts are then sampled normally at the
    // next Step() boundary and IRET resumes the same REP with updated CX/SI/DI.
    // This needs no explicit "in progress" flag: the architectural state and
    // PC describe the suspended REP exactly like a real 8086 restart.
    //
    // The one-time prefix + constant overhead is charged on the completing
    // slice, so an uninterrupted REP still totals prefix + 9 + N*iterations
    // while every intermediate slice costs exactly one iteration.
    if (repeatPrefix != 0 && IsStringOpcode(opCode)) {
        const bool conditional = IsConditionalStringOpcode(opCode);
        if (CX != 0) {
            const StepResult result = DecodeInstruction(opCode, *this);
            if (result != StepResult::Ok) {
                AddCycles(prefixCycles);
                stop_requested = true;
                return result;
            }
            --CX;  // once per iteration, including the first

            bool keepGoing = CX != 0;
            if (keepGoing && conditional) {
                // ZF now reflects the comparison just performed. REPZ/REPE keeps
                // going while ZF=1; REPNZ/REPNE keeps going while ZF=0.
                keepGoing = repeatPrefix == I8086_OpCodes_Main::REPZ
                            ? Status.Z() != 0
                            : Status.Z() == 0;
            }

            if (keepGoing) {
                PC = instructionPC;  // restart point for the next iteration
                AddCycles(I8086Cycles::RepeatPerIteration[opCode]);
                finishInterruptState();
                return StepResult::Ok;
            }
            AddCycles(I8086Cycles::RepeatPerIteration[opCode]);
        }
        // Completing slice: CX was zero on entry or this was the last
        // iteration. Table 97: 9 + N*CX (N=17 MOVS/CMPS, 15 SCAS, 10 STOS;
        // LODS uses Intel Table 2-21's 9+13/rep).
        AddCycles(prefixCycles + I8086Cycles::RepeatConstant[opCode]);
        finishInterruptState();
        return StepResult::Ok;
    }

    // Branch timing must be decided before DecodeInstruction(): LOOP changes CX
    // and a taken branch must be charged from the flags that caused it.
    U32 cyclesForInstruction = GroupBase(opCode, modReg.reg, memoryForm) +
                               BranchExtra(opCode, *this);
    if (opCode == I8086_OpCodes_Main::GRP2_Eb_CL ||
        opCode == I8086_OpCodes_Main::GRP2_Ev_CL) {
        // Table 97: 8+4*cl (register) / 20+EA+4*cl (memory).
        cyclesForInstruction += I8086Cycles::ShiftByClPerBit * CL;
    }

    const StepResult result = DecodeInstruction(opCode, *this);
    if (result != StepResult::Ok) {
        AddCycles(prefixCycles);
        stop_requested = true;
        return result;
    }
    AddCycles(prefixCycles + cyclesForInstruction);
    finishInterruptState();
    return StepResult::Ok;
}

void I8086::PerformSegmentOverriding(BYTE opCode) {
    I8086_SegmentRegister newSegment;
    switch (opCode) {
        case I8086_OpCodes_Main::ES: newSegment = I8086_SegmentRegister::ES; break;
        case I8086_OpCodes_Main::CS: newSegment = I8086_SegmentRegister::CS; break;
        case I8086_OpCodes_Main::SS: newSegment = I8086_SegmentRegister::SS; break;
        case I8086_OpCodes_Main::DS: newSegment = I8086_SegmentRegister::DS; break;
        default: return;
    }
    currentSegment = newSegment;
    segmentOverrideActive = true;
    // The 2-clock cost is charged by Step() along with the other prefixes.
}

U32 I8086::RunImpl(const RunMode mode) {
    // A missing memory bus cannot execute anything. The port device is
    // optional: IN/OUT already define open-bus behavior when it is not attached.
    if (bus == nullptr)
        return 0;

    if (stop_requested)
        return 0;

    U32 totalCycles = 0;
    const bool paced = mode == RunMode::Paced;

    while (!stop_requested) {
        cycles = 0;
        const StepResult result = Step();
        totalCycles += cycles;

        if (result != StepResult::Ok || stop_requested)
            break;

        if (paced)
            Pace(cycles);
    }
    return totalCycles;
}

double I8086::DefaultClockHz() const {
    return 5'000'000.0;
}

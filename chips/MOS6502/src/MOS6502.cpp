#include "MOS6502.h"
#include "MOS6502_OpCodes_Main.h"
#include "MOS6502_OpHandlers_Main.h"

void MOS6502::Reset() noexcept {
    SP = 0xFF;

    Status.Value = MOS6502_Status_I;
    A = X = Y = 0;
    cycles = 0;
    PC = 0;

    if (bus)
        PC = static_cast<WORD>(bus->Read(0xFFFC) | (bus->Read(0xFFFD) << 8));

    irqLine = false;
    nmiLine = false;
    nmiPending = false;
    trapRequested = false;
    stop_requested = false;
}

StepResult MOS6502::Step() {
    // Without a memory bus there is nothing to fetch. Report the same Trap
    // result as the other cores instead of dereferencing a null pointer.
    if (bus == nullptr)
        return StepResult::Trap;

    // A host-requested trap is checked before the opcode fetch, so PC and
    // cycles describe the instruction that was *not* executed.
    if (trapRequested) {
        trapRequested = false;
        if (trapHandler)
            trapHandler(*this);
        return StepResult::Trap;
    }

    if (ServicePendingInterrupt())
        return StepResult::Ok;

    const BYTE opCode = FetchByte();
    if (stopPredicate != nullptr && stopPredicate(*this, opCode))
        return StepResult::Stopped;

    const MOS6502_OpHandler instruction = MOS6502_OpHandlers_Main[opCode];
    if (instruction == nullptr) {
        NotifyInvalidOpcode(opCode);
        // Match I8086: an invalid opcode latches the stop request so a
        // subsequent Run() does not retry the same byte.
        Stop();
        return StepResult::InvalidOpcode;
    }

    instruction(*this);
    return StepResult::Ok;
}

void MOS6502::PushInterruptFrame(const WORD returnPC, const bool isBrk) {
    const BYTE pushedStatus = PushedStatus(isBrk);

    bus->Write(StackPointerToAddress(), static_cast<BYTE>(returnPC >> 8));
    --SP;
    bus->Write(StackPointerToAddress(), static_cast<BYTE>(returnPC));
    --SP;
    bus->Write(StackPointerToAddress(), pushedStatus);
    --SP;
}

WORD MOS6502::ReadVector(const WORD address) const {
    return static_cast<WORD>(
        bus->Read(address) | (bus->Read(static_cast<WORD>(address + 1)) << 8));
}

void MOS6502::TakeInterrupt(const WORD vector) {
    PushInterruptFrame(PC, false);
    PC = ReadVector(vector);
    Status.I(true);
    cycles += 7;
}

void MOS6502::TakeBrk() {
    PushInterruptFrame(static_cast<WORD>(PC + 1), true);
    PC = ReadVector(0xFFFE);
    Status.I(true);
    cycles += 6;  // the BRK opcode fetch already cost one cycle
}

bool MOS6502::ServicePendingInterrupt() {
    if (nmiPending) {
        nmiPending = false;
        TakeInterrupt(0xFFFA);
        return true;
    }

    if (irqLine && !Status.I()) {
        TakeInterrupt(0xFFFE);
        return true;
    }

    return false;
}

U32 MOS6502::RunImpl(const RunMode mode) {
    // A missing memory bus cannot execute anything. There is no separate I/O
    // bus on the 6502, so this is the only bus to validate.
    if (bus == nullptr)
        return 0;

    if (stop_requested)
        return 0;

    PC = static_cast<WORD>(bus->Read(0xFFFD) << 8 | bus->Read(0xFFFC));
    U32 total_cycles = 0;
    const bool paced = mode == RunMode::Paced;

    while (!stop_requested) {
        cycles = 0;
        const StepResult result = Step();
        total_cycles += cycles;

        // Trap is a host breakpoint: no opcode was fetched, so PC/cycles must
        // be left exactly as they were.
        if (result == StepResult::Trap)
            break;

        if (result != StepResult::Ok) {
            // InvalidOpcode and a matched stop predicate both fetched one byte that
            // was not executed. Keep the historical Run() contract: refund
            // that fetch and rewind PC so the caller sees the stopping opcode.
            if (total_cycles > 0)
                --total_cycles;
            --PC;
            break;
        }

        if (stop_requested)
            break;

        if (paced)
            Pace(cycles);
    }

    return total_cycles;
}

double MOS6502::DefaultClockHz() const {
    return 1'000'000.0;
}

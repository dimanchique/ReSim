#ifdef PRINT_DIAGNOSTICS
#include <iomanip>
#include <iostream>

#include "I8080_OpMetadata_Main.h"
#endif

#include "I8080.h"
#include "I8080_OpCodes_Main.h"
#include "I8080_OpHandlers_Main.h"

void I8080::Reset() noexcept {
    PC = 0x0000;
    SP = 0xFFFF;
    Status.Value = I8080_Status::FixedBits;

    // Accumulator and general-purpose registers are not defined after reset and may contain arbitrary values.
    stop_requested = false;
    cycles = 0;

    inte = false;
    eiDelay = false;
    intLine = false;
    intVector = 7;
}

StepResult I8080::Step() {
    if (bus == nullptr)
        return StepResult::Trap;

    // EI enables interrupts, but the 8080 executes one more instruction before
    // an interrupt can be recognised. Clear the delay on that instruction.
    if (eiDelay)
        eiDelay = false;
    else if (ServicePendingInterrupt())
        return StepResult::Ok;

#ifdef PRINT_DIAGNOSTICS
    std::cout << std::hex
              << std::setfill('0')
              << std::setw(4)
              << PC << ": ";
#endif
    const BYTE opCode = FetchByte();
    if (stopPredicate != nullptr && stopPredicate(*this, opCode))
        return StepResult::Stopped;

    const I8080_OpHandler instruction = I8080_OpHandlers_Main[opCode];

#ifdef PRINT_DIAGNOSTICS
    std::cout << I8080_OpMetadata_Main[opCode].name
    << " ("
    << std::hex
    << int(opCode)
    << ") ";
#endif

    if (instruction == nullptr) {
        // Match I8086: an invalid opcode latches the stop request so a
        // subsequent Run() does not retry the same byte.
        Stop();
        return StepResult::InvalidOpcode;
    }

    instruction(*this);
    ++cycles;  // additional decode cycle
    return StepResult::Ok;
}

U32 I8080::RunImpl(const RunMode mode) {
    // A missing memory bus cannot execute anything. The I/O bus is optional:
    // IN/OUT already define open-bus behavior when it is not attached.
    if (bus == nullptr)
        return 0;

    U32 total_cycles = 0;
    StepResult result = StepResult::Stopped;
    const bool paced = mode == RunMode::Paced;

    if (stop_requested)
        return 0;

#ifdef PRINT_DIAGNOSTICS
    WORD prevPC = PC;
#endif

    while (!stop_requested) {
        cycles = 0;

#ifdef PRINT_DIAGNOSTICS
        prevPC = PC;
#endif
        result = Step();
#ifdef PRINT_DIAGNOSTICS
        if (bus != nullptr) {
            WORD newPC = PC;
            WORD size = newPC - prevPC;
            size = size >= 3 ? 3 : size;

            for (BYTE i = 1; i < size; i++) {
                std::cout << std::hex
                          << std::setfill('0')
                          << std::setw(2) << (int) bus->Read(prevPC + i) << " ";
            }
        }
        std::cout << "\n";
#endif

        total_cycles += cycles;

        if (result != StepResult::Ok)
            break;

        if (paced && !stop_requested)
            Pace(cycles);
    }

    if (result != StepResult::Ok && result != StepResult::Trap) {
        total_cycles -= 3;  // revert the fetch of the never-executed opcode
        PC--;               // revert the extra PC increment
    }
    return total_cycles;
}

double I8080::DefaultClockHz() const {
    return 2'000'000.0;
}

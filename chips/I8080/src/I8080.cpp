#ifdef PRINT_DIAGNOSTICS
#include <iomanip>
#endif
#include "I8080.h"
#include "I8080_OpHelpers.h"

void I8080::Reset() noexcept {
    PC = 0x0000;
    SP = 0xFFFF;
    Status.Value = 0;

    // Accumulator and general-purpose registers are not defined after reset and may contain arbitrary values.
    stop_requested = false;
    cycles = 0;
}

StepResult I8080::Step() {
#ifdef PRINT_DIAGNOSTICS
    std::cout << std::hex
              << std::setfill('0')
              << std::setw(4)
              << PC << ": ";
#endif
    const BYTE opCode = FetchByte();
    return DecodeInstruction(opCode, *this);
}

U32 I8080::RunImpl(const RunMode mode) {
    U32 total_cycles = 0;
    StepResult result = StepResult::Stopped;
    const bool paced = mode == RunMode::Paced;

    do {
        cycles = 0;

#ifdef PRINT_DIAGNOSTICS
        WORD prevPC = PC;
#endif
        result = Step();
#ifdef PRINT_DIAGNOSTICS
        WORD newPC = PC;
        WORD size = newPC - prevPC;
        size = size >= 3 ? 3 : size;

        for (BYTE i = 1; i < size; i++) {
            std::cout << std::hex
                      << std::setfill('0')
                      << std::setw(2) << (int) bus->Read(prevPC + i) << " ";
        }
        std::cout << "\n";
#endif

        total_cycles += cycles;

        if (paced && !stop_requested)
            Pace(cycles);
    } while (result == StepResult::Ok && !stop_requested);

    if (result != StepResult::Ok) {
        total_cycles -= 3;  // revert the fetch of the never-executed opcode
        PC--;               // revert the extra PC increment
    }
    return total_cycles;
}

double I8080::DefaultClockHz() const {
    return 2'000'000.0;
}

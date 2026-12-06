#include "MOS6502.h"
#include "MOS6502_OpHelpers.h"

void MOS6502::Reset() noexcept {
    SP = 0xFF;

    Status.Value = 0;
    A = X = Y = 0;
    cycles = 0;
}

StepResult MOS6502::Step() {
    const BYTE opCode = FetchByte();
    return DecodeInstruction(opCode, *this);
}

U32 MOS6502::RunImpl(const RunMode mode) {
    if (stop_requested)
        return 0;

    PC = static_cast<WORD>(bus->Read(0xFFFD) << 8 | bus->Read(0xFFFC));
    U32 total_cycles = 0;
    const bool paced = mode == RunMode::Paced;

    while (!stop_requested) {
        cycles = 0;
        const StepResult result = Step();
        total_cycles += cycles;

        if (result != StepResult::Ok) {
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

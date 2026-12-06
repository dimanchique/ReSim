#include "I8086.h"
#include "I8086_OpCodes_Main.h"
#include "I8086_OpHelpers.h"

void I8086::Reset() noexcept {
    PC = 0x0000;
    CS = 0xFFFF;
    DS = 0x0000;
    SS = 0x0000;
    ES = 0x0000;
    Status.Value = 0;

    // Accumulator and general-purpose registers are not defined after reset and may contain arbitrary values.
    cycles = 0;
}

StepResult I8086::Step() {
    // Reset segment to default (DS) before each instruction fetch.
    // Segment override prefixes (ES/CS/SS/DS at 0x26/0x2E/0x36/0x3E)
    // will change this for the following instruction only.
    currentSegment = &DS;

    // ---- instruction prefixes ------------------------------------------------
    // Consume any number of consecutive prefix bytes; only the last one wins
    // within each prefix class (segment override, REP).
    BYTE opCode;
    do {
        opCode = Fetch<BYTE>();
        // segment override opCodes has pattern 001xx110
        // so we're using value 11100111 as a filter mask for fast search
        // if opCode & 11100111 equals I8086_OpCodes_Main::ES (which is 00100110)
        // then we detect segment override opCode
        if (((opCode & 0b11100111) == I8086_OpCodes_Main::ES))
            PerformSegmentOverriding(opCode);
        else break;
    } while (true);

    // opCode is now a regular (non-prefix) instruction → dispatch.
    return DecodeInstruction(opCode, *this);
}

void I8086::PerformSegmentOverriding(BYTE opCode) {
    WORD *newSegment = nullptr;
    switch (opCode) {
        case I8086_OpCodes_Main::ES: newSegment = &ES; break;
        case I8086_OpCodes_Main::CS: newSegment = &CS; break;
        case I8086_OpCodes_Main::SS: newSegment = &SS; break;
        case I8086_OpCodes_Main::DS: newSegment = &DS; break;
        default: break;
    }
    if (newSegment) {
        currentSegment = newSegment;
        cycles += 2;
    }
}


U32 I8086::RunImpl(const RunMode mode) {
    const bool paced = mode == RunMode::Paced;

    while (!stop_requested) {
        const U32 cyclesBefore = cycles;
        const StepResult result = Step();

        if (result != StepResult::Ok) {
            cycles -= 3;    // revert false fetch cycles
            PC--;           // revert extra PC increment for last instruction fetching
            break;
        }

        if (paced)
            Pace(cycles - cyclesBefore);
    }
    return cycles;
}

double I8086::DefaultClockHz() const {
    return 5'000'000.0;
}

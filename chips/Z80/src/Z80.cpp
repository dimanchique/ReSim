#include "Z80.h"
#include "Z80_OpHelpers.h"

void Z80::Reset() noexcept {

}

StepResult Z80::Step() {
    return StepResult::Ok;
}

U32 Z80::RunImpl(const RunMode) {
    return 0;
}

double Z80::DefaultClockHz() const {
    return 3'000'000.0;
}

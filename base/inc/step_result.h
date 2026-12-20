#pragma once

#include "core/types.h"

/**
 * @enum StepResult
 * @brief Outcome of executing one guest instruction.
 */
enum class StepResult : BYTE {
    Ok,             /**< Instruction executed normally. */
    InvalidOpcode,  /**< Opcode is not implemented for this CPU. */
    Trap,           /**< Host-requested trap; no instruction was executed. */
    Stopped,        /**< Program stop predicate matched the fetched opcode. */
    Halted,         /**< CPU is waiting for an interrupt; no instruction executed. */
};

[[nodiscard]] constexpr bool IsOk(const StepResult result) noexcept {
    return result == StepResult::Ok;
}

[[nodiscard]] constexpr const char *StepResultToString(const StepResult result) noexcept {
    switch (result) {
        case StepResult::Ok: return "Ok";
        case StepResult::InvalidOpcode: return "InvalidOpcode";
        case StepResult::Trap: return "Trap";
        case StepResult::Stopped: return "Stopped";
        case StepResult::Halted: return "Halted";
    }
    return "Unknown";
}

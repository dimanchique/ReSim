#pragma once

#include <array>

#include "core/types.h"
#include "core/compilers_macro.h"

#define I8080_Status_C          (1 << 0)
#define I8080_Status_P          (1 << 2)
#define I8080_Status_AC         (1 << 4)
#define I8080_Status_Z          (1 << 6)
#define I8080_Status_S          (1 << 7)

namespace I8080_StatusDetail {

/** 8-bit even-parity lookup table (1 = even number of set bits). */
constexpr std::array<BYTE, 256> BuildParityTable() {
    std::array<BYTE, 256> table{};
    for (std::size_t i = 0; i < table.size(); ++i) {
        BYTE value = static_cast<BYTE>(i);
        value ^= static_cast<BYTE>(value >> 4);
        value &= 0x0F;
        table[i] = static_cast<BYTE>((0x9669u >> value) & 1u);
    }
    return table;
}

inline constexpr std::array<BYTE, 256> ParityTable = BuildParityTable();

}  // namespace I8080_StatusDetail

/**
 * @struct I8080_Status
 * @brief I8080 CPU Status register implementation.
 * @details The register is one byte of state. Flags are accessed through bit
 * masks, so the layout does not depend on compiler-specific bitfield ordering.
 * Accessors are forced inline because they sit on the hot path of every
 * instruction.
 */
struct I8080_Status {
    /** Flags that carry information; the other bits do not exist in the F byte. */
    static constexpr BYTE DefinedMask = I8080_Status_C | I8080_Status_P | I8080_Status_AC |
                                        I8080_Status_Z | I8080_Status_S;
    /** Bit 1 is hard-wired to one, bits 3 and 5 read back as zero. */
    static constexpr BYTE FixedBits = 0x02;

    BYTE Value = 0;

    [[nodiscard]] FORCE_INLINE bool C() const noexcept { return Has(I8080_Status_C); }
    [[nodiscard]] FORCE_INLINE bool P() const noexcept { return Has(I8080_Status_P); }
    [[nodiscard]] FORCE_INLINE bool AC() const noexcept { return Has(I8080_Status_AC); }
    [[nodiscard]] FORCE_INLINE bool Z() const noexcept { return Has(I8080_Status_Z); }
    [[nodiscard]] FORCE_INLINE bool S() const noexcept { return Has(I8080_Status_S); }

    FORCE_INLINE void C(const bool on) noexcept { Set(I8080_Status_C, on); }
    FORCE_INLINE void P(const bool on) noexcept { Set(I8080_Status_P, on); }
    FORCE_INLINE void AC(const bool on) noexcept { Set(I8080_Status_AC, on); }
    FORCE_INLINE void Z(const bool on) noexcept { Set(I8080_Status_Z, on); }
    FORCE_INLINE void S(const bool on) noexcept { Set(I8080_Status_S, on); }

    /**
     * @brief Return the F byte as the 8080 exposes it (e.g. through PUSH PSW).
     */
    [[nodiscard]] FORCE_INLINE BYTE Normalized() const {
        return static_cast<BYTE>((Value & DefinedMask) | FixedBits);
    }

    /**
     * @brief Update status register using given value.
     * @details Function updates Zero, Sign, and Parity flags states.
     * @param value Input value to check.
     * @param mask Mask to define which bits to check.
     */
    FORCE_INLINE void UpdateStatusByValue(const BYTE &value, const BYTE mask) {
        if (mask & I8080_Status_Z)
            Z(value == 0);
        if (mask & I8080_Status_S)
            S((value & I8080_Status_S) > 0);
        if (mask & I8080_Status_P)
            P(I8080_StatusDetail::ParityTable[value] != 0);
    }

    /**
     * @brief Update Auxiliary Carry flag using short half adder logic.
     * @details Half adder logic is executing until fourth bit value is checked.
     * @param firstOp First operand of add operation.
     * @param secondOpWithCarry Second operand of add operation.
     * @param initialCarry Optional initial carry (for ADC instructions).
     */
    FORCE_INLINE void
    SetAuxiliaryCarryFlag(const BYTE firstOp, const BYTE secondOpWithCarry, const BYTE initialCarry = 0) {
        BYTE carryFlag = initialCarry;
        BYTE firstOpArg, secondOpArg;
        for (BYTE idx = 0; idx < 4; ++idx) {
            firstOpArg = (firstOp >> idx) & 0x01;
            secondOpArg = (secondOpWithCarry >> idx) & 0x01;
            carryFlag = ((firstOpArg + secondOpArg + carryFlag) >> 1) & 0x01;
        }
        AC(carryFlag);
    }

private:
    [[nodiscard]] FORCE_INLINE bool Has(const BYTE mask) const noexcept {
        return (Value & mask) != 0;
    }

    FORCE_INLINE void Set(const BYTE mask, const bool on) noexcept {
        const BYTE bits = static_cast<BYTE>(-static_cast<int>(on)) & mask;
        Value = static_cast<BYTE>((Value & static_cast<BYTE>(~mask)) | bits);
    }
};

static_assert(sizeof(I8080_Status) == 1, "Status register must stay one byte");

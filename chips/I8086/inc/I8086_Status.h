#pragma once

#include <array>

#include "core/types.h"
#include "core/compilers_macro.h"

#define I8086_Status_C          (1u << 0)
#define I8086_Status_P          (1u << 2)
#define I8086_Status_A          (1u << 4)
#define I8086_Status_Z          (1u << 6)
#define I8086_Status_S          (1u << 7)
#define I8086_Status_T          (1u << 8)
#define I8086_Status_I          (1u << 9)
#define I8086_Status_D          (1u << 10)
#define I8086_Status_O          (1u << 11)

namespace I8086_StatusDetail {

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

}  // namespace I8086_StatusDetail

/**
 * @struct I8086_Status
 * @brief I8086 FLAGS register.
 * @details The register is 16 bits of state. Flags are accessed through bit
 * masks, so the layout does not depend on compiler-specific bitfield ordering.
 * Accessors are forced inline because they sit on the hot path of every
 * instruction.
 */
struct I8086_Status {
    /** Flags defined by the 8086; other bits are reserved. */
    static constexpr WORD DefinedMask = I8086_Status_C | I8086_Status_P | I8086_Status_A |
                                        I8086_Status_Z | I8086_Status_S | I8086_Status_T |
                                        I8086_Status_I | I8086_Status_D | I8086_Status_O;

    /** Bits 1 and 12-15 are hard-wired to one on the 8086; bits 3 and 5 read zero. */
    static constexpr WORD FixedBits = 0xF002;

    WORD Value = 0;

    /** @brief Force the reserved FLAGS bits to their 8086 values. */
    [[nodiscard]] static constexpr WORD Normalize(const WORD value) noexcept {
        return static_cast<WORD>((value & DefinedMask) | FixedBits);
    }

    /** @brief FLAGS as the 8086 exposes them through PUSHF/LAHF. */
    [[nodiscard]] FORCE_INLINE WORD Normalized() const noexcept {
        return Normalize(Value);
    }

    [[nodiscard]] FORCE_INLINE bool C() const noexcept { return Has(I8086_Status_C); }
    [[nodiscard]] FORCE_INLINE bool P() const noexcept { return Has(I8086_Status_P); }
    [[nodiscard]] FORCE_INLINE bool A() const noexcept { return Has(I8086_Status_A); }
    [[nodiscard]] FORCE_INLINE bool Z() const noexcept { return Has(I8086_Status_Z); }
    [[nodiscard]] FORCE_INLINE bool S() const noexcept { return Has(I8086_Status_S); }
    [[nodiscard]] FORCE_INLINE bool T() const noexcept { return Has(I8086_Status_T); }
    [[nodiscard]] FORCE_INLINE bool I() const noexcept { return Has(I8086_Status_I); }
    [[nodiscard]] FORCE_INLINE bool D() const noexcept { return Has(I8086_Status_D); }
    [[nodiscard]] FORCE_INLINE bool O() const noexcept { return Has(I8086_Status_O); }

    FORCE_INLINE void C(const bool on) noexcept { Set(I8086_Status_C, on); }
    FORCE_INLINE void P(const bool on) noexcept { Set(I8086_Status_P, on); }
    FORCE_INLINE void A(const bool on) noexcept { Set(I8086_Status_A, on); }
    FORCE_INLINE void Z(const bool on) noexcept { Set(I8086_Status_Z, on); }
    FORCE_INLINE void S(const bool on) noexcept { Set(I8086_Status_S, on); }
    FORCE_INLINE void T(const bool on) noexcept { Set(I8086_Status_T, on); }
    FORCE_INLINE void I(const bool on) noexcept { Set(I8086_Status_I, on); }
    FORCE_INLINE void D(const bool on) noexcept { Set(I8086_Status_D, on); }
    FORCE_INLINE void O(const bool on) noexcept { Set(I8086_Status_O, on); }

    /**
     * @brief Update status register using given value.
     * @details Function updates Zero, Sign, and Parity flags states.
     * @param checkValue Input value to check.
     * @param mask Mask to define which bits to check.
     */
    template<typename OperandType>
    FORCE_INLINE void UpdateStatusByValue(const OperandType &checkValue, const WORD mask) {
        if (mask & I8086_Status_Z)
            Z(checkValue == 0);
        if (mask & I8086_Status_S) {
            const BYTE bitCheck = sizeof(OperandType) * 8 - 1;
            S((checkValue & (static_cast<OperandType>(1) << bitCheck)) != 0);
        }
        if (mask & I8086_Status_P) {
            // The 8086 parity flag reflects only the low byte of the result,
            // even for word operations. Z/S above still use the full value.
            const BYTE lowByte = static_cast<BYTE>(checkValue & 0xFF);
            P(I8086_StatusDetail::ParityTable[lowByte] != 0);
        }
    }

private:
    [[nodiscard]] FORCE_INLINE bool Has(const WORD mask) const noexcept {
        return (Value & mask) != 0;
    }

    FORCE_INLINE void Set(const WORD mask, const bool on) noexcept {
        const WORD bits = static_cast<WORD>(-static_cast<int>(on)) & mask;
        Value = static_cast<WORD>((Value & static_cast<WORD>(~mask)) | bits);
    }
};

static_assert(sizeof(I8086_Status) == 2, "Status register must stay two bytes");

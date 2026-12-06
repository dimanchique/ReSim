#pragma once

#include "core/types.h"
#include "core/compilers_macro.h"

#define MOS6502_Status_C    (1 << 0)
#define MOS6502_Status_Z    (1 << 1)
#define MOS6502_Status_I    (1 << 2)
#define MOS6502_Status_D    (1 << 3)
#define MOS6502_Status_B    (1 << 4)
#define MOS6502_Status_UNUSED (1 << 5)
#define MOS6502_Status_V    (1 << 6)
#define MOS6502_Status_N    (1 << 7)

/**
 * @struct MOS6502_Status
 * @brief MOS6502 CPU Status register implementation.
 * @details The register is one byte of state. Flags are accessed through
 * bit masks, so the layout does not depend on compiler-specific bitfield
 * ordering. Accessors are forced inline because they sit on the hot path of
 * every instruction.
 */
struct MOS6502_Status {
    BYTE Value = 0;  /**< Raw status byte (PHP/PLP/BRK/RTI use the raw bits). */

    [[nodiscard]] FORCE_INLINE bool C() const noexcept { return Has(MOS6502_Status_C); }
    [[nodiscard]] FORCE_INLINE bool Z() const noexcept { return Has(MOS6502_Status_Z); }
    [[nodiscard]] FORCE_INLINE bool I() const noexcept { return Has(MOS6502_Status_I); }
    [[nodiscard]] FORCE_INLINE bool D() const noexcept { return Has(MOS6502_Status_D); }
    [[nodiscard]] FORCE_INLINE bool B() const noexcept { return Has(MOS6502_Status_B); }
    [[nodiscard]] FORCE_INLINE bool V() const noexcept { return Has(MOS6502_Status_V); }
    [[nodiscard]] FORCE_INLINE bool N() const noexcept { return Has(MOS6502_Status_N); }

    FORCE_INLINE void C(const bool on) noexcept { Set(MOS6502_Status_C, on); }
    FORCE_INLINE void Z(const bool on) noexcept { Set(MOS6502_Status_Z, on); }
    FORCE_INLINE void I(const bool on) noexcept { Set(MOS6502_Status_I, on); }
    FORCE_INLINE void D(const bool on) noexcept { Set(MOS6502_Status_D, on); }
    FORCE_INLINE void B(const bool on) noexcept { Set(MOS6502_Status_B, on); }
    FORCE_INLINE void V(const bool on) noexcept { Set(MOS6502_Status_V, on); }
    FORCE_INLINE void N(const bool on) noexcept { Set(MOS6502_Status_N, on); }

    /**
     * @brief Set one or more flag bits.
     * @param mask Bits to set.
     */
    FORCE_INLINE void SetBits(const BYTE mask) noexcept {
        Value = static_cast<BYTE>(Value | mask);
    }

    /**
     * @brief Clear one or more flag bits.
     * @param mask Bits to clear.
     */
    FORCE_INLINE void ClearBits(const BYTE mask) noexcept {
        Value = static_cast<BYTE>(Value & static_cast<BYTE>(~mask));
    }

    /**
     * @brief Update Z and N from a result value.
     * @details All 6502 instructions that use this helper update Z and N
     * together. Keeping it mask-free lets the compiler emit a single
     * branchless read-modify-write of Value.
     */
    FORCE_INLINE void UpdateZN(const BYTE value) noexcept {
        constexpr BYTE clear = static_cast<BYTE>(
            ~(MOS6502_Status_Z | MOS6502_Status_N));
        const BYTE zero = static_cast<BYTE>(
            -static_cast<int>(value == 0)) & MOS6502_Status_Z;

        Value = static_cast<BYTE>(
            (Value & clear) | zero | (value & MOS6502_Status_N));
    }

private:
    [[nodiscard]] FORCE_INLINE bool Has(const BYTE mask) const noexcept {
        return (Value & mask) != 0;
    }

    FORCE_INLINE void Set(const BYTE mask, const bool on) noexcept {
        const BYTE bits = static_cast<BYTE>(
            -static_cast<int>(on)) & mask;

        Value = static_cast<BYTE>(
            (Value & static_cast<BYTE>(~mask)) | bits);
    }
};

static_assert(sizeof(MOS6502_Status) == 1, "Status register must stay one byte");

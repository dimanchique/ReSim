#pragma once

#include <cassert>

#include "compute.h"
#include "core/compilers_macro.h"
#include "MOS6502_Status.h"
#include "MOS6502_OpMetadata.h"
#include "core/macro.h"

/**
 * @brief Check whether two addresses belong to different 256-byte pages.
 * @details A page is 256 bytes, so only a change in the upper address byte
 * counts as a crossing. Comparing the XOR against 0xFF is not enough: a
 * same-page pair such as 0x12FF/0x1200 also has XOR 0x00FF.
 * @param src First address.
 * @param dst Second address.
 * @return True if the upper address byte differs.
 */
[[nodiscard]] constexpr bool IsPageCrossed(const WORD src, const WORD dst) noexcept {
    return ((src ^ dst) & 0xFF00) != 0;
}

/**
 * @class MOS6502
 * @brief MOS6502 CPU implementation
 * @details MOS6502 (Launch: 1975) is an 8-bit microprocessor with 56 documented instructions and 13 addressing modes.
 * Registers:
 * - Program Counter register (PC)
 * - Stack Pointer register (SP)
 * - Accumulator register (A)
 * - X index register (X)
 * - Y index register (Y)
 * - Status register
 * Max CPU clock rate 1-3 MHz. Data width: 8 bits. Address width: 16 bits
 */
class MOS6502 final : public Compute<WORD> {
public:

    WORD PC;                /**< Program Counter */
    BYTE SP;                /**< Stack Pointer (+ 0x100 offset) */
    BYTE A;                 /**< Accumulator */
    BYTE X;                 /**< X Register */
    BYTE Y;                 /**< Y Register */
    MOS6502_Status Status;  /**< Status Register */

    void Reset() noexcept override;

    U32 RunImpl(RunMode mode) override;
    [[nodiscard]] double DefaultClockHz() const override;

    /**
     * @brief Execute one instruction or service a pending interrupt.
     * @return Ok on success, InvalidOpcode for an unimplemented opcode,
     * Trap for a host-requested trap, or Stopped when the installed
     * stop predicate matches the fetched opcode.
     */
    StepResult Step() override;

    /** @name Interrupt lines
     *  IRQ is level-sensitive and masked by the I flag. NMI is edge-triggered
     *  and is serviced regardless of I. Assert/Clear correspond to the
     *  active-low hardware pins; the emulator stores the logical state.
     *  @{
     */
    void AssertIRQ() noexcept { irqLine = true; }
    void ClearIRQ() noexcept { irqLine = false; }

    void AssertNMI() noexcept {
        if (!nmiLine)
            nmiPending = true;  // NMI is triggered by a falling edge
        nmiLine = true;
    }

    void ClearNMI() noexcept { nmiLine = false; }

    [[nodiscard]] bool IsIRQPending() const noexcept { return irqLine && !Status.I(); }
    [[nodiscard]] bool IsNMIPending() const noexcept { return nmiPending; }
    /** @} */

    using InvalidOpcodeHandler = void (*)(MOS6502 &, BYTE);
    using TrapHandler = void (*)(MOS6502 &);
    // Program-level stop sentinel: called with the fetched opcode before it is
    // dispatched. Returning true makes Step() return Stopped without executing
    // the instruction (the fetch/PC behaviour matches the old RTS sentinel).
    using StopPredicate = bool (*)(const MOS6502 &, BYTE);

    void SetStopPredicate(const StopPredicate predicate) noexcept {
        stopPredicate = predicate;
    }
    [[nodiscard]] StopPredicate GetStopPredicate() const noexcept {
        return stopPredicate;
    }

    /** @name Host error hooks
     *  Called from the cold path only when an invalid opcode is decoded or a
     *  host-requested trap is taken.
     *  @{
     */
    void SetInvalidOpcodeHandler(const InvalidOpcodeHandler handler) noexcept {
        invalidOpcodeHandler = handler;
    }

    void SetTrapHandler(const TrapHandler handler) noexcept {
        trapHandler = handler;
    }

    void RequestTrap() noexcept { trapRequested = true; }
    /** @} */

    /**
     * @brief Invoke the invalid-opcode handler, if installed.
     * @param opcode Opcode that could not be decoded.
     */
    void NotifyInvalidOpcode(const BYTE opcode) noexcept {
        if (invalidOpcodeHandler)
            invalidOpcodeHandler(*this, opcode);
    }

    /**
     * @brief Execute the BRK sequence.
     * @details Pushes PC+1 (skipping the signature byte), sets B in the
     * pushed status, loads the IRQ/BRK vector and sets the I flag.
     */
    void TakeBrk();

    /**
     * @brief Fetch byte from a bus using address PC points to.
     * @note Increments PC and cycles count.
     * @return Fetched byte.
     */
    FORCE_INLINE BYTE FetchByte() {
        return ReadByte(PC++);
    }

    /**
     * @brief Fetch word from a bus using address PC points to.
     * @note Increments PC by 2. Increments cycles count by 2.
     * @attention MOS6502 is little-endian system.
     * 16-bit word value has memory layout [LOW][HIGH].
     * Additional 8-bit shift is needed.
     * @return Fetched word.
     */
    FORCE_INLINE WORD FetchWord() {
        const BYTE Lo = FetchByte();
        const BYTE Hi = FetchByte();
        return Lo | (Hi << 8);
    }

    /**
     * @brief Read byte from a bus.
     * @note Increments cycles count.
     * @param address Address to read from.
     * @return Read byte.
     */
    FORCE_INLINE BYTE ReadByte(const WORD address) {
        const BYTE Data = bus->Read(address);
        ++cycles;
        return Data;
    }

    /**
     * @brief Read word from a bus.
     * @note Increments cycles count by 2.
     * @attention MOS6502 is little-endian system.
     * 16-bit word value has memory layout [LOW][HIGH].
     * Additional 8-bit shift is needed.
     * @param address Address to read from.
     * @return Fetched word.
     */
    FORCE_INLINE WORD ReadWord(const WORD address) {
        const BYTE Lo = ReadByte(address);
        const BYTE Hi = ReadByte(address + 1);
        return Lo | (Hi << 8);
    }

    /**
     * @brief Write a byte to a bus.
     * @note Increments cycles count.
     * @param value Value to write.
     * @param address Address to write to.
     */
    FORCE_INLINE void WriteByte(const BYTE value, const WORD address) {
        bus->Write(address, value);
        ++cycles;
    }

    /**
     * @brief Write a word to a bus.
     * @note Increments cycles count by 2.
     * @attention MOS6502 is little-endian system.
     * 16-bit word value has memory layout [LOW][HIGH].
     * Additional 8-bit shift is needed.
     * @param value Value to write.
     * @param address Address to write to.
     */
    FORCE_INLINE void WriteWord(const WORD value, const WORD address) {
        WriteByte(value & 0xFF, address);
        WriteByte((value >> 8), address + 1);
    }

    /**
     * @brief Push Program Counter (PC) register value to stack.
     * @see PushWordToStack
     */
    FORCE_INLINE void PushProgramCounterToStack() {
        PushWordToStack(PC - 1);
    }

    /**
     * @brief Pop an address from stack.
     * @note Increments cycles count by 4. Increments the Stack Pointer by 2.
     * @see PopWordFromStack
     * @return Popped address.
     */
    FORCE_INLINE WORD PopAddressFromStack() {
        return PopWordFromStack() + 1;
    }

    /**
     * @brief Push Status register value to stack.
     * @note Increments cycles count by 2. Decrements the Stack Pointer.
     * @see WriteByte
     */
    FORCE_INLINE void PushStatusToStack() {
        PushByteToStack(PushedStatus(true));
    }

    /**
     * @brief Pop Status register value from the stack.
     * @note Increments cycles count by 3. Increments the Stack Pointer.
     * @see ReadByte
     */
    FORCE_INLINE void PopStatusFromStack() {
        SP++;
        ++cycles;
        // B and the unused bit 5 are not real status bits; ignore whatever
        // was left in the stack frame.
        Status.Value = static_cast<BYTE>(
            ReadByte(StackPointerToAddress()) &
            ~(MOS6502_Status_B | MOS6502_Status_UNUSED));
        ++cycles;
    }

    /**
     * @brief Push a byte to stack.
     * @note Increments cycles count by 2. Decrements the Stack Pointer.
     * @see WriteByte
     * @param value Value to push to stack.
     */
    FORCE_INLINE void PushByteToStack(const BYTE value) {
        WriteByte(value, StackPointerToAddress());
        SP--;
        ++cycles;
    }

    /**
     * @brief Pop a byte from stack.
     * @note Increments cycles count by 3. Increments the Stack Pointer.
     * @see ReadByte
     * @return Popped value.
     */
    FORCE_INLINE BYTE PopByteFromStack() {
        SP++;
        ++cycles;
        const BYTE value = ReadByte(StackPointerToAddress());
        ++cycles;
        return value;
    }

    /**
     * @brief Push a word to stack.
     * @note Increments cycles count by 2. Decrements the Stack Pointer by 2.
     * @see WriteWord
     * @param value Value to push to stack.
     */
    FORCE_INLINE void PushWordToStack(const WORD value) {
        WriteWord(value, StackPointerToAddress() - 1);
        SP -= 2;
    }

    /**
     * @brief Pop a word from stack.
     * @note Increments cycles count by 4. Increments the Stack Pointer by 2.
     * @see ReadWord
     * @return Popped value.
     */
    FORCE_INLINE WORD PopWordFromStack() {
        const WORD value = ReadWord(StackPointerToAddress() + 1);
        cycles += 2;
        SP += 2;
        return value;
    }

    /**
     * @brief Convert Stack Pointer register to a full 16-bit stack address.
     * @return 0x0100 + SP.
     */
    [[nodiscard]] FORCE_INLINE WORD StackPointerToAddress() const noexcept {
        return 0x100 + SP;
    }

/** @defgroup MOS6502-Addressing MOS6502 Addressing
 *  MOS6502 Addressing Modes
 *  @{
 */

    /**
     * @brief Get address based on given addressing mode
     * @note Offset value is calculating automatically if addressing mode is indexed.
     * @param addressing MOS6502 Addressing mode.
     * @param shouldCheckPageCross Whether this operation should check page crossing while target address is calculating.
     * @return Target address.
     */
    FORCE_INLINE WORD GetAddressingModeAddress(MOS6502_OpMode addressing, bool shouldCheckPageCross = true) {
        switch (addressing) {
            case MOS6502_OpMode::Immediate:
                return PC++;
            case MOS6502_OpMode::ZeroPage:
                return FetchByte();
            case MOS6502_OpMode::ZeroPage_X:
                return GetZeroPageIndexedAddress(X);
            case MOS6502_OpMode::ZeroPage_Y:
                return GetZeroPageIndexedAddress(Y);
            case MOS6502_OpMode::Absolute:
                return FetchWord();
            case MOS6502_OpMode::Absolute_X:
                return GetAbsIndexedAddress(X, shouldCheckPageCross);
            case MOS6502_OpMode::Absolute_Y:
                return GetAbsIndexedAddress(Y, shouldCheckPageCross);
            case MOS6502_OpMode::Indirect_X:
                return GetIndXAddress();
            case MOS6502_OpMode::Indirect_Y:
                return GetIndYAddress(shouldCheckPageCross);
            case MOS6502_OpMode::Accumulator:
                // Accumulator operations are handled directly by OpASL/OpLSR/
                // OpROL/OpROR and never ask for a memory address.
                assert(false && "accumulator has no memory address");
                return 0;
            default:
                // Invalid/Implied/Relative/Indirect have dedicated handlers and
                // never reach the generic operand fetch.
                break;
        }
        assert(false && "unreachable addressing mode");
        return 0;
    }

    /**
     * @brief Get value based on given addressing mode
     * @note Offset value is calculating automatically if addressing mode is indexed.
     * @param addressing MOS6502 Addressing mode.
     * @param shouldCheckPageCross Whether this operation should check page crossing while target address is calculating.
     * @return Memory value.
     */
    FORCE_INLINE BYTE GetAddressingModeValue(MOS6502_OpMode addressing, bool shouldCheckPageCross = true) {
        const WORD address = GetAddressingModeAddress(addressing, shouldCheckPageCross);
        return ReadByte(address);
    }

private:

    /**
     * @brief Push the interrupt frame: PCH, PCL, status.
     * @param returnPC Address placed in the frame (PC or PC+1 for BRK).
     * @param isBrk Whether the B flag is set in the pushed status.
     * @note This helper performs raw bus writes; the caller accounts for the
     * interrupt-sequence cycles explicitly.
     */
    void PushInterruptFrame(WORD returnPC, bool isBrk);

    /**
     * @brief Service an IRQ/NMI: push the frame, load the vector, set I.
     * @param vector $FFFE for IRQ/BRK, $FFFA for NMI.
     * @note Adds the 7 cycles of the hardware interrupt sequence.
     */
    void TakeInterrupt(WORD vector);

    /**
     * @brief Service a pending NMI or an unmasked IRQ, if any.
     * @return True if an interrupt was serviced instead of an opcode fetch.
     */
    bool ServicePendingInterrupt();

    /**
     * @brief Read a little-endian vector without charging bus cycles.
     */
    [[nodiscard]] WORD ReadVector(WORD address) const;

    /**
     * @brief Get Indexed ZeroPage addressing mode address (Generic).
     * @details Fetch byte. Add offset to fetched byte to get effective address.
     * @attention Increments cycles count by 2. Increments PC.
     * @addressing Zero Page,X
     * Zero Page,Y
     * @see FetchByte
     * @param offsetValue Address offset value.
     * @return Zero Page Indexed address.
     */
    FORCE_INLINE WORD GetZeroPageIndexedAddress(const BYTE offsetValue) {
        const BYTE baseAddress = FetchByte();
        ++cycles;
        return (BYTE) (baseAddress + offsetValue);
    }

    /**
     * @brief Get Indexed Absolute addressing mode address (Generic).
     * @note Fetch word. Add offset to fetched word to get effective address.
     * @attention FetchWord costs 2 cycles. If shouldCheckPageCross is true,
     * one extra cycle is added only when the effective address crosses a page.
     * Operations whose base timing already includes that cycle pass
     * shouldCheckPageCross=false, in which case the extra cycle is always added.
     * @addressing Absolute,X
     * Absolute,Y
     * @see FetchWord
     * @param offsetValue Address offset value.
     * @param shouldCheckPageCross Whether to add the page-cross cycle conditionally.
     * @return Absolute Indexed address.
     */
    FORCE_INLINE WORD GetAbsIndexedAddress(const BYTE offsetValue, bool shouldCheckPageCross = true) {
        const WORD baseAddress = FetchWord();
        const WORD effectiveAddress = baseAddress + offsetValue;

        // add extra cycle if NO page-cross check
        if (!shouldCheckPageCross || IsPageCrossed(effectiveAddress, baseAddress))
            ++cycles;
        return effectiveAddress;
    }

    /**
     * @brief Read a little-endian word from the zero page.
     * @details The pointer wraps inside the zero page: a pointer at $FF reads
     * its high byte from $00, not $0100.
     * @param address Zero-page address of the low byte.
     * @return Little-endian word.
     */
    FORCE_INLINE WORD ReadWordZeroPage(const BYTE address) {
        const BYTE low = ReadByte(address);
        const BYTE high = ReadByte(static_cast<BYTE>(address + 1));
        return static_cast<WORD>(low | (high << 8));
    }

    /**
     * @brief Get (Indirect,X) addressing mode address.
     * @details Fetch byte. Add X to the fetched value.
     * Read word using this value to get (Indirect,X) address.
     * @attention Increments cycles count by 4. Increments PC by 1.
     * @addressing (Indirect,X)
     * @see FetchByte
     * @see ReadWordZeroPage
     * @return (Indirect,X) address.
     */
    FORCE_INLINE WORD GetIndXAddress() {
        const BYTE baseAddress = FetchByte() + X;
        ++cycles;
        return ReadWordZeroPage(baseAddress);
    }

    /**
     * @brief Get (Indirect),Y addressing mode address.
     * @details Fetch byte. Read word using fetched byte to get effective address.
     * Add Y to the effective address to get (Indirect),Y address.
     * @attention FetchByte and the zero-page pointer read cost 3 cycles.
     * If shouldCheckPageCross is true, one extra cycle is added when the
     * effective address crosses a page. STA passes false because its base
     * timing already includes that cycle.
     * @addressing (Indirect),Y
     * @see FetchByte
     * @see ReadWordZeroPage
     * @param shouldCheckPageCross Whether to add the page-cross cycle.
     * @return (Indirect),Y address.
     */
    FORCE_INLINE WORD GetIndYAddress(bool shouldCheckPageCross = true) {
        const BYTE baseAddressPtr = FetchByte();
        const WORD baseAddress = ReadWordZeroPage(baseAddressPtr);
        const WORD effectiveAddress = baseAddress + Y;
        if (shouldCheckPageCross && IsPageCrossed(effectiveAddress, baseAddress))
            ++cycles;
        return effectiveAddress;
    }

/** @} */ // end of addressing

    /**
     * @brief Build the status byte pushed by PHP/BRK or an interrupt frame.
     * @param isBrk Whether the B flag is set in the pushed value.
     */
    [[nodiscard]] FORCE_INLINE BYTE PushedStatus(const bool isBrk) const noexcept {
        return static_cast<BYTE>(
            (Status.Value & ~MOS6502_Status_B) |
            MOS6502_Status_UNUSED |
            (isBrk ? MOS6502_Status_B : 0));
    }

    // Interrupt line state. IRQ is level-sensitive; NMI is latched on a
    // falling edge and is independent of the I flag.
    bool irqLine = false;
    bool nmiLine = false;
    bool nmiPending = false;

    InvalidOpcodeHandler invalidOpcodeHandler = nullptr;
    TrapHandler trapHandler = nullptr;
    StopPredicate stopPredicate = nullptr;
    bool trapRequested = false;
};

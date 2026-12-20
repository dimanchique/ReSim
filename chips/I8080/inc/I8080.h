#pragma once

#include "compute.h"
#include "core/macro.h"
#include "function_library/data_manipulation.h"
#include "I8080_Status.h"

/**
 * @class I8080
 * @brief I8080 CPU implementation
 * @details I8080 (Launch: 1974) is an 8-bit microprocessor with 78 supported instructions.
 * Registers:
 * - Program Counter register (PC)
 * - Stack Pointer register (SP)
 * - Accumulator register (A)
 * - BC paired register
 * - DE paired register
 * - HL paired register
 * - Status register
 * Max CPU clock rate 2-4 MHz. Data width: 8 bits. Address width: 16 bits
 */
class I8080 final: public Compute<WORD>{
public:

    WORD PC;                                /**< Program Counter */
    WORD SP;                                /**< Stack Pointer */
    BYTE A;                                 /**< Accumulator */
    I8080_Status Status;                    /**< Status Register */
    DECLARE_PAIRED_REG(BYTE, WORD, B, C);   /**< Paired BC Register */
    DECLARE_PAIRED_REG(BYTE, WORD, D, E);   /**< Paired DE Register */
    DECLARE_PAIRED_REG(BYTE, WORD, H, L);   /**< Paired HL Register */

    // The memory bus is attached with the inherited SetBusInstance() and read
    // back with GetBusInstance().

    /**
     * @brief Set the separate 8080 I/O bus used by IN/OUT.
     * @details The 8080 has a 256-byte I/O address space independent from
     * memory, so this is intentionally a separate bus.
     */
    void SetDataBusInstance(Bus<WORD>* new_bus) { ioBus = new_bus; }

    /** @brief I/O bus currently attached to the CPU. */
    [[nodiscard]] Bus<WORD>* GetDataBusInstance() const { return ioBus; }

    // Program-level stop sentinel: called with the fetched opcode before it is
    // dispatched. Returning true makes Step() return Stopped without executing
    // the instruction (the fetch/PC behaviour matches the old RET sentinel).
    using StopPredicate = bool (*)(const I8080 &, BYTE);
    void SetStopPredicate(const StopPredicate predicate) noexcept {
        stopPredicate = predicate;
    }
    [[nodiscard]] StopPredicate GetStopPredicate() const noexcept {
        return stopPredicate;
    }

    void Reset() noexcept override;

    U32 RunImpl(RunMode mode) override;
    double DefaultClockHz() const override;

    StepResult Step() override;

    /**
     * @brief Enable interrupts (EI).
     * @details INTE is set immediately, but interrupt recognition is delayed
     * until after the instruction following EI, matching the 8080.
     */
    void EnableInterrupts() {
        inte = true;
        eiDelay = true;
    }

    /** @brief Disable interrupts (DI). */
    void DisableInterrupts() {
        inte = false;
        eiDelay = false;
    }

    /**
     * @brief Request a maskable interrupt with an RST vector (0..7).
     * @details The INT line is level-sensitive on real hardware. This helper
     * asserts it and selects the vector the device will supply during INTA.
     * The line is cleared when the interrupt is acknowledged.
     */
    void RequestInterrupt(const BYTE vector) {
        intVector = static_cast<BYTE>(vector & 0x07);
        intLine = true;
    }

    /** @brief Assert or release the INT line without changing the vector. */
    void SetInterruptLine(const bool active) { intLine = active; }

    /** @brief Select the RST vector supplied during the next INTA. */
    void SetInterruptVector(const BYTE vector) {
        intVector = static_cast<BYTE>(vector & 0x07);
    }

    /** @brief Release the INT line. */
    void ClearInterrupt() { intLine = false; }

    [[nodiscard]] bool GetInterruptEnable() const { return inte; }
    [[nodiscard]] bool GetInterruptLine() const { return intLine; }

    /**
     * @brief Fetch byte from memory address PC points to.
     * @note Increments PC. Increments cycles count by 3.
     * @return Fetched byte.
     */
    FORCE_INLINE BYTE FetchByte() {
        return ReadByte(PC++);
    }

    /**
     * @brief Fetch word from memory address PC points to.
     * @note Increments PC by 2. Increments cycles count by 6.
     * @attention I8080 is little-endian system.
     * 16-bit word value has memory layout [LOW][HIGH].
     * Additional 8-bit shift is needed.
     * @return Fetched word.
     */
    FORCE_INLINE WORD FetchWord() {
        const BYTE Lo = FetchByte();
        const BYTE Hi = FetchByte();
        return (Hi << 8) | Lo;
    }

    /**
     * @brief Read byte from memory.
     * @note Increments cycles count by 3.
     * @param address Address to read from.
     * @return Read byte.
     */
    FORCE_INLINE BYTE ReadByte(const WORD address) {
        const BYTE Data = bus->Read(address);
        cycles += 3;
        return Data;
    }

    /**
     * @brief Read word from memory.
     * @note Increments cycles count by 6.
     * @attention I8080 is little-endian system.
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
     * @brief Write a byte to memory.
     * @note Increments cycles count by 3.
     * @param value Value to write.
     * @param address Address to write to.
     */
    FORCE_INLINE void WriteByte(const BYTE value, const WORD address) {
        bus->Write(address, value);
        cycles += 3;
    }

    /**
     * @brief Write a word to memory.
     * @note Increments cycles count by 6.
     * @attention I8080 is little-endian system.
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
     * @brief Push two bytes of data to stack.
     * @details Writes the high byte first (at the higher address, SP-1) and the
     * low byte second (at SP-2), matching PUSH B/D/H/PSW on the 8080.
     * @note Increments cycles count by 7. Decrements the Stack Pointer by 2.
     * @param high High byte to push (B/D/H/A).
     * @param low Low byte to push (C/E/L/F).
     */
    FORCE_INLINE void PushDataToStack(const BYTE &high, const BYTE &low) {
        WriteByte(high, --SP);
        WriteByte(low, --SP);
        ++cycles;
    }

    /**
     * @brief Push Program Counter (PC) register value to stack.
     * @note Increments cycles count by 7. Decrements the Stack Pointer by 2.
     */
    FORCE_INLINE void PushProgramCounterToStack() {
        PushDataToStack((PC >> 8), PC & 0xFF);
    }

    /**
     * @brief Pop Program Counter (PC) register value from stack.
     * @details Sets new value of PC register.
     * @note Increments cycles count by 6. Increments the Stack Pointer by 2.
     */
    FORCE_INLINE void PopProgramCounterFromStack() {
        PC = ReadWord(SP);
        SP += 2;
    }

    /**
     * @brief Pop two bytes of data from stack.
     * @details Reads the low byte first (from SP) and the high byte second
     * (from SP+1), matching POP B/D/H/PSW on the 8080.
     * @note Increments cycles count by 10. Increments the Stack Pointer by 2.
     * @param high High byte ref to write back to (B/D/H/A).
     * @param low Low byte ref to write back to (C/E/L/F).
     */
    FORCE_INLINE void PopDataFromStack(BYTE* high, BYTE* low) {
        *low = ReadByte(SP++);
        *high = ReadByte(SP++);
    }

private:
    /**
     * @brief Acknowledge a pending maskable interrupt.
     * @details Pushes the current PC, jumps to RST vector * 8 and accounts for
     * the 11 T-state INTA cycle. INTE is cleared; the ISR must execute EI.
     * @return true when an interrupt was serviced.
     */
    FORCE_INLINE bool ServicePendingInterrupt() {
        if (!inte || !intLine)
            return false;

        intLine = false;
        inte = false;
        eiDelay = false;

        PushProgramCounterToStack();
        PC = static_cast<WORD>(intVector << 3);
        cycles += 4;  // 7 for the push above + 4 INTA/decode = 11 T-states
        return true;
    }

protected:
    Bus<WORD>* ioBus = nullptr;

private:
    bool inte = false;
    bool eiDelay = false;
    bool intLine = false;
    BYTE intVector = 7;
    StopPredicate stopPredicate = nullptr;
};

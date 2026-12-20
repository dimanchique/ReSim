#pragma once

#include <cassert>
#include "core/macro.h"
#include "compute.h"
#include "io_device.h"
#include "I8086_Status.h"
#include "I8086_Addressing.h"
#include "I8086_Cycles.h"

// The 8086 drives a 20-bit physical address bus. A segment:offset pair maps to
//     (offset + segment * 16) mod 2^20
// where the offset itself is 16 bits, so it wraps modulo 64 KiB before the
// segment base is added. Both wraps are observable: offset 0xFFFF with segment
// 0xFFFF reaches 0x0FFEF, and segment 0xFFFF with offset 0x0010 aliases
// 0x00000. Masking here also keeps every bus cycle inside the 1 MiB RAM.
constexpr DWORD I8086_PHYSICAL_ADDRESS_MASK = 0x000FFFFF;

FORCE_INLINE constexpr DWORD I8086_PhysicalAddress(const DWORD offset, const WORD segment) noexcept {
    return ((offset & 0xFFFFu) + (static_cast<DWORD>(segment) << 4)) & I8086_PHYSICAL_ADDRESS_MASK;
}

#define EFFECTIVE_ADDRESS(m, n) (I8086_PhysicalAddress((m), (n)))

class I8086 final : public Compute<DWORD> {
public:

    DECLARE_PAIRED_REG_UNIQUE_NAME(BYTE, WORD, AH, AL, AX); // primary accumulator
    DECLARE_PAIRED_REG_UNIQUE_NAME(BYTE, WORD, BH, BL, BX); // base, accumulator
    DECLARE_PAIRED_REG_UNIQUE_NAME(BYTE, WORD, CH, CL, CX); // counter, accumulator
    DECLARE_PAIRED_REG_UNIQUE_NAME(BYTE, WORD, DH, DL, DX); // accumulator, other functions

    WORD SI;    // Source Index
    WORD DI;    // Destination Index

    WORD BP;    // Base Pointer
    WORD SP;    // Stack Pointer

    I8086_Status Status;

    WORD CS;    // Code Segment
    WORD DS;    // Data Segment
    WORD ES;    // Extra Segment
    WORD SS;    // Stack Segment

    WORD PC;    // Program Counter

    // Last repeat prefix consumed by Step() (0 = none, otherwise 0xF2/0xF3).
    // Reset at the start of every Step().
    BYTE repeatPrefix = 0;

    // Step() fetches the ModRM byte once and caches it here. Handlers then use
    // FetchModRM() instead of performing a second bus read of the same byte.
    BYTE fetchedModRM = 0;
    bool modRMReady = false;

    // HLT enters the halted state until an NMI, an unmasked INTR or a trap
    // wakes the CPU. A host StopPredicate can instead stop execution before
    // the HLT instruction is dispatched (finite-program tests use this).
    bool halted = false;

    // Program-level stop sentinel: called with the decoded opcode and the CPU
    // after prefixes/interrupt sampling, before the instruction executes.
    // Returning true makes Step() return Stopped without executing it.
    using StopPredicate = bool (*)(const I8086 &, BYTE);
    void SetStopPredicate(const StopPredicate predicate) noexcept {
        stopPredicate = predicate;
    }
    [[nodiscard]] StopPredicate GetStopPredicate() const noexcept {
        return stopPredicate;
    }
    [[nodiscard]] bool IsHalted() const noexcept { return halted; }

    // Observable interrupt/debug state. Kept per CPU instance so multiple
    // emulated CPUs and parallel tests never share trap records or counters.
    // lastTrapVector is the last vector the CPU actually serviced.
    WORD lastTrapVector = 0xFFFF;
    bool trapOccurred = false;
    U32 escCount = 0;

    // External interrupt request lines. A software INT instruction is handled
    // by its handler; these flags model the INTR/NMI pins sampled by Step().
    // INTR is level-sensitive and masked by IF; NMI is edge-triggered and
    // uses the fixed vector 2.
    bool intrPending = false;
    WORD intrVector = 0;
    bool nmiPending = false;

    // First-clock interrupt/trap state. TF is sampled before an instruction
    // and the resulting trap is serviced before the next instruction.
    bool pendingTrap = false;
    // POP sreg / MOV sreg delay NMI, INTR and trap by one instruction.
    bool inhibitAllSources = false;
    // STI / POPF delay INTR by one instruction when IF changes 0 -> 1.
    bool inhibitIntr = false;

    void RequestInterrupt(const BYTE vector) noexcept {
        intrPending = true;
        intrVector = vector;
    }

    void RequestNmi() noexcept { nmiPending = true; }

    void ClearInterruptRequests() noexcept {
        intrPending = false;
        nmiPending = false;
    }

    void ResetTrapRecord() noexcept {
        lastTrapVector = 0xFFFF;
        trapOccurred = false;
    }

    I8086_SegmentRegister currentSegment = I8086_SegmentRegister::DS;
    // True only when a segment override prefix was seen for this instruction.
    // BP-based operands default to SS otherwise; the segment index alone
    // cannot distinguish an explicit DS override from no override.
    bool segmentOverrideActive = false;
    void PerformSegmentOverriding(BYTE opCode);

    FORCE_INLINE WORD GetSegmentValue(const I8086_SegmentRegister segment) const {
        switch (segment) {
            case I8086_SegmentRegister::ES: return ES;
            case I8086_SegmentRegister::CS: return CS;
            case I8086_SegmentRegister::SS: return SS;
            case I8086_SegmentRegister::DS: return DS;
        }
        return DS;
    }

    void Reset() noexcept override;

    U32 RunImpl(RunMode mode) override;
    double DefaultClockHz() const override;

    StepResult Step() override;

    // Cycle accounting is performed once per instruction by Step(), from the
    // documented 8086 base table plus EA/branch/repeat extras. The data-movement
    // helpers below deliberately do NOT touch `cycles`.
    FORCE_INLINE void AddCycles(const U32 n) { cycles += n; }

    FORCE_INLINE BYTE FetchByte() {
        const DWORD EffectiveAddress = EFFECTIVE_ADDRESS(PC++, CS);
        return bus->Read(EffectiveAddress);
    }

    template<typename T>
    FORCE_INLINE T Fetch() {
        static_assert(std::is_same_v<T, BYTE> || std::is_same_v<T, WORD>,
                      "I8086 fetch is byte or word only");
        const BYTE ll = FetchByte();
        if constexpr (sizeof(T) == 1)
            return ll;
        const BYTE hh = FetchByte();
        return static_cast<T>((hh << 8) | ll);
    }

    // Return the ModRM byte cached by Step(). Falls back to a normal fetch for
    // callers that execute a handler without going through Step().
    FORCE_INLINE BYTE FetchModRM() {
        if (!modRMReady)
            return Fetch<BYTE>();
        modRMReady = false;
        return fetchedModRM;
    }

    FORCE_INLINE BYTE ReadByte(const DWORD address) const {
        return bus->Read(address & I8086_PHYSICAL_ADDRESS_MASK);
    }

    template<typename T>
    FORCE_INLINE T Read(const DWORD address) const {
        static_assert(std::is_same_v<T, BYTE> || std::is_same_v<T, WORD>,
                      "I8086 read is byte or word only");
        const BYTE ll = ReadByte(address);
        if constexpr (sizeof(T) == 1)
            return ll;
        // ReadByte() masks the second byte too: a word read at 0xFFFFF wraps
        // to 0x00000 exactly like the 8086 address bus does.
        const BYTE hh = ReadByte(address + 1);
        return static_cast<T>((hh << 8) | ll);
    }

    FORCE_INLINE void WriteByte(const DWORD address, const BYTE value) {
        bus->Write(address & I8086_PHYSICAL_ADDRESS_MASK, value);
    }

    template<typename T>
    FORCE_INLINE void Write(const DWORD address, const T value) {
        static_assert(std::is_same_v<T, BYTE> || std::is_same_v<T, WORD>,
                      "I8086 write is byte or word only");
        WriteByte(address, static_cast<BYTE>(value & 0xFF));
        if constexpr (sizeof(T) == 2)
            WriteByte(address + 1, static_cast<BYTE>((value >> 8) & 0xFF));
    }

    // ---- segment:offset accesses --------------------------------------------
    // A word memory access increments the 16-bit offset, so offset 0xFFFF
    // wraps to 0x0000 inside the segment. That is not the same as incrementing
    // the 20-bit physical address (which would cross into the next segment).
    FORCE_INLINE BYTE ReadByteSegmented(const WORD offset, const WORD segment) {
        return bus->Read(I8086_PhysicalAddress(offset, segment));
    }

    FORCE_INLINE void WriteByteSegmented(const WORD offset, const WORD segment, const BYTE value) {
        bus->Write(I8086_PhysicalAddress(offset, segment), value);
    }

    template<typename T>
    FORCE_INLINE T ReadSegmented(const WORD offset, const WORD segment) {
        static_assert(std::is_same_v<T, BYTE> || std::is_same_v<T, WORD>,
                      "I8086 segmented accesses are byte or word only");
        T value = 0;
        for (std::size_t index = 0; index < sizeof(T); ++index) {
            const BYTE byte = ReadByteSegmented(static_cast<WORD>(offset + index), segment);
            value |= static_cast<T>(byte) << (8 * index);
        }
        return value;
    }

    template<typename T>
    FORCE_INLINE void WriteSegmented(const WORD offset, const WORD segment, const T value) {
        static_assert(std::is_same_v<T, BYTE> || std::is_same_v<T, WORD>,
                      "I8086 segmented accesses are byte or word only");
        for (std::size_t index = 0; index < sizeof(T); ++index) {
            WriteByteSegmented(static_cast<WORD>(offset + index), segment,
                               static_cast<BYTE>((value >> (8 * index)) & 0xFF));
        }
    }

    FORCE_INLINE void PushDataToStack(const WORD data) {
        // Each half is addressed from the *updated* SP so the 16-bit SP wrap
        // and the 20-bit physical wrap are both applied per bus cycle.
        SP--;
        Write<BYTE>(EFFECTIVE_ADDRESS(SP, SS), (data & 0xFF00) >> 8);
        SP--;
        Write<BYTE>(EFFECTIVE_ADDRESS(SP, SS), data & 0xFF);
    }

    FORCE_INLINE WORD PopDataFromStack() {
        const BYTE ll = ReadByte(EFFECTIVE_ADDRESS(SP, SS));
        SP++;
        const BYTE hh = ReadByte(EFFECTIVE_ADDRESS(SP, SS));
        SP++;
        return hh << 8 | ll;
    }

    // ---- Port I/O -----------------------------------------------------------
    // A port device is optional. With no device attached, IN yields 0xFF per
    // byte and OUT is a no-op. Word accesses are two consecutive byte ports,
    // low port first (little-endian), as on the 8086.
    void SetDataBusInstance(IO_Device<WORD> *device) { portDevice = device; }

    /** @brief I/O port device currently attached to the CPU, or nullptr. */
    [[nodiscard]] IO_Device<WORD>* GetDataBusInstance() const { return portDevice; }

    FORCE_INLINE BYTE ReadPort(const WORD port) {
        return portDevice == nullptr ? 0xFF : portDevice->Read(port);
    }

    FORCE_INLINE WORD ReadPortWord(const WORD port) {
        const BYTE lo = ReadPort(port);
        const BYTE hi = ReadPort(port + 1);
        return (hi << 8) | lo;
    }

    FORCE_INLINE void WritePort(const WORD port, const BYTE value) {
        if (portDevice != nullptr)
            portDevice->Write(port, value);
    }

    FORCE_INLINE void WritePortWord(const WORD port, const WORD value) {
        WritePort(port, value & 0xFF);
        WritePort(port + 1, (value >> 8) & 0xFF);
    }

    // MOD|REG|R/M control byte principles
    //
    //
    // MOD Bits 6-7 (mode); determines how R/M field is interpreted
    //
    // 00 Use R/M Table 1 for R/M operand
    // 01 Use R/M Table 2 with 8-bit displacement
    // 10 Use R/M Table 2 with 16-bit displacement
    // 11 Two register instruction; use REG table
    //
    //
    // REG Bits 3-5 (register) or SREG (Seg register) (Mod = 11)
    //
    // REG | w=0 | w=1 | // SREG
    // 000 | AL  | AX  | // 000 ES
    // 001 | CL  | CX  | // 001 CS
    // 010 | DL  | DX  | // 010 SS
    // 011 | BL  | BX  | // 110 DS
    // 100 | AH  | SP
    // 101 | CH  | BP
    // 110 | DH  | SI
    // 111 | BH  | DI
    //
    //
    // R/M Bits 0-2 (register/memory)
    //
    // R/M Table 1 (Mod = 00)
    // 000 [BX+SI]
    // 001 [BX+DI]
    // 010 [BP+SI]
    // 011 [BP+DI]
    // 100    [SI]
    // 101    [DI]
    // 110  Direct
    // 111    [BX]
    //
    // R/M Table 2 (Mod = 01 || Mod = 10) Add DISP to register specified
    // 000 [BX+SI] + 1 or 2 bytes of disp
    // 001 [BX+DI] + 1 or 2 bytes of disp
    // 010 [BP+SI] + 1 or 2 bytes of disp
    // 011 [BP+DI] + 1 or 2 bytes of disp
    // 100    [SI] + 1 or 2 bytes of disp
    // 101    [DI] + 1 or 2 bytes of disp
    // 110    [BP] + 1 or 2 bytes of disp
    // 111    [BX] + 1 or 2 bytes of disp
    //
    // R/M Table 3 (Mod = 11)
    //
    // REG | w=0 | w=1
    // 000 | AL  | AX
    // 001 | CL  | CX
    // 010 | DL  | DX
    // 011 | BL  | BX
    // 100 | AH  | SP
    // 101 | CH  | BP
    // 110 | DH  | SI
    // 111 | BH  | DI

    template<typename T>
    InstructionData<T> GetInstructionDataNoFetch(const OperandSize operandSize, const InstructionDirection direction, const ModRegByte modReg) {
        InstructionData<T> instructionData;

        // Pre-calculate target registers pointers
        void *regRegPtr = operandSize == OperandSize::BYTE ?
                          (void *) GetRegBytePtr(modReg.reg) :
                          (void *) GetRegWordPtr(modReg.reg);
        void *rmRegPtr = operandSize == OperandSize::BYTE ?
                         (void *) GetRegBytePtr(modReg.rm) :
                         (void *) GetRegWordPtr(modReg.rm);

        // Reg-Reg instructions
        if (modReg.mod == 0b11) {
            OperandType regOperands = OperandType::Reg;
            instructionData.leftOp.type = instructionData.rightOp.type = regOperands;
            // MemReg_Imm instruction direction in this branch covers only Register destination
            // Only one operand needed if instruction direction is MemReg_Imm
            // (REG is the group opcode extension there, so the r/m field is the operand)
            if (direction == InstructionDirection::MemReg_Imm) {
                instructionData.leftOp.operand.reg = rmRegPtr;
                return instructionData;
            }

            // MemReg_Reg: r/m is the destination (E,G); Reg_MemReg: REG is the destination (G,E)
            instructionData.leftOp.operand.reg =
                    direction == InstructionDirection::Reg_MemReg ? regRegPtr : rmRegPtr;
            instructionData.rightOp.operand.reg =
                    direction == InstructionDirection::Reg_MemReg ? rmRegPtr : regRegPtr;
            return instructionData;
        }
        // Mem-Reg or Reg-Mem instructions
        else {
            OperandInfo<T> op1;
            op1.type = OperandType::Mem;
            op1.operand.mem = GetModRegAddress(modReg);

            // MemReg_Imm instruction direction in this branch covers only Memory destination
            // Only one operand needed if instruction direction is MemReg_Imm
            if (direction == InstructionDirection::MemReg_Imm) {
                instructionData.leftOp = op1;
                return instructionData;
            }

            OperandInfo<T> op2;
            op2.type = OperandType::Reg;
            op2.operand.reg = regRegPtr;

            instructionData.leftOp = direction == InstructionDirection::MemReg_Reg ? op1 : op2;
            instructionData.rightOp = direction == InstructionDirection::MemReg_Reg ? op2 : op1;
            return instructionData;
        }
    }

    template<typename T>
    InstructionData<T> GetInstructionData(const OperandSize operandSize, const InstructionDirection direction) {
        const BYTE modByte = FetchModRM();
        const ModRegByte modReg = ModRegByte(modByte);
        return GetInstructionDataNoFetch<T>(operandSize, direction, modReg);
    }

    I8086_MemoryAddress GetModRegAddress(const ModRegByte &modReg) {
        switch (modReg.rm) {
            case 0b000:
                return GetBasedIndexedAddress(&BX, &SI, modReg.mod);
            case 0b001:
                return GetBasedIndexedAddress(&BX, &DI, modReg.mod);
            case 0b010:
                return GetBasedIndexedAddress(&BP, &SI, modReg.mod);
            case 0b011:
                return GetBasedIndexedAddress(&BP, &DI, modReg.mod);
            case 0b100:
                return GetIndexedAddress(SI, modReg.mod);
            case 0b101:
                return GetIndexedAddress(DI, modReg.mod);
            case 0b110:
                return (modReg.mod != 0) ? // special case for 110
                       GetBasedAddress(BP, modReg.mod) :
                       GetDirectAddress();
            case 0b111:
                return GetBasedAddress(BX, modReg.mod);
        }
        assert(false && "unreachable ModRM addressing mode");
        return {};
    }

    // BP-based effective addresses default to SS unless an explicit segment
    // override prefix was present for this instruction.
    FORCE_INLINE I8086_SegmentRegister GetDefaultSegment(const WORD *baseRegister) const {
        if (!segmentOverrideActive && baseRegister == &BP)
            return I8086_SegmentRegister::SS;
        return currentSegment;
    }

    // Fetch a ModRM displacement. Mod=01 carries a signed 8-bit value which
    // must be sign-extended before it is added to the 16-bit base/index.
    FORCE_INLINE WORD FetchDisplacement(const BYTE dispSize) {
        if (dispSize == 1)
            return static_cast<WORD>(static_cast<SWORD>(static_cast<SBYTE>(Fetch<BYTE>())));
        if (dispSize == 2)
            return Fetch<WORD>();
        return 0;
    }

    // Addressing modes
    // Direct addressing mode
    // Effective address is taken directly from the displacement field of the instruction
    // Takes 6 cycles
    FORCE_INLINE I8086_MemoryAddress GetDirectAddress() {
        const WORD offset = Fetch<WORD>();
        // Intel 8086 Family User's Manual, Table 2-20: displacement only = 6.
        AddCycles(I8086Cycles::EA_Direct);
        return {offset, GetSegmentValue(currentSegment)};
    }

    // Base addressing mode
    // The effective address is the sum of a displacement value and the content of base registers BX or BP
    // Takes 5 cycles
    // Additional 4 cycles if displacement presented
    FORCE_INLINE I8086_MemoryAddress GetBasedAddress(const WORD &baseRegister, const BYTE dispSize = 0) {
        const WORD disp = FetchDisplacement(dispSize);
        // Table 2-20: base/index only = 5, base/index + displacement = 9.
        AddCycles(dispSize != 0 ? I8086Cycles::EA_BaseOrIndexDisp
                                : I8086Cycles::EA_BaseOrIndex);

        // if BP was chosen as a Base register, SS is the default segment register
        // unless a segment override prefix is present
        // See "The 8086 Family Users Manual", p.93 BaseAddressing section
        const I8086_SegmentRegister realSegment = GetDefaultSegment(&baseRegister);
        return {static_cast<WORD>(baseRegister + disp), GetSegmentValue(realSegment)};
    }

    // Indexed addressing mode
    // The effective address is the sum of a displacement value and the content of index registers SI or DI
    // Takes 5 cycles
    // Additional 4 cycles if displacement presented
    FORCE_INLINE I8086_MemoryAddress GetIndexedAddress(const WORD &indexRegister, const BYTE dispSize = 0) {
        const WORD disp = FetchDisplacement(dispSize);
        // Table 2-20: base/index only = 5, base/index + displacement = 9.
        AddCycles(dispSize != 0 ? I8086Cycles::EA_BaseOrIndexDisp
                                : I8086Cycles::EA_BaseOrIndex);
        return {static_cast<WORD>(indexRegister + disp), GetSegmentValue(currentSegment)};
    }

    // Based Indexed addressing mode
    // The effective address that is the sum of a base register (BP/BX), an index register (SI/DI) and a displacement
    // Takes 7 cycles for BP+DI / BX+SI
    // Takes 8 cycles for BP+SI / BX+DI
    // Additional 4 cycles if displacement presented
    FORCE_INLINE I8086_MemoryAddress GetBasedIndexedAddress(const WORD *baseRegister, const WORD *indexRegister, const BYTE dispSize = 0) {
        const WORD disp = FetchDisplacement(dispSize);
        // Table 2-20: BP+DI / BX+SI = 7, BP+SI / BX+DI = 8, +disp = 11 / 12.
        const bool slowPair = (baseRegister == &BP && indexRegister == &SI) ||
                              (baseRegister == &BX && indexRegister == &DI);
        U32 ea = slowPair ? I8086Cycles::EA_BasedIndexedBPSIBXDI
                          : I8086Cycles::EA_BasedIndexedBPDIBXSI;
        if (dispSize != 0)
            ea += I8086Cycles::EA_DisplacementExtra;
        AddCycles(ea);
        const WORD offset = static_cast<WORD>(*baseRegister + *indexRegister + disp);
        return {offset, GetSegmentValue(GetDefaultSegment(baseRegister))};
    }

    // REG | R/M should be passed
    BYTE *GetRegBytePtr(const BYTE modByte) {
        assert(modByte <= 7);
        BYTE *regTable[] = {&AL, &CL, &DL, &BL, &AH, &CH, &DH, &BH};
        return regTable[modByte];
    }

    // REG | R/M should be passed
    WORD *GetRegWordPtr(const BYTE modByte) {
        assert(modByte <= 7);
        // Must NOT be static: the addresses are members of *this* CPU. A
        // function-local static would freeze the first instance's registers
        // and make every later I8086 object decode to stale pointers.
        WORD *regTable[] = {&AX, &CX, &DX, &BX, &SP, &BP, &SI, &DI};
        return regTable[modByte];
    }

    // REG | R/M should be passed
    WORD *GetSRegWordPtr(const BYTE modByte) {
        assert(modByte <= 3);
        WORD *regTable[] = {&ES, &CS, &SS, &DS};
        return regTable[modByte];
    }

private:
    IO_Device<WORD> *portDevice = nullptr;
    StopPredicate stopPredicate = nullptr;
};

template<typename T>
FORCE_INLINE void OperandInfo<T>::set(I8086 &cpu, const T value) const {
    if (type == OperandType::Reg)
        *static_cast<T *>(operand.reg) = value;
    else
        cpu.WriteSegmented<T>(operand.mem.offset, operand.mem.segment, value);
}

template<typename T>
FORCE_INLINE T OperandInfo<T>::get(I8086 &cpu) const {
    if (type == OperandType::Reg)
        return *static_cast<const T *>(operand.reg);
    return cpu.ReadSegmented<T>(operand.mem.offset, operand.mem.segment);
}

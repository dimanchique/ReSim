#include <gtest/gtest.h>
#include <initializer_list>

#include "I8086.h"
#include "I8086_TestHelpers.h"
#include "bus.h"
#include "memory.h"

// End-to-end tests for the 8086 string instructions. As in Integration_Tests.cpp
// the programs below are raw opcode bytes written through a load() helper, and
// the CPU is driven by Run() so the decoder/table cannot hide a fixture bug.
// Code is fetched from CS:0x1000 (physical 0x11000); DS/ES/SS are 0, so data
// addressed through those segments lives at low physical addresses.
class I8086_StringFixture : public testing::Test {
protected:
    Memory<DWORD> mem{1024 * 1024};
    I8086 cpu{};
    Bus<DWORD> bus{};

    static constexpr WORD CODE_OFFSET = 0x1000;

    DWORD phys(WORD offset) const { return EFFECTIVE_ADDRESS(offset, cpu.CS); }

    void prepare() {
        cpu.CS = 0x1000;
        cpu.DS = 0x0000;
        cpu.SS = 0x0000;
        cpu.ES = 0x0000;
        cpu.PC = CODE_OFFSET;
        // Reset vector used by Run() is a real memory read.
        mem.Write(0xFFFC, CODE_OFFSET & 0xFF);
        mem.Write(0xFFFD, CODE_OFFSET >> 8);
    }

    void SetUp() override {
        mem.Reset();
        cpu.Reset();
        cpu.SetStopPredicate(&I8086_StopAtHlt);
        bus.Attach(&mem, 0x0000, 0x000FFFFF);
        cpu.SetBusInstance(&bus);
        prepare();
    }

    void load(std::initializer_list<BYTE> bytes, WORD offset = CODE_OFFSET) {
        DWORD address = phys(offset);
        for (BYTE b : bytes) mem.Write(address++, b);
    }
};

TEST_F(I8086_StringFixture, STOSB_Forward_WritesALToES_DI_AndIncrementsDI) {
    load({0xAA, 0xF4});  // STOSB ; HLT
    cpu.AL = 0x5A;
    cpu.DI = 0x0200;
    cpu.Status.D(0);

    cpu.RunUnpaced();

    EXPECT_EQ(mem.Read(0x0200), 0x5A) << "STOSB must store AL into ES:[DI]";
    EXPECT_EQ(cpu.DI, 0x0201u) << "DF=0 must increment DI by one";
}

TEST_F(I8086_StringFixture, STOSB_Backward_DecrementsDI) {
    load({0xAA, 0xF4});  // STOSB ; HLT
    cpu.AL = 0xA5;
    cpu.DI = 0x0200;
    cpu.Status.D(1);

    cpu.RunUnpaced();

    EXPECT_EQ(mem.Read(0x0200), 0xA5) << "store still goes to the original ES:[DI]";
    EXPECT_EQ(cpu.DI, 0x01FFu) << "DF=1 must decrement DI by one";
}

TEST_F(I8086_StringFixture, STOSW_Forward_WritesAXLittleEndianAndAddsTwoToDI) {
    load({0xAB, 0xF4});  // STOSW ; HLT
    cpu.AX = 0x1234;
    cpu.DI = 0x0300;
    cpu.Status.D(0);

    cpu.RunUnpaced();

    EXPECT_EQ(mem.Read(0x0300), 0x34) << "low byte of AX goes to the lower address";
    EXPECT_EQ(mem.Read(0x0301), 0x12) << "high byte of AX goes to the next address";
    EXPECT_EQ(cpu.DI, 0x0302u) << "DF=0 must increment DI by two";
}

TEST_F(I8086_StringFixture, STOSW_Backward_SubtractsTwoFromDI) {
    load({0xAB, 0xF4});  // STOSW ; HLT
    cpu.AX = 0xBEEF;
    cpu.DI = 0x0302;
    cpu.Status.D(1);

    cpu.RunUnpaced();

    EXPECT_EQ(mem.Read(0x0302), 0xEF);
    EXPECT_EQ(mem.Read(0x0303), 0xBE);
    EXPECT_EQ(cpu.DI, 0x0300u) << "DF=1 must decrement DI by two";
}

TEST_F(I8086_StringFixture, LODSB_LoadsALFromDS_SI_AndPreservesFlags) {
    load({0xAC, 0xF4});  // LODSB ; HLT
    cpu.SI = 0x0400;
    mem.Write(0x0400, 0x78);
    cpu.Status.Value = 0x08FD;  // all condition flags set, DF=0
    const WORD flagsBefore = cpu.Status.Value;

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.AL, 0x78) << "LODSB must load AL from DS:[SI]";
    EXPECT_EQ(cpu.SI, 0x0401u) << "DF=0 must increment SI by one";
    EXPECT_EQ(cpu.Status.Value, flagsBefore) << "LODSB must not affect any flag";
}

TEST_F(I8086_StringFixture, LODSW_LoadsAXFromDS_SI_AndPreservesFlags) {
    load({0xAD, 0xF4});  // LODSW ; HLT
    cpu.SI = 0x0402;
    mem.Write(0x0402, 0xCD);
    mem.Write(0x0403, 0xAB);
    cpu.Status.Value = 0x08FD;  // DF=0
    cpu.Status.D(1);           // exercise backward stepping as well
    const WORD flagsBefore = cpu.Status.Value;

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.AX, 0xABCD) << "LODSW must load AX little-endian from DS:[SI]";
    EXPECT_EQ(cpu.SI, 0x0400u) << "DF=1 must decrement SI by two";
    EXPECT_EQ(cpu.Status.Value, flagsBefore) << "LODSW must not affect any flag";
}

TEST_F(I8086_StringFixture, CMPSB_EqualSetsZFAndAdvancesBothPointers) {
    load({0xA6, 0xF4});  // CMPSB ; HLT
    cpu.SI = 0x0500;
    cpu.DI = 0x0600;
    mem.Write(0x0500, 0x42);
    mem.Write(0x0600, 0x42);
    cpu.Status.Z(0);  // pre-set opposite values so the compare must update them
    cpu.Status.C(1);

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.Status.Z(), 1) << "equal bytes must set ZF";
    EXPECT_EQ(cpu.Status.C(), 0) << "equal bytes must clear CF";
    EXPECT_EQ(cpu.SI, 0x0501u);
    EXPECT_EQ(cpu.DI, 0x0601u);
    EXPECT_EQ(mem.Read(0x0500), 0x42) << "CMPSB must not write back the source";
    EXPECT_EQ(mem.Read(0x0600), 0x42) << "CMPSB must not write back the destination";
}

TEST_F(I8086_StringFixture, CMPSB_UnequalClearsZFAndSetsCFWithoutWritingBack) {
    load({0xA6, 0xF4});  // CMPSB ; HLT
    cpu.SI = 0x0500;
    cpu.DI = 0x0600;
    mem.Write(0x0500, 0x10);
    mem.Write(0x0600, 0x20);
    cpu.Status.Z(1);  // 0x10 - 0x20 borrows: ZF=0, CF=1
    cpu.Status.C(0);

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.Status.Z(), 0) << "unequal bytes must clear ZF";
    EXPECT_EQ(cpu.Status.C(), 1) << "0x10 - 0x20 must borrow";
    EXPECT_EQ(cpu.SI, 0x0501u);
    EXPECT_EQ(cpu.DI, 0x0601u);
    EXPECT_EQ(mem.Read(0x0500), 0x10);
    EXPECT_EQ(mem.Read(0x0600), 0x20);
}

TEST_F(I8086_StringFixture, SCASB_EqualSetsZFAndAdvancesDIWithoutWritingBack) {
    load({0xAE, 0xF4});  // SCASB ; HLT
    cpu.AL = 0x42;
    cpu.DI = 0x0700;
    mem.Write(0x0700, 0x42);
    cpu.Status.Z(0);

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.Status.Z(), 1) << "AL equal to ES:[DI] must set ZF";
    EXPECT_EQ(cpu.DI, 0x0701u) << "DF=0 must increment DI by one";
    EXPECT_EQ(mem.Read(0x0700), 0x42) << "SCASB must not modify the scanned byte";
}

TEST_F(I8086_StringFixture, SCASB_UnequalClearsZFAndAdvancesDI) {
    load({0xAE, 0xF4});  // SCASB ; HLT
    cpu.AL = 0x42;
    cpu.DI = 0x0700;
    mem.Write(0x0700, 0x24);
    cpu.Status.Z(1);

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.Status.Z(), 0) << "AL unequal to ES:[DI] must clear ZF";
    EXPECT_EQ(cpu.DI, 0x0701u);
    EXPECT_EQ(mem.Read(0x0700), 0x24);
}

TEST_F(I8086_StringFixture, MOVSB_UsesDSForSourceAndESForDestination) {
    // DS=0x1000, ES=0: source and destination are far apart in physical memory.
    load({0xA4, 0xF4});  // MOVSB ; HLT
    cpu.DS = 0x1000;
    cpu.ES = 0x0000;
    cpu.SI = 0x0200;  // DS:[SI] -> physical 0x10200
    cpu.DI = 0x0300;  // ES:[DI] -> physical 0x00300
    mem.Write(0x10200, 0x77);
    cpu.Status.D(0);
    const WORD flagsBefore = cpu.Status.Value;

    cpu.RunUnpaced();

    EXPECT_EQ(mem.Read(0x00300), 0x77) << "destination byte must be written through ES";
    EXPECT_EQ(mem.Read(0x10200), 0x77) << "source byte must not be modified";
    EXPECT_EQ(cpu.SI, 0x0201u);
    EXPECT_EQ(cpu.DI, 0x0301u);
    EXPECT_EQ(cpu.Status.Value, flagsBefore) << "MOVSB must not affect any flag";
}

// On the 8086 a segment override is allowed on the string *source*; the
// destination of STOS/MOVS remains ES. Here LODSB with an ES prefix must read
// ES:[SI], not DS:[SI].
TEST_F(I8086_StringFixture, LODSB_WithESOverride_ReadsFromES) {
    load({0x26, 0xAC, 0xF4});  // ES: LODSB ; HLT
    cpu.DS = 0x0000;
    cpu.ES = 0x1000;
    cpu.SI = 0x0200;
    mem.Write(0x0200, 0x11);    // DS:[SI]
    mem.Write(0x10200, 0x77);   // ES:[SI]

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.AL, 0x77) << "LODSB source must honour the ES override";
    EXPECT_EQ(cpu.SI, 0x0201u);
}

#include <gtest/gtest.h>
#include <initializer_list>

#include "I8086.h"
#include "I8086_TestHelpers.h"
#include "bus.h"
#include "memory.h"

// REP/REPE/REPNE tests use the same raw-opcode fixture as Integration_Tests.cpp.
// A REP instruction executes one iteration per Step(); Run() keeps stepping
// until HLT. While iterations remain, PC stays at the instruction start so an
// interrupt can be taken between iterations and IRET resumes the REP.
class I8086_RepFixture : public testing::Test {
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

TEST_F(I8086_RepFixture, REP_MOVSB_CopiesCXBytesAndClearsCX) {
    load({0xF3, 0xA4, 0xF4});  // REP MOVSB ; HLT
    const BYTE src[4] = {0x11, 0x22, 0x33, 0x44};
    for (int i = 0; i < 4; ++i) mem.Write(0x0200 + i, src[i]);
    cpu.SI = 0x0200;
    cpu.DI = 0x0400;
    cpu.CX = 4;
    cpu.Status.D(0);

    cpu.RunUnpaced();

    for (int i = 0; i < 4; ++i)
        EXPECT_EQ(mem.Read(0x0400 + i), src[i]) << "byte " << i << " was not copied";
    EXPECT_EQ(cpu.SI, 0x0204u) << "SI must advance once per copied byte";
    EXPECT_EQ(cpu.DI, 0x0404u) << "DI must advance once per copied byte";
    EXPECT_EQ(cpu.CX, 0u) << "CX is decremented once per iteration";
}

TEST_F(I8086_RepFixture, REP_MOVSW_CopiesCXWordsAndAdvancesIndexesByFour) {
    load({0xF3, 0xA5, 0xF4});  // REP MOVSW ; HLT
    mem.Write(0x0200, 0x34);
    mem.Write(0x0201, 0x12);
    mem.Write(0x0202, 0x78);
    mem.Write(0x0203, 0x56);
    cpu.SI = 0x0200;
    cpu.DI = 0x0400;
    cpu.CX = 2;
    cpu.Status.D(0);

    cpu.RunUnpaced();

    EXPECT_EQ(mem.Read(0x0400), 0x34);
    EXPECT_EQ(mem.Read(0x0401), 0x12);
    EXPECT_EQ(mem.Read(0x0402), 0x78);
    EXPECT_EQ(mem.Read(0x0403), 0x56);
    EXPECT_EQ(cpu.SI, 0x0204u) << "each word iteration advances SI by two";
    EXPECT_EQ(cpu.DI, 0x0404u) << "each word iteration advances DI by two";
    EXPECT_EQ(cpu.CX, 0u);
}

TEST_F(I8086_RepFixture, REP_STOSB_FillsCXBytesFromAL) {
    load({0xF3, 0xAA, 0xF4});  // REP STOSB ; HLT
    cpu.AL = 0x5C;
    cpu.DI = 0x0500;
    cpu.CX = 3;
    cpu.Status.D(0);

    cpu.RunUnpaced();

    EXPECT_EQ(mem.Read(0x0500), 0x5C);
    EXPECT_EQ(mem.Read(0x0501), 0x5C);
    EXPECT_EQ(mem.Read(0x0502), 0x5C);
    EXPECT_EQ(mem.Read(0x0503), 0xFF) << "exactly CX bytes must be stored";
    EXPECT_EQ(cpu.DI, 0x0503u);
    EXPECT_EQ(cpu.CX, 0u);
}

TEST_F(I8086_RepFixture, REPE_CMPSB_StopsOnFirstUnequalByte) {
    load({0xF3, 0xA6, 0xF4});  // REPE CMPSB ; HLT
    const BYTE src[4] = {0x10, 0x20, 0x30, 0x40};
    const BYTE dst[4] = {0x10, 0x20, 0x99, 0x40};
    for (int i = 0; i < 4; ++i) {
        mem.Write(0x0200 + i, src[i]);
        mem.Write(0x0400 + i, dst[i]);
    }
    cpu.SI = 0x0200;
    cpu.DI = 0x0400;
    cpu.CX = 4;
    cpu.Status.D(0);

    cpu.RunUnpaced();

    // Two equal pairs, then the third pair differs: three iterations executed.
    EXPECT_EQ(cpu.Status.Z(), 0) << "REPE stops with ZF clear on mismatch";
    EXPECT_EQ(cpu.CX, 1u) << "CX must count only the three compared pairs";
    EXPECT_EQ(cpu.SI, 0x0203u);
    EXPECT_EQ(cpu.DI, 0x0403u);
    EXPECT_EQ(mem.Read(0x0202), 0x30) << "CMPSB must not alter either operand";
    EXPECT_EQ(mem.Read(0x0402), 0x99);
}

TEST_F(I8086_RepFixture, REPNE_CMPSB_StopsOnFirstEqualByte) {
    load({0xF2, 0xA6, 0xF4});  // REPNE CMPSB ; HLT
    const BYTE src[4] = {0x10, 0x20, 0x30, 0x40};
    const BYTE dst[4] = {0x99, 0x20, 0x88, 0x40};
    for (int i = 0; i < 4; ++i) {
        mem.Write(0x0200 + i, src[i]);
        mem.Write(0x0400 + i, dst[i]);
    }
    cpu.SI = 0x0200;
    cpu.DI = 0x0400;
    cpu.CX = 4;
    cpu.Status.D(0);

    cpu.RunUnpaced();

    // First pair differs (continue), second pair matches (stop): two iterations.
    EXPECT_EQ(cpu.Status.Z(), 1) << "REPNE stops with ZF set on a match";
    EXPECT_EQ(cpu.CX, 2u) << "CX must count only the two compared pairs";
    EXPECT_EQ(cpu.SI, 0x0202u);
    EXPECT_EQ(cpu.DI, 0x0402u);
    EXPECT_EQ(mem.Read(0x0201), 0x20);
    EXPECT_EQ(mem.Read(0x0401), 0x20);
}

TEST_F(I8086_RepFixture, REPNE_SCASB_StopsWhenALMatchesScannedByte) {
    load({0xF2, 0xAE, 0xF4});  // REPNE SCASB ; HLT
    const BYTE scanned[4] = {0x10, 0x20, 0x30, 0x40};
    for (int i = 0; i < 4; ++i) mem.Write(0x0600 + i, scanned[i]);
    cpu.AL = 0x30;
    cpu.DI = 0x0600;
    cpu.CX = 4;
    cpu.Status.D(0);

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.Status.Z(), 1) << "REPNE SCASB stops when AL equals ES:[DI]";
    EXPECT_EQ(cpu.CX, 1u) << "three bytes were scanned before the match";
    EXPECT_EQ(cpu.DI, 0x0603u) << "DI points just past the matching byte";
    EXPECT_EQ(mem.Read(0x0602), 0x30) << "SCASB must not modify the scanned byte";
}

TEST_F(I8086_RepFixture, REP_MOVSB_WithZeroCX_DoesNotExecute) {
    load({0xF3, 0xA4, 0xF4});  // REP MOVSB ; HLT
    mem.Write(0x0200, 0xAA);
    cpu.SI = 0x0200;
    cpu.DI = 0x0400;
    cpu.CX = 0;
    cpu.Status.D(0);

    cpu.RunUnpaced();

    EXPECT_EQ(mem.Read(0x0400), 0xFF) << "no byte may be copied when CX is zero";
    EXPECT_EQ(cpu.SI, 0x0200u) << "SI must be untouched";
    EXPECT_EQ(cpu.DI, 0x0400u) << "DI must be untouched";
    EXPECT_EQ(cpu.CX, 0u);
}

TEST_F(I8086_RepFixture, LOCK_Prefix_MOVSB_RunsOnceAndLeavesCXAlone) {
    load({0xF0, 0xA4, 0xF4});  // LOCK MOVSB ; HLT
    mem.Write(0x0200, 0x5A);
    cpu.SI = 0x0200;
    cpu.DI = 0x0400;
    cpu.CX = 3;
    cpu.Status.D(0);

    cpu.RunUnpaced();

    EXPECT_EQ(mem.Read(0x0400), 0x5A) << "LOCK must be consumed, then MOVSB runs once";
    EXPECT_EQ(mem.Read(0x0401), 0xFF) << "LOCK must not turn MOVSB into a repeat";
    EXPECT_EQ(cpu.SI, 0x0201u);
    EXPECT_EQ(cpu.DI, 0x0401u);
    EXPECT_EQ(cpu.CX, 3u) << "LOCK is not a repeat prefix";
}

TEST_F(I8086_RepFixture, REP_MOVSB_ExecutesOneIterationPerStep) {
    load({0xF3, 0xA4, 0xF4});  // REP MOVSB ; HLT
    mem.Write(0x0200, 0x11);
    mem.Write(0x0201, 0x22);
    mem.Write(0x0202, 0x33);
    cpu.SI = 0x0200;
    cpu.DI = 0x0400;
    cpu.CX = 3;
    cpu.Status.D(0);
    cpu.cycles = 0;

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, CODE_OFFSET) << "PC stays on the REP until it completes";
    EXPECT_EQ(cpu.CX, 2u);
    EXPECT_EQ(cpu.SI, 0x0201u);
    EXPECT_EQ(cpu.DI, 0x0401u);
    EXPECT_EQ(cpu.cycles, static_cast<U32>(I8086Cycles::RepeatPerIteration[0xA4]));

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, CODE_OFFSET);
    EXPECT_EQ(cpu.CX, 1u);
    EXPECT_EQ(cpu.SI, 0x0202u);
    EXPECT_EQ(cpu.DI, 0x0402u);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);
    EXPECT_EQ(cpu.PC, CODE_OFFSET + 2) << "the final iteration advances past REP";
    EXPECT_EQ(cpu.CX, 0u);
    EXPECT_EQ(cpu.SI, 0x0203u);
    EXPECT_EQ(cpu.DI, 0x0403u);
    EXPECT_EQ(cpu.cycles, static_cast<U32>(I8086Cycles::PrefixCycles +
                                           I8086Cycles::RepeatConstant[0xA4] +
                                           I8086Cycles::RepeatPerIteration[0xA4] * 3u));

    EXPECT_EQ(mem.Read(0x0400), 0x11);
    EXPECT_EQ(mem.Read(0x0401), 0x22);
    EXPECT_EQ(mem.Read(0x0402), 0x33);

    ASSERT_EQ(cpu.Step(), StepResult::Stopped);
    EXPECT_EQ(cpu.PC, CODE_OFFSET + 3);
}

TEST_F(I8086_RepFixture, REP_MOVSB_CanBeInterruptedBetweenIterations) {
    load({0xF3, 0xA4, 0xF4});  // REP MOVSB ; HLT
    mem.Write(0x0200, 0x11);
    mem.Write(0x0201, 0x22);
    const WORD vectorAddress = 0x08 * 4;
    mem.Write(vectorAddress, 0x00);
    mem.Write(vectorAddress + 1, 0x02);   // handler IP = 0x0200
    mem.Write(vectorAddress + 2, cpu.CS & 0xFF);
    mem.Write(vectorAddress + 3, cpu.CS >> 8);
    mem.Write(EFFECTIVE_ADDRESS(0x0200, cpu.CS), 0xCF);  // IRET
    cpu.SS = 0x2000;
    cpu.SP = 0x1000;
    cpu.SI = 0x0200;
    cpu.DI = 0x0400;
    cpu.CX = 2;
    cpu.Status.D(0);
    cpu.Status.I(1);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // first iteration
    EXPECT_EQ(cpu.CX, 1u);
    EXPECT_EQ(cpu.PC, CODE_OFFSET);

    cpu.RequestInterrupt(0x08);
    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // interrupt taken before iteration 2
    EXPECT_EQ(cpu.PC, 0x0200);
    EXPECT_EQ(cpu.CS, CODE_OFFSET);
    EXPECT_EQ(cpu.lastTrapVector, 0x08);
    EXPECT_EQ(cpu.CX, 1u) << "an interrupt must not consume a remaining iteration";
    EXPECT_EQ(cpu.SI, 0x0201u);
    EXPECT_EQ(cpu.DI, 0x0401u);
    const DWORD frameIp = EFFECTIVE_ADDRESS(0x1000 - 6, cpu.SS);
    EXPECT_EQ(cpu.Read<WORD>(frameIp), CODE_OFFSET)
        << "the interrupt frame must return to the suspended REP";

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // IRET
    EXPECT_EQ(cpu.PC, CODE_OFFSET);
    EXPECT_EQ(cpu.CS, CODE_OFFSET);

    ASSERT_EQ(cpu.Step(), StepResult::Ok);  // remaining iteration completes REP
    EXPECT_EQ(cpu.PC, CODE_OFFSET + 2);
    EXPECT_EQ(cpu.CX, 0u);
    EXPECT_EQ(cpu.SI, 0x0202u);
    EXPECT_EQ(cpu.DI, 0x0402u);
    EXPECT_EQ(mem.Read(0x0400), 0x11);
    EXPECT_EQ(mem.Read(0x0401), 0x22);
}

#include <gtest/gtest.h>
#include <iomanip>
#include <initializer_list>

#include "I8086.h"
#include "I8086_TestHelpers.h"
#include "bus.h"
#include "memory.h"

// ESC (D8-DF) is a coprocessor escape: it must swallow its ModRM byte and any
// following displacement but must not change architectural state. Step() is
// used here so PC can be inspected immediately after the ESC, before HLT.
class I8086_EscFixture : public testing::Test {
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
        cpu.escCount = 0;  // each test starts from a clean counter
    }

    void load(std::initializer_list<BYTE> bytes, WORD offset = CODE_OFFSET) {
        DWORD address = phys(offset);
        for (BYTE b : bytes) mem.Write(address++, b);
    }
};

TEST_F(I8086_EscFixture, D8_Mod00_Rm111_ConsumesOpcodeAndModRMOnly) {
    load({0xD8, 0x07, 0xF4});  // ESC D8, [BX] ; HLT  (ModRM 07 = mod 00, rm 111)
    cpu.BX = 0x0200;

    ASSERT_TRUE(cpu.Step() == StepResult::Ok) << "ESC must decode successfully";

    EXPECT_EQ(cpu.PC, CODE_OFFSET + 2u) << "only opcode and ModRM are consumed";
    EXPECT_EQ(cpu.escCount, 1u) << "each ESC increments the global counter";
    EXPECT_EQ(cpu.BX, 0x0200u) << "ESC must not modify registers";
    EXPECT_EQ(mem.Read(0x0200), 0xFF) << "ESC must not write to the addressed memory";
    EXPECT_TRUE(cpu.Step() == StepResult::Stopped) << "the following HLT must stop execution";
}

TEST_F(I8086_EscFixture, D9_Mod00_Rm110_ConsumesDirectAddressBytes) {
    load({0xD9, 0x06, 0x34, 0x12, 0xF4});  // ESC D9, [0x1234] ; HLT

    ASSERT_TRUE(cpu.Step() == StepResult::Ok) << "ESC with direct addressing must decode successfully";

    EXPECT_EQ(cpu.PC, CODE_OFFSET + 4u)
            << "opcode + ModRM + two displacement bytes are consumed";
    EXPECT_EQ(cpu.escCount, 1u);
    EXPECT_TRUE(cpu.Step() == StepResult::Stopped);
}

TEST_F(I8086_EscFixture, DA_Mod01_ConsumesDisp8Byte) {
    load({0xDA, 0x47, 0x10, 0xF4});  // ESC DA, [BX+0x10] ; HLT (ModRM 47 = mod 01)
    cpu.BX = 0x0300;

    ASSERT_TRUE(cpu.Step() == StepResult::Ok) << "ESC with an 8-bit displacement must decode successfully";

    EXPECT_EQ(cpu.PC, CODE_OFFSET + 3u) << "opcode + ModRM + one disp byte are consumed";
    EXPECT_EQ(cpu.escCount, 1u);
    EXPECT_TRUE(cpu.Step() == StepResult::Stopped);
}

TEST_F(I8086_EscFixture, AllEscapeOpcodesD8ThroughDFAreCounted) {
    // mod=11, rm=000: register form, so no displacement follows the ModRM.
    for (BYTE opcode = 0xD8; opcode <= 0xDF; ++opcode) {
        cpu.PC = CODE_OFFSET;
        load({opcode, 0xC0, 0xF4});
        ASSERT_TRUE(cpu.Step() == StepResult::Ok) << "opcode 0x" << std::hex << static_cast<int>(opcode);
        EXPECT_EQ(cpu.PC, CODE_OFFSET + 2u)
                << "opcode 0x" << std::hex << static_cast<int>(opcode)
                << " must consume exactly opcode + ModRM";
    }
    EXPECT_EQ(cpu.escCount, 8u) << "D8 through DF are eight distinct ESC opcodes";
}

TEST(I8086StateUnit, TrapAndEscStateIsPerCpu) {
    I8086 a{};
    I8086 b{};
    a.Reset();
    b.Reset();

    a.escCount = 3;
    a.lastTrapVector = 0x21;
    a.trapOccurred = true;

    EXPECT_EQ(b.escCount, 0u);
    EXPECT_EQ(b.lastTrapVector, 0xFFFFu);
    EXPECT_FALSE(b.trapOccurred);

    b.ResetTrapRecord();
    EXPECT_EQ(a.lastTrapVector, 0x21u);
    EXPECT_TRUE(a.trapOccurred);
}

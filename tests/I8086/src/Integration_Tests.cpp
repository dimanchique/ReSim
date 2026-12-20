#include <gtest/gtest.h>
#include <initializer_list>

#include "I8086.h"
#include "I8086_TestHelpers.h"
#include "bus.h"
#include "memory.h"

// End-to-end tests that execute real 8086 machine code. The existing suite
// synthesises ModRM bytes through ModRegByteConstructor; these tests instead
// write raw opcode bytes, so the decoder/table/direction bugs cannot hide
// behind a fixture that constructs the very bytes it later checks.
class I8086_IntegrationFixture : public testing::Test {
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
        cpu.PC = CODE_OFFSET;  // Step()-based tests do not read the reset vector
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

TEST_F(I8086_IntegrationFixture, ModRM_RegReg_EG_WritesRmRegister) {
    // 00 C7: ADD BH, AL  (reg=AL, rm=BH; E,G form writes r/m)
    load({0x00, 0xC7, 0xF4});
    cpu.AL = 0x10;
    cpu.BH = 0x20;
    cpu.RunUnpaced();
    EXPECT_EQ(cpu.BH, 0x30);
    EXPECT_EQ(cpu.AL, 0x10);
}

TEST_F(I8086_IntegrationFixture, ModRM_RegReg_GE_WritesRegRegister) {
    // 02 C7: ADD AL, BH  (G,E form writes reg)
    load({0x02, 0xC7, 0xF4});
    cpu.AL = 0x10;
    cpu.BH = 0x20;
    cpu.RunUnpaced();
    EXPECT_EQ(cpu.AL, 0x30);
    EXPECT_EQ(cpu.BH, 0x20);
}

TEST_F(I8086_IntegrationFixture, ModRM_Memory_GE_WritesRegister) {
    // 03 07: ADD AX, [BX]  (reg=AX, rm=[BX])
    load({0x03, 0x07, 0xF4});
    cpu.BX = 0x0100;
    cpu.AX = 0x0010;
    // [BX] is addressed through DS, not CS (DS == 0 here).
    mem.Write(0x0100, 0x55);
    mem.Write(0x0101, 0x00);
    cpu.RunUnpaced();
    EXPECT_EQ(cpu.AX, 0x0065);
}

TEST_F(I8086_IntegrationFixture, Group1_80_IsExecutable) {
    // 80 C0 01: ADD AL, 1
    load({0x80, 0xC0, 0x01, 0xF4});
    cpu.AL = 0x0F;
    cpu.RunUnpaced();
    EXPECT_EQ(cpu.AL, 0x10);
}

TEST_F(I8086_IntegrationFixture, Group1_83_SignExtendsImmediate) {
    // 83 C0 FF: ADD AX, -1 (sign-extended imm8)
    load({0x83, 0xC0, 0xFF, 0xF4});
    cpu.AX = 0x1000;
    cpu.RunUnpaced();
    EXPECT_EQ(cpu.AX, 0x0FFF);
}

TEST_F(I8086_IntegrationFixture, Group1_CmpDoesNotThrowAndSetsZ) {
    // 80 F8 05: CMP AL, 5
    load({0x80, 0xF8, 0x05, 0xF4});
    cpu.AL = 0x05;
    EXPECT_NO_THROW(cpu.RunUnpaced());
    EXPECT_EQ(cpu.AL, 0x05);
    EXPECT_EQ(cpu.Status.Z(), 1);
}

TEST_F(I8086_IntegrationFixture, BPPlusSI_DefaultsToSS) {
    // 8B 02: MOV AX, [BP+SI]. DS points elsewhere on purpose.
    load({0x8B, 0x02, 0xF4});
    cpu.DS = 0x1000;
    cpu.SS = 0x0000;
    cpu.BP = 0x0100;
    cpu.SI = 0x0010;
    // [BP+SI] defaults to SS (SS == 0 here), not CS or DS.
    mem.Write(0x0110, 0x34);
    mem.Write(0x0111, 0x12);
    cpu.RunUnpaced();
    EXPECT_EQ(cpu.AX, 0x1234);
}

TEST_F(I8086_IntegrationFixture, MOV_PreservesFlags) {
    // B8 34 12: MOV AX, 0x1234
    load({0xB8, 0x34, 0x12, 0xF4});
    cpu.Status.Value = 0x08FD;
    cpu.RunUnpaced();
    EXPECT_EQ(cpu.Status.C(), 1);
    EXPECT_EQ(cpu.Status.Z(), 1);
    EXPECT_EQ(cpu.Status.S(), 1);
    EXPECT_EQ(cpu.Status.P(), 1);
    EXPECT_EQ(cpu.Status.O(), 1);
    EXPECT_EQ(cpu.Status.A(), 1);
}

TEST_F(I8086_IntegrationFixture, LES_ReadsFarPointerFromMemory) {
    // C4 07: LES AX, [BX]
    load({0xC4, 0x07, 0xF4});
    cpu.BX = 0x0100;
    // [BX] is addressed through DS (DS == 0 here).
    mem.Write(0x0100, 0x78);
    mem.Write(0x0101, 0x56);
    mem.Write(0x0102, 0x34);
    mem.Write(0x0103, 0x12);
    cpu.RunUnpaced();
    EXPECT_EQ(cpu.AX, 0x5678);
    EXPECT_EQ(cpu.ES, 0x1234);
}

TEST_F(I8086_IntegrationFixture, FarIndirectJMP_LoadsCS) {
    // FF 2F: JMP FAR [BX]  (GRP5 /5 = JMP Mp)
    load({0xFF, 0x2F, 0xF4});
    cpu.BX = 0x0100;
    // The far pointer is read through DS (DS == 0 here).
    mem.Write(0x0100, 0x40);
    mem.Write(0x0101, 0x00);
    mem.Write(0x0102, 0x00);
    mem.Write(0x0103, 0x20);
    ASSERT_TRUE(cpu.Step() == StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x0040);
    EXPECT_EQ(cpu.CS, 0x2000);
}

TEST_F(I8086_IntegrationFixture, RET_PopsIP) {
    load({0xC3, 0xF4});
    cpu.SP = 0x0100;
    mem.Write(0x0100, 0x34);
    mem.Write(0x0101, 0x12);
    ASSERT_TRUE(cpu.Step() == StepResult::Ok);
    EXPECT_EQ(cpu.PC, 0x1234);
    EXPECT_EQ(cpu.SP, 0x0102);
}

TEST_F(I8086_IntegrationFixture, Group5_INC_WordRegisterDoesNotThrow) {
    // FF C0: INC AX  (GRP5 /0 with a register operand)
    load({0xFF, 0xC0, 0xF4});
    cpu.AX = 0x1234;
    EXPECT_NO_THROW(cpu.RunUnpaced());
    EXPECT_EQ(cpu.AX, 0x1235);
}

TEST_F(I8086_IntegrationFixture, DAA_FA_Produces60AndCarry) {
    load({0x27, 0xF4});  // DAA
    cpu.AL = 0xFA;
    cpu.RunUnpaced();
    EXPECT_EQ(cpu.AL, 0x60);
    EXPECT_EQ(cpu.Status.C(), 1);
}

TEST_F(I8086_IntegrationFixture, HLT_StopsWithoutCycleUnderflow) {
    load({0x90, 0xF4});  // NOP ; HLT
    const U32 cycles = cpu.RunUnpaced();
    EXPECT_LE(cycles, 64u);
    EXPECT_EQ(cpu.PC, CODE_OFFSET + 2);
}

TEST_F(I8086_IntegrationFixture, Reset_ClearsStopRequest) {
    cpu.Stop();
    cpu.Reset();
    prepare();
    load({0x90, 0xF4});
    const U32 cycles = cpu.RunUnpaced();
    EXPECT_LE(cycles, 64u);
    EXPECT_EQ(cpu.PC, CODE_OFFSET + 2);
}

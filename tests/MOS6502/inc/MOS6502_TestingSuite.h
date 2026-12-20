#pragma once
#include <gtest/gtest.h>
#include "MOS6502_OpCodes_Main.h"
#include "MOS6502.h"
#include "MOS6502_CycleReference.h"

class MOS6502_TestFixture : public testing::Test {
public:
    Memory<WORD> mem{64 * 1024};
    MOS6502 cpu{};
    Bus<WORD> bus{};

    U32 cyclesPassed = 0;
    U32 cyclesExpected = 0;

    WORD effectiveAddress = 0xFF00;

    void SetUp() override {
        mem.Reset();
        cpu.Reset();
        bus.Attach(&mem, 0x0000, 0xFFFF);
        cpu.SetBusInstance(&bus);
        cpu.SetStopPredicate([](const MOS6502 &state, const BYTE opCode) {
            return opCode == MOS6502_OpCodes_Main::RTS_IMPL && state.SP == 0xFF;
        });

        mem[0xFFFC] = effectiveAddress & 0xFF;
        mem[0xFFFD] = (effectiveAddress >> 8) & 0xFF;
    }

    void TearDown() override {}

    void CheckCyclesCount() const noexcept {
        EXPECT_EQ(cyclesPassed, cyclesExpected);
    }

    void SetStatusBitByMask(BYTE mask, BYTE value) {
        if (value)
            cpu.Status.Value |= mask;
        else
            cpu.Status.Value &= ~mask;
    }
};

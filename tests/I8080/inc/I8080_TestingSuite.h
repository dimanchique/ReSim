#pragma once
#include <gtest/gtest.h>
#include "I8080_OpCodes_Main.h"
#include "I8080.h"

inline I8080_Status MakeStatus(const bool C, const bool P, const bool AC,
                                 const bool Z, const bool S) {
    I8080_Status status{};
    status.C(C);
    status.P(P);
    status.AC(AC);
    status.Z(Z);
    status.S(S);
    return status;
}

class I8080_TestFixture : public testing::Test {
public:
    Memory<WORD> mem{64 * 1024};
    I8080 cpu{};
    Bus<WORD> bus{};

    U32 cyclesPassed = 0;
    U32 cyclesExpected = 0;

    void SetUp() override {
        mem.Reset();
        cpu.Reset();
        bus.Attach(&mem, 0x0000, 0xFFFF);
        cpu.SetBusInstance(&bus);
        cpu.SetStopPredicate([](const I8080 &state, const BYTE opCode) {
            return opCode == I8080_OpCodes_Main::RET && state.SP == 0xFFFF;
        });
    }

    void CheckCyclesCount() const noexcept {
        EXPECT_EQ(cyclesPassed, cyclesExpected);
    }

    void CheckStatus(const I8080_Status &targetStatus) const {
        EXPECT_EQ(cpu.Status.C(), targetStatus.C());
        EXPECT_EQ(cpu.Status.Z(), targetStatus.Z());
        EXPECT_EQ(cpu.Status.AC(), targetStatus.AC());
        EXPECT_EQ(cpu.Status.P(), targetStatus.P());
        EXPECT_EQ(cpu.Status.S(), targetStatus.S());
    }
};

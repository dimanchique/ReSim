#include <gtest/gtest.h>
#include <iomanip>

#include "MOS6502_Status.h"

TEST(MOS6502StatusUnit, StatusBitsHaveHardwarePositions) {
    EXPECT_EQ(MOS6502_Status_C, 0x01);
    EXPECT_EQ(MOS6502_Status_Z, 0x02);
    EXPECT_EQ(MOS6502_Status_I, 0x04);
    EXPECT_EQ(MOS6502_Status_D, 0x08);
    EXPECT_EQ(MOS6502_Status_B, 0x10);
    EXPECT_EQ(MOS6502_Status_UNUSED, 0x20);
    EXPECT_EQ(MOS6502_Status_V, 0x40);
    EXPECT_EQ(MOS6502_Status_N, 0x80);
}

TEST(MOS6502StatusUnit, StatusRegisterIsOneByte) {
    EXPECT_EQ(sizeof(MOS6502_Status), 1u);
}

TEST(MOS6502StatusUnit, ValueByteRoundTripsEveryNamedFlag) {
    struct Expected {
        BYTE value;
        BYTE c, z, i, d, b, v, n;
    };
    const Expected cases[] = {
            {0x00, 0, 0, 0, 0, 0, 0, 0},
            {0x01, 1, 0, 0, 0, 0, 0, 0},
            {0x02, 0, 1, 0, 0, 0, 0, 0},
            {0x04, 0, 0, 1, 0, 0, 0, 0},
            {0x08, 0, 0, 0, 1, 0, 0, 0},
            {0x10, 0, 0, 0, 0, 1, 0, 0},
            {0x40, 0, 0, 0, 0, 0, 1, 0},
            {0x80, 0, 0, 0, 0, 0, 0, 1},
            // The unused bit (0x20) must not alias any named flag.
            {0x20, 0, 0, 0, 0, 0, 0, 0},
            {0xFF, 1, 1, 1, 1, 1, 1, 1},
            {0xA5, 1, 0, 1, 0, 0, 0, 1},
    };

    for (const auto &tc : cases) {
        MOS6502_Status status{};
        status.Value = tc.value;
        EXPECT_EQ(status.C(), tc.c) << std::hex << static_cast<int>(tc.value);
        EXPECT_EQ(status.Z(), tc.z) << std::hex << static_cast<int>(tc.value);
        EXPECT_EQ(status.I(), tc.i) << std::hex << static_cast<int>(tc.value);
        EXPECT_EQ(status.D(), tc.d) << std::hex << static_cast<int>(tc.value);
        EXPECT_EQ(status.B(), tc.b) << std::hex << static_cast<int>(tc.value);
        EXPECT_EQ(status.V(), tc.v) << std::hex << static_cast<int>(tc.value);
        EXPECT_EQ(status.N(), tc.n) << std::hex << static_cast<int>(tc.value);
        EXPECT_EQ(status.Value, tc.value);
    }
}

TEST(MOS6502StatusUnit, IndividualFlagAssignmentRoundTripsThroughValue) {
    const BYTE masks[] = {
            MOS6502_Status_C, MOS6502_Status_Z, MOS6502_Status_I,
            MOS6502_Status_D, MOS6502_Status_B, MOS6502_Status_V,
            MOS6502_Status_N,
    };
    for (const BYTE mask : masks) {
        MOS6502_Status status{};
        status.Value = static_cast<BYTE>(~mask);
        switch (mask) {
            case MOS6502_Status_C: status.C(false); break;
            case MOS6502_Status_Z: status.Z(false); break;
            case MOS6502_Status_I: status.I(false); break;
            case MOS6502_Status_D: status.D(false); break;
            case MOS6502_Status_B: status.B(false); break;
            case MOS6502_Status_V: status.V(false); break;
            case MOS6502_Status_N: status.N(false); break;
            default: FAIL() << "unreachable";
        }
        EXPECT_EQ(status.Value & mask, 0u) << std::hex << static_cast<int>(mask);
        EXPECT_EQ(status.Value, static_cast<BYTE>(~mask));
    }
}

TEST(MOS6502StatusUnit, SettersOnlyTouchTheirOwnBit) {
    MOS6502_Status status{};
    status.Value = 0x00;

    status.C(true);
    EXPECT_EQ(status.Value, MOS6502_Status_C);
    status.C(false);
    EXPECT_EQ(status.Value, 0x00);

    status.N(true);
    EXPECT_EQ(status.Value, MOS6502_Status_N);
    status.N(false);
    EXPECT_EQ(status.Value, 0x00);
}

TEST(MOS6502StatusUnit, SetBitsAndClearBitsPreserveUnrelatedBits) {
    MOS6502_Status status{};
    status.Value = 0xA5;

    status.SetBits(static_cast<BYTE>(MOS6502_Status_Z | MOS6502_Status_V));
    EXPECT_EQ(status.Value, 0xE7);
    EXPECT_TRUE(status.Z());
    EXPECT_TRUE(status.V());

    status.ClearBits(static_cast<BYTE>(MOS6502_Status_C | MOS6502_Status_N));
    EXPECT_EQ(status.Value, 0x66);
    EXPECT_FALSE(status.C());
    EXPECT_FALSE(status.N());
    EXPECT_EQ(status.Value & MOS6502_Status_UNUSED, MOS6502_Status_UNUSED);
}

TEST(MOS6502StatusUnit, UpdateZNSetsZAndPreservesArithmeticFlags) {
    MOS6502_Status status{};
    status.Value = 0xFF;

    status.UpdateZN(0x00);

    EXPECT_TRUE(status.Z());
    EXPECT_FALSE(status.N());
    EXPECT_TRUE(status.C());
    EXPECT_TRUE(status.I());
    EXPECT_TRUE(status.D());
    EXPECT_TRUE(status.B());
    EXPECT_TRUE(status.V());
    EXPECT_EQ(status.Value, 0x7F);
}

TEST(MOS6502StatusUnit, UpdateZNSetsNAndClearsZ) {
    MOS6502_Status status{};
    status.Value = 0xFF;

    status.UpdateZN(0x80);

    EXPECT_FALSE(status.Z());
    EXPECT_TRUE(status.N());
    EXPECT_TRUE(status.C());
    EXPECT_TRUE(status.V());
    EXPECT_EQ(status.Value, 0xFD);
}

TEST(MOS6502StatusUnit, UpdateZNClearsBothZAndNForPositiveValue) {
    MOS6502_Status status{};
    status.Value = 0xFF;

    status.UpdateZN(0x01);

    EXPECT_FALSE(status.Z());
    EXPECT_FALSE(status.N());
    EXPECT_EQ(status.Value, 0x7D);
}

TEST(MOS6502StatusUnit, UpdateZNCanBeAppliedRepeatedly) {
    MOS6502_Status status{};

    status.UpdateZN(0x00);
    EXPECT_EQ(status.Value, MOS6502_Status_Z);

    status.UpdateZN(0x80);
    EXPECT_EQ(status.Value, MOS6502_Status_N);

    status.UpdateZN(0x7F);
    EXPECT_EQ(status.Value, 0x00);
}

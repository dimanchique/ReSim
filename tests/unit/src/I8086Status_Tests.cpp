#include <gtest/gtest.h>

#include "I8086_Status.h"

TEST(I8086StatusUnit, RegisterIsTwoBytesAndDefinedMaskCoversNineFlags) {
    static_assert(sizeof(I8086_Status) == 2, "I8086 flags register must stay 16-bit");

    EXPECT_EQ(I8086_Status::DefinedMask,
              I8086_Status_C | I8086_Status_P | I8086_Status_A |
              I8086_Status_Z | I8086_Status_S | I8086_Status_T |
              I8086_Status_I | I8086_Status_D | I8086_Status_O);
}

TEST(I8086StatusUnit, NormalizeForcesFixedAndReservedBits) {
    EXPECT_EQ(I8086_Status::Normalize(0x0000), 0xF002u);
    EXPECT_EQ(I8086_Status::Normalize(0xFFFF),
              static_cast<WORD>(I8086_Status::DefinedMask | I8086_Status::FixedBits));

    const WORD raw = I8086_Status_C | I8086_Status_Z | 0x0008 | 0x0020 | 0xF000;
    EXPECT_EQ(I8086_Status::Normalize(raw),
              static_cast<WORD>(I8086_Status_C | I8086_Status_Z | I8086_Status::FixedBits));

    I8086_Status status{};
    status.Value = raw;
    EXPECT_EQ(status.Normalized(),
              static_cast<WORD>(I8086_Status_C | I8086_Status_Z | I8086_Status::FixedBits));
}

TEST(I8086StatusUnit, UpdateStatusByValueRespectsMask) {
    I8086_Status status{};
    status.Value = 0xFFFF;

    const BYTE zero = 0x00;
    status.UpdateStatusByValue(zero, I8086_Status_Z);
    EXPECT_TRUE(status.Z());
    EXPECT_TRUE(status.S());  // untouched by the mask
    EXPECT_TRUE(status.P());

    const BYTE negative = 0x80;
    status.UpdateStatusByValue(negative, I8086_Status_S);
    EXPECT_TRUE(status.S());

    status.UpdateStatusByValue(zero, I8086_Status_S);
    EXPECT_FALSE(status.S());
}

TEST(I8086StatusUnit, ZeroFlagUsesTheWholeOperand) {
    I8086_Status status{};

    WORD value = 0x0100;
    status.UpdateStatusByValue(value, I8086_Status_Z);
    EXPECT_FALSE(status.Z());

    value = 0x0000;
    status.UpdateStatusByValue(value, I8086_Status_Z);
    EXPECT_TRUE(status.Z());
}

TEST(I8086StatusUnit, SignFlagUsesTheOperandWidth) {
    I8086_Status status{};

    const BYTE byteValue = 0x80;
    status.UpdateStatusByValue(byteValue, I8086_Status_S);
    EXPECT_TRUE(status.S());

    WORD wordValue = 0x0080;
    status.UpdateStatusByValue(wordValue, I8086_Status_S);
    EXPECT_FALSE(status.S());

    wordValue = 0x8000;
    status.UpdateStatusByValue(wordValue, I8086_Status_S);
    EXPECT_TRUE(status.S());
}

TEST(I8086StatusUnit, ParityFlagUsesOnlyTheLowByteOfWordOperands) {
    I8086_Status status{};

    WORD value = 0x0100;  // low byte 0x00: even
    status.UpdateStatusByValue(value, I8086_Status_P);
    EXPECT_TRUE(status.P());

    value = 0x0101;       // low byte 0x01: odd
    status.UpdateStatusByValue(value, I8086_Status_P);
    EXPECT_FALSE(status.P());

    value = 0x01FF;       // low byte 0xFF: even
    status.UpdateStatusByValue(value, I8086_Status_P);
    EXPECT_TRUE(status.P());

    value = 0x01FE;       // low byte 0xFE: odd
    status.UpdateStatusByValue(value, I8086_Status_P);
    EXPECT_FALSE(status.P());
}

TEST(I8086StatusUnit, ParityMatchesIndependentBitCountForAllBytes) {
    I8086_Status status{};

    for (int value = 0; value <= 0xFF; ++value) {
        int bits = 0;
        for (int bit = 0; bit < 8; ++bit)
            bits += (value >> bit) & 1;

        const BYTE byteValue = static_cast<BYTE>(value);
        status.UpdateStatusByValue(byteValue, I8086_Status_P);
        EXPECT_EQ(status.P(), (bits & 1) == 0) << "value=" << value;
    }
}

TEST(I8086StatusUnit, UpdateDoesNotTouchFlagsOutsideTheMask) {
    I8086_Status status{};
    status.Value = I8086_Status_C | I8086_Status_A | I8086_Status_T |
                   I8086_Status_I | I8086_Status_D | I8086_Status_O;
    const WORD preserved = status.Value;

    const BYTE zero = 0x00;
    status.UpdateStatusByValue(zero, I8086_Status_Z | I8086_Status_S | I8086_Status_P);

    EXPECT_EQ(status.Value & static_cast<WORD>(~(I8086_Status_Z | I8086_Status_S | I8086_Status_P)),
              preserved);
    EXPECT_TRUE(status.Z());
    EXPECT_FALSE(status.S());
    EXPECT_TRUE(status.P());
}

TEST(I8086StatusUnit, AccessorsSetAndClearEveryDefinedBit) {
    I8086_Status status{};

    status.C(true);
    status.P(true);
    status.A(true);
    status.Z(true);
    status.S(true);
    status.T(true);
    status.I(true);
    status.D(true);
    status.O(true);
    EXPECT_EQ(status.Value, I8086_Status::DefinedMask);

    status.C(false);
    status.P(false);
    status.A(false);
    status.Z(false);
    status.S(false);
    status.T(false);
    status.I(false);
    status.D(false);
    status.O(false);
    EXPECT_EQ(status.Value, 0u);
}

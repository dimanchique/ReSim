#include <gtest/gtest.h>
#include "I8080_Status.h"

TEST(I8080StatusUnit, UpdateStatusByValueRespectsMask) {
    I8080_Status status{};
    status.Value = 0xFF;

    status.UpdateStatusByValue(0x00, I8080_Status_Z);
    EXPECT_EQ(status.Z(), 1);
    EXPECT_EQ(status.S(), 1);  // untouched by the mask
    EXPECT_EQ(status.P(), 1);

    status.UpdateStatusByValue(0x80, I8080_Status_S);
    EXPECT_EQ(status.S(), 1);

    status.UpdateStatusByValue(0x00, I8080_Status_S);
    EXPECT_EQ(status.S(), 0);
}

TEST(I8080StatusUnit, ParityIsSetForEvenBitCount) {
    I8080_Status status{};
    status.UpdateStatusByValue(0x00, I8080_Status_P);
    EXPECT_EQ(status.P(), 1);  // zero bits -> even parity
    status.UpdateStatusByValue(0x01, I8080_Status_P);
    EXPECT_EQ(status.P(), 0);
    status.UpdateStatusByValue(0x03, I8080_Status_P);
    EXPECT_EQ(status.P(), 1);
    status.UpdateStatusByValue(0xFF, I8080_Status_P);
    EXPECT_EQ(status.P(), 1);
}

TEST(I8080StatusUnit, ParityMatchesIndependentBitCountForAllBytes) {
    I8080_Status status{};
    for (int value = 0; value <= 0xFF; ++value) {
        int bits = 0;
        for (int bit = 0; bit < 8; ++bit)
            bits += (value >> bit) & 1;

        status.UpdateStatusByValue(static_cast<BYTE>(value), I8080_Status_P);
        EXPECT_EQ(status.P(), (bits & 1) == 0) << "value=" << value;
    }
}

TEST(I8080StatusUnit, AuxiliaryCarryUsesHalfAdder) {
    I8080_Status status{};
    status.SetAuxiliaryCarryFlag(0x0F, 0x01);
    EXPECT_EQ(status.AC(), 1);

    status.SetAuxiliaryCarryFlag(0x08, 0x01);
    EXPECT_EQ(status.AC(), 0);

    status.SetAuxiliaryCarryFlag(0x08, 0x07);
    EXPECT_EQ(status.AC(), 0);  // 8 + 7 = 15, no carry out of bit 3

    status.SetAuxiliaryCarryFlag(0x09, 0x07);
    EXPECT_EQ(status.AC(), 1);  // 9 + 7 = 16, carry out of bit 3
}

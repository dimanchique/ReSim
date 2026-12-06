#include <gtest/gtest.h>
#include "function_library/data_manipulation.h"

using ReSimFunctionLibrary::DataManipulation::putTwoBytesToLIWord;
using ReSimFunctionLibrary::DataManipulation::swapWord;

TEST(DataManipulation, PutsHighByteFirstForLittleEndianWord) {
    EXPECT_EQ(putTwoBytesToLIWord(0x12, 0x34), 0x1234);
    EXPECT_EQ(putTwoBytesToLIWord(0x00, 0xFF), 0x00FF);
    EXPECT_EQ(putTwoBytesToLIWord(0xFF, 0x00), 0xFF00);
    EXPECT_EQ(putTwoBytesToLIWord(0xFF, 0xFF), 0xFFFF);
}

TEST(DataManipulation, SwapWordExchangesBothBytes) {
    EXPECT_EQ(swapWord(0x1234), 0x3412);
    EXPECT_EQ(swapWord(0x00FF), 0xFF00);
    EXPECT_EQ(swapWord(swapWord(0xABCD)), 0xABCD);
}

TEST(DataManipulation, ByteArgumentsDoNotTruncateTheWord) {
    const BYTE hi = 0xFE, lo = 0xDC;
    EXPECT_EQ(putTwoBytesToLIWord(hi, lo), 0xFEDC);
}

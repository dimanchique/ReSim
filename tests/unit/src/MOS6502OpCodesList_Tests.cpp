#include <gtest/gtest.h>
#include <array>
#include <algorithm>
#include "MOS6502.h"

#define ADD_CALL(x) #x
static const std::array<const char*, 256> MOS6502OpNames = {
#include "MOS6502_OpNames_Main.h"
};
#undef ADD_CALL

TEST(MOS6502OpCodesListUnit, TableHasExactly256Entries) {
    EXPECT_EQ(MOS6502OpNames.size(), 256u);
}

TEST(MOS6502OpCodesListUnit, LegalOpcodesAreMapped) {
    EXPECT_STREQ(MOS6502OpNames[0x00], "BRK_IMPL");
    EXPECT_STREQ(MOS6502OpNames[0x01], "ORA_INDX");
    EXPECT_STREQ(MOS6502OpNames[0x05], "ORA_ZP");
    EXPECT_STREQ(MOS6502OpNames[0x08], "PHP_IMPL");
    EXPECT_STREQ(MOS6502OpNames[0x0A], "ASL_ACC");
    EXPECT_STREQ(MOS6502OpNames[0x0D], "ORA_ABS");
}

TEST(MOS6502OpCodesListUnit, IllegalOpcodesAreExplicitlyInvalid) {
    // The NMOS 6502 has no defined behaviour for these encodings.
    EXPECT_STREQ(MOS6502OpNames[0x02], "INVALID_OP");
    EXPECT_STREQ(MOS6502OpNames[0x03], "INVALID_OP");
    EXPECT_STREQ(MOS6502OpNames[0x04], "INVALID_OP");
}

TEST(MOS6502OpCodesListUnit, PageCrossDetectsOnlyUpperByteChange) {
    EXPECT_TRUE(IsPageCrossed(0x1100, 0x10FF));
    EXPECT_TRUE(IsPageCrossed(0x4001, 0x3FFE));
    EXPECT_FALSE(IsPageCrossed(0x12FF, 0x1200));
    EXPECT_FALSE(IsPageCrossed(0x100F, 0x1000));
}

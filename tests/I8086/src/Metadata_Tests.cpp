#include <iterator>

#include <gtest/gtest.h>

#include "I8086_OpMetadata_Main.h"

// The generated metadata table is the cold documentation view of the opcode
// map. These checks catch a code generator or CSV that silently dropped rows.
TEST(I8086OpMetadata, TableCoversEveryOpcode) {
    EXPECT_EQ(std::size(I8086_OpMetadata_Main), 256u);
}

TEST(I8086OpMetadata, KnownInstructionsHaveMetadata) {
    EXPECT_STREQ(I8086_OpMetadata_Main[0x90].name, "NOP");
    EXPECT_STREQ(I8086_OpMetadata_Main[0xF4].mnemonic, "HLT");
    EXPECT_STREQ(I8086_OpMetadata_Main[0x80].mnemonic, "GRP1");
    EXPECT_STREQ(I8086_OpMetadata_Main[0xF6].mnemonic, "GRP3");
}

TEST(I8086OpMetadata, I8086OnlyFormsArePresent) {
    EXPECT_STREQ(I8086_OpMetadata_Main[0x0F].name, "POP_CS");
    EXPECT_STREQ(I8086_OpMetadata_Main[0xD6].name, "SALC");
    EXPECT_TRUE(I8086_OpMetadata_Main[0x60].undocumented);
    EXPECT_TRUE(I8086_OpMetadata_Main[0x82].undocumented);
    EXPECT_TRUE(I8086_OpMetadata_Main[0xD6].undocumented);
}

TEST(I8086OpMetadata, UndefinedOpcodeIsMarkedInvalid) {
    EXPECT_STREQ(I8086_OpMetadata_Main[0xF1].name, "INVALID_OP");
    EXPECT_STREQ(I8086_OpMetadata_Main[0xF1].flags, "-");
}

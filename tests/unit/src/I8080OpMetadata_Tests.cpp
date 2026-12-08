#include <gtest/gtest.h>
#include <iterator>

#include "I8080_OpMetadata_Main.h"

TEST(OpCodesListUnit, TableHasExactly256Entries) {
    EXPECT_EQ(std::size(I8080_OpMetadata_Main), 256u);
}

TEST(OpCodesListUnit, NoOpcodeIsLeftInvalid) {
    for (const auto &op : I8080_OpMetadata_Main) {
        EXPECT_NE(op.name, nullptr);
        EXPECT_STRNE(op.name, "INVALID_OP");
    }
}

TEST(OpCodesListUnit, UndocumentedNopsAreMapped) {
    EXPECT_STREQ(I8080_OpMetadata_Main[0x08].name, "NOP_08");
    EXPECT_STREQ(I8080_OpMetadata_Main[0x10].name, "NOP_10");
    EXPECT_STREQ(I8080_OpMetadata_Main[0x18].name, "NOP_18");
    EXPECT_STREQ(I8080_OpMetadata_Main[0x20].name, "NOP_20");
    EXPECT_STREQ(I8080_OpMetadata_Main[0x28].name, "NOP_28");
    EXPECT_STREQ(I8080_OpMetadata_Main[0x30].name, "NOP_30");
    EXPECT_STREQ(I8080_OpMetadata_Main[0x38].name, "NOP_38");
}

TEST(OpCodesListUnit, UndocumentedAliasesAreMapped) {
    EXPECT_STREQ(I8080_OpMetadata_Main[0x76].name, "HLT");
    EXPECT_STREQ(I8080_OpMetadata_Main[0xCB].name, "JMP_CB");
    EXPECT_STREQ(I8080_OpMetadata_Main[0xD9].name, "RET_D9");
    EXPECT_STREQ(I8080_OpMetadata_Main[0xDD].name, "CALL_DD");
    EXPECT_STREQ(I8080_OpMetadata_Main[0xED].name, "CALL_ED");
    EXPECT_STREQ(I8080_OpMetadata_Main[0xFD].name, "CALL_FD");
}

TEST(OpCodesListUnit, UndocumentedFlagsAreSet) {
    for (const BYTE opcode : {0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38,
                              0xCB, 0xD9, 0xDD, 0xED, 0xFD}) {
        EXPECT_TRUE(I8080_OpMetadata_Main[opcode].undocumented) << "opcode=" << int(opcode);
    }
    EXPECT_FALSE(I8080_OpMetadata_Main[0x00].undocumented);  // NOP
    EXPECT_FALSE(I8080_OpMetadata_Main[0x76].undocumented);  // HLT
}

TEST(OpCodesListUnit, CycleSpotChecks) {
    EXPECT_EQ(I8080_OpMetadata_Main[0x00].cycles, 4);   // NOP
    EXPECT_EQ(I8080_OpMetadata_Main[0x78].cycles, 5);   // MOV A,B
    EXPECT_EQ(I8080_OpMetadata_Main[0x7E].cycles, 7);   // MOV A,M
    EXPECT_EQ(I8080_OpMetadata_Main[0x01].cycles, 10);  // LXI B
    EXPECT_EQ(I8080_OpMetadata_Main[0xCD].cycles, 17);  // CALL
    EXPECT_EQ(I8080_OpMetadata_Main[0xC9].cycles, 10);  // RET
    EXPECT_EQ(I8080_OpMetadata_Main[0xEB].cycles, 4);   // XCHG
    EXPECT_EQ(I8080_OpMetadata_Main[0x76].cycles, 7);   // HLT
}

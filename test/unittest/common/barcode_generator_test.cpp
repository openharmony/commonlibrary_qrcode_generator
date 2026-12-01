/*
 * Copyright (c) 2026-2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "interfaces/kits/qrcode_generator.h"
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace testing::ext;

namespace {
const int32_t BARCODE_MODULE_BITS = 11;
const int32_t BARCODE_STOP_BITS = 13;
const int32_t BARCODE_STOP_VALUE = 6379; // 1100011101011
const int32_t BARCODE_CHECKSUM_MOD = 103;
const int32_t BARCODE_START_CODE_A = 103;
const int32_t BARCODE_START_CODE_B = 104;
const int32_t BARCODE_START_CODE_C = 105;
const uint32_t BARCODE_MIN_WIDTH = 35;
const size_t BARCODE_MAX_PAYLOAD = BARCODE_MAX_PAYLOAD_LEN;

/* Reverse lookup table of the ISO/IEC 15417 symbol patterns (values 0..105). */
int32_t BarcodePattern(int32_t code)
{
    static const int32_t patterns[] = {
        1740, 1644, 1638, 1176, 1164, 1100, 1224, 1220, 1124, 1608, 1604, 1572, 1436, 1244, 1230,
        1484, 1260, 1254, 1650, 1628, 1614, 1764, 1652, 1902, 1868, 1836, 1830, 1892, 1844, 1842,
        1752, 1734, 1590, 1304, 1112, 1094, 1416, 1128, 1122, 1672, 1576, 1570, 1464, 1422, 1134,
        1496, 1478, 1142, 1910, 1678, 1582, 1768, 1762, 1774, 1880, 1862, 1814, 1896, 1890, 1818,
        1914, 1602, 1930, 1328, 1292, 1200, 1158, 1068, 1062, 1424, 1412, 1232, 1218, 1076, 1074,
        1554, 1616, 1978, 1556, 1146, 1340, 1212, 1182, 1508, 1268, 1266, 1956, 1940, 1938, 1758,
        1782, 1974, 1400, 1310, 1118, 1512, 1506, 1960, 1954, 1502, 1518, 1886, 1966, 1668, 1680,
        1692,
    };
    if (code < 0 || code > BARCODE_START_CODE_C) {
        return -1;
    }
    return patterns[code];
}

/* Convert n modules into their integer bit value. */
int32_t BarcodeBits(const uint8_t *data, int32_t count)
{
    int32_t value = 0;
    for (int32_t i = 0; i < count; i++) {
        value = (value << 1) | ((data[i] != 0) ? 1 : 0);
    }
    return value;
}

/* Decode the symbol characters of a barcode. Returns the character count or -1. */
int32_t BarcodeDecodeCodes(const BarcodeImage *barcode, int32_t *codes, int32_t capacity)
{
    if (barcode == nullptr || barcode->data == nullptr || barcode->width < BARCODE_MIN_WIDTH) {
        return -1;
    }
    if ((barcode->width - (uint32_t)BARCODE_STOP_BITS) % (uint32_t)BARCODE_MODULE_BITS != 0) {
        return -1;
    }
    int32_t codeCount = (int32_t)((barcode->width - (uint32_t)BARCODE_STOP_BITS) / (uint32_t)BARCODE_MODULE_BITS);
    if (codeCount > capacity) {
        return -1;
    }
    for (int32_t i = 0; i < codeCount; i++) {
        int32_t bits = BarcodeBits(barcode->data + i * BARCODE_MODULE_BITS, BARCODE_MODULE_BITS);
        codes[i] = -1;
        for (int32_t code = 0; code <= BARCODE_START_CODE_C; code++) {
            if (BarcodePattern(code) == bits) {
                codes[i] = code;
                break;
            }
        }
        if (codes[i] < 0) {
            return -1;
        }
    }
    return codeCount;
}

/* Expected module count for a payload that needs no mode switch. */
uint32_t BarcodeExpectedWidth(size_t payloadLen)
{
    int32_t codeCount = 1 + static_cast<int32_t>(payloadLen) + 1; // start + data + checksum
    return static_cast<uint32_t>(codeCount * BARCODE_MODULE_BITS + BARCODE_STOP_BITS);
}
#define CODE128_MODE_PLANCODES_LEN 2
/* Verify the stop pattern, the start code and the MOD 103 checksum. */
bool BarcodeIsIso15417Valid(const BarcodeImage *barcode)
{
    if (BarcodeBits(barcode->data + barcode->width - (uint32_t)BARCODE_STOP_BITS, BARCODE_STOP_BITS) !=
        BARCODE_STOP_VALUE) {
        return false;
    }
    int32_t codes[256];
    int32_t codeCount = BarcodeDecodeCodes(barcode, codes, 256);
    if (codeCount < CODE128_MODE_PLANCODES_LEN) {
        return false;
    }
    int32_t start = codes[0];
    if (start != BARCODE_START_CODE_A && start != BARCODE_START_CODE_B && start != BARCODE_START_CODE_C) {
        return false;
    }
    int32_t sum = codes[0];
    for (int32_t i = 1; i < codeCount - 1; i++) {
        sum += codes[i] * i;
    }
    return codes[codeCount - 1] == sum % BARCODE_CHECKSUM_MOD;
}

/* Verify every module is 0 or 1 and the buffer length invariants hold. */
bool BarcodeHasValidModules(const BarcodeImage *barcode)
{
    if (barcode == nullptr || barcode->data == nullptr) {
        return false;
    }
    if (barcode->width < BARCODE_MIN_WIDTH) {
        return false;
    }
    if ((barcode->width - (uint32_t)BARCODE_STOP_BITS) % (uint32_t)BARCODE_MODULE_BITS != 0) {
        return false;
    }
    for (uint32_t i = 0; i < barcode->width; i++) {
        if (barcode->data[i] != 0 && barcode->data[i] != 1) {
            return false;
        }
    }
    return true;
}
} // namespace

class BarcodeGeneratorTest : public testing::Test {
public:
    static void SetUpTestCase(void);
    static void TearDownTestCase(void);
    void SetUp();
    void TearDown();
};

void BarcodeGeneratorTest::SetUpTestCase(void) {}

void BarcodeGeneratorTest::TearDownTestCase(void) {}

void BarcodeGeneratorTest::SetUp(void) {}

void BarcodeGeneratorTest::TearDown(void) {}

/**
 * @tc.name: barcode_encode_numeric_001
 * @tc.desc: Verify encoding a numeric string selects mode C and yields the expected width.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_numeric_001, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("12345678");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 79u);
    EXPECT_EQ(barcode->width, BarcodeExpectedWidth(4)); // four digit pairs in mode C
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_uppercase_002
 * @tc.desc: Verify encoding an uppercase string uses mode A/B and yields the expected width.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_uppercase_002, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("HELLO-WORLD");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 156u);
    EXPECT_EQ(barcode->width, BarcodeExpectedWidth(11));
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_lowercase_003
 * @tc.desc: Verify encoding a lowercase string is supported.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_lowercase_003, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("abc");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 68u);
    EXPECT_EQ(barcode->width, BarcodeExpectedWidth(3));
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_mixed_chars_004
 * @tc.desc: Verify encoding a mixed alphanumeric string yields the expected width.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_mixed_chars_004, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("A1B2C3");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 101u);
    EXPECT_EQ(barcode->width, BarcodeExpectedWidth(6));
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_single_digit_005
 * @tc.desc: Verify encoding a single digit produces the minimal three-character symbol.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_single_digit_005, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("1");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 46u);
    EXPECT_EQ(barcode->width, BarcodeExpectedWidth(1));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_single_letter_006
 * @tc.desc: Verify encoding a single letter produces the minimal three-character symbol.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_single_letter_006, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("A");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 46u);
    EXPECT_EQ(barcode->width, BarcodeExpectedWidth(1));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_mode_c_long_numeric_007
 * @tc.desc: Verify a long numeric string is packed two digits per code (mode C).
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_mode_c_long_numeric_007, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("0123456789012345678901");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 156u);
    EXPECT_EQ(barcode->width, BarcodeExpectedWidth(11)); // 22 digits -> 11 pairs
    int32_t codes[256];
    int32_t codeCount = BarcodeDecodeCodes(barcode, codes, 256);
    ASSERT_GT(codeCount, 0);
    EXPECT_EQ(codes[0], BARCODE_START_CODE_C);
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_fnc1_prefix_008
 * @tc.desc: Verify the [FNC1] token is converted to a single FNC1 character.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_fnc1_prefix_008, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("[FNC1]0112345678");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 101u); // FNC1 + five digit pairs -> six data codes
    EXPECT_EQ(barcode->width, BarcodeExpectedWidth(6));
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_fnc1_middle_009
 * @tc.desc: Verify the [FNC1] token is also handled when it appears mid-string.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_fnc1_middle_009, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("011[FNC1]2345678");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 134u);
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_space_dropped_010
 * @tc.desc: Verify spaces are dropped so "A B C" encodes identically to "ABC".
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_space_dropped_010, TestSize.Level1)
{
    BarcodeImage *withSpaces = BarcodeImageEncodeString("A B C");
    BarcodeImage *withoutSpaces = BarcodeImageEncodeString("ABC");
    ASSERT_NE(withSpaces, nullptr);
    ASSERT_NE(withoutSpaces, nullptr);
    EXPECT_EQ(withSpaces->width, withoutSpaces->width);
    EXPECT_EQ(withSpaces->width, 68u);
    EXPECT_EQ(memcmp(withSpaces->data, withoutSpaces->data, withSpaces->width), 0);
    BarcodeImageFree(withSpaces);
    BarcodeImageFree(withoutSpaces);
}

/**
 * @tc.name: barcode_encode_all_spaces_011
 * @tc.desc: Verify an all-space input yields a valid empty-payload symbol of width 35.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_all_spaces_011, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("   ");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 35u); // start + checksum + stop only
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_null_text_012
 * @tc.desc: Verify encoding nullptr returns nullptr.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_null_text_012, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString(nullptr);
    EXPECT_EQ(barcode, nullptr);
}

/**
 * @tc.name: barcode_encode_empty_string_013
 * @tc.desc: Verify encoding an empty string returns nullptr.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_empty_string_013, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("");
    EXPECT_EQ(barcode, nullptr);
}

/**
 * @tc.name: barcode_encode_max_payload_014
 * @tc.desc: Verify a 64 byte payload is accepted and produces the expected width.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_max_payload_014, TestSize.Level1)
{
    std::string text(BARCODE_MAX_PAYLOAD, 'A');
    BarcodeImage *barcode = BarcodeImageEncodeString(text.c_str());
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, BarcodeExpectedWidth(BARCODE_MAX_PAYLOAD));
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_over_max_payload_015
 * @tc.desc: Verify a 65 byte payload exceeds the limit and returns nullptr.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_over_max_payload_015, TestSize.Level1)
{
    std::string text(BARCODE_MAX_PAYLOAD + 1, 'A');
    BarcodeImage *barcode = BarcodeImageEncodeString(text.c_str());
    EXPECT_EQ(barcode, nullptr);
}

/**
 * @tc.name: barcode_structure_constraints_016
 * @tc.desc: Verify width >= 35, (width - 13) % 11 == 0 and modules are only 0 or 1.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_structure_constraints_016, TestSize.Level1)
{
    const char *inputs[] = { "1", "abc", "12345678", "HELLO-WORLD", "A1B2C3", "[FNC1]0112345678" };
    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++) {
        BarcodeImage *barcode = BarcodeImageEncodeString(inputs[i]);
        ASSERT_NE(barcode, nullptr);
        EXPECT_GE(barcode->width, BARCODE_MIN_WIDTH);
        EXPECT_EQ((barcode->width - (uint32_t)BARCODE_STOP_BITS) % (uint32_t)BARCODE_MODULE_BITS, 0u);
        EXPECT_TRUE(BarcodeHasValidModules(barcode));
        BarcodeImageFree(barcode);
    }
}

/**
 * @tc.name: barcode_iso_stop_pattern_017
 * @tc.desc: Verify the last 13 modules are the stop pattern 1100011101011.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_iso_stop_pattern_017, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("12345678");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(BarcodeBits(barcode->data + barcode->width - (uint32_t)BARCODE_STOP_BITS, BARCODE_STOP_BITS),
        BARCODE_STOP_VALUE);
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_iso_start_code_018
 * @tc.desc: Verify the first symbol character is one of the three valid start codes.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_iso_start_code_018, TestSize.Level1)
{
    const char *inputs[] = { "1", "A", "abc", "12345678", "HELLO-WORLD", "   " };
    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++) {
        BarcodeImage *barcode = BarcodeImageEncodeString(inputs[i]);
        ASSERT_NE(barcode, nullptr);
        int32_t codes[256];
        int32_t codeCount = BarcodeDecodeCodes(barcode, codes, 256);
        ASSERT_GT(codeCount, 0);
        EXPECT_TRUE(codes[0] == BARCODE_START_CODE_A || codes[0] == BARCODE_START_CODE_B ||
            codes[0] == BARCODE_START_CODE_C);
        BarcodeImageFree(barcode);
    }
}

/**
 * @tc.name: barcode_iso_mod103_checksum_019
 * @tc.desc: Verify the checksum equals (C0 + sum(Ci * i)) % 103 for i starting at 1.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_iso_mod103_checksum_019, TestSize.Level1)
{
    const char *inputs[] = { "1", "abc", "12345678", "HELLO-WORLD", "A1B2C3", "[FNC1]0112345678", "   " };
    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++) {
        BarcodeImage *barcode = BarcodeImageEncodeString(inputs[i]);
        ASSERT_NE(barcode, nullptr);
        int32_t codes[256];
        int32_t codeCount = BarcodeDecodeCodes(barcode, codes, 256);
        ASSERT_GT(codeCount, 1);
        int32_t sum = codes[0];
        for (int32_t k = 1; k < codeCount - 1; k++) {
            sum += codes[k] * k;
        }
        EXPECT_EQ(codes[codeCount - 1], sum % BARCODE_CHECKSUM_MOD);
        BarcodeImageFree(barcode);
    }
}

/**
 * @tc.name: barcode_get_module_at_boundary_020
 * @tc.desc: Verify BarcodeGetModule accepts index 0 and width-1 and rejects width.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_get_module_at_boundary_020, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("12345678");
    ASSERT_NE(barcode, nullptr);
    /* Start code C (11010011100) and stop pattern (1100011101011) both begin/end with a bar. */
    EXPECT_TRUE(BarcodeGetModule(barcode, 0));
    EXPECT_TRUE(BarcodeGetModule(barcode, barcode->width - 1));
    EXPECT_FALSE(BarcodeGetModule(barcode, barcode->width));
    EXPECT_FALSE(BarcodeGetModule(barcode, barcode->width + 1));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_get_module_null_barcode_021
 * @tc.desc: Verify BarcodeGetModule returns false when the barcode pointer is null.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_get_module_null_barcode_021, TestSize.Level1)
{
    EXPECT_FALSE(BarcodeGetModule(nullptr, 0));
    EXPECT_FALSE(BarcodeGetModule(nullptr, 100));
}

/**
 * @tc.name: barcode_get_module_zero_width_022
 * @tc.desc: Verify BarcodeGetModule returns false for a zero-width or null-data barcode.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_get_module_zero_width_022, TestSize.Level1)
{
    uint8_t storage[4] = { 1, 0, 1, 0 };
    BarcodeImage zeroWidth;
    zeroWidth.width = 0;
    zeroWidth.data = storage;
    EXPECT_FALSE(BarcodeGetModule(&zeroWidth, 0));

    BarcodeImage nullData;
    nullData.width = 4;
    nullData.data = nullptr;
    EXPECT_FALSE(BarcodeGetModule(&nullData, 0));
}

/**
 * @tc.name: barcode_free_null_image_023
 * @tc.desc: Verify freeing a null barcode is a safe no-op.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_free_null_image_023, TestSize.Level1)
{
    BarcodeImageFree(nullptr);

    BarcodeImage *barcode = BarcodeImageEncodeString("A");
    ASSERT_NE(barcode, nullptr);
    BarcodeImageFree(barcode);

    /* The generator stays usable after a free. */
    BarcodeImage *again = BarcodeImageEncodeString("A");
    ASSERT_NE(again, nullptr);
    EXPECT_EQ(again->width, 46u);
    EXPECT_TRUE(BarcodeHasValidModules(again));
    BarcodeImageFree(again);
}

/**
 * @tc.name: barcode_encode_repeated_calls_024
 * @tc.desc: Verify repeated encoding of the same input is deterministic.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_repeated_calls_024, TestSize.Level1)
{
    BarcodeImage *first = BarcodeImageEncodeString("12345678");
    BarcodeImage *second = BarcodeImageEncodeString("12345678");
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    EXPECT_EQ(first->width, second->width);
    EXPECT_EQ(memcmp(first->data, second->data, first->width), 0);
    BarcodeImageFree(first);
    BarcodeImageFree(second);
}

/**
 * @tc.name: barcode_encode_batch_no_leak_025
 * @tc.desc: Verify a batch of encodes and frees keeps returning consistent results.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_batch_no_leak_025, TestSize.Level1)
{
    const char *inputs[] = { "1", "abc", "12345678", "HELLO-WORLD", "A1B2C3", "[FNC1]0112345678", "   " };
    uint32_t expected[sizeof(inputs) / sizeof(inputs[0])] = { 0 };
    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++) {
        BarcodeImage *barcode = BarcodeImageEncodeString(inputs[i]);
        ASSERT_NE(barcode, nullptr);
        expected[i] = barcode->width;
        BarcodeImageFree(barcode);
    }
    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++) {
        BarcodeImage *barcode = BarcodeImageEncodeString(inputs[i]);
        ASSERT_NE(barcode, nullptr);
        EXPECT_EQ(barcode->width, expected[i]);
        BarcodeImageFree(barcode);
    }
}

/**
 * @tc.name: barcode_encode_mode_switch_letters_to_digits_026
 * @tc.desc: Verify a letters-then-digits payload switches from mode B to mode C.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_mode_switch_letters_to_digits_026, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("ab12");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 79u);
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_mode_switch_digits_to_letters_027
 * @tc.desc: Verify a digits-then-letters payload switches from mode C to mode B.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_mode_switch_digits_to_letters_027, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("12ab");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 79u);
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_mode_a_control_chars_028
 * @tc.desc: Verify control characters are encoded with mode A.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_mode_a_control_chars_028, TestSize.Level1)
{
    const char *text = "\x01\x02";
    BarcodeImage *barcode = BarcodeImageEncodeString(text);
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 57u);
    int32_t codes[256];
    int32_t codeCount = BarcodeDecodeCodes(barcode, codes, 256);
    ASSERT_GT(codeCount, 0);
    EXPECT_EQ(codes[0], BARCODE_START_CODE_A);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_fnc2_fnc3_fnc4_029
 * @tc.desc: Verify the FNC2, FNC3 and FNC4 characters are accepted in both modes.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_fnc2_fnc3_fnc4_029, TestSize.Level1)
{
    const char *inputs[] = { "\xf2", "\xf3", "\xf4", "A\xf2", "a\xf3", "1\xf4" };
    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++) {
        BarcodeImage *barcode = BarcodeImageEncodeString(inputs[i]);
        ASSERT_NE(barcode, nullptr);
        EXPECT_TRUE(BarcodeHasValidModules(barcode));
        EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
        BarcodeImageFree(barcode);
    }
}

/**
 * @tc.name: barcode_encode_fnc1_character_030
 * @tc.desc: Verify a literal FNC1 character (0xf1) is accepted like the [FNC1] token.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_fnc1_character_030, TestSize.Level1)
{
    BarcodeImage *literal = BarcodeImageEncodeString("\xf1" "0112345678");
    BarcodeImage *token = BarcodeImageEncodeString("[FNC1]0112345678");
    ASSERT_NE(literal, nullptr);
    ASSERT_NE(token, nullptr);
    EXPECT_EQ(literal->width, token->width);
    EXPECT_EQ(memcmp(literal->data, token->data, literal->width), 0);
    BarcodeImageFree(literal);
    BarcodeImageFree(token);
}

/**
 * @tc.name: barcode_encode_switch_a_to_b_031
 * @tc.desc: Verify a control character followed by letters switches from mode A to mode B.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_switch_a_to_b_031, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("\x01" "A");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 57u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_switch_b_to_a_032
 * @tc.desc: Verify a letter followed by a control character switches from mode B to mode A.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_switch_b_to_a_032, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("A\x01");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 57u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_switch_c_to_b_033
 * @tc.desc: Verify digits followed by letters switch from mode C to mode B.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_switch_c_to_b_033, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("12A");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 68u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_switch_c_to_a_034
 * @tc.desc: Verify digits followed by a control character switch from mode C to mode A.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_switch_c_to_a_034, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("12\x01");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 68u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_switch_a_to_b_lowercase_035
 * @tc.desc: Verify a control character followed by a lowercase letter switches from mode A to mode B.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_switch_a_to_b_lowercase_035, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("\x01" "a");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 68u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_switch_b_to_a_control_036
 * @tc.desc: Verify a lowercase letter followed by a control character switches from mode B to mode A.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_switch_b_to_a_control_036, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("a\x01");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 68u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_switch_c_to_b_long_digits_037
 * @tc.desc: Verify a long digit run followed by lowercase letters switches from mode C to mode B.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_switch_c_to_b_long_digits_037, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("1234ab");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 90u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_switch_c_to_a_long_digits_038
 * @tc.desc: Verify a long digit run followed by a control character switches from mode C to mode A.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_switch_c_to_a_long_digits_038, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("1234\x01");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 79u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_lowercase_digits_039
 * @tc.desc: Verify a lowercase and digit mix is encoded correctly.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_lowercase_digits_039, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("abc123");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 101u);
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_url_040
 * @tc.desc: Verify a URL-like payload is encoded correctly.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_url_040, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("https://www.example.com");
    ASSERT_NE(barcode, nullptr);
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_date_041
 * @tc.desc: Verify a date string is encoded correctly.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_date_041, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("2026-07-02");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 134u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_time_042
 * @tc.desc: Verify a time string is encoded correctly.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_time_042, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("21:03:20");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 123u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_email_043
 * @tc.desc: Verify an email address is encoded correctly.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_email_043, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("user@example.com");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 211u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_path_044
 * @tc.desc: Verify a file path is encoded correctly.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_path_044, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("/home/user/documents/file.txt");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 354u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_base64_045
 * @tc.desc: Verify a base64 string is encoded correctly.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_base64_045, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("SGVsbG8gV29ybGQ=");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 211u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_hex_046
 * @tc.desc: Verify a hex string is encoded correctly.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_hex_046, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("48656C6C6F20576F726C64");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 266u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_unsupported_utf8_047
 * @tc.desc: Verify a UTF-8 multi-byte string is rejected because Code 128 is 7-bit.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_unsupported_utf8_047, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("\xe6\xb5\x8b\xe8\xaf\x95");
    EXPECT_EQ(barcode, nullptr);
}

/**
 * @tc.name: barcode_encode_tab_048
 * @tc.desc: Verify a tab character is encoded with mode A.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_tab_048, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("Hello\tWorld");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 178u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_newline_049
 * @tc.desc: Verify a newline character is encoded with mode A.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_newline_049, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("Hello\nWorld");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 178u);
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_all_digits_050
 * @tc.desc: Verify a 64 digit payload is accepted and fully packed in mode C.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_all_digits_050, TestSize.Level1)
{
    std::string text(BARCODE_MAX_PAYLOAD, '1');
    BarcodeImage *barcode = BarcodeImageEncodeString(text.c_str());
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 387u); // 32 digit pairs -> 32 data codes
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_over_max_digits_051
 * @tc.desc: Verify a 65 digit payload exceeds the limit and returns nullptr.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_over_max_digits_051, TestSize.Level1)
{
    std::string text(BARCODE_MAX_PAYLOAD + 1, '1');
    BarcodeImage *barcode = BarcodeImageEncodeString(text.c_str());
    EXPECT_EQ(barcode, nullptr);
}

/**
 * @tc.name: barcode_encode_fnc_tokens_052
 * @tc.desc: Verify the "[FNC2]".."[FNC4]" aliases match their literal FNC bytes.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_fnc_tokens_052, TestSize.Level1)
{
    const char *tokens[] = { "[FNC1]", "[FNC2]", "[FNC3]", "[FNC4]" };
    const char *literals[] = { "\xf1", "\xf2", "\xf3", "\xf4" };
    for (size_t i = 0; i < sizeof(tokens) / sizeof(tokens[0]); i++) {
        std::string tokenText = std::string(tokens[i]) + "1234";
        std::string literalText = std::string(literals[i]) + "1234";
        BarcodeImage *token = BarcodeImageEncodeString(tokenText.c_str());
        BarcodeImage *literal = BarcodeImageEncodeString(literalText.c_str());
        ASSERT_NE(token, nullptr);
        ASSERT_NE(literal, nullptr);
        EXPECT_EQ(token->width, literal->width);
        EXPECT_EQ(memcmp(token->data, literal->data, token->width), 0);
        EXPECT_TRUE(BarcodeIsIso15417Valid(token));
        BarcodeImageFree(token);
        BarcodeImageFree(literal);
    }
}

/**
 * @tc.name: barcode_encode_fnc1_only_053
 * @tc.desc: Verify a payload consisting only of FNC1 produces a valid symbol.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_fnc1_only_053, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("[FNC1]");
    ASSERT_NE(barcode, nullptr);
    EXPECT_EQ(barcode->width, 46u); // start + FNC1 + checksum + stop
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_encode_fnc1_at_end_054
 * @tc.desc: Verify the "[FNC1]" alias is also folded when it appears at the end.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_encode_fnc1_at_end_054, TestSize.Level1)
{
    BarcodeImage *barcode = BarcodeImageEncodeString("0112345678[FNC1]");
    ASSERT_NE(barcode, nullptr);
    EXPECT_TRUE(BarcodeHasValidModules(barcode));
    EXPECT_TRUE(BarcodeIsIso15417Valid(barcode));
    BarcodeImageFree(barcode);
}

/**
 * @tc.name: barcode_free_null_data_055
 * @tc.desc: Verify BarcodeImageFree tolerates a barcode whose data pointer is null.
 * @tc.type: FUNC
 * @tc.require: issueI000001
 */
HWTEST_F(BarcodeGeneratorTest, barcode_free_null_data_055, TestSize.Level1)
{
    BarcodeImage *barcode = static_cast<BarcodeImage *>(malloc(sizeof(BarcodeImage)));
    ASSERT_NE(barcode, nullptr);
    barcode->width = 0;
    barcode->data = nullptr;
    BarcodeImageFree(barcode);
}

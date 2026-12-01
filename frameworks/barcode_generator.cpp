/*
 * Copyright (c) 2022-2026 Huawei Device Co., Ltd.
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

#include "qrcode_generator.h"
#include <climits>
#include <cstring>
#include "qrcode_inner.h"
#include "securec.h"

namespace {
const int32_t MODULE_BITS = 11;
const int32_t STOP_BITS = 13;
const uint16_t STOP_PATTERN = 0x18EB;
const int32_t CHECKSUM_MOD = 103;

const int32_t START_CODE_A = 103;
const int32_t START_CODE_B = 104;
const int32_t START_CODE_C = 105;

const int32_t SWITCH_TO_A = 101;
const int32_t SWITCH_TO_B = 100;
const int32_t SWITCH_TO_C = 99;

const char FNC1 = '\xf1';
const char FNC2 = '\xf2';
const char FNC3 = '\xf3';
const char FNC4 = '\xf4';

struct FncToken {
    const char *token;
    size_t length;
    char value;
};

const FncToken FNC_TOKENS[] = {
    { "[FNC1]", sizeof("[FNC1]") - 1, FNC1},
    { "[FNC2]", sizeof("[FNC2]") - 1, FNC2},
    { "[FNC3]", sizeof("[FNC3]") - 1, FNC3},
    { "[FNC4]", sizeof("[FNC4]") - 1, FNC4},
};

#ifndef BARCODE_MAX_PAYLOAD_LEN
#define BARCODE_MAX_PAYLOAD_LEN 64
#endif

const int32_t MAX_PAYLOAD_LEN = BARCODE_MAX_PAYLOAD_LEN;

enum BarcodeMode {
    MODE_A = 0,
    MODE_B,
    MODE_C,
    MODE_COUNT,
};

const int32_t TRY_ORDER[MODE_COUNT] = { MODE_C, MODE_A, MODE_B};
const int32_t START_CODES[MODE_COUNT] = {START_CODE_A, START_CODE_B, START_CODE_C};

const uint16_t SYMBOL_PATTERNS[] = {
    0x6CC,
    0x66C,
    0x666,
    0x498,
    0x48C,
    0x44C,
    0x4C8,
    0x4C4,
    0x464,
    0x648,
    0x644,
    0x624,
    0x59C,
    0x4DC,
    0x4CE,
    0x5CC,
    0x4EC,
    0x4E6,
    0x672,
    0x65C,
    0x64E,
    0x6E4,
    0x674,
    0x76E,
    0x74C,
    0x72C,
    0x726,
    0x764,
    0x734,
    0x732,
    0x6D8,
    0x6C6,
    0x636,
    0x518,
    0x458,
    0x446,
    0x588,
    0x468,
    0x462,
    0x688,
    0x628,
    0x622,
    0x5B8,
    0x58E,
    0x46E,
    0x5D8,
    0x5C6,
    0x476,
    0x776,
    0x68E,
    0x62E,
    0x6E8,
    0x6E2,
    0x6EE,
    0x758,
    0x746,
    0x716,
    0x768,
    0x762,
    0x71A,
    0x77A,
    0x642,
    0x78A,
    0x530,
    0x50C,
    0x4B0,
    0x486,
    0x42C,
    0x426,
    0x590,
    0x584,
    0x4D0,
    0x4C2,
    0x434,
    0x432,
    0x612,
    0x650,
    0x7BA,
    0x614,
    0x47A,
    0x53C,
    0x4BC,
    0x49E,
    0x5E4,
    0x4F4,
    0x4F2,
    0x7A4,
    0x794,
    0x792,
    0x6DE,
    0x6F6,
    0x7B6,
    0x578,
    0x51E,
    0x45E,
    0x5E8,
    0x5E2,
    0x7A8,
    0x7A2,
    0x5DE,
    0x5EE,
    0x75E,
    0x7AE,
    0x684,
    0x690,
    0x69C,
};

static_assert(sizeof(SYMBOL_PATTERNS)/sizeof(SYMBOL_PATTERNS[0]) == 106,
    "Code 128 defines symbol characters 0..105");

struct DpState {
    int32_t cost;
    int32_t prevPos;
    int32_t prevMode;
    int32_t code;
};

#define CODE128_MODE_A_NUM_OFFEST 64
#define CODE128_MODE_A_NUM_FNC1 102
#define CODE128_MODE_A_NUM_FNC2 97
#define CODE128_MODE_A_NUM_FNC3 96
#define CODE128_MODE_A_NUM_FNC4 101

int32_t CharToCodeA(char value)
{
    if (value >= ' ' && value <= '_') {
        return value - ' ';
    }
    if (value > 0 && value < ' ') {
        return value + CODE128_MODE_A_NUM_OFFEST;
    }
    switch (value) {
        case FNC1: return CODE128_MODE_A_NUM_FNC1;
        case FNC2: return CODE128_MODE_A_NUM_FNC2;
        case FNC3: return CODE128_MODE_A_NUM_FNC3;
        case FNC4: return CODE128_MODE_A_NUM_FNC4;
        default: return -1;
    }
}

#define CODE128_MODE_B_NUM_FNC1 102
#define CODE128_MODE_B_NUM_FNC2 97
#define CODE128_MODE_B_NUM_FNC3 96
#define CODE128_MODE_B_NUM_FNC4 100

int32_t CharToCodeB(char value)
{
    uint8_t byte = static_cast<uint8_t>(value);
    if (byte >= ' ' && byte <= 0x7F) {
        return byte - ' ';
    }
    switch (value) {
        case FNC1: return CODE128_MODE_B_NUM_FNC1;
        case FNC2: return CODE128_MODE_B_NUM_FNC2;
        case FNC3: return CODE128_MODE_B_NUM_FNC3;
        case FNC4: return CODE128_MODE_B_NUM_FNC4;
        default: return -1;
    }
}

#define CODE128_MODE_C_NUM_OFFEST 10
#define CODE128_MODE_C_NUM_FNC1 102
#define CODE128_MODE_PLANCODES_LEN 2
int32_t CharToCode(int32_t mode, const char *p, int32_t remain, int32_t *consumed)
{
    if (remain <= 0) {
        return -1;
    }
    *consumed = 1;

    if (mode == MODE_A) {
        return CharToCodeA(*p);
    }
    if (mode == MODE_B) {
        return CharToCodeB(*p);
    }
    if (mode != MODE_C) {
        return -1;
    }

    if (*p == FNC1) {
        return CODE128_MODE_C_NUM_FNC1;
    }
    if (remain < CODE128_MODE_PLANCODES_LEN) {
        return -1;
    }
    if (p[0] >= '0' && p[0] <= '9' && p[1] >= '0' && p[1] <= '9') {
        *consumed = CODE128_MODE_PLANCODES_LEN;
        return CODE128_MODE_C_NUM_OFFEST * (p[0] - '0') + (p[1] - '0');
    }
    return -1;
}

int32_t SwitchCode(int32_t toMode)
{
    if (toMode == MODE_C) {
        return SWITCH_TO_C;
    }
    if (toMode == MODE_A) {
        return SWITCH_TO_A;
    }
    if (toMode == MODE_B) {
        return SWITCH_TO_B;
    }
    return -1;
}

bool EmitCode(int32_t code, uint8_t *out, int32_t capacity, int32_t *pos)
{
    if (code < 0 || code >= static_cast<int32_t>(sizeof(SYMBOL_PATTERNS)/sizeof(SYMBOL_PATTERNS[0]))) {
        return false;
    }
    if (*pos + MODULE_BITS > capacity) {
        return false;
    }
    uint32_t pattern = SYMBOL_PATTERNS[code];
    for (int32_t i = MODULE_BITS - 1; i >= 0; i--) {
        out[(*pos)++] = ((pattern >> static_cast<uint32_t>(i)) & 1U) ? 1 : 0;
    }
    return true;
}

bool EmitStopPattern(uint8_t *out, int32_t capacity, int32_t *pos)
{
    if (*pos + STOP_BITS > capacity) {
        return false;
    }
    for (int32_t i = STOP_BITS - 1; i >= 0; i--) {
        out[(*pos)++] = ((STOP_PATTERN >> static_cast<uint32_t>(i)) & 1U) ? 1 : 0;
    }
    return true;
}

bool EmitChecksum(const int32_t *codes, int32_t  count, uint8_t *out, int32_t capacity, int32_t *pos)
{
    int32_t sum = codes[0];
    for (int32_t i = 1; i < count; i++) {
        sum += codes[i] * i;
    }
    return EmitCode(sum % CHECKSUM_MOD, out, capacity, pos);
}

int32_t EncodeEmpty(uint8_t *out, int32_t capacity)
{
    int32_t pos = 0;
    const int32_t codes[] = { START_CODE_C };
    if (!EmitCode(codes[0], out, capacity, &pos) ||
        !EmitChecksum(codes, 1, out, capacity, &pos) ||
        !EmitStopPattern(out, capacity, &pos)) {
        return 0;
    }
    return pos;
}

static int32_t ComputePlanCodes(const char *payload, int32_t len, DpState *dp)
{
    int32_t stateCount = (len + 1) * MODE_COUNT;
    for (int32_t i = 0; i < stateCount; i++) {
        dp[i].cost = -1;
        dp[i].prevPos = -1;
        dp[i].prevMode = -1;
        dp[i].code = -1;
    }
    for (int32_t m = 0; m < MODE_COUNT; m++) {
        dp[m].cost = 1;
    }
    for (int32_t pos = 0; pos < len; pos++) {
        for (int32_t m = 0; m < MODE_COUNT; m++) {
            const DpState *cur = &dp[pos * MODE_COUNT + m];
            if (cur->cost < 0) {
                continue;
            }
            for (int32_t k = 0; k < MODE_COUNT; k++) {
                int32_t toMode = TRY_ORDER[k];
                int32_t consumed = 0;
                int32_t code = CharToCode(toMode, payload + pos, len - pos, &consumed);
                if (code < 0) {
                    continue;
                }
                int32_t nextPos = pos + consumed;
                int32_t nextCost = cur->cost + 1 + ((toMode != m) ? 1 : 0);
                DpState *next = &dp[nextPos * MODE_COUNT + toMode];
                if (next->cost < 0 || nextCost < next->cost) {
                    next->cost = nextCost;
                    next->prevPos = pos;
                    next->prevMode = m;
                    next->code = code;
                }
            }
        }
    }
    int32_t bestMode = -1;
    int32_t bestCost = INT_MAX;
    for (int32_t k = 0; k < MODE_COUNT; k++) {
        int32_t m = TRY_ORDER[k];
        const DpState *st = &dp[len * MODE_COUNT + m];
        if (st->cost >= 0 && st->cost < bestCost) {
            bestCost = st->cost;
            bestMode = m;
        }
    }
    return bestMode;
}


int32_t PlanCodes(const char *payload, int32_t len, int32_t *codes, int32_t codeCapacity)
{
    int32_t stateCount = (len + 1) * MODE_COUNT;
    DpState *dp = static_cast<DpState *>(QrcodeMalloc(static_cast<size_t>(stateCount) * sizeof(DpState)));
    if (dp == nullptr) {
        return 0;
    }
    int32_t bestMode = ComputePlanCodes(payload, len, dp);
    if (bestMode < 0) {
        QrcodeFree(dp);
        return 0;
    }

    int32_t count = 0;
    int32_t pos = len;
    int32_t m = bestMode;
    while (pos > 0) {
        const DpState *st = &dp[pos * MODE_COUNT + m];
        if (count >= codeCapacity) {
            QrcodeFree(dp);
            return 0;
        }
        codes[count++] = st->code;
        int32_t prevMode = st->prevMode;
        if (prevMode != m) {
            if (count >= codeCapacity) {
                QrcodeFree(dp);
                return 0;
            }
            codes[count++] = SwitchCode(m);
        }
        pos = st->prevPos;
        m = prevMode;
    }
    if (count >= codeCapacity) {
        QrcodeFree(dp);
        return 0;
    }
    codes[count++] = START_CODES[m];
    QrcodeFree(dp);

    for (int32_t i = 0; i < count / CODE128_MODE_PLANCODES_LEN; i++) {
        int32_t tmp = codes[i];
        codes[i] = codes[count - 1 - i];
        codes[count - 1 - i] = tmp;
    }
    return count;
}

int32_t EncodeModules(const char *payload, int32_t len, uint8_t *out, int32_t capacity)
{
    if (len == 0) {
        return EncodeEmpty(out, capacity);
    }

    int32_t codeCapacity = 2 * len + 2;
    int32_t *codes = static_cast<int32_t *>(QrcodeMalloc(static_cast<size_t>(codeCapacity) * sizeof(int32_t)));
    if (codes == nullptr) {
        return 0;
    }
    int32_t codeCount = PlanCodes(payload, len, codes, codeCapacity);
    if (codeCount <= 0) {
        QrcodeFree(codes);
        return 0;
    }
    int32_t pos = 0;
    bool ok = true;
    for (int32_t i = 0; i < codeCount && ok; i++) {
        ok = EmitCode(codes[i], out, capacity, &pos);
    }
    if (ok) {
        ok = EmitChecksum(codes, codeCount, out, capacity, &pos);
    }
    QrcodeFree(codes);
    if (!ok) {
        return 0;
    }
    if (!EmitStopPattern(out, capacity, &pos)) {
        return 0;
    }
    return pos;
}

int32_t Preprocess(const char *text, char *out, size_t outCapacity)
{
    const size_t maxLen = outCapacity - 1;
    size_t len = 0;
    for (const char *s = text; *s != '\0'; s++) {
        bool folded = false;
        for (size_t i = 0; i < sizeof(FNC_TOKENS) / sizeof(FNC_TOKENS[0]); i++) {
            if (strncmp(s, FNC_TOKENS[i].token, FNC_TOKENS[i].length) != 0) {
                continue;
            }
            if (len >= maxLen) {
                return -1;
            }
            out[len++] = FNC_TOKENS[i].value;
            s += FNC_TOKENS[i].length - 1;
            folded = true;
            break;
        }
        if (folded) {
            continue;
        }
        if (*s == ' ') {
            continue;
        }
        if (len >= maxLen) {
                return -1;
        }
        out[len++] = *s;
    }
    out[len] = '\0';
    return static_cast<int32_t>(len);
}
} // namespace

BarcodeImage *BarcodeImageEncodeString(const char *text)
{
    if (text == nullptr || text[0] == '\0') {
        return nullptr;
    }

    char *payload = static_cast<char *>(QrcodeMalloc(MAX_PAYLOAD_LEN + 1));
    if (payload == nullptr) {
        return nullptr;
    }
    int32_t payloadLen = Preprocess(text, payload, MAX_PAYLOAD_LEN + 1);
    if (payloadLen < 0) {
        QrcodeFree(payload);
        return nullptr;
    }
    
    int32_t capacity = (2 * payloadLen + 2) * MODULE_BITS + STOP_BITS;
    uint8_t *modules = static_cast<uint8_t *>(QrcodeMalloc(static_cast<size_t>(capacity)));
    if (modules == nullptr) {
        QrcodeFree(payload);
        return nullptr;
    }
    int32_t width = EncodeModules(payload, payloadLen, modules, capacity);
    QrcodeFree(payload);
    if (width <= 0) {
        QrcodeFree(modules);
        return nullptr;
    }
    BarcodeImage *barcode = static_cast<BarcodeImage *>(QrcodeMalloc(sizeof(BarcodeImage)));
    if (barcode == nullptr) {
        QrcodeFree(modules);
        return nullptr;
    }
    barcode->data = static_cast<uint8_t *>(QrcodeMalloc(static_cast<size_t>(width)));
    if (barcode->data == nullptr) {
        QrcodeFree(barcode);
        QrcodeFree(modules);
        return nullptr;
    }
    if (memcpy_s(barcode->data, static_cast<size_t>(width), modules, static_cast<size_t>(width)) != EOK) {
        QrcodeFree(barcode->data);
        QrcodeFree(barcode);
        QrcodeFree(modules);
        return nullptr;
    }
    barcode->width = static_cast<uint32_t>(width);
    QrcodeFree(modules);
    return barcode;
}

bool BarcodeGetModule(const BarcodeImage *barcode, uint32_t xPos)
{
    if (barcode == nullptr || barcode->data == nullptr || barcode->width == 0) {
        return false;
    }
    if (xPos >= barcode->width) {
        return false;
    }
    return barcode->data[xPos] != 0;
}


void BarcodeImageFree(BarcodeImage *barcode)
{
    if (barcode != nullptr) {
        if (barcode->data != nullptr) {
            QrcodeFree(barcode->data);
        }
        QrcodeFree(barcode);
    }
}
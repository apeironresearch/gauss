#include "encoding/leb128.h"
#include "core/buffer.h"
#include "core/log.h"

#include <stdio.h>
#include <string.h>

static int g_failures = 0;

static void expect(int condition, const char *what) {
    if(!condition) {
        gauss_log_error("CHECK FAILED: %s", what);
        g_failures = g_failures + 1;
        return;
    }
    printf("  ok: %s\n", what);
    return;
}

static int bytes_is(const gauss_buffer_t *b, const uint8_t *exp, size_t len) {
    if(b->len != len) {
        return 0;
    }
    return memcmp(b->data, exp, len) == 0;
}

static void test_uleb(void) {
    gauss_buffer_t b;
    gauss_status_t s = GAUSS_ERR;
    uint8_t exp[3] = { 0xe5, 0x8e, 0x26 };     /* 624485 */
    uint64_t value = 0;
    size_t consumed = 0;
    uint64_t cases[5] = { 0, 1, 127, 128, 0xffffffffffffffffull };
    size_t i = 0;

    gauss_buffer_init(&b);
    s = gauss_leb128_encode_u64(624485, &b);
    expect(s == GAUSS_OK && bytes_is(&b, exp, 3), "uleb128(624485) = e5 8e 26");
    s = gauss_leb128_decode_u64(b.data, b.len, &value, &consumed);
    expect(s == GAUSS_OK && value == 624485 && consumed == 3, "uleb128 decode(624485)");
    gauss_buffer_free(&b);

    for(i = 0 ; i < 5 ; i++) {
        gauss_buffer_init(&b);
        s = gauss_leb128_encode_u64(cases[i], &b);
        expect(s == GAUSS_OK, "uleb128 encode case");
        s = gauss_leb128_decode_u64(b.data, b.len, &value, &consumed);
        expect(s == GAUSS_OK && value == cases[i] && consumed == b.len, "uleb128 round-trip");
        gauss_buffer_free(&b);
    }

    /* Truncated: a single continuation byte with no terminator. */
    {
        uint8_t trunc[1] = { 0x80 };
        s = gauss_leb128_decode_u64(trunc, 1, &value, &consumed);
        expect(s == GAUSS_ERR_BAD_ARG, "uleb128 rejects truncated input");
    }
    /* Overflow: 11 continuation bytes. */
    {
        uint8_t over[11] = { 0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x7f };
        s = gauss_leb128_decode_u64(over, 11, &value, &consumed);
        expect(s == GAUSS_ERR_OVERFLOW, "uleb128 rejects >64-bit");
    }

    return;
}

static void test_sleb(void) {
    gauss_buffer_t b;
    gauss_status_t s = GAUSS_ERR;
    uint8_t exp[3] = { 0xc0, 0xbb, 0x78 };     /* -123456 */
    int64_t value = 0;
    size_t consumed = 0;
    int64_t cases[7] = { 0, 1, -1, 63, -64, 64, -123456 };
    size_t i = 0;

    gauss_buffer_init(&b);
    s = gauss_leb128_encode_i64(-123456, &b);
    expect(s == GAUSS_OK && bytes_is(&b, exp, 3), "sleb128(-123456) = c0 bb 78");
    gauss_buffer_free(&b);

    for(i = 0 ; i < 7 ; i++) {
        gauss_buffer_init(&b);
        s = gauss_leb128_encode_i64(cases[i], &b);
        expect(s == GAUSS_OK, "sleb128 encode case");
        s = gauss_leb128_decode_i64(b.data, b.len, &value, &consumed);
        expect(s == GAUSS_OK && value == cases[i] && consumed == b.len, "sleb128 round-trip");
        gauss_buffer_free(&b);
    }

    /* 63 fits in one byte (0x3f); -64 fits in one byte (0x40). */
    gauss_buffer_init(&b);
    s = gauss_leb128_encode_i64(63, &b);
    expect(s == GAUSS_OK && b.len == 1 && b.data[0] == 0x3f, "sleb128(63) = 3f");
    gauss_buffer_free(&b);
    gauss_buffer_init(&b);
    s = gauss_leb128_encode_i64(-64, &b);
    expect(s == GAUSS_OK && b.len == 1 && b.data[0] == 0x40, "sleb128(-64) = 40");
    gauss_buffer_free(&b);

    return;
}

static void test_vlq(void) {
    gauss_buffer_t b;
    gauss_status_t s = GAUSS_ERR;
    uint64_t value = 0;
    size_t consumed = 0;
    uint8_t e80[2] = { 0x81, 0x00 };
    uint8_t e3fff[2] = { 0xff, 0x7f };
    uint8_t e200000[4] = { 0x81, 0x80, 0x80, 0x00 };
    uint64_t cases[6] = { 0, 127, 128, 0x3fff, 0x200000, 0x0fffffff };
    size_t i = 0;

    gauss_buffer_init(&b);
    s = gauss_vlq_encode_u64(0x80, &b);
    expect(s == GAUSS_OK && bytes_is(&b, e80, 2), "vlq(0x80) = 81 00");
    gauss_buffer_free(&b);

    gauss_buffer_init(&b);
    s = gauss_vlq_encode_u64(0x3fff, &b);
    expect(s == GAUSS_OK && bytes_is(&b, e3fff, 2), "vlq(0x3fff) = ff 7f");
    gauss_buffer_free(&b);

    gauss_buffer_init(&b);
    s = gauss_vlq_encode_u64(0x200000, &b);
    expect(s == GAUSS_OK && bytes_is(&b, e200000, 4), "vlq(0x200000) = 81 80 80 00");
    gauss_buffer_free(&b);

    for(i = 0 ; i < 6 ; i++) {
        gauss_buffer_init(&b);
        s = gauss_vlq_encode_u64(cases[i], &b);
        expect(s == GAUSS_OK, "vlq encode case");
        s = gauss_vlq_decode_u64(b.data, b.len, &value, &consumed);
        expect(s == GAUSS_OK && value == cases[i] && consumed == b.len, "vlq round-trip");
        gauss_buffer_free(&b);
    }

    {
        uint8_t trunc[1] = { 0x80 };
        s = gauss_vlq_decode_u64(trunc, 1, &value, &consumed);
        expect(s == GAUSS_ERR_BAD_ARG, "vlq rejects truncated input");
    }

    return;
}

int main(void) {
    printf("[leb128 unsigned]\n");
    test_uleb();
    printf("[leb128 signed]\n");
    test_sleb();
    printf("[vlq]\n");
    test_vlq();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }
    printf("\nPASSED\n");
    return 0;
}

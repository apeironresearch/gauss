#include "core/types.h"
#include "core/log.h"
#include "core/buffer.h"
#include "util/bits.h"

#include <stdio.h>
#include <string.h>

/*
 * Minimal self-checking harness for the foundation layer. No external test framework:
 * each check logs and sets a failure flag, main() returns non-zero if anything failed.
 * This doubles as living documentation of how the primitives are meant to be used.
 */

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

static void test_buffer(void) {
    gauss_buffer_t buf;
    gauss_status_t status = GAUSS_ERR;
    const uint8_t hello[5] = { 'h', 'e', 'l', 'l', 'o' };

    gauss_buffer_init(&buf);

    status = gauss_buffer_from_bytes(&buf, hello, sizeof(hello));
    expect(status == GAUSS_OK, "from_bytes returns GAUSS_OK");
    expect(buf.len == 5, "length is 5 after from_bytes");
    expect(memcmp(buf.data, hello, 5) == 0, "contents match source");

    status = gauss_buffer_append(&buf, (const uint8_t *)" world", 6);
    expect(status == GAUSS_OK, "append returns GAUSS_OK");
    expect(buf.len == 11, "length is 11 after append");
    expect(memcmp(buf.data, "hello world", 11) == 0, "contents match after append");
    expect(buf.cap >= buf.len, "capacity covers length");

    gauss_buffer_free(&buf);
    expect(buf.data == NULL, "data is NULL after free");
    expect(buf.len == 0 && buf.cap == 0, "sizes reset after free");

    gauss_buffer_free(&buf);
    expect(buf.data == NULL, "double free is safe");

    status = gauss_buffer_alloc(&buf, 0);
    expect(status == GAUSS_ERR_BAD_ARG, "zero-capacity alloc is rejected");

    status = gauss_buffer_from_bytes(NULL, hello, 5);
    expect(status == GAUSS_ERR_NULL_ARG, "NULL buffer is rejected");

    return;
}

static void test_logic_ops(void) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t a[4] = { 0xf0, 0x0f, 0xaa, 0x55 };
    uint8_t b[4] = { 0x0f, 0xf0, 0x55, 0xaa };
    uint8_t out[4] = { 0, 0, 0, 0 };

    status = gauss_xor_bytes(out, a, b, 4);
    expect(status == GAUSS_OK, "xor returns GAUSS_OK");
    expect(out[0] == 0xff && out[2] == 0xff, "xor of complements is 0xff");

    status = gauss_and_bytes(out, a, b, 4);
    expect(status == GAUSS_OK && out[0] == 0x00, "and of complements is 0x00");

    status = gauss_or_bytes(out, a, b, 4);
    expect(status == GAUSS_OK && out[0] == 0xff, "or of complements is 0xff");

    /* in-place: xor twice with the same operand restores the original */
    status = gauss_xor_bytes(a, a, b, 4);
    expect(status == GAUSS_OK, "in-place xor returns GAUSS_OK");
    status = gauss_xor_bytes(a, a, b, 4);
    expect(status == GAUSS_OK && a[0] == 0xf0, "double xor restores original (in-place)");

    status = gauss_xor_bytes(NULL, a, b, 4);
    expect(status == GAUSS_ERR_NULL_ARG, "NULL dst rejected");

    return;
}

static void test_words(void) {
    uint8_t be[4] = { 0x12, 0x34, 0x56, 0x78 };
    uint8_t le[4] = { 0x78, 0x56, 0x34, 0x12 };
    uint8_t out[4] = { 0, 0, 0, 0 };

    expect(gauss_load_be32(be) == 0x12345678u, "load_be32 reads big-endian");
    expect(gauss_load_le32(le) == 0x12345678u, "load_le32 reads little-endian");

    gauss_store_be32(out, 0x12345678u);
    expect(memcmp(out, be, 4) == 0, "store_be32 round-trips");

    expect(gauss_rotl32(0x80000001u, 1) == 0x00000003u, "rotl32 wraps the top bit");
    expect(gauss_rotr32(0x00000003u, 1) == 0x80000001u, "rotr32 is the inverse of rotl32");
    expect(gauss_rotl32(0xdeadbeefu, 0) == 0xdeadbeefu, "rotl32 by 0 is identity");
    expect(gauss_rotl64(0x1u, 4) == 0x10u, "rotl64 shifts correctly");

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[buffer]\n");
    test_buffer();

    printf("[logic ops]\n");
    test_logic_ops();

    printf("[words]\n");
    test_words();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

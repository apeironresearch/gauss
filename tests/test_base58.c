#include "core/buffer.h"
#include "encoding/base58.h"
#include "encoding/baserepr.h"
#include "core/log.h"

#include <stdio.h>
#include <string.h>

/*
 * Known-answer tests for base58.
 * Vectors: Bitcoin Core base58_encode_decode.json (hex input -> base58 string).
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

/*
 * Decode the hex input to raw bytes, assert base58-encoding them yields `expected`, and
 * assert decoding `expected` reproduces the raw bytes.
 */
static void check_vector(const char *hex_in, const char *expected) {
    gauss_buffer_t raw;
    gauss_buffer_t enc;
    gauss_buffer_t dec;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&raw);
    gauss_buffer_init(&enc);
    gauss_buffer_init(&dec);

    status = gauss_hex_decode(hex_in, &raw);
    expect(status == GAUSS_OK, "hex input decodes");

    status = gauss_base58_encode(raw.data, raw.len, &enc);
    expect(status == GAUSS_OK && strcmp((const char *)enc.data, expected) == 0, expected);

    status = gauss_base58_decode(expected, &dec);
    expect(status == GAUSS_OK, "base58 decodes");
    expect(dec.len == raw.len && (raw.len == 0 || memcmp(dec.data, raw.data, raw.len) == 0),
           "base58 round-trips to original bytes");

    gauss_buffer_free(&raw);
    gauss_buffer_free(&enc);
    gauss_buffer_free(&dec);

    return;
}

static void test_vectors(void) {
    check_vector("", "");
    check_vector("61", "2g");
    check_vector("626262", "a3gV");
    check_vector("636363", "aPEr");
    check_vector("73696d706c792061206c6f6e6720737472696e67", "2cFupjhnEsSn59qHXstmK2ffpLv2");
    check_vector("00eb15231dfceb60925886b67d065299925915aeb172c06647",
                 "1NS17iag9jJgTHD1VXjvLCEnZuQ3rJDE9L");
    check_vector("00000000000000000000", "1111111111");

    return;
}

static void test_errors(void) {
    gauss_buffer_t dec;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&dec);
    status = gauss_base58_decode("0OIl", &dec);     /* all excluded from the alphabet */
    expect(status == GAUSS_ERR_BAD_ARG, "excluded characters rejected");
    gauss_buffer_free(&dec);

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[base58 vectors]\n");
    test_vectors();

    printf("[base58 errors]\n");
    test_errors();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

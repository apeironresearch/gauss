#include "encoding/baserepr.h"
#include "encoding/base64.h"
#include "encoding/base58.h"
#include "encoding/url.h"
#include "core/log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Exercises the one-shot "_alloc" convenience API: ptr = encode/decode(...); free(ptr).
 * Confirms round-trips, out_len, and that a successful-but-empty result is non-NULL.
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

static void test_hex(void) {
    const uint8_t in[4] = { 0xde, 0xad, 0xbe, 0xef };
    char *hex = NULL;
    uint8_t *back = NULL;
    size_t hex_len = 0;
    size_t back_len = 0;

    hex = gauss_hex_encode_alloc(in, sizeof(in), &hex_len);
    expect(hex != NULL && hex_len == 8 && strcmp(hex, "deadbeef") == 0, "hex_encode_alloc");

    back = gauss_hex_decode_alloc(hex, &back_len);
    expect(back != NULL && back_len == 4 && memcmp(back, in, 4) == 0, "hex_decode_alloc round-trip");

    free(hex);
    free(back);

    return;
}

static void test_base64_and_url(void) {
    const char *msg = "Hello World!";
    char *enc = NULL;
    uint8_t *dec = NULL;
    size_t enc_len = 0;
    size_t dec_len = 0;

    enc = gauss_base64_encode_alloc((const uint8_t *)msg, strlen(msg), 0, 1, &enc_len);
    expect(enc != NULL && strcmp(enc, "SGVsbG8gV29ybGQh") == 0, "base64_encode_alloc");

    dec = gauss_base64_decode_alloc(enc, &dec_len);
    expect(dec != NULL && dec_len == strlen(msg) && memcmp(dec, msg, dec_len) == 0,
           "base64_decode_alloc round-trip");

    free(enc);
    free(dec);

    enc = gauss_url_encode_alloc((const uint8_t *)msg, strlen(msg), 1, &enc_len);
    expect(enc != NULL && strcmp(enc, "Hello+World%21") == 0, "url_encode_alloc (form)");
    free(enc);

    return;
}

static void test_base58(void) {
    const uint8_t in[2] = { 0x00, 0x61 };   /* leading zero + 'a' */
    char *enc = NULL;
    uint8_t *dec = NULL;
    size_t enc_len = 0;
    size_t dec_len = 0;

    enc = gauss_base58_encode_alloc(in, sizeof(in), &enc_len);
    expect(enc != NULL, "base58_encode_alloc");

    dec = gauss_base58_decode_alloc(enc, &dec_len);
    expect(dec != NULL && dec_len == 2 && memcmp(dec, in, 2) == 0, "base58_decode_alloc round-trip");

    free(enc);
    free(dec);

    return;
}

static void test_empty_is_non_null(void) {
    char *enc = NULL;
    size_t enc_len = 123;

    enc = gauss_base64_encode_alloc((const uint8_t *)"", 0, 0, 1, &enc_len);
    expect(enc != NULL && enc_len == 0 && enc[0] == '\0', "empty encode returns non-NULL, len 0");

    free(enc);

    return;
}

static void test_error_is_null(void) {
    uint8_t *dec = NULL;
    size_t dec_len = 7;

    dec = gauss_base64_decode_alloc("@@@@", &dec_len);
    expect(dec == NULL && dec_len == 0, "decode error returns NULL, len 0");

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[alloc api: hex]\n");
    test_hex();

    printf("[alloc api: base64 + url]\n");
    test_base64_and_url();

    printf("[alloc api: base58]\n");
    test_base58();

    printf("[alloc api: empty / error]\n");
    test_empty_is_non_null();
    test_error_is_null();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

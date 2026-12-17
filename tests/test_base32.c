#include "core/buffer.h"
#include "encoding/base32.h"
#include "core/log.h"

#include <stdio.h>
#include <string.h>

/*
 * Known-answer tests for base32.
 * Vectors: RFC 4648 section 10 ("", f, fo, foo, foob, fooba, foobar).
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

static void check_encode(const char *in, const char *expected, const char *desc) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);

    status = gauss_base32_encode((const uint8_t *)in, strlen(in), 1, &out);
    expect(status == GAUSS_OK, desc);

    if(status == GAUSS_OK) {
        expect(out.data != NULL && strcmp((const char *)out.data, expected) == 0, expected);
    }

    gauss_buffer_free(&out);

    return;
}

static void check_decode(const char *in, const char *expected, size_t expected_len, const char *desc) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);

    status = gauss_base32_decode(in, &out);
    expect(status == GAUSS_OK, desc);

    if(status == GAUSS_OK) {
        expect(out.len == expected_len, "decoded length matches");
        expect(expected_len == 0 || memcmp(out.data, expected, expected_len) == 0, "decoded bytes match");
    }

    gauss_buffer_free(&out);

    return;
}

static void test_rfc_vectors(void) {
    check_encode("", "", "encode empty");
    check_encode("f", "MY======", "encode f");
    check_encode("fo", "MZXQ====", "encode fo");
    check_encode("foo", "MZXW6===", "encode foo");
    check_encode("foob", "MZXW6YQ=", "encode foob");
    check_encode("fooba", "MZXW6YTB", "encode fooba");
    check_encode("foobar", "MZXW6YTBOI======", "encode foobar");

    check_decode("MY======", "f", 1, "decode MY======");
    check_decode("MZXW6YTBOI======", "foobar", 6, "decode foobar");
    check_decode("mzxw6ytboi======", "foobar", 6, "decode lower-case accepted");

    return;
}

static void test_roundtrip_and_errors(void) {
    gauss_buffer_t enc;
    gauss_buffer_t dec;
    gauss_status_t status = GAUSS_ERR;
    uint8_t all[256];
    size_t i = 0;

    for(i = 0 ; i < sizeof(all) ; i++) {
        all[i] = (uint8_t)i;
    }

    gauss_buffer_init(&enc);
    gauss_buffer_init(&dec);

    status = gauss_base32_encode(all, sizeof(all), 1, &enc);
    expect(status == GAUSS_OK, "encode 0..255");

    status = gauss_base32_decode((const char *)enc.data, &dec);
    expect(status == GAUSS_OK, "decode 0..255");
    expect(dec.len == sizeof(all) && memcmp(dec.data, all, sizeof(all)) == 0, "0..255 round-trips");

    gauss_buffer_free(&enc);
    gauss_buffer_free(&dec);

    gauss_buffer_init(&dec);
    status = gauss_base32_decode("0189", &dec);
    expect(status == GAUSS_ERR_BAD_ARG, "invalid digits (0,1,8,9) rejected");
    gauss_buffer_free(&dec);

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[base32 rfc vectors]\n");
    test_rfc_vectors();

    printf("[base32 round-trip + errors]\n");
    test_roundtrip_and_errors();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

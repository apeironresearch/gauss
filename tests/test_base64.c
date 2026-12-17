#include "core/buffer.h"
#include "encoding/base64.h"
#include "core/log.h"

#include <stdio.h>
#include <string.h>

/*
 * Known-answer tests for base64.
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

    status = gauss_base64_encode((const uint8_t *)in, strlen(in), 0, 1, &out);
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

    status = gauss_base64_decode(in, &out);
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
    check_encode("f", "Zg==", "encode f");
    check_encode("fo", "Zm8=", "encode fo");
    check_encode("foo", "Zm9v", "encode foo");
    check_encode("foob", "Zm9vYg==", "encode foob");
    check_encode("fooba", "Zm9vYmE=", "encode fooba");
    check_encode("foobar", "Zm9vYmFy", "encode foobar");

    check_decode("Zg==", "f", 1, "decode Zg==");
    check_decode("Zm8=", "fo", 2, "decode Zm8=");
    check_decode("Zm9vYmFy", "foobar", 6, "decode foobar");
    check_decode("Zg", "f", 1, "decode unpadded Zg");

    return;
}

static void test_url_safe(void) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;
    const uint8_t ff[3] = { 0xff, 0xff, 0xff };

    gauss_buffer_init(&out);
    status = gauss_base64_encode(ff, sizeof(ff), 0, 1, &out);
    expect(status == GAUSS_OK && strcmp((const char *)out.data, "////") == 0, "standard alphabet uses +/");
    gauss_buffer_free(&out);

    gauss_buffer_init(&out);
    status = gauss_base64_encode(ff, sizeof(ff), 1, 1, &out);
    expect(status == GAUSS_OK && strcmp((const char *)out.data, "____") == 0, "url-safe alphabet uses -_");
    gauss_buffer_free(&out);

    /* both alphabets decode */
    check_decode("////", (const char *)ff, 3, "decode standard ////");
    check_decode("____", (const char *)ff, 3, "decode url-safe ____");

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

    status = gauss_base64_encode(all, sizeof(all), 0, 1, &enc);
    expect(status == GAUSS_OK, "encode 0..255");

    status = gauss_base64_decode((const char *)enc.data, &dec);
    expect(status == GAUSS_OK, "decode 0..255");
    expect(dec.len == sizeof(all) && memcmp(dec.data, all, sizeof(all)) == 0, "0..255 round-trips");

    gauss_buffer_free(&enc);
    gauss_buffer_free(&dec);

    gauss_buffer_init(&dec);
    status = gauss_base64_decode("@@@@", &dec);
    expect(status == GAUSS_ERR_BAD_ARG, "invalid char rejected");
    gauss_buffer_free(&dec);

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[base64 rfc vectors]\n");
    test_rfc_vectors();

    printf("[base64 url-safe]\n");
    test_url_safe();

    printf("[base64 round-trip + errors]\n");
    test_roundtrip_and_errors();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

#include "encoding/radix.h"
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

static int str_is(const gauss_buffer_t *b, const char *expected) {
    if(b->len != strlen(expected)) {
        return 0;
    }
    return memcmp(b->data, expected, b->len) == 0;
}

static int bytes_is(const gauss_buffer_t *b, const uint8_t *expected, size_t len) {
    if(b->len != len) {
        return 0;
    }
    if(len == 0) {
        return 1;
    }
    return memcmp(b->data, expected, len) == 0;
}

/* encode in -> alphabet, decode back, verify both the text and the round trip. */
static void roundtrip(const uint8_t *in, size_t len, const char *alphabet, const char *expect_text) {
    gauss_buffer_t enc;
    gauss_buffer_t dec;
    gauss_status_t s = GAUSS_ERR;

    gauss_buffer_init(&enc);
    gauss_buffer_init(&dec);

    s = gauss_radix_encode(in, len, alphabet, &enc);
    expect(s == GAUSS_OK, "radix encode ok");
    if(expect_text) {
        expect(str_is(&enc, expect_text), expect_text);
    }

    s = gauss_radix_decode((const char *)enc.data, alphabet, &dec);
    expect(s == GAUSS_OK, "radix decode ok");
    expect(bytes_is(&dec, in, len), "radix round-trip matches");

    gauss_buffer_free(&enc);
    gauss_buffer_free(&dec);
    return;
}

int main(void) {
    gauss_buffer_t enc;
    gauss_buffer_t dec;
    gauss_status_t s = GAUSS_ERR;
    uint8_t one_ff[1] = { 0xff };
    uint8_t leading[3] = { 0x00, 0x00, 0x01 };
    uint8_t five[1] = { 0x05 };
    const uint8_t *hello = (const uint8_t *)"Hello, world!";

    printf("[radix base36 / base62]\n");

    /* 255 in base36 is 7*36 + 3 -> "73". */
    roundtrip(one_ff, 1, GAUSS_RADIX_BASE36, "73");

    /* Leading zero bytes map to leading '0' digits (base36 alphabet[0] = '0'). */
    roundtrip(leading, 3, GAUSS_RADIX_BASE36, NULL);
    gauss_buffer_init(&enc);
    s = gauss_radix_encode(leading, 3, GAUSS_RADIX_BASE36, &enc);
    expect(s == GAUSS_OK && enc.len == 3 && enc.data[0] == '0' && enc.data[1] == '0',
           "base36 keeps two leading zero digits");
    gauss_buffer_free(&enc);

    roundtrip(hello, 13, GAUSS_RADIX_BASE62, NULL);
    roundtrip(hello, 13, GAUSS_RADIX_BASE36, NULL);

    printf("[radix custom alphabet]\n");
    /* Binary alphabet: 0x05 -> "101". */
    roundtrip(five, 1, "01", "101");

    printf("[radix errors]\n");
    gauss_buffer_init(&dec);
    s = gauss_radix_decode("7$", GAUSS_RADIX_BASE36, &dec);
    expect(s != GAUSS_OK, "radix rejects invalid character");
    gauss_buffer_free(&dec);

    gauss_buffer_init(&enc);
    s = gauss_radix_encode(one_ff, 1, "0", &enc);     /* base 1 */
    expect(s == GAUSS_ERR_BAD_ARG, "radix rejects alphabet shorter than 2");
    gauss_buffer_free(&enc);

    gauss_buffer_init(&enc);
    s = gauss_radix_encode(one_ff, 1, "0120", &enc);  /* duplicate '0' */
    expect(s == GAUSS_ERR_BAD_ARG, "radix rejects duplicate alphabet char");
    gauss_buffer_free(&enc);

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }
    printf("\nPASSED\n");
    return 0;
}

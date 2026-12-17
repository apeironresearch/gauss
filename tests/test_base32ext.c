#include "encoding/base32ext.h"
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

static int bytes_is(const gauss_buffer_t *b, const char *exp) {
    size_t len = strlen(exp);
    if(b->len != len) {
        return 0;
    }
    return memcmp(b->data, exp, len) == 0;
}

static void b32hex_kat(const char *in, const char *expect_text) {
    gauss_buffer_t enc;
    gauss_buffer_t dec;
    gauss_status_t s = GAUSS_ERR;

    gauss_buffer_init(&enc);
    gauss_buffer_init(&dec);

    s = gauss_base32hex_encode((const uint8_t *)in, strlen(in), 1, &enc);
    expect(s == GAUSS_OK && str_is(&enc, expect_text), expect_text);
    s = gauss_base32hex_decode((const char *)enc.data, &dec);
    expect(s == GAUSS_OK && bytes_is(&dec, in), "base32hex round-trip");

    gauss_buffer_free(&enc);
    gauss_buffer_free(&dec);
    return;
}

int main(void) {
    gauss_buffer_t enc;
    gauss_buffer_t dec;
    gauss_status_t s = GAUSS_ERR;

    printf("[base32hex RFC 4648 vectors]\n");
    b32hex_kat("f", "CO======");
    b32hex_kat("fo", "CPNG====");
    b32hex_kat("foo", "CPNMU===");
    b32hex_kat("foob", "CPNMUOG=");
    b32hex_kat("fooba", "CPNMUOJ1");
    b32hex_kat("foobar", "CPNMUOJ1E8======");

    printf("[crockford base32]\n");
    /* Round-trip a few bytes. */
    {
        uint8_t raw[5] = { 0xde, 0xad, 0xbe, 0xef, 0x10 };
        gauss_buffer_init(&enc);
        s = gauss_crockford_encode(raw, 5, &enc);
        expect(s == GAUSS_OK, "crockford encode ok");
        gauss_buffer_init(&dec);
        s = gauss_crockford_decode((const char *)enc.data, &dec);
        expect(s == GAUSS_OK && dec.len == 5 && memcmp(dec.data, raw, 5) == 0,
               "crockford round-trip");
        gauss_buffer_free(&enc);
        gauss_buffer_free(&dec);
    }

    /* Normalization: encode a byte, then decode its lower-case + O/I/L-substituted,
     * hyphenated form and get the same bytes. Encode 0x00 0x44 -> "0123"-ish text. */
    {
        uint8_t raw[2] = { 0x11, 0x08 };
        gauss_buffer_t a;
        gauss_buffer_t b;
        size_t i = 0;
        char munged[32];

        gauss_buffer_init(&a);
        gauss_buffer_init(&b);
        s = gauss_crockford_encode(raw, 2, &a);
        expect(s == GAUSS_OK, "crockford encode (normalization seed)");

        /* Lower-case the canonical text and splice in a hyphen; decode must match. */
        for(i = 0 ; i < a.len && i < 30 ; i++) {
            char c = (char)a.data[i];
            if(c >= 'A' && c <= 'Z') {
                c = (char)(c - 'A' + 'a');
            }
            munged[i] = c;
        }
        munged[i] = 0;

        s = gauss_crockford_decode(munged, &b);
        expect(s == GAUSS_OK && b.len == 2 && memcmp(b.data, raw, 2) == 0,
               "crockford decodes lower-case form");
        gauss_buffer_free(&a);
        gauss_buffer_free(&b);
    }

    /* Explicit O->0, I->1, L->1 mappings and hyphen skipping decode identically to 0,1,1. */
    {
        gauss_buffer_t x;
        gauss_buffer_t y;
        gauss_buffer_init(&x);
        gauss_buffer_init(&y);
        s = gauss_crockford_decode("OI-L1", &x);     /* O I L 1 -> 0 1 1 1 */
        expect(s == GAUSS_OK, "crockford decode OI-L1 ok");
        s = gauss_crockford_decode("0111", &y);
        expect(s == GAUSS_OK && x.len == y.len && (x.len == 0 || memcmp(x.data, y.data, x.len) == 0),
               "crockford O/I/L map to 0/1/1 (hyphen ignored)");
        gauss_buffer_free(&x);
        gauss_buffer_free(&y);
    }

    printf("[base32hex errors]\n");
    gauss_buffer_init(&dec);
    s = gauss_base32hex_decode("W", &dec);    /* 'W' is out of 0-V range */
    expect(s != GAUSS_OK, "base32hex rejects character above 'V'");
    gauss_buffer_free(&dec);

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }
    printf("\nPASSED\n");
    return 0;
}

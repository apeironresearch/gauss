#include "core/buffer.h"
#include "encoding/baserepr.h"
#include "core/log.h"

#include <stdio.h>
#include <string.h>

/*
 * Tests for the flexible per-byte radix representation: canonical hex, the surface-form
 * matrix the decoder must tolerate, every radix round-trip, and the ambiguity rejection.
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

/* Decode `text` at `radix` and assert it equals the expected bytes. */
static void check_decode(const char *text, gauss_radix_t radix,
                         const uint8_t *exp, size_t exp_len, const char *desc) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);

    status = gauss_baserepr_decode(text, radix, &out);
    expect(status == GAUSS_OK, desc);

    if(status == GAUSS_OK) {
        expect(out.len == exp_len && (exp_len == 0 || memcmp(out.data, exp, exp_len) == 0), text);
    }

    gauss_buffer_free(&out);

    return;
}

/* Decode is expected to fail with a specific status. */
static void check_decode_fail(const char *text, gauss_radix_t radix,
                              gauss_status_t want, const char *desc) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);

    status = gauss_baserepr_decode(text, radix, &out);
    expect(status == want, desc);

    gauss_buffer_free(&out);

    return;
}

/* Encode `in` under `fmt` and assert the text equals `expected`. */
static void check_encode(const uint8_t *in, size_t in_len, const gauss_baserepr_fmt_t *fmt,
                         const char *expected, const char *desc) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);

    status = gauss_baserepr_encode(in, in_len, fmt, &out);
    expect(status == GAUSS_OK, desc);

    if(status == GAUSS_OK) {
        expect(out.data != NULL && strcmp((const char *)out.data, expected) == 0, expected);
    }

    gauss_buffer_free(&out);

    return;
}

static void test_hex_convenience(void) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;
    const uint8_t foobar[6] = { 'f', 'o', 'o', 'b', 'a', 'r' };

    gauss_buffer_init(&out);
    status = gauss_hex_encode(foobar, sizeof(foobar), &out);
    expect(status == GAUSS_OK && strcmp((const char *)out.data, "666f6f626172") == 0, "hex_encode foobar");
    gauss_buffer_free(&out);

    check_decode("666f6f626172", GAUSS_RADIX_HEX, foobar, 6, "hex_decode round-trip");

    return;
}

static void test_surface_forms(void) {
    const uint8_t want[2] = { 0x01, 0x44 };

    /* every one of these is the same two bytes in hex */
    check_decode("0144", GAUSS_RADIX_HEX, want, 2, "bare concatenated");
    check_decode("01 44", GAUSS_RADIX_HEX, want, 2, "space separated");
    check_decode("01:44", GAUSS_RADIX_HEX, want, 2, "colon separated");
    check_decode("01,44", GAUSS_RADIX_HEX, want, 2, "comma separated");
    check_decode("1-44", GAUSS_RADIX_HEX, want, 2, "dash separated, short token");
    check_decode("0x0144", GAUSS_RADIX_HEX, want, 2, "single 0x prefix");
    check_decode("\\x01\\x44", GAUSS_RADIX_HEX, want, 2, "per-byte backslash-x prefix");
    check_decode("0x01 0x44", GAUSS_RADIX_HEX, want, 2, "per-byte 0x prefix with spaces");
    check_decode("  0144  ", GAUSS_RADIX_HEX, want, 2, "surrounding whitespace ignored");

    return;
}

static void test_prefix_modes(void) {
    const uint8_t in[2] = { 0x01, 0x44 };
    gauss_baserepr_fmt_t fmt;

    fmt.radix = GAUSS_RADIX_HEX;
    fmt.letter_case = GAUSS_CASE_LOWER;
    fmt.prefix_mode = GAUSS_PREFIX_NONE;
    fmt.prefix = NULL;
    fmt.separator = NULL;
    fmt.pad_bytes = 1;
    check_encode(in, sizeof(in), &fmt, "0144", "encode no prefix");

    fmt.letter_case = GAUSS_CASE_UPPER;
    check_encode(in, sizeof(in), &fmt, "0144", "encode uppercase (digits only here)");

    fmt.letter_case = GAUSS_CASE_LOWER;
    fmt.prefix_mode = GAUSS_PREFIX_ONCE;
    check_encode(in, sizeof(in), &fmt, "0x0144", "encode single 0x prefix");

    fmt.prefix_mode = GAUSS_PREFIX_EACH;
    fmt.prefix = "\\x";
    check_encode(in, sizeof(in), &fmt, "\\x01\\x44", "encode per-byte backslash-x");

    return;
}

static void test_uppercase_letters(void) {
    const uint8_t in[2] = { 0xab, 0xcd };
    gauss_baserepr_fmt_t fmt;

    fmt.radix = GAUSS_RADIX_HEX;
    fmt.letter_case = GAUSS_CASE_UPPER;
    fmt.prefix_mode = GAUSS_PREFIX_NONE;
    fmt.prefix = NULL;
    fmt.separator = ":";
    fmt.pad_bytes = 1;
    check_encode(in, sizeof(in), &fmt, "AB:CD", "encode uppercase with colon separator");

    return;
}

static void test_other_radices(void) {
    const uint8_t ad[2] = { 0x41, 0x44 };
    const uint8_t mix[3] = { 0x00, 0x44, 0xff };
    gauss_baserepr_fmt_t fmt;

    /* binary */
    fmt.radix = GAUSS_RADIX_BIN;
    fmt.letter_case = GAUSS_CASE_LOWER;
    fmt.prefix_mode = GAUSS_PREFIX_NONE;
    fmt.prefix = NULL;
    fmt.separator = " ";
    fmt.pad_bytes = 1;
    check_encode(ad, sizeof(ad), &fmt, "01000001 01000100", "encode binary padded");
    check_decode("01000001 01000100", GAUSS_RADIX_BIN, ad, 2, "decode binary separated");
    check_decode("0b01000001 0b01000100", GAUSS_RADIX_BIN, ad, 2, "decode binary with 0b prefixes");
    check_decode("0100000101000100", GAUSS_RADIX_BIN, ad, 2, "decode binary concatenated");

    /* octal */
    fmt.radix = GAUSS_RADIX_OCT;
    fmt.separator = ":";
    check_encode(mix, sizeof(mix), &fmt, "000:104:377", "encode octal padded");
    check_decode("000:104:377", GAUSS_RADIX_OCT, mix, 3, "decode octal separated");

    /* decimal */
    fmt.radix = GAUSS_RADIX_DEC;
    fmt.separator = ",";
    check_encode(mix, sizeof(mix), &fmt, "000,068,255", "encode decimal padded");
    check_decode("000,068,255", GAUSS_RADIX_DEC, mix, 3, "decode decimal separated");
    check_decode("0,68,255", GAUSS_RADIX_DEC, mix, 3, "decode decimal minimal tokens");

    return;
}

static void test_errors(void) {
    check_decode_fail("0xZZ", GAUSS_RADIX_HEX, GAUSS_ERR_BAD_ARG, "invalid hex digit rejected");
    check_decode_fail("400", GAUSS_RADIX_OCT, GAUSS_ERR_RANGE, "octal value > 255 rejected");
    check_decode_fail("256", GAUSS_RADIX_DEC, GAUSS_ERR_RANGE, "decimal value > 255 rejected");
    check_decode_fail("1045", GAUSS_RADIX_OCT, GAUSS_ERR_BAD_ARG, "ambiguous unseparated octal rejected");

    return;
}

static void test_full_byte_roundtrip(void) {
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

    status = gauss_hex_encode(all, sizeof(all), &enc);
    expect(status == GAUSS_OK, "hex encode 0..255");

    status = gauss_hex_decode((const char *)enc.data, &dec);
    expect(status == GAUSS_OK, "hex decode 0..255");
    expect(dec.len == sizeof(all) && memcmp(dec.data, all, sizeof(all)) == 0, "0..255 hex round-trips");

    gauss_buffer_free(&enc);
    gauss_buffer_free(&dec);

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[hex convenience]\n");
    test_hex_convenience();

    printf("[surface forms]\n");
    test_surface_forms();

    printf("[prefix modes]\n");
    test_prefix_modes();

    printf("[uppercase + separator]\n");
    test_uppercase_letters();

    printf("[other radices]\n");
    test_other_radices();

    printf("[errors]\n");
    test_errors();

    printf("[full byte round-trip]\n");
    test_full_byte_roundtrip();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

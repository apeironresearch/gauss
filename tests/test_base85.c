#include "core/buffer.h"
#include "encoding/base85.h"
#include "core/log.h"

#include <stdio.h>
#include <string.h>

/*
 * Tests for Ascii85 (base85).
 * Vector: the classic "Man " -> "9jqo^" group, plus the 'z' zero shorthand, framing
 * tolerance and a full 0..255 round-trip.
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

static void test_known(void) {
    gauss_buffer_t enc;
    gauss_buffer_t dec;
    gauss_status_t status = GAUSS_ERR;
    const uint8_t zeros[4] = { 0, 0, 0, 0 };

    gauss_buffer_init(&enc);
    status = gauss_base85_encode((const uint8_t *)"Man ", 4, &enc);
    expect(status == GAUSS_OK && strcmp((const char *)enc.data, "9jqo^") == 0, "encode 'Man ' -> 9jqo^");
    gauss_buffer_free(&enc);

    gauss_buffer_init(&dec);
    status = gauss_base85_decode("9jqo^", &dec);
    expect(status == GAUSS_OK && dec.len == 4 && memcmp(dec.data, "Man ", 4) == 0, "decode 9jqo^ -> 'Man '");
    gauss_buffer_free(&dec);

    gauss_buffer_init(&enc);
    status = gauss_base85_encode(zeros, 4, &enc);
    expect(status == GAUSS_OK && strcmp((const char *)enc.data, "z") == 0, "zero group -> 'z'");
    gauss_buffer_free(&enc);

    gauss_buffer_init(&dec);
    status = gauss_base85_decode("z", &dec);
    expect(status == GAUSS_OK && dec.len == 4 && memcmp(dec.data, zeros, 4) == 0, "'z' -> 4 zero bytes");
    gauss_buffer_free(&dec);

    gauss_buffer_init(&dec);
    status = gauss_base85_decode("<~9jqo^~>", &dec);
    expect(status == GAUSS_OK && dec.len == 4 && memcmp(dec.data, "Man ", 4) == 0, "framing <~ ~> tolerated");
    gauss_buffer_free(&dec);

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

    status = gauss_base85_encode(all, sizeof(all), &enc);
    expect(status == GAUSS_OK, "encode 0..255");

    status = gauss_base85_decode((const char *)enc.data, &dec);
    expect(status == GAUSS_OK, "decode 0..255");
    expect(dec.len == sizeof(all) && memcmp(dec.data, all, sizeof(all)) == 0, "0..255 round-trips");

    gauss_buffer_free(&enc);
    gauss_buffer_free(&dec);

    gauss_buffer_init(&dec);
    status = gauss_base85_decode("abcvz", &dec);    /* 'v' (0x76) is out of range '!'..'u' */
    expect(status == GAUSS_ERR_BAD_ARG, "out-of-range character rejected");
    gauss_buffer_free(&dec);

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[base85 known]\n");
    test_known();

    printf("[base85 round-trip + errors]\n");
    test_roundtrip_and_errors();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

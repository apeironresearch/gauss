#include "core/buffer.h"
#include "encoding/base91.h"
#include "core/log.h"

#include <stdio.h>
#include <string.h>

/*
 * Tests for basE91.
 * Vector: single byte 'a' (0x61) -> "GB" (derived from the reference algorithm), plus a
 * full 0..255 round-trip and invalid-character rejection.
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
    const uint8_t a = 'a';

    gauss_buffer_init(&enc);
    status = gauss_base91_encode(&a, 1, &enc);
    expect(status == GAUSS_OK && strcmp((const char *)enc.data, "GB") == 0, "encode 'a' -> GB");
    gauss_buffer_free(&enc);

    gauss_buffer_init(&dec);
    status = gauss_base91_decode("GB", &dec);
    expect(status == GAUSS_OK && dec.len == 1 && dec.data[0] == 'a', "decode GB -> 'a'");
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

    status = gauss_base91_encode(all, sizeof(all), &enc);
    expect(status == GAUSS_OK, "encode 0..255");

    status = gauss_base91_decode((const char *)enc.data, &dec);
    expect(status == GAUSS_OK, "decode 0..255");
    expect(dec.len == sizeof(all) && memcmp(dec.data, all, sizeof(all)) == 0, "0..255 round-trips");

    gauss_buffer_free(&enc);
    gauss_buffer_free(&dec);

    gauss_buffer_init(&dec);
    status = gauss_base91_decode("GB-GB", &dec);    /* '-' is not in the basE91 alphabet */
    expect(status == GAUSS_ERR_BAD_ARG, "character outside alphabet rejected");
    gauss_buffer_free(&dec);

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[base91 known]\n");
    test_known();

    printf("[base91 round-trip + errors]\n");
    test_roundtrip_and_errors();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

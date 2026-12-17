#include "encoding/base45.h"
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

static void kat(const char *in, const char *expect_text) {
    gauss_buffer_t enc;
    gauss_buffer_t dec;
    gauss_status_t s = GAUSS_ERR;
    size_t len = 0;

    len = strlen(in);

    gauss_buffer_init(&enc);
    gauss_buffer_init(&dec);

    s = gauss_base45_encode((const uint8_t *)in, len, &enc);
    expect(s == GAUSS_OK, "base45 encode ok");
    expect(enc.len == strlen(expect_text) && memcmp(enc.data, expect_text, enc.len) == 0, expect_text);

    s = gauss_base45_decode((const char *)enc.data, &dec);
    expect(s == GAUSS_OK, "base45 decode ok");
    expect(dec.len == len && (len == 0 || memcmp(dec.data, in, len) == 0), "base45 round-trip");

    gauss_buffer_free(&enc);
    gauss_buffer_free(&dec);
    return;
}

int main(void) {
    gauss_buffer_t dec;
    gauss_status_t s = GAUSS_ERR;

    printf("[base45 RFC 9285 vectors]\n");
    kat("AB", "BB8");
    kat("Hello!!", "%69 VD92EX0");
    kat("base-45", "UJCLQE7W581");

    printf("[base45 single byte + errors]\n");
    /* One byte 0x41 ('A') encodes to the 2-char group "K1" (65 = 20 + 1*45). */
    {
        uint8_t one[1] = { 0x41 };
        gauss_buffer_t e;
        gauss_buffer_init(&e);
        s = gauss_base45_encode(one, 1, &e);
        expect(s == GAUSS_OK && e.len == 2 && memcmp(e.data, "K1", 2) == 0, "base45 'A' -> K1");
        gauss_buffer_free(&e);
    }
    gauss_buffer_init(&dec);
    s = gauss_base45_decode("K1", &dec);
    expect(s == GAUSS_OK && dec.len == 1 && dec.data[0] == 0x41, "base45 pair 'K1' -> 0x41");
    gauss_buffer_free(&dec);

    gauss_buffer_init(&dec);
    s = gauss_base45_decode("B", &dec);     /* lone trailing char */
    expect(s != GAUSS_OK, "base45 rejects lone trailing char");
    gauss_buffer_free(&dec);

    gauss_buffer_init(&dec);
    s = gauss_base45_decode("::", &dec);    /* 44 + 44*45 = 2024 > 255 */
    expect(s != GAUSS_OK, "base45 rejects out-of-range pair");
    gauss_buffer_free(&dec);

    gauss_buffer_init(&dec);
    s = gauss_base45_decode(":::", &dec);   /* 44 + 44*45 + 44*2025 = 91124 > 65535 */
    expect(s != GAUSS_OK, "base45 rejects out-of-range triple");
    gauss_buffer_free(&dec);

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }
    printf("\nPASSED\n");
    return 0;
}

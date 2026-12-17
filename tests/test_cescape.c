#include "encoding/cescape.h"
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

static int bytes_is(const gauss_buffer_t *b, const uint8_t *exp, size_t len) {
    if(b->len != len) {
        return 0;
    }
    return memcmp(b->data, exp, len) == 0;
}

static void roundtrip(const uint8_t *in, size_t len) {
    gauss_buffer_t enc;
    gauss_buffer_t dec;
    gauss_status_t s = GAUSS_ERR;

    gauss_buffer_init(&enc);
    gauss_buffer_init(&dec);

    s = gauss_cescape_encode(in, len, &enc);
    expect(s == GAUSS_OK, "cescape encode ok");
    s = gauss_cescape_decode((const char *)enc.data, &dec);
    expect(s == GAUSS_OK && bytes_is(&dec, in, len), "cescape round-trip");

    gauss_buffer_free(&enc);
    gauss_buffer_free(&dec);
    return;
}

int main(void) {
    gauss_buffer_t enc;
    gauss_buffer_t dec;
    gauss_status_t s = GAUSS_ERR;
    /* 0x01 then 'A' (0x41): octal output keeps the 'A' from being swallowed. */
    uint8_t tricky[2] = { 0x01, 0x41 };
    uint8_t mixed[6] = { 'h', 'i', '\n', 0x00, 0xff, '"' };
    uint8_t all[256];
    uint8_t decoded_x[1] = { 0x4a };
    size_t i = 0;

    printf("[cescape encode]\n");
    gauss_buffer_init(&enc);
    s = gauss_cescape_encode(tricky, 2, &enc);
    expect(s == GAUSS_OK && str_is(&enc, "\\001A"), "cescape 0x01 'A' -> \\001A");
    gauss_buffer_free(&enc);

    gauss_buffer_init(&enc);
    s = gauss_cescape_encode(mixed, 6, &enc);
    expect(s == GAUSS_OK && str_is(&enc, "hi\\n\\000\\377\\\""), "cescape mixed controls");
    gauss_buffer_free(&enc);

    printf("[cescape round-trips]\n");
    roundtrip(tricky, 2);
    roundtrip(mixed, 6);
    for(i = 0 ; i < 256 ; i++) {
        all[i] = (uint8_t)i;
    }
    roundtrip(all, 256);

    printf("[cescape decode forms]\n");
    /* \x4A and named/octal forms. */
    gauss_buffer_init(&dec);
    s = gauss_cescape_decode("\\x4A", &dec);
    expect(s == GAUSS_OK && bytes_is(&dec, decoded_x, 1), "cescape decode \\x4A = 0x4a");
    gauss_buffer_free(&dec);

    gauss_buffer_init(&dec);
    s = gauss_cescape_decode("\\t\\\\\\'", &dec);
    expect(s == GAUSS_OK && dec.len == 3 && dec.data[0] == 0x09 &&
           dec.data[1] == 0x5c && dec.data[2] == 0x27, "cescape decode \\t \\\\ \\'");
    gauss_buffer_free(&dec);

    printf("[cescape errors]\n");
    gauss_buffer_init(&dec);
    s = gauss_cescape_decode("\\q", &dec);
    expect(s != GAUSS_OK, "cescape rejects unknown escape");
    gauss_buffer_free(&dec);

    gauss_buffer_init(&dec);
    s = gauss_cescape_decode("\\x", &dec);
    expect(s != GAUSS_OK, "cescape rejects \\x with no hex digits");
    gauss_buffer_free(&dec);

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }
    printf("\nPASSED\n");
    return 0;
}

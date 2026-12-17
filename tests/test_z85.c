#include "encoding/z85.h"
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

int main(void) {
    gauss_buffer_t enc;
    gauss_buffer_t dec;
    gauss_status_t s = GAUSS_ERR;
    /* Canonical Z85 test vector (RFC 32/Z85). */
    uint8_t hello[8] = { 0x86, 0x4F, 0xD2, 0x6F, 0xB5, 0x59, 0xF7, 0x5B };

    printf("[z85 vector]\n");
    gauss_buffer_init(&enc);
    s = gauss_z85_encode(hello, 8, &enc);
    expect(s == GAUSS_OK && enc.len == 10 && memcmp(enc.data, "HelloWorld", 10) == 0,
           "z85 encode -> HelloWorld");

    gauss_buffer_init(&dec);
    s = gauss_z85_decode("HelloWorld", &dec);
    expect(s == GAUSS_OK && dec.len == 8 && memcmp(dec.data, hello, 8) == 0,
           "z85 decode HelloWorld -> bytes");
    gauss_buffer_free(&enc);
    gauss_buffer_free(&dec);

    printf("[z85 errors]\n");
    gauss_buffer_init(&enc);
    s = gauss_z85_encode(hello, 3, &enc);     /* not a multiple of 4 */
    expect(s == GAUSS_ERR_BAD_ARG, "z85 rejects input length not multiple of 4");
    gauss_buffer_free(&enc);

    gauss_buffer_init(&dec);
    s = gauss_z85_decode("Hello", &dec);      /* 5 chars, ok */
    expect(s == GAUSS_OK && dec.len == 4, "z85 decodes one 5-char group");
    gauss_buffer_free(&dec);

    gauss_buffer_init(&dec);
    s = gauss_z85_decode("Hell", &dec);       /* not a multiple of 5 */
    expect(s == GAUSS_ERR_BAD_ARG, "z85 rejects text length not multiple of 5");
    gauss_buffer_free(&dec);

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }
    printf("\nPASSED\n");
    return 0;
}

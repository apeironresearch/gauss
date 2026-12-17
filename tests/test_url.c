#include "core/buffer.h"
#include "encoding/url.h"
#include "core/log.h"

#include <stdio.h>
#include <string.h>

/*
 * Tests for URL percent-encoding (RFC 3986), including form (+ for space) behaviour.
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

static void check_encode(const char *in, int form, const char *expected, const char *desc) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);

    status = gauss_url_encode((const uint8_t *)in, strlen(in), form, &out);
    expect(status == GAUSS_OK && strcmp((const char *)out.data, expected) == 0, desc);

    gauss_buffer_free(&out);

    return;
}

static void check_decode(const char *in, int form, const char *expected, const char *desc) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);

    status = gauss_url_decode(in, form, &out);
    expect(status == GAUSS_OK && out.len == strlen(expected) &&
           memcmp(out.data, expected, out.len) == 0, desc);

    gauss_buffer_free(&out);

    return;
}

static void test_encode(void) {
    check_encode("Hello World!", 0, "Hello%20World%21", "encode space as %20 (non-form)");
    check_encode("Hello World!", 1, "Hello+World%21", "encode space as + (form)");
    check_encode("Az0-_.~", 0, "Az0-_.~", "unreserved set unchanged");

    return;
}

static void test_decode(void) {
    check_decode("Hello%20World%21", 0, "Hello World!", "decode %20 and %21");
    check_decode("a+b", 1, "a b", "decode + as space (form)");
    check_decode("a+b", 0, "a+b", "decode + literally (non-form)");
    check_decode("%41%42", 0, "AB", "decode %41%42 -> AB");

    return;
}

static void test_errors(void) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_url_decode("%zz", 0, &out);
    expect(status == GAUSS_ERR_BAD_ARG, "invalid %% escape rejected");
    gauss_buffer_free(&out);

    gauss_buffer_init(&out);
    status = gauss_url_decode("ab%4", 0, &out);
    expect(status == GAUSS_ERR_BAD_ARG, "truncated %% escape rejected");
    gauss_buffer_free(&out);

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[url encode]\n");
    test_encode();

    printf("[url decode]\n");
    test_decode();

    printf("[url errors]\n");
    test_errors();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

#include "util/bitops.h"
#include "encoding/baserepr.h"
#include "core/buffer.h"
#include "core/log.h"

#include <stdio.h>
#include <string.h>

/*
 * Tests for the bit-level toolkit. Notable known-answer vectors:
 *   - Hamming distance "this is a test" vs "wokka wokka!!!" = 37 (cryptopals set 1 #6)
 *   - repeating-key XOR of the Ice-Ice-Baby lines with key "ICE" (cryptopals set 1 #5)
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

static void test_word_ops(void) {
    expect(gauss_popcount32(0xdeadbeefu) == 24, "popcount32(0xdeadbeef) = 24");
    expect(gauss_popcount32(0u) == 0, "popcount32(0) = 0");
    expect(gauss_popcount32(0xffffffffu) == 32, "popcount32(0xffffffff) = 32");
    expect(gauss_popcount64(0xffffffffffffffffull) == 64, "popcount64(all ones) = 64");

    expect(gauss_parity32(0x7u) == 1, "parity32(0b111) = 1");
    expect(gauss_parity32(0xfu) == 0, "parity32(0b1111) = 0");

    expect(gauss_clz32(1u) == 31, "clz32(1) = 31");
    expect(gauss_clz32(0x80000000u) == 0, "clz32(top bit) = 0");
    expect(gauss_clz32(0u) == 32, "clz32(0) = 32");
    expect(gauss_ctz32(8u) == 3, "ctz32(8) = 3");
    expect(gauss_ctz32(0u) == 32, "ctz32(0) = 32");
    expect(gauss_clz64(1ull) == 63, "clz64(1) = 63");
    expect(gauss_ctz64(0x100000000ull) == 32, "ctz64(2^32) = 32");

    expect(gauss_bitrev8(0x01u) == 0x80u, "bitrev8(0x01) = 0x80");
    expect(gauss_bitrev8(0x02u) == 0x40u, "bitrev8(0x02) = 0x40");
    expect(gauss_bitrev32(1u) == 0x80000000u, "bitrev32(1) = 0x80000000");
    expect(gauss_bswap32(0x11223344u) == 0x44332211u, "bswap32");
    expect(gauss_bswap64(0x1122334455667788ull) == 0x8877665544332211ull, "bswap64");
    expect(gauss_nibble_swap8(0x12u) == 0x21u, "nibble_swap8(0x12) = 0x21");

    return;
}

static void test_counting_and_boolean(void) {
    gauss_status_t status = GAUSS_ERR;
    const uint8_t x[2] = { 0xff, 0xff };
    uint8_t a[4] = { 0xf0, 0x0f, 0xaa, 0x55 };
    uint8_t b[4] = { 0x0f, 0xf0, 0x55, 0xaa };
    uint8_t out[4] = { 0, 0, 0, 0 };
    size_t count = 0;
    size_t i = 0;
    int ok = 1;

    status = gauss_popcount_bytes(x, 2, &count);
    expect(status == GAUSS_OK && count == 16, "popcount_bytes(0xffff) = 16");

    /* Hamming distance cryptopals vector. */
    status = gauss_hamming_distance((const uint8_t *)"this is a test",
                                    (const uint8_t *)"wokka wokka!!!", 14, &count);
    expect(status == GAUSS_OK && count == 37, "hamming_distance cryptopals = 37");

    /* Generic boolean applicator matches the named XOR (truth table 0b0110 = 6). */
    status = gauss_bitfn_bytes(out, a, b, 4, 6u);
    ok = (status == GAUSS_OK);
    for(i = 0 ; i < 4 ; i++) {
        if(out[i] != (uint8_t)(a[i] ^ b[i])) {
            ok = 0;
        }
    }
    expect(ok == 1, "bitfn truth=6 equals XOR");

    /* AND (8) and OR (14). */
    status = gauss_bitfn_bytes(out, a, b, 4, 8u);
    expect(status == GAUSS_OK && out[0] == (uint8_t)(a[0] & b[0]), "bitfn truth=8 equals AND");
    status = gauss_bitfn_bytes(out, a, b, 4, 14u);
    expect(status == GAUSS_OK && out[0] == (uint8_t)(a[0] | b[0]), "bitfn truth=14 equals OR");

    status = gauss_andnot_bytes(out, a, b, 4);
    expect(status == GAUSS_OK && out[0] == (uint8_t)(a[0] & (uint8_t)~b[0]), "andnot a & ~b");
    status = gauss_ornot_bytes(out, a, b, 4);
    expect(status == GAUSS_OK && out[0] == (uint8_t)(a[0] | (uint8_t)~b[0]), "ornot a | ~b");

    return;
}

static void test_repeating_key_xor(void) {
    const char *plain =
        "Burning 'em, if you ain't quick and nimble\n"
        "I go crazy when I hear a cymbal";
    const char *expected =
        "0b3637272a2b2e63622c2e69692a23693a2a3c6324202d623d63343c2a26226324272765272a"
        "282b2f20430a652e2c652a3124333a653e2b2027630c692b20283165286326302e27282f";
    gauss_buffer_t hex;
    gauss_status_t status = GAUSS_ERR;
    uint8_t cipher[256];
    size_t plen = 0;

    plen = strlen(plain);

    status = gauss_xor_repeating_key(cipher, (const uint8_t *)plain, plen,
                                     (const uint8_t *)"ICE", 3);
    expect(status == GAUSS_OK, "repeating-key XOR runs");

    gauss_buffer_init(&hex);
    status = gauss_hex_encode(cipher, plen, &hex);
    expect(status == GAUSS_OK && strcmp((const char *)hex.data, expected) == 0,
           "repeating-key XOR cryptopals vector");
    gauss_buffer_free(&hex);

    return;
}

static void test_bit_access(void) {
    uint8_t buf[2] = { 0x00, 0x00 };

    expect(gauss_bit_set(buf, 2, 0) == GAUSS_OK && buf[0] == 0x80, "set MSB bit 0 -> 0x80");
    expect(gauss_bit_get(buf, 2, 0) == 1, "get bit 0 = 1");
    expect(gauss_bit_set(buf, 2, 15) == GAUSS_OK && buf[1] == 0x01, "set bit 15 -> 0x01");
    expect(gauss_bit_toggle(buf, 2, 0) == GAUSS_OK && buf[0] == 0x00, "toggle bit 0 -> 0x00");
    expect(gauss_bit_clear(buf, 2, 15) == GAUSS_OK && buf[1] == 0x00, "clear bit 15 -> 0x00");
    expect(gauss_bit_get(buf, 2, 16) == -1, "out-of-range bit get = -1");

    return;
}

static void test_shift_rotate(void) {
    uint8_t s[2] = { 0x01, 0x02 };
    uint8_t r[2] = { 0x80, 0x00 };

    gauss_shl_bytes(s, 2, 4);
    expect(s[0] == 0x10 && s[1] == 0x20, "shl 0x0102 by 4 -> 0x1020");
    gauss_shr_bytes(s, 2, 4);
    expect(s[0] == 0x01 && s[1] == 0x02, "shr back -> 0x0102");
    gauss_shl_bytes(s, 2, 8);
    expect(s[0] == 0x02 && s[1] == 0x00, "shl by a whole byte");

    gauss_rotl_bytes(r, 2, 1);
    expect(r[0] == 0x00 && r[1] == 0x01, "rotl 0x8000 by 1 -> 0x0001");
    gauss_rotr_bytes(r, 2, 1);
    expect(r[0] == 0x80 && r[1] == 0x00, "rotr back -> 0x8000");

    return;
}

static void test_constant_time(void) {
    const uint8_t a[4] = { 1, 2, 3, 4 };
    const uint8_t b[4] = { 1, 2, 3, 4 };
    const uint8_t c[4] = { 1, 2, 3, 5 };
    uint8_t out[4] = { 0, 0, 0, 0 };

    expect(gauss_ct_equal(a, b, 4) == 1, "ct_equal identical = 1");
    expect(gauss_ct_equal(a, c, 4) == 0, "ct_equal differing = 0");

    gauss_ct_select(out, a, c, 4, 0);
    expect(out[3] == 4, "ct_select chooses a when 0");
    gauss_ct_select(out, a, c, 4, 1);
    expect(out[3] == 5, "ct_select chooses b when 1");

    return;
}

static void test_gf2(void) {
    gauss_status_t status = GAUSS_ERR;
    uint64_t hi = 0;
    uint64_t lo = 0;

    status = gauss_gf2_mul64(3u, 7u, &hi, &lo);
    expect(status == GAUSS_OK && hi == 0 && lo == 9, "gf2 (x+1)(x^2+x+1) = x^3+1 (9)");

    status = gauss_gf2_mul64(0x8000000000000000ull, 2u, &hi, &lo);
    expect(status == GAUSS_OK && hi == 1 && lo == 0, "gf2 x^63 * x = x^64 (carry into hi)");

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[word ops]\n");
    test_word_ops();

    printf("[counting + boolean]\n");
    test_counting_and_boolean();

    printf("[repeating-key xor]\n");
    test_repeating_key_xor();

    printf("[bit access]\n");
    test_bit_access();

    printf("[shift + rotate]\n");
    test_shift_rotate();

    printf("[constant time]\n");
    test_constant_time();

    printf("[gf(2) multiply]\n");
    test_gf2();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

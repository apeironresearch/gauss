#include "core/buffer.h"
#include "math/bignum.h"
#include "core/log.h"

#include <stdio.h>
#include <string.h>

/*
 * Tests for the bignum module.
 *
 * Known answers:
 *   - modexp: textbook RSA (n=3233, e=17, d=2753): 65^17 mod 3233 = 2790 and
 *     2790^2753 mod 3233 = 65; the Wikipedia example 4^13 mod 497 = 445.
 *   - gcd: gcd(1071, 462) = 21.
 * Plus big-endian byte conversion and multi-limb division/multiplication identities
 * (a*b / b == a, (a/b)*b + a%b == a) that exercise the many-limb paths.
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

/* Is `bn` equal to the small constant `v`? */
static int eq_u64(const gauss_bignum_t *bn, uint64_t v) {
    gauss_bignum_t t;
    int result = 0;

    gauss_bignum_init(&t);
    if(gauss_bignum_set_u64(&t, v) != GAUSS_OK) {
        gauss_bignum_free(&t);
        return 0;
    }

    result = (gauss_bignum_cmp(bn, &t) == 0) ? 1 : 0;
    gauss_bignum_free(&t);

    return result;
}

static void test_basic_arithmetic(void) {
    gauss_bignum_t a;
    gauss_bignum_t b;
    gauss_bignum_t r;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&a);
    gauss_bignum_init(&b);
    gauss_bignum_init(&r);

    status = gauss_bignum_set_u64(&a, 0xfffffffful);
    expect(status == GAUSS_OK, "set a = 2^32-1");
    status = gauss_bignum_set_u32(&b, 1);
    expect(status == GAUSS_OK, "set b = 1");

    status = gauss_bignum_add(&r, &a, &b);
    expect(status == GAUSS_OK && eq_u64(&r, 0x100000000ull), "carry across limb boundary (add)");

    status = gauss_bignum_sub(&r, &r, &b);
    expect(status == GAUSS_OK && eq_u64(&r, 0xfffffffful), "borrow across limb boundary (sub)");

    status = gauss_bignum_set_u32(&a, 123456789);
    status = gauss_bignum_set_u32(&b, 987654321);
    status = gauss_bignum_mul(&r, &a, &b);
    expect(status == GAUSS_OK && eq_u64(&r, 121932631112635269ull), "multiply two 32-bit values");

    status = gauss_bignum_sub(&r, &a, &b);
    expect(status == GAUSS_ERR_RANGE, "sub smaller - larger is rejected");

    gauss_bignum_free(&a);
    gauss_bignum_free(&b);
    gauss_bignum_free(&r);

    return;
}

static void test_shifts(void) {
    gauss_bignum_t a;
    gauss_bignum_t r;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&a);
    gauss_bignum_init(&r);

    status = gauss_bignum_set_u32(&a, 1);
    status = gauss_bignum_shl(&r, &a, 40);
    expect(status == GAUSS_OK && eq_u64(&r, 1ull << 40), "1 << 40");

    status = gauss_bignum_shr(&r, &r, 40);
    expect(status == GAUSS_OK && eq_u64(&r, 1), "(1 << 40) >> 40 == 1");

    status = gauss_bignum_set_u32(&a, 5);
    status = gauss_bignum_shl(&r, &a, 3);
    expect(status == GAUSS_OK && eq_u64(&r, 40), "5 << 3 == 40");

    gauss_bignum_free(&a);
    gauss_bignum_free(&r);

    return;
}

static void test_bytes(void) {
    gauss_bignum_t bn;
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;
    const uint8_t be[2] = { 0x01, 0x00 };
    const uint8_t big[5] = { 0x12, 0x34, 0x56, 0x78, 0x9a };

    gauss_bignum_init(&bn);
    gauss_buffer_init(&out);

    status = gauss_bignum_from_bytes(&bn, be, sizeof(be));
    expect(status == GAUSS_OK && eq_u64(&bn, 256), "from_bytes {01,00} big-endian == 256");

    status = gauss_bignum_from_bytes(&bn, big, sizeof(big));
    expect(status == GAUSS_OK && eq_u64(&bn, 0x123456789aull), "from_bytes 5 bytes big-endian");

    status = gauss_bignum_to_bytes(&bn, 0, &out);
    expect(status == GAUSS_OK && out.len == 5 && memcmp(out.data, big, 5) == 0, "to_bytes minimal round-trip");
    gauss_buffer_free(&out);

    status = gauss_bignum_to_bytes(&bn, 8, &out);
    expect(status == GAUSS_OK && out.len == 8 && out.data[0] == 0 && out.data[2] == 0 &&
           out.data[3] == 0x12 && out.data[7] == 0x9a, "to_bytes fixed length left-pads");
    gauss_buffer_free(&out);

    status = gauss_bignum_to_bytes(&bn, 3, &out);
    expect(status == GAUSS_ERR_RANGE, "to_bytes too-short fixed length rejected");
    gauss_buffer_free(&out);

    gauss_bignum_free(&bn);

    return;
}

static void test_divmod_and_gcd(void) {
    gauss_bignum_t a;
    gauss_bignum_t b;
    gauss_bignum_t q;
    gauss_bignum_t r;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&a);
    gauss_bignum_init(&b);
    gauss_bignum_init(&q);
    gauss_bignum_init(&r);

    status = gauss_bignum_set_u32(&a, 1000003);
    status = gauss_bignum_set_u32(&b, 997);
    status = gauss_bignum_divmod(&q, &r, &a, &b);
    expect(status == GAUSS_OK && eq_u64(&q, 1003) && eq_u64(&r, 12), "1000003 / 997 = 1003 r 12");

    status = gauss_bignum_set_u32(&a, 1071);
    status = gauss_bignum_set_u32(&b, 462);
    status = gauss_bignum_gcd(&r, &a, &b);
    expect(status == GAUSS_OK && eq_u64(&r, 21), "gcd(1071, 462) = 21");

    gauss_bignum_free(&a);
    gauss_bignum_free(&b);
    gauss_bignum_free(&q);
    gauss_bignum_free(&r);

    return;
}

static void test_modexp_rsa(void) {
    gauss_bignum_t base;
    gauss_bignum_t exp;
    gauss_bignum_t mod;
    gauss_bignum_t r;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&base);
    gauss_bignum_init(&exp);
    gauss_bignum_init(&mod);
    gauss_bignum_init(&r);

    /* Wikipedia modular-exponentiation example. */
    status = gauss_bignum_set_u32(&base, 4);
    status = gauss_bignum_set_u32(&exp, 13);
    status = gauss_bignum_set_u32(&mod, 497);
    status = gauss_bignum_modexp(&r, &base, &exp, &mod);
    expect(status == GAUSS_OK && eq_u64(&r, 445), "4^13 mod 497 = 445");

    /* Textbook RSA: encrypt then decrypt, n = 3233, e = 17, d = 2753. */
    status = gauss_bignum_set_u32(&mod, 3233);

    status = gauss_bignum_set_u32(&base, 65);
    status = gauss_bignum_set_u32(&exp, 17);
    status = gauss_bignum_modexp(&r, &base, &exp, &mod);
    expect(status == GAUSS_OK && eq_u64(&r, 2790), "RSA encrypt 65^17 mod 3233 = 2790");

    status = gauss_bignum_set_u32(&base, 2790);
    status = gauss_bignum_set_u32(&exp, 2753);
    status = gauss_bignum_modexp(&r, &base, &exp, &mod);
    expect(status == GAUSS_OK && eq_u64(&r, 65), "RSA decrypt 2790^2753 mod 3233 = 65");

    gauss_bignum_free(&base);
    gauss_bignum_free(&exp);
    gauss_bignum_free(&mod);
    gauss_bignum_free(&r);

    return;
}

static void test_modinv(void) {
    gauss_bignum_t a;
    gauss_bignum_t m;
    gauss_bignum_t r;
    gauss_bignum_t prod;
    gauss_bignum_t one;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&a);
    gauss_bignum_init(&m);
    gauss_bignum_init(&r);
    gauss_bignum_init(&prod);
    gauss_bignum_init(&one);

    status = gauss_bignum_set_u32(&a, 3);
    status = gauss_bignum_set_u32(&m, 11);
    status = gauss_bignum_modinv(&r, &a, &m);
    expect(status == GAUSS_OK && eq_u64(&r, 4), "3^-1 mod 11 = 4");

    /* RSA private exponent: d = e^-1 mod phi(n), e=17, phi=3120 -> d=2753. */
    status = gauss_bignum_set_u32(&a, 17);
    status = gauss_bignum_set_u32(&m, 3120);
    status = gauss_bignum_modinv(&r, &a, &m);
    expect(status == GAUSS_OK && eq_u64(&r, 2753), "17^-1 mod 3120 = 2753 (RSA d)");

    /* a * a^-1 mod m == 1 */
    status = gauss_bignum_mul(&prod, &a, &r);
    status = gauss_bignum_mod(&prod, &prod, &m);
    status = gauss_bignum_set_u32(&one, 1);
    expect(status == GAUSS_OK && gauss_bignum_cmp(&prod, &one) == 0, "a * a^-1 == 1 mod m");

    /* no inverse when gcd != 1 */
    status = gauss_bignum_set_u32(&a, 6);
    status = gauss_bignum_set_u32(&m, 9);
    status = gauss_bignum_modinv(&r, &a, &m);
    expect(status == GAUSS_ERR_RANGE, "no inverse for gcd(6,9) != 1");

    gauss_bignum_free(&a);
    gauss_bignum_free(&m);
    gauss_bignum_free(&r);
    gauss_bignum_free(&prod);
    gauss_bignum_free(&one);

    return;
}

static void test_multilimb_identities(void) {
    gauss_bignum_t a;
    gauss_bignum_t b;
    gauss_bignum_t prod;
    gauss_bignum_t q;
    gauss_bignum_t r;
    gauss_bignum_t check;
    gauss_status_t status = GAUSS_ERR;
    const uint8_t a_bytes[20] = {
        0x9a, 0x3f, 0x01, 0xc2, 0x7e, 0x55, 0x88, 0x10, 0x00, 0xff,
        0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0, 0x11, 0x22
    };
    const uint8_t b_bytes[9] = { 0xde, 0xad, 0xbe, 0xef, 0x01, 0x02, 0x03, 0x04, 0x05 };

    gauss_bignum_init(&a);
    gauss_bignum_init(&b);
    gauss_bignum_init(&prod);
    gauss_bignum_init(&q);
    gauss_bignum_init(&r);
    gauss_bignum_init(&check);

    status = gauss_bignum_from_bytes(&a, a_bytes, sizeof(a_bytes));
    expect(status == GAUSS_OK, "load 20-byte a");
    status = gauss_bignum_from_bytes(&b, b_bytes, sizeof(b_bytes));
    expect(status == GAUSS_OK, "load 9-byte b");

    /* (a * b) / b == a, (a * b) % b == 0 */
    status = gauss_bignum_mul(&prod, &a, &b);
    expect(status == GAUSS_OK, "multiply multi-limb");

    status = gauss_bignum_divmod(&q, &r, &prod, &b);
    expect(status == GAUSS_OK && gauss_bignum_cmp(&q, &a) == 0 && gauss_bignum_is_zero(&r),
           "(a*b)/b == a with zero remainder");

    /* (a / b) * b + (a % b) == a, with remainder < b */
    status = gauss_bignum_divmod(&q, &r, &a, &b);
    expect(status == GAUSS_OK && gauss_bignum_cmp(&r, &b) < 0, "remainder < divisor");

    status = gauss_bignum_mul(&check, &q, &b);
    status = gauss_bignum_add(&check, &check, &r);
    expect(status == GAUSS_OK && gauss_bignum_cmp(&check, &a) == 0, "q*b + r == a");

    gauss_bignum_free(&a);
    gauss_bignum_free(&b);
    gauss_bignum_free(&prod);
    gauss_bignum_free(&q);
    gauss_bignum_free(&r);
    gauss_bignum_free(&check);

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[bignum arithmetic]\n");
    test_basic_arithmetic();

    printf("[bignum shifts]\n");
    test_shifts();

    printf("[bignum bytes]\n");
    test_bytes();

    printf("[bignum divmod + gcd]\n");
    test_divmod_and_gcd();

    printf("[bignum modexp / rsa]\n");
    test_modexp_rsa();

    printf("[bignum modinv]\n");
    test_modinv();

    printf("[bignum multi-limb identities]\n");
    test_multilimb_identities();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

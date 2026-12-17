#include "math/numtheory.h"
#include "math/bignum.h"
#include "core/log.h"

#include <stdio.h>

/*
 * Tests for the number-theory module.
 *
 * Known answers:
 *   - extgcd(240, 46): gcd 2, with 240*(-9) + 46*47 = 2.
 *   - gcd(1071, 462) = 21 (binary gcd must agree with the Euclidean one).
 *   - lcm(21, 6) = 42, lcm(4, 6) = 12.
 *   - Jacobi symbol (1001/9907) = -1 (Wikipedia worked example); Legendre residues
 *     mod 7 are {1,2,4}.
 *   - isqrt(100)=10, isqrt(99)=9; 144 is a perfect square, 145 is not.
 *   - sqrtmod: 3^2 = 2 (mod 7) [p = 3 mod 4 path]; 6^2 = 10 (mod 13) [Tonelli-Shanks
 *     path]; 5 is a non-residue mod 7.
 *   - CRT: x = 2 (mod 3), x = 3 (mod 5) -> 8; x = 1 (mod 4), x = 2 (mod 9) -> 29.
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

static void set_u64(gauss_bignum_t *bn, uint64_t v) {
    if(gauss_bignum_set_u64(bn, v) != GAUSS_OK) {
        g_failures = g_failures + 1;
    }

    return;
}

static void test_extgcd(void) {
    gauss_bignum_t a;
    gauss_bignum_t b;
    gauss_bignum_t g;
    gauss_bignum_t x;
    gauss_bignum_t y;
    int x_neg = 0;
    int y_neg = 0;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&a);
    gauss_bignum_init(&b);
    gauss_bignum_init(&g);
    gauss_bignum_init(&x);
    gauss_bignum_init(&y);

    set_u64(&a, 240);
    set_u64(&b, 46);

    status = gauss_bignum_extgcd(&g, &x, &x_neg, &y, &y_neg, &a, &b);
    expect(status == GAUSS_OK, "extgcd(240,46) ok");
    expect(eq_u64(&g, 2), "extgcd(240,46): gcd = 2");
    expect(eq_u64(&x, 9) && x_neg == 1, "extgcd(240,46): x = -9");
    expect(eq_u64(&y, 47) && y_neg == 0, "extgcd(240,46): y = 47");

    /* a = 0 edge case: gcd(0,5) = 5 with coefficients (0,1). */
    set_u64(&a, 0);
    set_u64(&b, 5);
    status = gauss_bignum_extgcd(&g, &x, &x_neg, &y, &y_neg, &a, &b);
    expect(status == GAUSS_OK, "extgcd(0,5) ok");
    expect(eq_u64(&g, 5), "extgcd(0,5): gcd = 5");
    expect(eq_u64(&x, 0) && x_neg == 0, "extgcd(0,5): x = 0");
    expect(eq_u64(&y, 1) && y_neg == 0, "extgcd(0,5): y = 1");

    gauss_bignum_free(&a);
    gauss_bignum_free(&b);
    gauss_bignum_free(&g);
    gauss_bignum_free(&x);
    gauss_bignum_free(&y);

    return;
}

static void test_gcd_lcm(void) {
    gauss_bignum_t a;
    gauss_bignum_t b;
    gauss_bignum_t r;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&a);
    gauss_bignum_init(&b);
    gauss_bignum_init(&r);

    set_u64(&a, 1071);
    set_u64(&b, 462);
    status = gauss_bignum_gcd_binary(&r, &a, &b);
    expect(status == GAUSS_OK && eq_u64(&r, 21), "binary gcd(1071,462) = 21");

    set_u64(&a, 462);
    set_u64(&b, 1071);
    status = gauss_bignum_gcd_binary(&r, &a, &b);
    expect(status == GAUSS_OK && eq_u64(&r, 21), "binary gcd(462,1071) = 21 (swapped)");

    set_u64(&a, 21);
    set_u64(&b, 6);
    status = gauss_bignum_lcm(&r, &a, &b);
    expect(status == GAUSS_OK && eq_u64(&r, 42), "lcm(21,6) = 42");

    set_u64(&a, 4);
    set_u64(&b, 6);
    status = gauss_bignum_lcm(&r, &a, &b);
    expect(status == GAUSS_OK && eq_u64(&r, 12), "lcm(4,6) = 12");

    set_u64(&a, 0);
    set_u64(&b, 6);
    status = gauss_bignum_lcm(&r, &a, &b);
    expect(status == GAUSS_OK && eq_u64(&r, 0), "lcm(0,6) = 0");

    gauss_bignum_free(&a);
    gauss_bignum_free(&b);
    gauss_bignum_free(&r);

    return;
}

static void test_jacobi_legendre(void) {
    gauss_bignum_t a;
    gauss_bignum_t n;
    int out = 0;
    gauss_status_t status = GAUSS_ERR;
    uint32_t i = 0;
    /* Residues mod 7 are {1,2,4}; so (i/7) for i=1..6: */
    int legendre7[7] = { 0, 1, 1, -1, 1, -1, -1 };

    gauss_bignum_init(&a);
    gauss_bignum_init(&n);

    set_u64(&a, 1001);
    set_u64(&n, 9907);
    status = gauss_bignum_jacobi(&a, &n, &out);
    expect(status == GAUSS_OK && out == -1, "jacobi(1001,9907) = -1");

    set_u64(&n, 7);
    for(i = 1 ; i < 7 ; i++) {
        set_u64(&a, i);
        status = gauss_bignum_legendre(&a, &n, &out);
        expect(status == GAUSS_OK && out == legendre7[i], "legendre(i,7) matches residue table");
    }

    /* Even modulus is rejected. */
    set_u64(&a, 3);
    set_u64(&n, 8);
    status = gauss_bignum_jacobi(&a, &n, &out);
    expect(status != GAUSS_OK, "jacobi rejects even modulus");

    gauss_bignum_free(&a);
    gauss_bignum_free(&n);

    return;
}

static void test_isqrt(void) {
    gauss_bignum_t a;
    gauss_bignum_t r;
    int sq = 0;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&a);
    gauss_bignum_init(&r);

    set_u64(&a, 0);
    status = gauss_bignum_isqrt(&r, &a);
    expect(status == GAUSS_OK && eq_u64(&r, 0), "isqrt(0) = 0");

    set_u64(&a, 100);
    status = gauss_bignum_isqrt(&r, &a);
    expect(status == GAUSS_OK && eq_u64(&r, 10), "isqrt(100) = 10");

    set_u64(&a, 99);
    status = gauss_bignum_isqrt(&r, &a);
    expect(status == GAUSS_OK && eq_u64(&r, 9), "isqrt(99) = 9");

    set_u64(&a, 1000000000000ull);     /* 10^12, sqrt = 10^6 */
    status = gauss_bignum_isqrt(&r, &a);
    expect(status == GAUSS_OK && eq_u64(&r, 1000000ull), "isqrt(10^12) = 10^6");

    set_u64(&a, 144);
    status = gauss_bignum_is_square(&a, &sq);
    expect(status == GAUSS_OK && sq == 1, "144 is a perfect square");

    set_u64(&a, 145);
    status = gauss_bignum_is_square(&a, &sq);
    expect(status == GAUSS_OK && sq == 0, "145 is not a perfect square");

    gauss_bignum_free(&a);
    gauss_bignum_free(&r);

    return;
}

/* Does r*r mod p == a mod p? */
static int is_sqrtmod(const gauss_bignum_t *r, uint64_t a, uint64_t p) {
    gauss_bignum_t sq;
    gauss_bignum_t pp;
    gauss_bignum_t rem;
    int ok = 0;

    gauss_bignum_init(&sq);
    gauss_bignum_init(&pp);
    gauss_bignum_init(&rem);

    if(gauss_bignum_mul(&sq, r, r) == GAUSS_OK &&
       gauss_bignum_set_u64(&pp, p) == GAUSS_OK &&
       gauss_bignum_mod(&rem, &sq, &pp) == GAUSS_OK) {
        ok = eq_u64(&rem, a % p);
    }

    gauss_bignum_free(&sq);
    gauss_bignum_free(&pp);
    gauss_bignum_free(&rem);

    return ok;
}

static void test_sqrtmod(void) {
    gauss_bignum_t a;
    gauss_bignum_t p;
    gauss_bignum_t r;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&a);
    gauss_bignum_init(&p);
    gauss_bignum_init(&r);

    /* p = 7 ≡ 3 mod 4 fast path: sqrt(2) mod 7 in {3,4}. */
    set_u64(&a, 2);
    set_u64(&p, 7);
    status = gauss_bignum_sqrtmod(&r, &a, &p);
    expect(status == GAUSS_OK && is_sqrtmod(&r, 2, 7), "sqrtmod(2,7): r^2 = 2 mod 7");

    /* p = 13 ≡ 1 mod 4 Tonelli-Shanks path: sqrt(10) mod 13 in {6,7}. */
    set_u64(&a, 10);
    set_u64(&p, 13);
    status = gauss_bignum_sqrtmod(&r, &a, &p);
    expect(status == GAUSS_OK && is_sqrtmod(&r, 10, 13), "sqrtmod(10,13): r^2 = 10 mod 13");

    /* Larger Tonelli-Shanks: p = 10009 ≡ 1 mod 4, sqrt(2). */
    set_u64(&a, 1000);
    set_u64(&p, 10009);
    status = gauss_bignum_sqrtmod(&r, &a, &p);
    expect(status == GAUSS_OK && is_sqrtmod(&r, 1000, 10009), "sqrtmod(1000,10009) Tonelli");

    /* Non-residue: 5 is not a QR mod 7. */
    set_u64(&a, 5);
    set_u64(&p, 7);
    status = gauss_bignum_sqrtmod(&r, &a, &p);
    expect(status == GAUSS_ERR_RANGE, "sqrtmod(5,7): non-residue -> RANGE");

    /* a ≡ 0. */
    set_u64(&a, 0);
    set_u64(&p, 7);
    status = gauss_bignum_sqrtmod(&r, &a, &p);
    expect(status == GAUSS_OK && eq_u64(&r, 0), "sqrtmod(0,7) = 0");

    gauss_bignum_free(&a);
    gauss_bignum_free(&p);
    gauss_bignum_free(&r);

    return;
}

static void test_crt(void) {
    gauss_bignum_t r1;
    gauss_bignum_t m1;
    gauss_bignum_t r2;
    gauss_bignum_t m2;
    gauss_bignum_t r;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&r1);
    gauss_bignum_init(&m1);
    gauss_bignum_init(&r2);
    gauss_bignum_init(&m2);
    gauss_bignum_init(&r);

    set_u64(&r1, 2);
    set_u64(&m1, 3);
    set_u64(&r2, 3);
    set_u64(&m2, 5);
    status = gauss_bignum_crt2(&r, &r1, &m1, &r2, &m2);
    expect(status == GAUSS_OK && eq_u64(&r, 8), "crt(2 mod 3, 3 mod 5) = 8");

    set_u64(&r1, 1);
    set_u64(&m1, 4);
    set_u64(&r2, 2);
    set_u64(&m2, 9);
    status = gauss_bignum_crt2(&r, &r1, &m1, &r2, &m2);
    expect(status == GAUSS_OK && eq_u64(&r, 29), "crt(1 mod 4, 2 mod 9) = 29");

    /* Non-coprime moduli -> RANGE. */
    set_u64(&r1, 1);
    set_u64(&m1, 4);
    set_u64(&r2, 2);
    set_u64(&m2, 6);
    status = gauss_bignum_crt2(&r, &r1, &m1, &r2, &m2);
    expect(status == GAUSS_ERR_RANGE, "crt rejects non-coprime moduli");

    gauss_bignum_free(&r1);
    gauss_bignum_free(&m1);
    gauss_bignum_free(&r2);
    gauss_bignum_free(&m2);
    gauss_bignum_free(&r);

    return;
}

int main(void) {
    printf("[numtheory extgcd]\n");
    test_extgcd();

    printf("[numtheory gcd + lcm]\n");
    test_gcd_lcm();

    printf("[numtheory jacobi/legendre]\n");
    test_jacobi_legendre();

    printf("[numtheory isqrt]\n");
    test_isqrt();

    printf("[numtheory sqrtmod]\n");
    test_sqrtmod();

    printf("[numtheory crt]\n");
    test_crt();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

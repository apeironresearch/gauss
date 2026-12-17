#include "math/factor.h"
#include "math/bignum.h"
#include "core/log.h"

#include <stdio.h>

/*
 * Tests for the factorization module.
 *
 * Known answers:
 *   - Fermat: 5959 = 59 * 101 (factors near sqrt, so Fermat finds 59 fast).
 *   - Pollard rho: 8051 = 83 * 97; 455459 = 613 * 743.
 *   - Pollard p-1: 299 = 13 * 23 with bound 5 (p-1 = 12 is smooth, q-1 = 22 is not).
 *   - factorize: 360 = 2^3 * 3^2 * 5; 1024 = 2^10; 8051 = 83 * 97; 101 prime; 1 empty.
 *   - Euler phi: phi(1)=1, phi(10)=4, phi(36)=12, phi(97)=96, phi(3233)=3120 (3233=61*53).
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

/* Is f a non-trivial divisor of v (1 < f < v and v mod f == 0)? */
static int divides_nontrivial(const gauss_bignum_t *f, uint64_t v) {
    gauss_bignum_t n;
    gauss_bignum_t rem;
    gauss_bignum_t one;
    int ok = 0;

    gauss_bignum_init(&n);
    gauss_bignum_init(&rem);
    gauss_bignum_init(&one);

    if(gauss_bignum_set_u64(&n, v) == GAUSS_OK &&
       gauss_bignum_set_u32(&one, 1) == GAUSS_OK &&
       gauss_bignum_divmod(NULL, &rem, &n, f) == GAUSS_OK) {
        ok = gauss_bignum_is_zero(&rem) &&
             gauss_bignum_cmp(f, &one) > 0 &&
             gauss_bignum_cmp(f, &n) < 0;
    }

    gauss_bignum_free(&n);
    gauss_bignum_free(&rem);
    gauss_bignum_free(&one);

    return ok;
}

static void test_fermat(void) {
    gauss_bignum_t n;
    gauss_bignum_t f;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&n);
    gauss_bignum_init(&f);

    set_u64(&n, 5959);
    status = gauss_fermat_factor(&f, &n, 1000);
    expect(status == GAUSS_OK && eq_u64(&f, 59), "fermat(5959) = 59");

    gauss_bignum_free(&n);
    gauss_bignum_free(&f);

    return;
}

static void test_pollard_rho(void) {
    gauss_bignum_t n;
    gauss_bignum_t f;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&n);
    gauss_bignum_init(&f);

    set_u64(&n, 8051);
    status = gauss_pollard_rho(&f, &n);
    expect(status == GAUSS_OK && divides_nontrivial(&f, 8051), "pollard_rho(8051) splits");

    set_u64(&n, 455459);
    status = gauss_pollard_rho(&f, &n);
    expect(status == GAUSS_OK && divides_nontrivial(&f, 455459), "pollard_rho(455459) splits");

    gauss_bignum_free(&n);
    gauss_bignum_free(&f);

    return;
}

static void test_pollard_p1(void) {
    gauss_bignum_t n;
    gauss_bignum_t f;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&n);
    gauss_bignum_init(&f);

    /* 299 = 13 * 23: with bound 5, p-1 = 12 is 5-smooth but q-1 = 22 is not, so p-1
     * cleanly splits out 13. (Too large a bound absorbs both factors and fails, which
     * is the expected behaviour of the method.) */
    set_u64(&n, 299);
    status = gauss_pollard_p1(&f, &n, 5);
    expect(status == GAUSS_OK && divides_nontrivial(&f, 299), "pollard_p1(299, B=5) splits");

    gauss_bignum_free(&n);
    gauss_bignum_free(&f);

    return;
}

/* Expect the i-th prime power to be (prime, exponent). */
static int factor_is(const gauss_factor_list_t *l, size_t i, uint64_t prime, size_t exp) {
    if(i >= l->count) {
        return 0;
    }
    return eq_u64(&l->items[i].prime, prime) && (l->items[i].exponent == exp);
}

static void test_factorize(void) {
    gauss_bignum_t n;
    gauss_factor_list_t l;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&n);

    set_u64(&n, 360);
    status = gauss_factorize(&l, &n, 20);
    expect(status == GAUSS_OK && l.count == 3 &&
           factor_is(&l, 0, 2, 3) && factor_is(&l, 1, 3, 2) && factor_is(&l, 2, 5, 1),
           "factorize(360) = 2^3 * 3^2 * 5");
    gauss_factor_list_free(&l);

    set_u64(&n, 1024);
    status = gauss_factorize(&l, &n, 20);
    expect(status == GAUSS_OK && l.count == 1 && factor_is(&l, 0, 2, 10),
           "factorize(1024) = 2^10");
    gauss_factor_list_free(&l);

    set_u64(&n, 8051);
    status = gauss_factorize(&l, &n, 20);
    expect(status == GAUSS_OK && l.count == 2 &&
           factor_is(&l, 0, 83, 1) && factor_is(&l, 1, 97, 1),
           "factorize(8051) = 83 * 97");
    gauss_factor_list_free(&l);

    set_u64(&n, 101);
    status = gauss_factorize(&l, &n, 20);
    expect(status == GAUSS_OK && l.count == 1 && factor_is(&l, 0, 101, 1),
           "factorize(101) = 101^1");
    gauss_factor_list_free(&l);

    set_u64(&n, 1);
    status = gauss_factorize(&l, &n, 20);
    expect(status == GAUSS_OK && l.count == 0, "factorize(1) is empty");
    gauss_factor_list_free(&l);

    gauss_bignum_free(&n);

    return;
}

static void test_euler_phi(void) {
    gauss_bignum_t n;
    gauss_bignum_t r;
    gauss_status_t status = GAUSS_ERR;

    gauss_bignum_init(&n);
    gauss_bignum_init(&r);

    set_u64(&n, 1);
    status = gauss_euler_phi(&r, &n, 20);
    expect(status == GAUSS_OK && eq_u64(&r, 1), "phi(1) = 1");

    set_u64(&n, 10);
    status = gauss_euler_phi(&r, &n, 20);
    expect(status == GAUSS_OK && eq_u64(&r, 4), "phi(10) = 4");

    set_u64(&n, 36);
    status = gauss_euler_phi(&r, &n, 20);
    expect(status == GAUSS_OK && eq_u64(&r, 12), "phi(36) = 12");

    set_u64(&n, 97);
    status = gauss_euler_phi(&r, &n, 20);
    expect(status == GAUSS_OK && eq_u64(&r, 96), "phi(97) = 96");

    set_u64(&n, 3233);
    status = gauss_euler_phi(&r, &n, 20);
    expect(status == GAUSS_OK && eq_u64(&r, 3120), "phi(3233) = 3120 (RSA 61*53)");

    gauss_bignum_free(&n);
    gauss_bignum_free(&r);

    return;
}

int main(void) {
    printf("[factor fermat]\n");
    test_fermat();

    printf("[factor pollard rho]\n");
    test_pollard_rho();

    printf("[factor pollard p-1]\n");
    test_pollard_p1();

    printf("[factor factorize]\n");
    test_factorize();

    printf("[factor euler phi]\n");
    test_euler_phi();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

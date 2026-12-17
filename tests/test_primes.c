#include "math/bignum.h"
#include "math/primes.h"
#include "core/log.h"

#include <stdio.h>

/*
 * Tests for the primes module: random bignum bounds, Miller-Rabin primality against
 * known primes/composites (including composites with no small factors, to exercise the
 * MR path rather than trial division), and prime generation.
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

static void check_prime(uint64_t value, int expected, const char *desc) {
    gauss_bignum_t n;
    gauss_status_t status = GAUSS_ERR;
    int prime = -1;

    gauss_bignum_init(&n);

    status = gauss_bignum_set_u64(&n, value);
    if(status != GAUSS_OK) {
        expect(0, desc);
        gauss_bignum_free(&n);
        return;
    }

    status = gauss_is_prime(&n, 25, &prime);
    expect(status == GAUSS_OK && prime == expected, desc);

    gauss_bignum_free(&n);

    return;
}

static void test_rand(void) {
    gauss_bignum_t r;
    gauss_bignum_t max;
    gauss_status_t status = GAUSS_ERR;
    int i = 0;
    int ok_bits = 1;
    int ok_range = 1;

    gauss_bignum_init(&r);
    gauss_bignum_init(&max);

    for(i = 0 ; i < 50 ; i++) {
        status = gauss_bignum_rand_bits(&r, 64);
        if(status != GAUSS_OK || gauss_bignum_bit_length(&r) > 64) {
            ok_bits = 0;
        }
    }
    expect(ok_bits == 1, "rand_bits(64) stays within 64 bits");

    status = gauss_bignum_set_u32(&max, 1000);
    for(i = 0 ; i < 50 ; i++) {
        status = gauss_bignum_rand_range(&r, &max);
        if(status != GAUSS_OK || gauss_bignum_cmp(&r, &max) >= 0) {
            ok_range = 0;
        }
    }
    expect(ok_range == 1, "rand_range(1000) stays in [0,1000)");

    gauss_bignum_free(&r);
    gauss_bignum_free(&max);

    return;
}

static void test_primality(void) {
    check_prime(1, 0, "1 is not prime");
    check_prime(2, 1, "2 is prime");
    check_prime(3, 1, "3 is prime");
    check_prime(4, 0, "4 is composite");
    check_prime(97, 1, "97 is prime");
    check_prime(561, 0, "561 (Carmichael) is composite");
    check_prime(7919, 1, "7919 is prime");
    check_prime(104729, 1, "104729 is prime");

    /* 257*263: both factors exceed the small-prime table, so this exercises Miller-Rabin
       rather than trial division. */
    check_prime(67591, 0, "67591 = 257*263 is composite (via Miller-Rabin)");

    /* Mersenne primes, exercising larger modexp. */
    check_prime(2147483647ull, 1, "2^31-1 is prime");
    check_prime(2305843009213693951ull, 1, "2^61-1 (M61) is prime");

    return;
}

static void test_gen_prime(void) {
    gauss_bignum_t p;
    gauss_status_t status = GAUSS_ERR;
    int prime = 0;

    gauss_bignum_init(&p);

    status = gauss_gen_prime(&p, 64, 25);
    expect(status == GAUSS_OK, "generate a 64-bit prime");
    expect(gauss_bignum_bit_length(&p) == 64, "generated prime has full 64-bit length");
    expect(gauss_bignum_is_odd(&p) == 1, "generated prime is odd");

    status = gauss_is_prime(&p, 25, &prime);
    expect(status == GAUSS_OK && prime == 1, "generated value passes primality");

    gauss_bignum_free(&p);

    return;
}

int main(void) {
    gauss_log_set_level(GAUSS_LOG_WARN);

    printf("[random bignums]\n");
    test_rand();

    printf("[primality]\n");
    test_primality();

    printf("[prime generation]\n");
    test_gen_prime();

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }

    printf("\nPASSED\n");
    return 0;
}

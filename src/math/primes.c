#include "math/primes.h"
#include "core/log.h"
#include "core/random.h"
#include "core/buffer.h"

/*
 * Primes below 256, used for trial division before the (much more expensive) Miller-
 * Rabin rounds. This rejects the overwhelming majority of composites cheaply.
 */
static const uint32_t GAUSS_SMALL_PRIMES[] = {
    2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71,
    73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131, 137, 139, 149, 151,
    157, 163, 167, 173, 179, 181, 191, 193, 197, 199, 211, 223, 227, 229, 233,
    239, 241, 251
};

gauss_status_t gauss_bignum_rand_bits(gauss_bignum_t *r, size_t bits) {
    gauss_status_t status = GAUSS_ERR;
    gauss_buffer_t buf;
    size_t nbytes = 0;
    unsigned int top_bits = 0;

    if(!r) {
        gauss_log_error("invalid bignum pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(bits == 0) {
        return gauss_bignum_set_u32(r, 0);
    }

    nbytes = (bits + 7) / 8;

    gauss_buffer_init(&buf);
    status = gauss_buffer_alloc(&buf, nbytes);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to allocate %zu random bytes", nbytes);
        return status;
    }

    status = gauss_random_bytes(buf.data, nbytes);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to draw random bytes");
        gauss_buffer_free(&buf);
        return status;
    }

    /* Mask the surplus high bits in the most significant byte. */
    top_bits = (unsigned int)(bits % 8);
    if(top_bits != 0) {
        buf.data[0] = (uint8_t)(buf.data[0] & (uint8_t)(0xffu >> (8 - top_bits)));
    }

    status = gauss_bignum_from_bytes(r, buf.data, nbytes);

    gauss_buffer_free(&buf);

    return status;
}

gauss_status_t gauss_bignum_rand_range(gauss_bignum_t *r, const gauss_bignum_t *max) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t tmp;
    size_t bits = 0;

    if(!r || !max) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_bignum_is_zero(max)) {
        gauss_log_error("range maximum is zero");
        return GAUSS_ERR_BAD_ARG;
    }

    bits = gauss_bignum_bit_length(max);

    gauss_bignum_init(&tmp);

    for(;;) {
        status = gauss_bignum_rand_bits(&tmp, bits);
        if(status != GAUSS_OK) {
            gauss_bignum_free(&tmp);
            return status;
        }

        if(gauss_bignum_cmp(&tmp, max) < 0) {
            status = gauss_bignum_copy(r, &tmp);
            gauss_bignum_free(&tmp);
            return status;
        }
    }
}

gauss_status_t gauss_is_prime(const gauss_bignum_t *n, unsigned int rounds, int *is_prime) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t one;
    gauss_bignum_t two;
    gauss_bignum_t three;
    gauss_bignum_t sp;
    gauss_bignum_t nm1;
    gauss_bignum_t d;
    gauss_bignum_t span;
    gauss_bignum_t a;
    gauss_bignum_t x;
    gauss_bignum_t tmp;
    size_t count = 0;
    size_t i = 0;
    size_t s = 0;
    unsigned int round = 0;
    unsigned int j = 0;
    int composite = 0;

    if(!n || !is_prime) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    *is_prime = 0;

    gauss_bignum_init(&one);
    gauss_bignum_init(&two);
    gauss_bignum_init(&three);
    gauss_bignum_init(&sp);
    gauss_bignum_init(&nm1);
    gauss_bignum_init(&d);
    gauss_bignum_init(&span);
    gauss_bignum_init(&a);
    gauss_bignum_init(&x);
    gauss_bignum_init(&tmp);

    status = gauss_bignum_set_u32(&one, 1);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&two, 2);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&three, 3);
    if(status != GAUSS_OK) {
        goto done;
    }

    /* n < 2 is not prime. */
    if(gauss_bignum_cmp(n, &two) < 0) {
        *is_prime = 0;
        status = GAUSS_OK;
        goto done;
    }

    /* Trial division by small primes: an exact match is prime, a divisor is composite. */
    count = sizeof(GAUSS_SMALL_PRIMES) / sizeof(GAUSS_SMALL_PRIMES[0]);

    for(i = 0 ; i < count ; i++) {
        status = gauss_bignum_set_u32(&sp, GAUSS_SMALL_PRIMES[i]);
        if(status != GAUSS_OK) {
            goto done;
        }

        if(gauss_bignum_cmp(n, &sp) == 0) {
            *is_prime = 1;
            status = GAUSS_OK;
            goto done;
        }

        status = gauss_bignum_mod(&tmp, n, &sp);
        if(status != GAUSS_OK) {
            goto done;
        }

        if(gauss_bignum_is_zero(&tmp)) {
            *is_prime = 0;
            status = GAUSS_OK;
            goto done;
        }
    }

    /* Write n - 1 = d * 2^s with d odd. n is odd here, so s >= 1. */
    status = gauss_bignum_sub(&nm1, n, &one);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_copy(&d, &nm1);
    if(status != GAUSS_OK) {
        goto done;
    }

    s = 0;
    while(!gauss_bignum_is_odd(&d)) {
        status = gauss_bignum_shr(&d, &d, 1);
        if(status != GAUSS_OK) {
            goto done;
        }
        s = s + 1;
    }

    /* Witnesses are drawn from [2, n-2]: a = 2 + rand_range(n - 3). */
    status = gauss_bignum_sub(&span, n, &three);
    if(status != GAUSS_OK) {
        goto done;
    }

    for(round = 0 ; round < rounds ; round++) {
        status = gauss_bignum_rand_range(&a, &span);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_add(&a, &a, &two);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_modexp(&x, &a, &d, n);
        if(status != GAUSS_OK) {
            goto done;
        }

        if(gauss_bignum_cmp(&x, &one) == 0 || gauss_bignum_cmp(&x, &nm1) == 0) {
            continue;
        }

        composite = 1;

        for(j = 0 ; (j + 1) < s ; j++) {
            status = gauss_bignum_mul(&tmp, &x, &x);
            if(status != GAUSS_OK) {
                goto done;
            }

            status = gauss_bignum_mod(&x, &tmp, n);
            if(status != GAUSS_OK) {
                goto done;
            }

            if(gauss_bignum_cmp(&x, &nm1) == 0) {
                composite = 0;
                break;
            }
        }

        if(composite) {
            *is_prime = 0;
            status = GAUSS_OK;
            goto done;
        }
    }

    *is_prime = 1;
    status = GAUSS_OK;

done:
    gauss_bignum_free(&one);
    gauss_bignum_free(&two);
    gauss_bignum_free(&three);
    gauss_bignum_free(&sp);
    gauss_bignum_free(&nm1);
    gauss_bignum_free(&d);
    gauss_bignum_free(&span);
    gauss_bignum_free(&a);
    gauss_bignum_free(&x);
    gauss_bignum_free(&tmp);

    return status;
}

gauss_status_t gauss_gen_prime(gauss_bignum_t *r, size_t bits, unsigned int rounds) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t cand;
    size_t attempt = 0;
    size_t max_attempts = 0;
    int prime = 0;

    if(!r) {
        gauss_log_error("invalid bignum pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(bits < 2) {
        gauss_log_error("prime bit length must be at least 2");
        return GAUSS_ERR_BAD_ARG;
    }

    /* A generous safety bound; the prime density near 2^bits means we expect to succeed
       in O(bits) odd candidates, far below this. */
    max_attempts = 10000 * bits;

    gauss_bignum_init(&cand);

    for(attempt = 0 ; attempt < max_attempts ; attempt++) {
        status = gauss_bignum_rand_bits(&cand, bits);
        if(status != GAUSS_OK) {
            goto done;
        }

        /* Force the full bit length and oddness. */
        status = gauss_bignum_set_bit(&cand, bits - 1);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_set_bit(&cand, 0);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_is_prime(&cand, rounds, &prime);
        if(status != GAUSS_OK) {
            goto done;
        }

        if(prime) {
            status = gauss_bignum_copy(r, &cand);
            goto done;
        }
    }

    gauss_log_error("failed to find a prime in %zu attempts", max_attempts);
    status = GAUSS_ERR;

done:
    gauss_bignum_free(&cand);

    return status;
}

#ifndef GAUSS_MATH_PRIMES_H
#define GAUSS_MATH_PRIMES_H

#include "core/types.h"
#include "math/bignum.h"

/*
 * Randomness-backed bignum helpers and primality, built on bignum + core/random. These
 * live outside bignum.c so the pure arithmetic core carries no dependency on the CSPRNG.
 */

/*
 * r = a uniformly random non-negative integer with exactly `bits` random bits (value in
 * [0, 2^bits)). The top bit is NOT forced, so the result may be shorter than `bits`.
 * bits == 0 yields zero.
 */
gauss_status_t gauss_bignum_rand_bits(gauss_bignum_t *r, size_t bits);

/*
 * r = a uniformly random integer in [0, max), by rejection sampling. `max` must be > 0.
 */
gauss_status_t gauss_bignum_rand_range(gauss_bignum_t *r, const gauss_bignum_t *max);

/*
 * Probabilistic primality test (Miller-Rabin) with `rounds` random witnesses, after
 * trial division by small primes. Writes 1 (probably prime) or 0 (composite) to
 * `*is_prime`. For cryptographic use pass rounds >= 40 (false-positive rate <= 4^-rounds).
 */
gauss_status_t gauss_is_prime(const gauss_bignum_t *n, unsigned int rounds, int *is_prime);

/*
 * Generate a random probable prime of exactly `bits` bits (top and bottom bits set, so
 * the result is odd and has the full bit length). `bits` must be >= 2. `rounds` is the
 * Miller-Rabin witness count.
 */
gauss_status_t gauss_gen_prime(gauss_bignum_t *r, size_t bits, unsigned int rounds);

#endif /* GAUSS_MATH_PRIMES_H */

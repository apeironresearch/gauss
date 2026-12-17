#ifndef GAUSS_MATH_FACTOR_H
#define GAUSS_MATH_FACTOR_H

#include "core/types.h"
#include "math/bignum.h"

/*
 * Integer factorization and Euler's totient — the heart of RSA cryptanalysis (recovering
 * p, q from a weak modulus) and the engine behind phi(n) for key recovery.
 *
 * The named single-factor finders (Fermat, Pollard rho, Pollard p-1) each return ONE
 * non-trivial factor of a composite n; gauss_factorize combines them into a full prime
 * factorization.
 */

/* A prime power p^exponent in a factorization. */
typedef struct {
    gauss_bignum_t prime;
    size_t exponent;
} gauss_factor_t;

/* An owned, growable list of prime powers, in ascending prime order. */
typedef struct {
    gauss_factor_t *items;
    size_t count;
    size_t cap;
} gauss_factor_list_t;

void gauss_factor_list_init(gauss_factor_list_t *list);
void gauss_factor_list_free(gauss_factor_list_t *list);

/*
 * Fermat's method: finds a factor of odd n by writing n = a^2 - b^2. Fast when n has two
 * factors close to sqrt(n), slow otherwise, so it is bounded by max_iters; it returns
 * GAUSS_ERR_RANGE if no factor is found within that many steps. *f receives one factor.
 */
gauss_status_t gauss_fermat_factor(gauss_bignum_t *f, const gauss_bignum_t *n, size_t max_iters);

/*
 * Pollard's rho (Floyd cycle variant, with automatic retries on different polynomials):
 * finds a non-trivial factor of composite n. Returns GAUSS_ERR_RANGE if it exhausts its
 * attempts without splitting n.
 */
gauss_status_t gauss_pollard_rho(gauss_bignum_t *f, const gauss_bignum_t *n);

/*
 * Pollard's p-1: finds a factor p of n for which p-1 is smooth with respect to the given
 * smoothness bound. Returns GAUSS_ERR_RANGE if the bound yields no factor. *f receives
 * one factor.
 */
gauss_status_t gauss_pollard_p1(gauss_bignum_t *f, const gauss_bignum_t *n, unsigned int bound);

/*
 * Complete prime factorization of n (n >= 1): fills `out` with prime powers in ascending
 * order. n = 1 yields an empty list. `rounds` is the Miller-Rabin witness count used for
 * the primality checks. The caller must gauss_factor_list_free(out).
 */
gauss_status_t gauss_factorize(gauss_factor_list_t *out, const gauss_bignum_t *n, unsigned int rounds);

/*
 * Euler's totient phi(n) via full factorization: phi(n) = n * prod(1 - 1/p). phi(1) = 1.
 * `rounds` is forwarded to the primality checks inside factorization.
 */
gauss_status_t gauss_euler_phi(gauss_bignum_t *r, const gauss_bignum_t *n, unsigned int rounds);

#endif /* GAUSS_MATH_FACTOR_H */

#ifndef GAUSS_MATH_NUMTHEORY_H
#define GAUSS_MATH_NUMTHEORY_H

#include "core/types.h"
#include "math/bignum.h"

/*
 * Number-theory operations built on bignum: the toolkit RSA/DH/ECC and classical
 * cryptanalysis reach for beyond the basic arithmetic in bignum.c.
 */

/*
 * Extended gcd: finds g = gcd(a, b) and Bezout coefficients with a*x + b*y = g. Because
 * x and y can be negative, each is returned as a magnitude plus a sign flag (*x_neg /
 * *y_neg are 1 when negative, 0 otherwise). All six output pointers must be non-NULL.
 */
gauss_status_t gauss_bignum_extgcd(gauss_bignum_t *g,
                                   gauss_bignum_t *x, int *x_neg,
                                   gauss_bignum_t *y, int *y_neg,
                                   const gauss_bignum_t *a, const gauss_bignum_t *b);

/* r = lcm(a, b) (0 if either is 0). */
gauss_status_t gauss_bignum_lcm(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b);

/* r = gcd(a, b) via the binary (Stein) algorithm — a shift/subtract alternative to the
 * Euclidean gcd in bignum.c. */
gauss_status_t gauss_bignum_gcd_binary(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b);

/*
 * Jacobi symbol (a/n) for odd n > 0, written to *out as -1, 0 or 1. For an odd prime p
 * the Jacobi symbol equals the Legendre symbol, so gauss_bignum_legendre is a thin alias
 * documented for that case.
 */
gauss_status_t gauss_bignum_jacobi(const gauss_bignum_t *a, const gauss_bignum_t *n, int *out);
gauss_status_t gauss_bignum_legendre(const gauss_bignum_t *a, const gauss_bignum_t *p, int *out);

/* r = floor(sqrt(a)) (exact integer square root). */
gauss_status_t gauss_bignum_isqrt(gauss_bignum_t *r, const gauss_bignum_t *a);

/* *out = 1 if a is a perfect square, else 0. */
gauss_status_t gauss_bignum_is_square(const gauss_bignum_t *a, int *out);

/*
 * Modular square root: r with r*r ≡ a (mod p) for an odd prime p (Tonelli-Shanks, with a
 * fast path for p ≡ 3 mod 4). Returns GAUSS_OK with r (0 <= r < p; the other root is
 * p - r). Returns GAUSS_ERR_RANGE if a is a quadratic non-residue (no root exists).
 */
gauss_status_t gauss_bignum_sqrtmod(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *p);

/*
 * Chinese Remainder Theorem for two coprime moduli: finds the unique r in [0, m1*m2)
 * with r ≡ r1 (mod m1) and r ≡ r2 (mod m2). Fails with GAUSS_ERR_RANGE if m1, m2 are not
 * coprime.
 */
gauss_status_t gauss_bignum_crt2(gauss_bignum_t *r,
                                 const gauss_bignum_t *r1, const gauss_bignum_t *m1,
                                 const gauss_bignum_t *r2, const gauss_bignum_t *m2);

/*
 * Chinese Remainder Theorem over a list of `count` (>= 1) pairwise-coprime moduli:
 * r ≡ residues[i] (mod moduli[i]) for all i, with 0 <= r < prod(moduli). Folds the pairs
 * left to right with gauss_bignum_crt2; fails GAUSS_ERR_RANGE if any pair is not coprime.
 */
gauss_status_t gauss_bignum_crt_list(gauss_bignum_t *r,
                                     const gauss_bignum_t *residues, const gauss_bignum_t *moduli,
                                     size_t count);

/* r = floor(a^(1/n)), the integer n-th root (n >= 1). */
gauss_status_t gauss_bignum_iroot(gauss_bignum_t *r, const gauss_bignum_t *a, size_t n);

/*
 * *out = 1 if a == b^k for some integers b >= 2, k >= 2 (a is a perfect power), else 0.
 * 0 and 1 are reported as 0. When base/exp are non-NULL and a is a perfect power, they
 * receive the smallest such base and its exponent.
 */
gauss_status_t gauss_bignum_is_perfect_power(const gauss_bignum_t *a, int *out,
                                             gauss_bignum_t *base, size_t *exp);

/*
 * Kronecker symbol (a/n), the extension of the Jacobi symbol to every n >= 0 (including
 * even n and n = 0), written to *out as -1, 0 or 1. (Inputs are unsigned, so the
 * negative-n leg of the full Kronecker symbol does not apply.)
 */
gauss_status_t gauss_bignum_kronecker(const gauss_bignum_t *a, const gauss_bignum_t *n, int *out);

#endif /* GAUSS_MATH_NUMTHEORY_H */

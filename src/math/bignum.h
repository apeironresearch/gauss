#ifndef GAUSS_MATH_BIGNUM_H
#define GAUSS_MATH_BIGNUM_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * bignum — arbitrary-precision unsigned integers.
 *
 * The value is stored as an array of 32-bit limbs in little-endian order (limbs[0] is
 * least significant). 32-bit limbs with 64-bit intermediate products keep the code
 * portable (no need for __int128). The representation is kept normalized: `size` is the
 * number of significant limbs, and either size == 0 (the value is zero) or the top limb
 * limbs[size-1] is non-zero.
 *
 * This first pass is correctness-first: multiplication is schoolbook and division is
 * binary long division. Those are easy to verify against known answers; Montgomery /
 * Barrett reduction for fast modular exponentiation at RSA sizes comes later.
 *
 * Every operation that produces a value takes a destination pointer that the caller has
 * initialized (gauss_bignum_init). Destinations may alias sources (e.g. add(r, r, b)).
 */
typedef struct {
    uint32_t *limbs;   /* little-endian; limbs[0] least significant */
    size_t    size;    /* number of significant limbs (0 => value is zero) */
    size_t    cap;     /* allocated limbs */
} gauss_bignum_t;

/* Put a bignum into the zero state. Call before any other use. Safe on NULL. */
void gauss_bignum_init(gauss_bignum_t *bn);

/* Release storage and reset to zero. Safe on NULL and idempotent. */
void gauss_bignum_free(gauss_bignum_t *bn);

/* Assignment of small constants. */
gauss_status_t gauss_bignum_set_u32(gauss_bignum_t *bn, uint32_t value);
gauss_status_t gauss_bignum_set_u64(gauss_bignum_t *bn, uint64_t value);

/* dst = src (deep copy). */
gauss_status_t gauss_bignum_copy(gauss_bignum_t *dst, const gauss_bignum_t *src);

/* Swap the contents of two bignums in O(1) (no allocation). */
void gauss_bignum_swap(gauss_bignum_t *a, gauss_bignum_t *b);

/* Predicates. cmp returns -1, 0 or 1 (and 0 on a NULL argument, which it also logs). */
int gauss_bignum_is_zero(const gauss_bignum_t *bn);
int gauss_bignum_is_odd(const gauss_bignum_t *bn);
int gauss_bignum_cmp(const gauss_bignum_t *a, const gauss_bignum_t *b);

/* Number of significant bits (0 for the value zero). */
size_t gauss_bignum_bit_length(const gauss_bignum_t *bn);

/* Bit at `index` (0 = least significant), or 0 if beyond the value. */
int gauss_bignum_get_bit(const gauss_bignum_t *bn, size_t index);

/* Set the bit at `index` to 1, growing the value as needed. */
gauss_status_t gauss_bignum_set_bit(gauss_bignum_t *bn, size_t index);

/* Big-endian conversions. from_bytes reads the most-significant byte first. */
gauss_status_t gauss_bignum_from_bytes(gauss_bignum_t *bn, const uint8_t *bytes, size_t len);

/*
 * Write the value big-endian into `out`. fixed_len == 0 gives the minimal encoding (one
 * 0x00 byte for zero); a non-zero fixed_len left-pads with zero bytes, or fails with
 * GAUSS_ERR_RANGE if the value does not fit.
 */
gauss_status_t gauss_bignum_to_bytes(const gauss_bignum_t *bn, size_t fixed_len, gauss_buffer_t *out);

/* Arithmetic. r may alias a and/or b. */
gauss_status_t gauss_bignum_add(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b);

/* r = a - b; requires a >= b, else GAUSS_ERR_RANGE (unsigned). */
gauss_status_t gauss_bignum_sub(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b);

gauss_status_t gauss_bignum_mul(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b);

/* Bit shifts by an arbitrary number of bits. */
gauss_status_t gauss_bignum_shl(gauss_bignum_t *r, const gauss_bignum_t *a, size_t bits);
gauss_status_t gauss_bignum_shr(gauss_bignum_t *r, const gauss_bignum_t *a, size_t bits);

/*
 * q = a / b, rem = a % b, with b != 0. Either q or rem may be NULL if not wanted. q and
 * rem must be distinct bignums.
 */
gauss_status_t gauss_bignum_divmod(gauss_bignum_t *q, gauss_bignum_t *rem,
                                   const gauss_bignum_t *a, const gauss_bignum_t *b);

/* r = a mod m, with m != 0 and 0 <= r < m. */
gauss_status_t gauss_bignum_mod(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *m);

/* r = base^exp mod mod, with mod != 0. */
gauss_status_t gauss_bignum_modexp(gauss_bignum_t *r, const gauss_bignum_t *base,
                                   const gauss_bignum_t *exp, const gauss_bignum_t *mod);

/* r = gcd(a, b). */
gauss_status_t gauss_bignum_gcd(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b);

/*
 * r = a^-1 mod m (the modular inverse), with 0 <= r < m. Fails with GAUSS_ERR_RANGE if
 * the inverse does not exist (gcd(a, m) != 1).
 */
gauss_status_t gauss_bignum_modinv(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *m);

#endif /* GAUSS_MATH_BIGNUM_H */

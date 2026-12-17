#ifndef GAUSS_CORE_RANDOM_H
#define GAUSS_CORE_RANDOM_H

#include "core/types.h"

/*
 * Cryptographically secure randomness.
 *
 * gauss_random_bytes fills `out` with `len` bytes from the operating system CSPRNG. On
 * this (Linux) target it reads /dev/urandom, retrying short reads and EINTR. This is the
 * single randomness entry point for the whole library: key generation, prime search,
 * nonces and probabilistic primality all draw from here, so there is one thing to audit
 * and one thing to stub in tests.
 *
 * It fails loudly (never silently returns predictable bytes) if the source cannot be
 * read in full.
 */
gauss_status_t gauss_random_bytes(uint8_t *out, size_t len);

/*
 * Uniform integer in [0, bound) using rejection sampling over the CSPRNG (no modulo
 * bias). `bound` must be non-zero.
 */
gauss_status_t gauss_random_below(uint64_t bound, uint64_t *out);

/*
 * Uniform integer in the inclusive range [lo, hi] (requires lo <= hi). The full 64-bit
 * range (lo = 0, hi = UINT64_MAX) is supported.
 */
gauss_status_t gauss_random_between(uint64_t lo, uint64_t hi, uint64_t *out);

/*
 * In-place uniform (Fisher-Yates) shuffle of `n` elements of `size` bytes each, drawing
 * from the CSPRNG. `base` may be NULL only when n == 0.
 */
gauss_status_t gauss_shuffle(void *base, size_t n, size_t size);

#endif /* GAUSS_CORE_RANDOM_H */

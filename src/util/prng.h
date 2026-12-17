#ifndef GAUSS_UTIL_PRNG_H
#define GAUSS_UTIL_PRNG_H

#include <stdint.h>

/*
 * Deterministic (NON-cryptographic) pseudo-random generators.
 *
 * These are reproducible number streams, not sources of entropy — the CSPRNG lives in
 * core/random. They matter here because predicting or reconstructing a weak PRNG is a
 * recurring cryptanalysis task (session tokens, nonces, "random" keys), so the toolkit
 * needs faithful, bit-exact implementations of the common generators to attack and to
 * compare against.
 *
 * Every generator has an explicit state struct, a seed function and a next function; no
 * hidden global state. Seeds of 0 are handled (remapped where a generator cannot accept
 * an all-zero state).
 */

/* ---- SplitMix64 (also used to seed the xoshiro/xoroshiro family) ---- */
typedef struct {
    uint64_t state;
} gauss_splitmix64_t;

void gauss_splitmix64_seed(gauss_splitmix64_t *s, uint64_t seed);
uint64_t gauss_splitmix64_next(gauss_splitmix64_t *s);

/* ---- xoshiro256** ---- */
typedef struct {
    uint64_t s[4];
} gauss_xoshiro256ss_t;

void gauss_xoshiro256ss_seed(gauss_xoshiro256ss_t *x, uint64_t seed);
uint64_t gauss_xoshiro256ss_next(gauss_xoshiro256ss_t *x);

/* ---- xoroshiro128+ ---- */
typedef struct {
    uint64_t s[2];
} gauss_xoroshiro128p_t;

void gauss_xoroshiro128p_seed(gauss_xoroshiro128p_t *x, uint64_t seed);
uint64_t gauss_xoroshiro128p_next(gauss_xoroshiro128p_t *x);

/* ---- Marsaglia xorshift ---- */
typedef struct {
    uint32_t state;
} gauss_xorshift32_t;

void gauss_xorshift32_seed(gauss_xorshift32_t *x, uint32_t seed);
uint32_t gauss_xorshift32_next(gauss_xorshift32_t *x);

typedef struct {
    uint64_t state;
} gauss_xorshift64_t;

void gauss_xorshift64_seed(gauss_xorshift64_t *x, uint64_t seed);
uint64_t gauss_xorshift64_next(gauss_xorshift64_t *x);

/* ---- Linear congruential generators ---- */

/* Generic LCG modulo 2^64: state = a*state + c. */
typedef struct {
    uint64_t state;
    uint64_t a;
    uint64_t c;
} gauss_lcg_t;

void gauss_lcg_seed(gauss_lcg_t *l, uint64_t a, uint64_t c, uint64_t seed);
uint64_t gauss_lcg_next(gauss_lcg_t *l);
/* Knuth's MMIX constants, a common 64-bit LCG preset. */
void gauss_lcg_seed_mmix(gauss_lcg_t *l, uint64_t seed);

/* MINSTD / Park-Miller: state = 16807*state mod (2^31 - 1). Seed is taken mod the
 * modulus and forced into [1, 2^31-2] (0 is a fixed point). */
typedef struct {
    uint32_t state;
} gauss_minstd_t;

void gauss_minstd_seed(gauss_minstd_t *m, uint32_t seed);
uint32_t gauss_minstd_next(gauss_minstd_t *m);

/* ---- PCG32 (O'Neill, pcg32_random_r) ---- */
typedef struct {
    uint64_t state;
    uint64_t inc;
} gauss_pcg32_t;

void gauss_pcg32_seed(gauss_pcg32_t *p, uint64_t seed, uint64_t seq);
uint32_t gauss_pcg32_next(gauss_pcg32_t *p);

/* ---- Mersenne Twister (MT19937, 32-bit) ---- */
typedef struct {
    uint32_t mt[624];
    int index;
} gauss_mt19937_t;

void gauss_mt19937_seed(gauss_mt19937_t *m, uint32_t seed);
uint32_t gauss_mt19937_next(gauss_mt19937_t *m);

/* ---- Mersenne Twister (MT19937-64) ---- */
typedef struct {
    uint64_t mt[312];
    int index;
} gauss_mt19937_64_t;

void gauss_mt19937_64_seed(gauss_mt19937_64_t *m, uint64_t seed);
uint64_t gauss_mt19937_64_next(gauss_mt19937_64_t *m);

#endif /* GAUSS_UTIL_PRNG_H */

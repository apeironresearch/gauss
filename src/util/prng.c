#include "util/prng.h"

static uint64_t gauss_rotl64(uint64_t x, unsigned int k) {
    return (x << k) | (x >> ((64u - k) & 63u));
}

/* ---- SplitMix64 ---- */

void gauss_splitmix64_seed(gauss_splitmix64_t *s, uint64_t seed) {
    if(!s) {
        return;
    }

    s->state = seed;

    return;
}

uint64_t gauss_splitmix64_next(gauss_splitmix64_t *s) {
    uint64_t z = 0;

    if(!s) {
        return 0;
    }

    s->state = s->state + 0x9e3779b97f4a7c15ull;
    z = s->state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    z = z ^ (z >> 31);

    return z;
}

/* ---- xoshiro256** ---- */

void gauss_xoshiro256ss_seed(gauss_xoshiro256ss_t *x, uint64_t seed) {
    gauss_splitmix64_t sm;
    int i = 0;

    if(!x) {
        return;
    }

    gauss_splitmix64_seed(&sm, seed);
    for(i = 0 ; i < 4 ; i++) {
        x->s[i] = gauss_splitmix64_next(&sm);
    }

    return;
}

uint64_t gauss_xoshiro256ss_next(gauss_xoshiro256ss_t *x) {
    uint64_t result = 0;
    uint64_t t = 0;

    if(!x) {
        return 0;
    }

    result = gauss_rotl64(x->s[1] * 5u, 7) * 9u;
    t = x->s[1] << 17;

    x->s[2] ^= x->s[0];
    x->s[3] ^= x->s[1];
    x->s[1] ^= x->s[2];
    x->s[0] ^= x->s[3];
    x->s[2] ^= t;
    x->s[3] = gauss_rotl64(x->s[3], 45);

    return result;
}

/* ---- xoroshiro128+ ---- */

void gauss_xoroshiro128p_seed(gauss_xoroshiro128p_t *x, uint64_t seed) {
    gauss_splitmix64_t sm;
    int i = 0;

    if(!x) {
        return;
    }

    gauss_splitmix64_seed(&sm, seed);
    for(i = 0 ; i < 2 ; i++) {
        x->s[i] = gauss_splitmix64_next(&sm);
    }

    return;
}

uint64_t gauss_xoroshiro128p_next(gauss_xoroshiro128p_t *x) {
    uint64_t s0 = 0;
    uint64_t s1 = 0;
    uint64_t result = 0;

    if(!x) {
        return 0;
    }

    s0 = x->s[0];
    s1 = x->s[1];
    result = s0 + s1;

    s1 ^= s0;
    x->s[0] = gauss_rotl64(s0, 24) ^ s1 ^ (s1 << 16);
    x->s[1] = gauss_rotl64(s1, 37);

    return result;
}

/* ---- Marsaglia xorshift ---- */

void gauss_xorshift32_seed(gauss_xorshift32_t *x, uint32_t seed) {
    if(!x) {
        return;
    }

    /* A zero state is a fixed point; remap it to the canonical non-zero seed. */
    x->state = (seed != 0) ? seed : 0x1u;

    return;
}

uint32_t gauss_xorshift32_next(gauss_xorshift32_t *x) {
    uint32_t v = 0;

    if(!x) {
        return 0;
    }

    v = x->state;
    v ^= v << 13;
    v ^= v >> 17;
    v ^= v << 5;
    x->state = v;

    return v;
}

void gauss_xorshift64_seed(gauss_xorshift64_t *x, uint64_t seed) {
    if(!x) {
        return;
    }

    x->state = (seed != 0) ? seed : 0x1ull;

    return;
}

uint64_t gauss_xorshift64_next(gauss_xorshift64_t *x) {
    uint64_t v = 0;

    if(!x) {
        return 0;
    }

    v = x->state;
    v ^= v << 13;
    v ^= v >> 7;
    v ^= v << 17;
    x->state = v;

    return v;
}

/* ---- LCG ---- */

void gauss_lcg_seed(gauss_lcg_t *l, uint64_t a, uint64_t c, uint64_t seed) {
    if(!l) {
        return;
    }

    l->a = a;
    l->c = c;
    l->state = seed;

    return;
}

uint64_t gauss_lcg_next(gauss_lcg_t *l) {
    if(!l) {
        return 0;
    }

    l->state = l->a * l->state + l->c;

    return l->state;
}

void gauss_lcg_seed_mmix(gauss_lcg_t *l, uint64_t seed) {
    gauss_lcg_seed(l, 6364136223846793005ull, 1442695040888963407ull, seed);

    return;
}

/* ---- MINSTD ---- */

void gauss_minstd_seed(gauss_minstd_t *m, uint32_t seed) {
    uint32_t s = 0;

    if(!m) {
        return;
    }

    s = seed % 2147483647u;
    if(s == 0) {
        s = 1u;
    }
    m->state = s;

    return;
}

uint32_t gauss_minstd_next(gauss_minstd_t *m) {
    if(!m) {
        return 0;
    }

    m->state = (uint32_t)(((uint64_t)m->state * 16807ull) % 2147483647ull);

    return m->state;
}

/* ---- PCG32 ---- */

uint32_t gauss_pcg32_next(gauss_pcg32_t *p) {
    uint64_t oldstate = 0;
    uint32_t xorshifted = 0;
    uint32_t rot = 0;

    if(!p) {
        return 0;
    }

    oldstate = p->state;
    p->state = oldstate * 6364136223846793005ull + p->inc;
    xorshifted = (uint32_t)(((oldstate >> 18) ^ oldstate) >> 27);
    rot = (uint32_t)(oldstate >> 59);

    return (xorshifted >> rot) | (xorshifted << ((0u - rot) & 31u));
}

void gauss_pcg32_seed(gauss_pcg32_t *p, uint64_t seed, uint64_t seq) {
    if(!p) {
        return;
    }

    p->state = 0;
    p->inc = (seq << 1) | 1u;
    (void)gauss_pcg32_next(p);
    p->state = p->state + seed;
    (void)gauss_pcg32_next(p);

    return;
}

/* ---- MT19937 (32-bit) ---- */

void gauss_mt19937_seed(gauss_mt19937_t *m, uint32_t seed) {
    int i = 0;

    if(!m) {
        return;
    }

    m->mt[0] = seed;
    for(i = 1 ; i < 624 ; i++) {
        m->mt[i] = 1812433253u * (m->mt[i - 1] ^ (m->mt[i - 1] >> 30)) + (uint32_t)i;
    }
    m->index = 624;

    return;
}

static void gauss_mt19937_generate(gauss_mt19937_t *m) {
    int i = 0;
    uint32_t y = 0;

    for(i = 0 ; i < 624 ; i++) {
        y = (m->mt[i] & 0x80000000u) | (m->mt[(i + 1) % 624] & 0x7fffffffu);
        m->mt[i] = m->mt[(i + 397) % 624] ^ (y >> 1);
        if((y & 1u) != 0) {
            m->mt[i] ^= 2567483615u;
        }
    }
    m->index = 0;

    return;
}

uint32_t gauss_mt19937_next(gauss_mt19937_t *m) {
    uint32_t y = 0;

    if(!m) {
        return 0;
    }

    if(m->index >= 624) {
        gauss_mt19937_generate(m);
    }

    y = m->mt[m->index];
    m->index = m->index + 1;

    y ^= y >> 11;
    y ^= (y << 7) & 2636928640u;
    y ^= (y << 15) & 4022730752u;
    y ^= y >> 18;

    return y;
}

/* ---- MT19937-64 ---- */

void gauss_mt19937_64_seed(gauss_mt19937_64_t *m, uint64_t seed) {
    int i = 0;

    if(!m) {
        return;
    }

    m->mt[0] = seed;
    for(i = 1 ; i < 312 ; i++) {
        m->mt[i] = (uint64_t)6364136223846793005ull * (m->mt[i - 1] ^ (m->mt[i - 1] >> 62)) + (uint64_t)i;
    }
    m->index = 312;

    return;
}

static void gauss_mt19937_64_generate(gauss_mt19937_64_t *m) {
    int i = 0;
    uint64_t x = 0;
    const uint64_t upper = 0xffffffff80000000ull;
    const uint64_t lower = 0x000000007fffffffull;

    for(i = 0 ; i < 312 ; i++) {
        x = (m->mt[i] & upper) | (m->mt[(i + 1) % 312] & lower);
        m->mt[i] = m->mt[(i + 156) % 312] ^ (x >> 1);
        if((x & 1ull) != 0) {
            m->mt[i] ^= 0xb5026f5aa96619e9ull;
        }
    }
    m->index = 0;

    return;
}

uint64_t gauss_mt19937_64_next(gauss_mt19937_64_t *m) {
    uint64_t x = 0;

    if(!m) {
        return 0;
    }

    if(m->index >= 312) {
        gauss_mt19937_64_generate(m);
    }

    x = m->mt[m->index];
    m->index = m->index + 1;

    x ^= (x >> 29) & 0x5555555555555555ull;
    x ^= (x << 17) & 0x71d67fffeda60000ull;
    x ^= (x << 37) & 0xfff7eee000000000ull;
    x ^= x >> 43;

    return x;
}

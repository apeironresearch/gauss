#include "util/prng.h"
#include "core/log.h"

#include <stdio.h>
#include <inttypes.h>

/*
 * Tests for the deterministic PRNG zoo.
 *
 * Canonical external known-answers:
 *   - SplitMix64(seed=0): first output 0xe220a8397b1dcdaf.
 *   - MINSTD / Park-Miller (seed=1): the 10000th output is 1043618065 (the classic
 *     minimal-standard conformance value).
 *   - PCG32 (seed=42, seq=54): 0xa15c02b7, 0x7b47f409, 0xba1d3330 (O'Neill demo).
 *   - MT19937 (seed=5489): 10000th output 4123659995.
 *   - MT19937-64 (seed=5489): 10000th output 0x8a8592f5817ed872.
 * The remaining generators are cross-checked against an independent reference
 * implementation (see tests notes / the Python reference used to derive these).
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

int main(void) {
    printf("[splitmix64]\n");
    {
        gauss_splitmix64_t s;
        gauss_splitmix64_seed(&s, 0);
        expect(gauss_splitmix64_next(&s) == 0xe220a8397b1dcdafull, "splitmix64(0)[0]");
        expect(gauss_splitmix64_next(&s) == 0x6e789e6aa1b965f4ull, "splitmix64(0)[1]");
        expect(gauss_splitmix64_next(&s) == 0x06c45d188009454full, "splitmix64(0)[2]");
    }

    printf("[xoshiro256**]\n");
    {
        gauss_xoshiro256ss_t x;
        gauss_xoshiro256ss_seed(&x, 1);
        expect(gauss_xoshiro256ss_next(&x) == 0xb3f2af6d0fc710c5ull, "xoshiro256ss(1)[0]");
        expect(gauss_xoshiro256ss_next(&x) == 0x853b559647364ceaull, "xoshiro256ss(1)[1]");
        expect(gauss_xoshiro256ss_next(&x) == 0x92f89756082a4514ull, "xoshiro256ss(1)[2]");
    }

    printf("[xoroshiro128+]\n");
    {
        gauss_xoroshiro128p_t x;
        gauss_xoroshiro128p_seed(&x, 1);
        expect(gauss_xoroshiro128p_next(&x) == 0x4ff5bb8dee914928ull, "xoroshiro128p(1)[0]");
        expect(gauss_xoroshiro128p_next(&x) == 0xf4bb636399efc448ull, "xoroshiro128p(1)[1]");
        expect(gauss_xoroshiro128p_next(&x) == 0x676ce74bb045e184ull, "xoroshiro128p(1)[2]");
    }

    printf("[xorshift]\n");
    {
        gauss_xorshift32_t a;
        gauss_xorshift64_t b;
        gauss_xorshift32_seed(&a, 1);
        expect(gauss_xorshift32_next(&a) == 0x00042021u, "xorshift32(1)[0]");
        expect(gauss_xorshift32_next(&a) == 0x04080601u, "xorshift32(1)[1]");
        gauss_xorshift64_seed(&b, 1);
        expect(gauss_xorshift64_next(&b) == 0x0000000040822041ull, "xorshift64(1)[0]");
        expect(gauss_xorshift64_next(&b) == 0x100041060c011441ull, "xorshift64(1)[1]");
    }

    printf("[lcg mmix]\n");
    {
        gauss_lcg_t l;
        gauss_lcg_seed_mmix(&l, 0);
        expect(gauss_lcg_next(&l) == 0x14057b7ef767814full, "lcg_mmix(0)[0]");
        expect(gauss_lcg_next(&l) == 0x1a08ee1184ba6d32ull, "lcg_mmix(0)[1]");
    }

    printf("[minstd / park-miller]\n");
    {
        gauss_minstd_t m;
        uint32_t v = 0;
        int i = 0;
        gauss_minstd_seed(&m, 1);
        expect(gauss_minstd_next(&m) == 16807u, "minstd(1)[0] = 16807");
        /* Reseed and take the 10000th output. */
        gauss_minstd_seed(&m, 1);
        for(i = 0 ; i < 10000 ; i++) {
            v = gauss_minstd_next(&m);
        }
        expect(v == 1043618065u, "minstd(1) 10000th = 1043618065");
    }

    printf("[pcg32]\n");
    {
        gauss_pcg32_t p;
        gauss_pcg32_seed(&p, 42, 54);
        expect(gauss_pcg32_next(&p) == 0xa15c02b7u, "pcg32(42,54)[0]");
        expect(gauss_pcg32_next(&p) == 0x7b47f409u, "pcg32(42,54)[1]");
        expect(gauss_pcg32_next(&p) == 0xba1d3330u, "pcg32(42,54)[2]");
    }

    printf("[mt19937]\n");
    {
        gauss_mt19937_t m;
        uint32_t v = 0;
        int i = 0;
        gauss_mt19937_seed(&m, 5489);
        expect(gauss_mt19937_next(&m) == 0xd091bb5cu, "mt19937(5489)[0]");
        gauss_mt19937_seed(&m, 5489);
        for(i = 0 ; i < 10000 ; i++) {
            v = gauss_mt19937_next(&m);
        }
        expect(v == 4123659995u, "mt19937(5489) 10000th = 4123659995");
    }

    printf("[mt19937-64]\n");
    {
        gauss_mt19937_64_t m;
        uint64_t v = 0;
        int i = 0;
        gauss_mt19937_64_seed(&m, 5489);
        expect(gauss_mt19937_64_next(&m) == 0xc96d191cf6f6aea6ull, "mt19937_64(5489)[0]");
        gauss_mt19937_64_seed(&m, 5489);
        for(i = 0 ; i < 10000 ; i++) {
            v = gauss_mt19937_64_next(&m);
        }
        expect(v == 0x8a8592f5817ed872ull, "mt19937_64(5489) 10000th");
    }

    if(g_failures > 0) {
        printf("\nFAILED: %d check(s)\n", g_failures);
        return 1;
    }
    printf("\nPASSED\n");
    return 0;
}

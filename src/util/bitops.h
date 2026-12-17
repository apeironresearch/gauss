#ifndef GAUSS_UTIL_BITOPS_H
#define GAUSS_UTIL_BITOPS_H

#include "core/types.h"

/*
 * Bit-level toolkit: word primitives, buffer-wide operations, cryptanalysis helpers and
 * side-channel-safe comparisons. The simpler byte-wise boolean ops (xor/and/or/not/…)
 * and word rotations live in util/bits.h; this header adds the rest of the bit toolbox.
 *
 * Buffer bit numbering is MSB-first: bit index 0 is the most significant bit of byte 0,
 * matching how crypto specs (DES, SHA, bit strings in RFCs) number bits.
 */

/* ---- word population / scan (pure, cannot fail) ---- */

unsigned int gauss_popcount32(uint32_t v);          /* number of set bits */
unsigned int gauss_popcount64(uint64_t v);
unsigned int gauss_parity32(uint32_t v);            /* 1 if an odd number of set bits */
unsigned int gauss_parity64(uint64_t v);
unsigned int gauss_clz32(uint32_t v);               /* leading zeros; 32 if v == 0 */
unsigned int gauss_clz64(uint64_t v);               /* 64 if v == 0 */
unsigned int gauss_ctz32(uint32_t v);               /* trailing zeros; 32 if v == 0 */
unsigned int gauss_ctz64(uint64_t v);               /* 64 if v == 0 */

/* ---- word permutations (pure) ---- */

uint8_t  gauss_bitrev8(uint8_t v);                  /* reverse bit order */
uint32_t gauss_bitrev32(uint32_t v);
uint64_t gauss_bitrev64(uint64_t v);
uint32_t gauss_bswap32(uint32_t v);                 /* reverse byte order */
uint64_t gauss_bswap64(uint64_t v);
uint8_t  gauss_nibble_swap8(uint8_t v);             /* swap the two nibbles */

/* ---- buffer-wide counting ---- */

/* Total set bits across the buffer, written to *out. */
gauss_status_t gauss_popcount_bytes(const uint8_t *data, size_t len, size_t *out);

/* Hamming distance (number of differing bits) between equal-length buffers, to *out. */
gauss_status_t gauss_hamming_distance(const uint8_t *a, const uint8_t *b, size_t len, size_t *out);

/* ---- generic and named boolean operations over buffers ---- */

/*
 * Apply any two-input boolean function to equal-length buffers, bit by bit. The function
 * is given by its 4-bit truth table `truth4` (low 4 bits used): for input bits (a,b) the
 * output bit is bit (a*2 + b) of truth4. This realizes all 16 boolean functions; e.g.
 * XOR = 0b0110 (6), AND = 0b1000 (8), OR = 0b1110 (14), NAND = 0b0111 (7).
 * dst may alias a and/or b.
 */
gauss_status_t gauss_bitfn_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b,
                                 size_t len, unsigned int truth4);

gauss_status_t gauss_andnot_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len); /* a & ~b */
gauss_status_t gauss_ornot_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len);  /* a | ~b */

/*
 * dst[i] = in[i] ^ key[i mod key_len]. The classic repeating-key XOR; `dst` may alias
 * `in`. key_len must be non-zero.
 */
gauss_status_t gauss_xor_repeating_key(uint8_t *dst, const uint8_t *in, size_t in_len,
                                       const uint8_t *key, size_t key_len);

/* ---- single-bit access within a buffer (MSB-first) ---- */

int gauss_bit_get(const uint8_t *data, size_t len, size_t index);        /* 0/1, or -1 if out of range */
gauss_status_t gauss_bit_set(uint8_t *data, size_t len, size_t index);
gauss_status_t gauss_bit_clear(uint8_t *data, size_t len, size_t index);
gauss_status_t gauss_bit_toggle(uint8_t *data, size_t len, size_t index);

/* ---- whole-buffer shifts and rotations (in place, treating the buffer as one big-
 *      endian bit string; shifts zero-fill and drop bits off the end) ---- */

gauss_status_t gauss_shl_bytes(uint8_t *data, size_t len, size_t bits);
gauss_status_t gauss_shr_bytes(uint8_t *data, size_t len, size_t bits);
gauss_status_t gauss_rotl_bytes(uint8_t *data, size_t len, size_t bits);
gauss_status_t gauss_rotr_bytes(uint8_t *data, size_t len, size_t bits);

/* ---- constant-time (side-channel-safe) ---- */

/*
 * Equality in time independent of where the buffers differ. Returns 1 if equal, 0 if not
 * (and 0, logged, on a NULL argument). Use this, not memcmp, to compare secrets/MACs.
 */
int gauss_ct_equal(const uint8_t *a, const uint8_t *b, size_t len);

/*
 * Branchless select: dst = choose_b ? b : a, byte by byte, without a data-dependent
 * branch. dst may alias a or b.
 */
gauss_status_t gauss_ct_select(uint8_t *dst, const uint8_t *a, const uint8_t *b,
                               size_t len, int choose_b);

/* ---- GF(2) carryless multiply ---- */

/*
 * 128-bit carryless product of two 64-bit polynomials over GF(2): (*hi:*lo) = a (x) b.
 * The building block for GHASH / AES-GCM and CRC-style arithmetic.
 */
gauss_status_t gauss_gf2_mul64(uint64_t a, uint64_t b, uint64_t *hi, uint64_t *lo);

#endif /* GAUSS_UTIL_BITOPS_H */

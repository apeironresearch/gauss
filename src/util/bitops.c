#include "util/bitops.h"
#include "core/log.h"

#include <stdlib.h>
#include <string.h>

unsigned int gauss_popcount32(uint32_t v) {
    v = v - ((v >> 1) & 0x55555555u);
    v = (v & 0x33333333u) + ((v >> 2) & 0x33333333u);
    v = (v + (v >> 4)) & 0x0f0f0f0fu;

    return (unsigned int)((v * 0x01010101u) >> 24);
}

unsigned int gauss_popcount64(uint64_t v) {
    return gauss_popcount32((uint32_t)v) + gauss_popcount32((uint32_t)(v >> 32));
}

unsigned int gauss_parity32(uint32_t v) {
    return gauss_popcount32(v) & 1u;
}

unsigned int gauss_parity64(uint64_t v) {
    return gauss_popcount64(v) & 1u;
}

unsigned int gauss_clz32(uint32_t v) {
    unsigned int n = 0;

    if(v == 0) {
        return 32;
    }

    while((v & 0x80000000u) == 0u) {
        n = n + 1;
        v = v << 1;
    }

    return n;
}

unsigned int gauss_clz64(uint64_t v) {
    if(v == 0) {
        return 64;
    }

    if((v >> 32) != 0) {
        return gauss_clz32((uint32_t)(v >> 32));
    }

    return 32 + gauss_clz32((uint32_t)v);
}

unsigned int gauss_ctz32(uint32_t v) {
    unsigned int n = 0;

    if(v == 0) {
        return 32;
    }

    while((v & 1u) == 0u) {
        n = n + 1;
        v = v >> 1;
    }

    return n;
}

unsigned int gauss_ctz64(uint64_t v) {
    if(v == 0) {
        return 64;
    }

    if((uint32_t)v != 0) {
        return gauss_ctz32((uint32_t)v);
    }

    return 32 + gauss_ctz32((uint32_t)(v >> 32));
}

uint8_t gauss_bitrev8(uint8_t v) {
    uint8_t x = v;

    x = (uint8_t)(((x & 0xf0u) >> 4) | ((x & 0x0fu) << 4));
    x = (uint8_t)(((x & 0xccu) >> 2) | ((x & 0x33u) << 2));
    x = (uint8_t)(((x & 0xaau) >> 1) | ((x & 0x55u) << 1));

    return x;
}

uint32_t gauss_bitrev32(uint32_t v) {
    v = ((v >> 1) & 0x55555555u) | ((v & 0x55555555u) << 1);
    v = ((v >> 2) & 0x33333333u) | ((v & 0x33333333u) << 2);
    v = ((v >> 4) & 0x0f0f0f0fu) | ((v & 0x0f0f0f0fu) << 4);
    v = ((v >> 8) & 0x00ff00ffu) | ((v & 0x00ff00ffu) << 8);
    v = (v >> 16) | (v << 16);

    return v;
}

uint64_t gauss_bitrev64(uint64_t v) {
    return ((uint64_t)gauss_bitrev32((uint32_t)v) << 32) | (uint64_t)gauss_bitrev32((uint32_t)(v >> 32));
}

uint32_t gauss_bswap32(uint32_t v) {
    return ((v & 0x000000ffu) << 24) | ((v & 0x0000ff00u) << 8) |
           ((v & 0x00ff0000u) >> 8) | ((v & 0xff000000u) >> 24);
}

uint64_t gauss_bswap64(uint64_t v) {
    return ((uint64_t)gauss_bswap32((uint32_t)v) << 32) | (uint64_t)gauss_bswap32((uint32_t)(v >> 32));
}

uint8_t gauss_nibble_swap8(uint8_t v) {
    return (uint8_t)((v << 4) | (v >> 4));
}

gauss_status_t gauss_popcount_bytes(const uint8_t *data, size_t len, size_t *out) {
    size_t total = 0;
    size_t i = 0;

    if(!data || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < len ; i++) {
        total = total + gauss_popcount32((uint32_t)data[i]);
    }

    *out = total;

    return GAUSS_OK;
}

gauss_status_t gauss_hamming_distance(const uint8_t *a, const uint8_t *b, size_t len, size_t *out) {
    size_t total = 0;
    size_t i = 0;

    if(!a || !b || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < len ; i++) {
        total = total + gauss_popcount32((uint32_t)(a[i] ^ b[i]));
    }

    *out = total;

    return GAUSS_OK;
}

gauss_status_t gauss_bitfn_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b,
                                 size_t len, unsigned int truth4) {
    size_t i = 0;
    unsigned int bit = 0;
    unsigned int ai = 0;
    unsigned int bi = 0;
    unsigned int idx = 0;
    unsigned int obit = 0;
    uint8_t out = 0;

    if(!dst || !a || !b) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    truth4 = truth4 & 0x0fu;

    for(i = 0 ; i < len ; i++) {
        out = 0;

        for(bit = 0 ; bit < 8 ; bit++) {
            ai = ((unsigned int)a[i] >> bit) & 1u;
            bi = ((unsigned int)b[i] >> bit) & 1u;
            idx = (ai << 1) | bi;
            obit = (truth4 >> idx) & 1u;
            out = (uint8_t)(out | (obit << bit));
        }

        dst[i] = out;
    }

    return GAUSS_OK;
}

gauss_status_t gauss_andnot_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len) {
    size_t i = 0;

    if(!dst || !a || !b) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < len ; i++) {
        dst[i] = (uint8_t)(a[i] & (uint8_t)(~b[i]));
    }

    return GAUSS_OK;
}

gauss_status_t gauss_ornot_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len) {
    size_t i = 0;

    if(!dst || !a || !b) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < len ; i++) {
        dst[i] = (uint8_t)(a[i] | (uint8_t)(~b[i]));
    }

    return GAUSS_OK;
}

gauss_status_t gauss_xor_repeating_key(uint8_t *dst, const uint8_t *in, size_t in_len,
                                       const uint8_t *key, size_t key_len) {
    size_t i = 0;

    if(!dst || !in || !key) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(key_len == 0) {
        gauss_log_error("empty key");
        return GAUSS_ERR_BAD_ARG;
    }

    for(i = 0 ; i < in_len ; i++) {
        dst[i] = (uint8_t)(in[i] ^ key[i % key_len]);
    }

    return GAUSS_OK;
}

int gauss_bit_get(const uint8_t *data, size_t len, size_t index) {
    size_t byte = 0;
    unsigned int shift = 0;

    if(!data) {
        gauss_log_error("invalid data pointer");
        return -1;
    }

    if(index >= (len * 8)) {
        gauss_log_error("bit index %zu out of range", index);
        return -1;
    }

    byte = index / 8;
    shift = (unsigned int)(7 - (index % 8));

    return (int)((data[byte] >> shift) & 1u);
}

gauss_status_t gauss_bit_set(uint8_t *data, size_t len, size_t index) {
    size_t byte = 0;
    unsigned int shift = 0;

    if(!data) {
        gauss_log_error("invalid data pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(index >= (len * 8)) {
        gauss_log_error("bit index %zu out of range", index);
        return GAUSS_ERR_RANGE;
    }

    byte = index / 8;
    shift = (unsigned int)(7 - (index % 8));
    data[byte] = (uint8_t)(data[byte] | (uint8_t)(1u << shift));

    return GAUSS_OK;
}

gauss_status_t gauss_bit_clear(uint8_t *data, size_t len, size_t index) {
    size_t byte = 0;
    unsigned int shift = 0;

    if(!data) {
        gauss_log_error("invalid data pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(index >= (len * 8)) {
        gauss_log_error("bit index %zu out of range", index);
        return GAUSS_ERR_RANGE;
    }

    byte = index / 8;
    shift = (unsigned int)(7 - (index % 8));
    data[byte] = (uint8_t)(data[byte] & (uint8_t)(~(1u << shift)));

    return GAUSS_OK;
}

gauss_status_t gauss_bit_toggle(uint8_t *data, size_t len, size_t index) {
    size_t byte = 0;
    unsigned int shift = 0;

    if(!data) {
        gauss_log_error("invalid data pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(index >= (len * 8)) {
        gauss_log_error("bit index %zu out of range", index);
        return GAUSS_ERR_RANGE;
    }

    byte = index / 8;
    shift = (unsigned int)(7 - (index % 8));
    data[byte] = (uint8_t)(data[byte] ^ (uint8_t)(1u << shift));

    return GAUSS_OK;
}

gauss_status_t gauss_shl_bytes(uint8_t *data, size_t len, size_t bits) {
    size_t byte_shift = 0;
    unsigned int bit_shift = 0;
    size_t i = 0;
    size_t src = 0;
    unsigned int acc = 0;

    if(!data) {
        gauss_log_error("invalid data pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(len == 0) {
        return GAUSS_OK;
    }

    byte_shift = (bits / 8);
    bit_shift = (unsigned int)(bits % 8);

    for(i = 0 ; i < len ; i++) {
        src = i + byte_shift;
        acc = 0;

        if(src < len) {
            acc = (unsigned int)data[src] << bit_shift;
        }

        if(bit_shift != 0 && (src + 1) < len) {
            acc = acc | ((unsigned int)data[src + 1] >> (8 - bit_shift));
        }

        data[i] = (uint8_t)(acc & 0xffu);
    }

    return GAUSS_OK;
}

gauss_status_t gauss_shr_bytes(uint8_t *data, size_t len, size_t bits) {
    size_t byte_shift = 0;
    unsigned int bit_shift = 0;
    size_t i = 0;
    size_t src = 0;
    unsigned int acc = 0;

    if(!data) {
        gauss_log_error("invalid data pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(len == 0) {
        return GAUSS_OK;
    }

    byte_shift = (bits / 8);
    bit_shift = (unsigned int)(bits % 8);

    for(i = len ; i > 0 ; i--) {
        acc = 0;

        if((i - 1) >= byte_shift) {
            src = (i - 1) - byte_shift;
            acc = (unsigned int)data[src] >> bit_shift;

            if(bit_shift != 0 && src > 0) {
                acc = acc | ((unsigned int)data[src - 1] << (8 - bit_shift));
            }
        }

        data[i - 1] = (uint8_t)(acc & 0xffu);
    }

    return GAUSS_OK;
}

/* Rotate the buffer as one big-endian bit string: new bit i = old bit (i + off) mod N. */
static gauss_status_t gauss_rotate_bytes(uint8_t *data, size_t len, size_t bits, int left) {
    uint8_t *copy = NULL;
    size_t total_bits = 0;
    size_t shift = 0;
    size_t i = 0;
    size_t src = 0;
    unsigned int value = 0;

    if(!data) {
        gauss_log_error("invalid data pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(len == 0) {
        return GAUSS_OK;
    }

    total_bits = len * 8;
    shift = bits % total_bits;

    if(shift == 0) {
        return GAUSS_OK;
    }

    if(!left) {
        shift = total_bits - shift;
    }

    copy = calloc(len, 1);
    if(!copy) {
        gauss_log_error("allocation of %zu bytes failed", len);
        return GAUSS_ERR_NOMEM;
    }

    memcpy(copy, data, len);

    for(i = 0 ; i < total_bits ; i++) {
        src = (i + shift) % total_bits;
        value = (copy[src / 8] >> (7 - (src % 8))) & 1u;

        if(value != 0) {
            data[i / 8] = (uint8_t)(data[i / 8] | (uint8_t)(1u << (7 - (i % 8))));
        } else {
            data[i / 8] = (uint8_t)(data[i / 8] & (uint8_t)(~(1u << (7 - (i % 8)))));
        }
    }

    free(copy);
    copy = NULL;

    return GAUSS_OK;
}

gauss_status_t gauss_rotl_bytes(uint8_t *data, size_t len, size_t bits) {
    return gauss_rotate_bytes(data, len, bits, 1);
}

gauss_status_t gauss_rotr_bytes(uint8_t *data, size_t len, size_t bits) {
    return gauss_rotate_bytes(data, len, bits, 0);
}

int gauss_ct_equal(const uint8_t *a, const uint8_t *b, size_t len) {
    uint8_t diff = 0;
    size_t i = 0;

    if(!a || !b) {
        gauss_log_error("invalid buffer pointer");
        return 0;
    }

    for(i = 0 ; i < len ; i++) {
        diff = (uint8_t)(diff | (uint8_t)(a[i] ^ b[i]));
    }

    return (diff == 0) ? 1 : 0;
}

gauss_status_t gauss_ct_select(uint8_t *dst, const uint8_t *a, const uint8_t *b,
                               size_t len, int choose_b) {
    uint8_t mask = 0;
    size_t i = 0;

    if(!dst || !a || !b) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    /* mask is all-ones when choose_b is non-zero, all-zeros otherwise, with no branch on
       the value itself. */
    mask = (uint8_t)(-(choose_b != 0));

    for(i = 0 ; i < len ; i++) {
        dst[i] = (uint8_t)((a[i] & (uint8_t)(~mask)) | (b[i] & mask));
    }

    return GAUSS_OK;
}

gauss_status_t gauss_gf2_mul64(uint64_t a, uint64_t b, uint64_t *hi, uint64_t *lo) {
    uint64_t rlo = 0;
    uint64_t rhi = 0;
    unsigned int i = 0;

    if(!hi || !lo) {
        gauss_log_error("invalid output pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < 64 ; i++) {
        if(((b >> i) & 1u) != 0u) {
            rlo = rlo ^ (a << i);

            if(i != 0) {
                rhi = rhi ^ (a >> (64 - i));
            }
        }
    }

    *hi = rhi;
    *lo = rlo;

    return GAUSS_OK;
}

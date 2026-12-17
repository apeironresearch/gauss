#include "math/bignum.h"
#include "core/log.h"

#include <stdlib.h>
#include <string.h>

#define GAUSS_LIMB_BITS 32
#define GAUSS_LIMB_MASK 0xffffffffu

/*
 * Ensure at least `need` limbs are allocated, zeroing any newly added limbs so callers
 * can treat the extra space as leading zeros.
 */
static gauss_status_t gauss_bignum_reserve(gauss_bignum_t *bn, size_t need) {
    uint32_t *grown = NULL;
    size_t i = 0;

    if(!bn) {
        gauss_log_error("invalid bignum pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(need <= bn->cap) {
        return GAUSS_OK;
    }

    if(need > (SIZE_MAX / sizeof(uint32_t))) {
        gauss_log_error("requested limb count %zu overflows", need);
        return GAUSS_ERR_OVERFLOW;
    }

    grown = realloc(bn->limbs, need * sizeof(uint32_t));
    if(!grown) {
        gauss_log_error("reallocation to %zu limbs failed", need);
        return GAUSS_ERR_NOMEM;
    }

    bn->limbs = grown;

    for(i = bn->cap ; i < need ; i++) {
        bn->limbs[i] = 0;
    }

    bn->cap = need;

    return GAUSS_OK;
}

static void gauss_bignum_normalize(gauss_bignum_t *bn) {
    if(!bn) {
        return;
    }

    while(bn->size > 0 && bn->limbs[bn->size - 1] == 0) {
        bn->size = bn->size - 1;
    }

    return;
}

void gauss_bignum_swap(gauss_bignum_t *a, gauss_bignum_t *b) {
    gauss_bignum_t tmp;

    if(!a || !b) {
        return;
    }

    tmp = *a;
    *a = *b;
    *b = tmp;

    return;
}

gauss_status_t gauss_bignum_set_bit(gauss_bignum_t *bn, size_t index) {
    gauss_status_t status = GAUSS_ERR;
    size_t limb = 0;
    unsigned int off = 0;

    if(!bn) {
        gauss_log_error("invalid bignum pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    limb = index / GAUSS_LIMB_BITS;
    off = (unsigned int)(index % GAUSS_LIMB_BITS);

    status = gauss_bignum_reserve(bn, limb + 1);
    if(status != GAUSS_OK) {
        return status;
    }

    bn->limbs[limb] = bn->limbs[limb] | (1u << off);

    if((limb + 1) > bn->size) {
        bn->size = limb + 1;
    }

    return GAUSS_OK;
}

/* In-place doubling (shift left by one bit). */
static gauss_status_t gauss_bignum_shl1(gauss_bignum_t *bn) {
    gauss_status_t status = GAUSS_ERR;
    uint64_t v = 0;
    uint32_t carry = 0;
    size_t i = 0;

    if(!bn) {
        gauss_log_error("invalid bignum pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    status = gauss_bignum_reserve(bn, bn->size + 1);
    if(status != GAUSS_OK) {
        return status;
    }

    for(i = 0 ; i < bn->size ; i++) {
        v = ((uint64_t)bn->limbs[i] << 1) | carry;
        bn->limbs[i] = (uint32_t)(v & GAUSS_LIMB_MASK);
        carry = (uint32_t)(v >> GAUSS_LIMB_BITS);
    }

    if(carry != 0) {
        bn->limbs[bn->size] = carry;
        bn->size = bn->size + 1;
    }

    return GAUSS_OK;
}

void gauss_bignum_init(gauss_bignum_t *bn) {
    if(!bn) {
        return;
    }

    bn->limbs = NULL;
    bn->size = 0;
    bn->cap = 0;

    return;
}

void gauss_bignum_free(gauss_bignum_t *bn) {
    if(!bn) {
        return;
    }

    if(bn->limbs) {
        free(bn->limbs);
        bn->limbs = NULL;
    }

    bn->size = 0;
    bn->cap = 0;

    return;
}

gauss_status_t gauss_bignum_set_u32(gauss_bignum_t *bn, uint32_t value) {
    gauss_status_t status = GAUSS_ERR;

    if(!bn) {
        gauss_log_error("invalid bignum pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(value == 0) {
        bn->size = 0;
        return GAUSS_OK;
    }

    status = gauss_bignum_reserve(bn, 1);
    if(status != GAUSS_OK) {
        return status;
    }

    bn->limbs[0] = value;
    bn->size = 1;

    return GAUSS_OK;
}

gauss_status_t gauss_bignum_set_u64(gauss_bignum_t *bn, uint64_t value) {
    gauss_status_t status = GAUSS_ERR;

    if(!bn) {
        gauss_log_error("invalid bignum pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(value == 0) {
        bn->size = 0;
        return GAUSS_OK;
    }

    status = gauss_bignum_reserve(bn, 2);
    if(status != GAUSS_OK) {
        return status;
    }

    bn->limbs[0] = (uint32_t)(value & GAUSS_LIMB_MASK);
    bn->limbs[1] = (uint32_t)(value >> GAUSS_LIMB_BITS);
    bn->size = (bn->limbs[1] != 0) ? 2 : 1;

    return GAUSS_OK;
}

gauss_status_t gauss_bignum_copy(gauss_bignum_t *dst, const gauss_bignum_t *src) {
    gauss_status_t status = GAUSS_ERR;

    if(!dst || !src) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(dst == src) {
        return GAUSS_OK;
    }

    status = gauss_bignum_reserve(dst, (src->size > 0) ? src->size : 1);
    if(status != GAUSS_OK) {
        return status;
    }

    if(src->size > 0) {
        memcpy(dst->limbs, src->limbs, src->size * sizeof(uint32_t));
    }

    dst->size = src->size;

    return GAUSS_OK;
}

int gauss_bignum_is_zero(const gauss_bignum_t *bn) {
    if(!bn) {
        return 1;
    }

    return (bn->size == 0) ? 1 : 0;
}

int gauss_bignum_is_odd(const gauss_bignum_t *bn) {
    if(!bn || bn->size == 0) {
        return 0;
    }

    return (int)(bn->limbs[0] & 1u);
}

int gauss_bignum_cmp(const gauss_bignum_t *a, const gauss_bignum_t *b) {
    size_t i = 0;

    if(!a || !b) {
        gauss_log_error("invalid argument");
        return 0;
    }

    if(a->size != b->size) {
        return (a->size < b->size) ? -1 : 1;
    }

    for(i = a->size ; i > 0 ; i--) {
        if(a->limbs[i - 1] != b->limbs[i - 1]) {
            return (a->limbs[i - 1] < b->limbs[i - 1]) ? -1 : 1;
        }
    }

    return 0;
}

size_t gauss_bignum_bit_length(const gauss_bignum_t *bn) {
    size_t bits = 0;
    uint32_t top = 0;

    if(!bn || bn->size == 0) {
        return 0;
    }

    top = bn->limbs[bn->size - 1];
    bits = (bn->size - 1) * GAUSS_LIMB_BITS;

    while(top != 0) {
        bits = bits + 1;
        top = top >> 1;
    }

    return bits;
}

int gauss_bignum_get_bit(const gauss_bignum_t *bn, size_t index) {
    size_t limb = 0;
    unsigned int off = 0;

    if(!bn) {
        return 0;
    }

    limb = index / GAUSS_LIMB_BITS;
    off = (unsigned int)(index % GAUSS_LIMB_BITS);

    if(limb >= bn->size) {
        return 0;
    }

    return (int)((bn->limbs[limb] >> off) & 1u);
}

gauss_status_t gauss_bignum_from_bytes(gauss_bignum_t *bn, const uint8_t *bytes, size_t len) {
    gauss_status_t status = GAUSS_ERR;
    size_t nlimbs = 0;
    size_t i = 0;
    size_t sig = 0;
    size_t limb = 0;
    unsigned int off = 0;

    if(!bn) {
        gauss_log_error("invalid bignum pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!bytes && len > 0) {
        gauss_log_error("NULL input with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    if(len == 0) {
        bn->size = 0;
        return GAUSS_OK;
    }

    nlimbs = (len + 3) / 4;

    status = gauss_bignum_reserve(bn, nlimbs);
    if(status != GAUSS_OK) {
        return status;
    }

    for(i = 0 ; i < nlimbs ; i++) {
        bn->limbs[i] = 0;
    }

    for(i = 0 ; i < len ; i++) {
        sig = len - 1 - i;
        limb = sig / 4;
        off = (unsigned int)((sig % 4) * 8);
        bn->limbs[limb] = bn->limbs[limb] | ((uint32_t)bytes[i] << off);
    }

    bn->size = nlimbs;
    gauss_bignum_normalize(bn);

    return GAUSS_OK;
}

gauss_status_t gauss_bignum_to_bytes(const gauss_bignum_t *bn, size_t fixed_len, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t bits = 0;
    size_t minimal = 0;
    size_t outlen = 0;
    size_t j = 0;
    size_t sig = 0;
    uint8_t byte = 0;

    if(!bn || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    bits = gauss_bignum_bit_length(bn);
    minimal = (bits + 7) / 8;
    if(minimal == 0) {
        minimal = 1;
    }

    if(fixed_len == 0) {
        outlen = minimal;
    } else {
        if(fixed_len < minimal) {
            gauss_log_error("value needs %zu bytes but fixed_len is %zu", minimal, fixed_len);
            return GAUSS_ERR_RANGE;
        }
        outlen = fixed_len;
    }

    status = gauss_buffer_alloc(out, outlen);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to allocate %zu output bytes", outlen);
        return status;
    }

    for(j = 0 ; j < outlen ; j++) {
        sig = outlen - 1 - j;
        byte = 0;

        if((sig / 4) < bn->size) {
            byte = (uint8_t)((bn->limbs[sig / 4] >> ((sig % 4) * 8)) & 0xffu);
        }

        out->data[j] = byte;
    }

    out->len = outlen;

    return GAUSS_OK;
}

gauss_status_t gauss_bignum_add(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t tmp;
    uint64_t sum = 0;
    uint64_t carry = 0;
    uint64_t av = 0;
    uint64_t bv = 0;
    size_t n = 0;
    size_t i = 0;

    if(!r || !a || !b) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    n = (a->size > b->size) ? a->size : b->size;

    gauss_bignum_init(&tmp);
    status = gauss_bignum_reserve(&tmp, n + 1);
    if(status != GAUSS_OK) {
        gauss_bignum_free(&tmp);
        return status;
    }

    for(i = 0 ; i < n ; i++) {
        av = (i < a->size) ? a->limbs[i] : 0;
        bv = (i < b->size) ? b->limbs[i] : 0;
        sum = av + bv + carry;
        tmp.limbs[i] = (uint32_t)(sum & GAUSS_LIMB_MASK);
        carry = sum >> GAUSS_LIMB_BITS;
    }

    tmp.limbs[n] = (uint32_t)carry;
    tmp.size = n + 1;
    gauss_bignum_normalize(&tmp);

    gauss_bignum_swap(r, &tmp);
    gauss_bignum_free(&tmp);

    return GAUSS_OK;
}

gauss_status_t gauss_bignum_sub(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t tmp;
    int64_t diff = 0;
    int64_t borrow = 0;
    int64_t av = 0;
    int64_t bv = 0;
    size_t i = 0;

    if(!r || !a || !b) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_bignum_cmp(a, b) < 0) {
        gauss_log_error("subtraction would be negative");
        return GAUSS_ERR_RANGE;
    }

    gauss_bignum_init(&tmp);
    status = gauss_bignum_reserve(&tmp, (a->size > 0) ? a->size : 1);
    if(status != GAUSS_OK) {
        gauss_bignum_free(&tmp);
        return status;
    }

    for(i = 0 ; i < a->size ; i++) {
        av = (int64_t)a->limbs[i];
        bv = (i < b->size) ? (int64_t)b->limbs[i] : 0;
        diff = av - bv - borrow;

        if(diff < 0) {
            diff = diff + ((int64_t)1 << GAUSS_LIMB_BITS);
            borrow = 1;
        } else {
            borrow = 0;
        }

        tmp.limbs[i] = (uint32_t)diff;
    }

    tmp.size = a->size;
    gauss_bignum_normalize(&tmp);

    gauss_bignum_swap(r, &tmp);
    gauss_bignum_free(&tmp);

    return GAUSS_OK;
}

gauss_status_t gauss_bignum_mul(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t tmp;
    uint64_t product = 0;
    uint64_t carry = 0;
    size_t i = 0;
    size_t j = 0;
    size_t k = 0;

    if(!r || !a || !b) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(a->size == 0 || b->size == 0) {
        return gauss_bignum_set_u32(r, 0);
    }

    gauss_bignum_init(&tmp);
    status = gauss_bignum_reserve(&tmp, a->size + b->size);
    if(status != GAUSS_OK) {
        gauss_bignum_free(&tmp);
        return status;
    }

    for(i = 0 ; i < (a->size + b->size) ; i++) {
        tmp.limbs[i] = 0;
    }

    for(i = 0 ; i < a->size ; i++) {
        carry = 0;

        for(j = 0 ; j < b->size ; j++) {
            product = (uint64_t)a->limbs[i] * (uint64_t)b->limbs[j]
                      + (uint64_t)tmp.limbs[i + j] + carry;
            tmp.limbs[i + j] = (uint32_t)(product & GAUSS_LIMB_MASK);
            carry = product >> GAUSS_LIMB_BITS;
        }

        k = i + b->size;
        while(carry != 0) {
            product = (uint64_t)tmp.limbs[k] + carry;
            tmp.limbs[k] = (uint32_t)(product & GAUSS_LIMB_MASK);
            carry = product >> GAUSS_LIMB_BITS;
            k = k + 1;
        }
    }

    tmp.size = a->size + b->size;
    gauss_bignum_normalize(&tmp);

    gauss_bignum_swap(r, &tmp);
    gauss_bignum_free(&tmp);

    return GAUSS_OK;
}

gauss_status_t gauss_bignum_shl(gauss_bignum_t *r, const gauss_bignum_t *a, size_t bits) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t tmp;
    size_t limb_shift = 0;
    unsigned int bit_shift = 0;
    uint64_t v = 0;
    size_t i = 0;

    if(!r || !a) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(a->size == 0) {
        return gauss_bignum_set_u32(r, 0);
    }

    limb_shift = bits / GAUSS_LIMB_BITS;
    bit_shift = (unsigned int)(bits % GAUSS_LIMB_BITS);

    gauss_bignum_init(&tmp);
    status = gauss_bignum_reserve(&tmp, a->size + limb_shift + 1);
    if(status != GAUSS_OK) {
        gauss_bignum_free(&tmp);
        return status;
    }

    for(i = 0 ; i < (a->size + limb_shift + 1) ; i++) {
        tmp.limbs[i] = 0;
    }

    for(i = 0 ; i < a->size ; i++) {
        if(bit_shift == 0) {
            tmp.limbs[i + limb_shift] = a->limbs[i];
        } else {
            v = (uint64_t)a->limbs[i] << bit_shift;
            tmp.limbs[i + limb_shift] = tmp.limbs[i + limb_shift] | (uint32_t)(v & GAUSS_LIMB_MASK);
            tmp.limbs[i + limb_shift + 1] = tmp.limbs[i + limb_shift + 1] | (uint32_t)(v >> GAUSS_LIMB_BITS);
        }
    }

    tmp.size = a->size + limb_shift + 1;
    gauss_bignum_normalize(&tmp);

    gauss_bignum_swap(r, &tmp);
    gauss_bignum_free(&tmp);

    return GAUSS_OK;
}

gauss_status_t gauss_bignum_shr(gauss_bignum_t *r, const gauss_bignum_t *a, size_t bits) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t tmp;
    size_t limb_shift = 0;
    unsigned int bit_shift = 0;
    size_t new_size = 0;
    uint64_t v = 0;
    size_t i = 0;

    if(!r || !a) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    limb_shift = bits / GAUSS_LIMB_BITS;
    bit_shift = (unsigned int)(bits % GAUSS_LIMB_BITS);

    if(limb_shift >= a->size) {
        return gauss_bignum_set_u32(r, 0);
    }

    new_size = a->size - limb_shift;

    gauss_bignum_init(&tmp);
    status = gauss_bignum_reserve(&tmp, new_size);
    if(status != GAUSS_OK) {
        gauss_bignum_free(&tmp);
        return status;
    }

    for(i = 0 ; i < new_size ; i++) {
        if(bit_shift == 0) {
            tmp.limbs[i] = a->limbs[i + limb_shift];
        } else {
            v = (uint64_t)a->limbs[i + limb_shift] >> bit_shift;

            if((i + limb_shift + 1) < a->size) {
                v = v | ((uint64_t)a->limbs[i + limb_shift + 1] << (GAUSS_LIMB_BITS - bit_shift));
            }

            tmp.limbs[i] = (uint32_t)(v & GAUSS_LIMB_MASK);
        }
    }

    tmp.size = new_size;
    gauss_bignum_normalize(&tmp);

    gauss_bignum_swap(r, &tmp);
    gauss_bignum_free(&tmp);

    return GAUSS_OK;
}

gauss_status_t gauss_bignum_divmod(gauss_bignum_t *q, gauss_bignum_t *rem,
                                   const gauss_bignum_t *a, const gauss_bignum_t *b) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t quot;
    gauss_bignum_t r;
    size_t nbits = 0;
    size_t i = 0;

    if(!a || !b) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(q && rem && q == rem) {
        gauss_log_error("quotient and remainder must be distinct");
        return GAUSS_ERR_BAD_ARG;
    }

    if(gauss_bignum_is_zero(b)) {
        gauss_log_error("division by zero");
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_bignum_init(&quot);
    gauss_bignum_init(&r);

    nbits = gauss_bignum_bit_length(a);

    for(i = nbits ; i > 0 ; i--) {
        status = gauss_bignum_shl1(&r);
        if(status != GAUSS_OK) {
            goto done;
        }

        if(gauss_bignum_get_bit(a, i - 1)) {
            status = gauss_bignum_set_bit(&r, 0);
            if(status != GAUSS_OK) {
                goto done;
            }
        }

        if(gauss_bignum_cmp(&r, b) >= 0) {
            status = gauss_bignum_sub(&r, &r, b);
            if(status != GAUSS_OK) {
                goto done;
            }

            status = gauss_bignum_set_bit(&quot, i - 1);
            if(status != GAUSS_OK) {
                goto done;
            }
        }
    }

    gauss_bignum_normalize(&quot);
    gauss_bignum_normalize(&r);

    if(q) {
        gauss_bignum_swap(q, &quot);
    }

    if(rem) {
        gauss_bignum_swap(rem, &r);
    }

    status = GAUSS_OK;

done:
    gauss_bignum_free(&quot);
    gauss_bignum_free(&r);

    return status;
}

gauss_status_t gauss_bignum_mod(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *m) {
    if(!r || !a || !m) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    return gauss_bignum_divmod(NULL, r, a, m);
}

gauss_status_t gauss_bignum_modexp(gauss_bignum_t *r, const gauss_bignum_t *base,
                                   const gauss_bignum_t *exp, const gauss_bignum_t *mod) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t result;
    gauss_bignum_t b;
    gauss_bignum_t tmp;
    size_t nbits = 0;
    size_t i = 0;

    if(!r || !base || !exp || !mod) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_bignum_is_zero(mod)) {
        gauss_log_error("modulus is zero");
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_bignum_init(&result);
    gauss_bignum_init(&b);
    gauss_bignum_init(&tmp);

    status = gauss_bignum_set_u32(&result, 1);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_mod(&b, base, mod);
    if(status != GAUSS_OK) {
        goto done;
    }

    nbits = gauss_bignum_bit_length(exp);

    for(i = 0 ; i < nbits ; i++) {
        if(gauss_bignum_get_bit(exp, i)) {
            status = gauss_bignum_mul(&tmp, &result, &b);
            if(status != GAUSS_OK) {
                goto done;
            }

            status = gauss_bignum_mod(&result, &tmp, mod);
            if(status != GAUSS_OK) {
                goto done;
            }
        }

        status = gauss_bignum_mul(&tmp, &b, &b);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_mod(&b, &tmp, mod);
        if(status != GAUSS_OK) {
            goto done;
        }
    }

    /* Final reduction also yields the correct answer for exp == 0 and for mod == 1. */
    status = gauss_bignum_mod(&tmp, &result, mod);
    if(status != GAUSS_OK) {
        goto done;
    }

    gauss_bignum_swap(r, &tmp);
    status = GAUSS_OK;

done:
    gauss_bignum_free(&result);
    gauss_bignum_free(&b);
    gauss_bignum_free(&tmp);

    return status;
}

gauss_status_t gauss_bignum_gcd(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t x;
    gauss_bignum_t y;
    gauss_bignum_t t;

    if(!r || !a || !b) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    gauss_bignum_init(&x);
    gauss_bignum_init(&y);
    gauss_bignum_init(&t);

    status = gauss_bignum_copy(&x, a);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_copy(&y, b);
    if(status != GAUSS_OK) {
        goto done;
    }

    while(!gauss_bignum_is_zero(&y)) {
        status = gauss_bignum_mod(&t, &x, &y);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_copy(&x, &y);
        if(status != GAUSS_OK) {
            goto done;
        }

        gauss_bignum_swap(&y, &t);
    }

    gauss_bignum_swap(r, &x);
    status = GAUSS_OK;

done:
    gauss_bignum_free(&x);
    gauss_bignum_free(&y);
    gauss_bignum_free(&t);

    return status;
}

gauss_status_t gauss_bignum_modinv(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *m) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t one;
    gauss_bignum_t r0;
    gauss_bignum_t r1;
    gauss_bignum_t t0;
    gauss_bignum_t t1;
    gauss_bignum_t q;
    gauss_bignum_t newr;
    gauss_bignum_t qmod;
    gauss_bignum_t prod;
    gauss_bignum_t p;
    gauss_bignum_t newt;
    gauss_bignum_t tmp;

    if(!r || !a || !m) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_bignum_is_zero(m)) {
        gauss_log_error("modulus is zero");
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_bignum_init(&one);
    gauss_bignum_init(&r0);
    gauss_bignum_init(&r1);
    gauss_bignum_init(&t0);
    gauss_bignum_init(&t1);
    gauss_bignum_init(&q);
    gauss_bignum_init(&newr);
    gauss_bignum_init(&qmod);
    gauss_bignum_init(&prod);
    gauss_bignum_init(&p);
    gauss_bignum_init(&newt);
    gauss_bignum_init(&tmp);

    /*
     * Extended Euclid, but the Bezout coefficients t0, t1 are kept reduced modulo m
     * throughout. Because the coefficient recurrence is linear, reducing at every step
     * still yields the final coefficient mod m, and nothing ever goes negative, so no
     * signed arithmetic is needed. Invertibility is decided by the exact gcd in r0.
     *
     *   r0 = m, r1 = a mod m ; t0 = 0, t1 = 1 (mod m)
     *   while r1 != 0:
     *       q, newr = divmod(r0, r1)
     *       newt = (t0 - (q*t1 mod m)) mod m        (computed as t0 + m - p)
     *       (r0, r1) = (r1, newr) ; (t0, t1) = (t1, newt)
     */
    status = gauss_bignum_set_u32(&one, 1);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_copy(&r0, m);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_mod(&r1, a, m);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_set_u32(&t0, 0);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_mod(&t1, &one, m);
    if(status != GAUSS_OK) {
        goto done;
    }

    while(!gauss_bignum_is_zero(&r1)) {
        status = gauss_bignum_divmod(&q, &newr, &r0, &r1);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_mod(&qmod, &q, m);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_mul(&prod, &qmod, &t1);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_mod(&p, &prod, m);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_add(&tmp, &t0, m);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_sub(&tmp, &tmp, &p);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_mod(&newt, &tmp, m);
        if(status != GAUSS_OK) {
            goto done;
        }

        gauss_bignum_swap(&r0, &r1);
        gauss_bignum_swap(&r1, &newr);

        gauss_bignum_swap(&t0, &t1);
        gauss_bignum_swap(&t1, &newt);
    }

    if(gauss_bignum_cmp(&r0, &one) != 0) {
        gauss_log_error("inverse does not exist (gcd != 1)");
        status = GAUSS_ERR_RANGE;
        goto done;
    }

    gauss_bignum_swap(r, &t0);
    status = GAUSS_OK;

done:
    gauss_bignum_free(&one);
    gauss_bignum_free(&r0);
    gauss_bignum_free(&r1);
    gauss_bignum_free(&t0);
    gauss_bignum_free(&t1);
    gauss_bignum_free(&q);
    gauss_bignum_free(&newr);
    gauss_bignum_free(&qmod);
    gauss_bignum_free(&prod);
    gauss_bignum_free(&p);
    gauss_bignum_free(&newt);
    gauss_bignum_free(&tmp);

    return status;
}

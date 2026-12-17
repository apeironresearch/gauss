#include "util/bits.h"
#include "core/log.h"

/*
 * All byte-wise logical ops share the same shape: validate the pointers, then walk the
 * buffers once. They tolerate dst aliasing a or b because each output byte depends only
 * on the same index of the inputs.
 */

gauss_status_t gauss_xor_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len) {
    size_t i = 0;

    if(!dst || !a || !b) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < len ; i++) {
        dst[i] = (uint8_t)(a[i] ^ b[i]);
    }

    return GAUSS_OK;
}

gauss_status_t gauss_and_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len) {
    size_t i = 0;

    if(!dst || !a || !b) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < len ; i++) {
        dst[i] = (uint8_t)(a[i] & b[i]);
    }

    return GAUSS_OK;
}

gauss_status_t gauss_or_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len) {
    size_t i = 0;

    if(!dst || !a || !b) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < len ; i++) {
        dst[i] = (uint8_t)(a[i] | b[i]);
    }

    return GAUSS_OK;
}

gauss_status_t gauss_not_bytes(uint8_t *dst, const uint8_t *a, size_t len) {
    size_t i = 0;

    if(!dst || !a) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < len ; i++) {
        dst[i] = (uint8_t)(~a[i]);
    }

    return GAUSS_OK;
}

gauss_status_t gauss_nand_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len) {
    size_t i = 0;

    if(!dst || !a || !b) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < len ; i++) {
        dst[i] = (uint8_t)(~(a[i] & b[i]));
    }

    return GAUSS_OK;
}

gauss_status_t gauss_nor_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len) {
    size_t i = 0;

    if(!dst || !a || !b) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < len ; i++) {
        dst[i] = (uint8_t)(~(a[i] | b[i]));
    }

    return GAUSS_OK;
}

gauss_status_t gauss_xnor_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len) {
    size_t i = 0;

    if(!dst || !a || !b) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < len ; i++) {
        dst[i] = (uint8_t)(~(a[i] ^ b[i]));
    }

    return GAUSS_OK;
}

uint32_t gauss_rotl32(uint32_t value, unsigned int count) {
    count &= 31u;

    return (uint32_t)((value << count) | (value >> ((32u - count) & 31u)));
}

uint32_t gauss_rotr32(uint32_t value, unsigned int count) {
    count &= 31u;

    return (uint32_t)((value >> count) | (value << ((32u - count) & 31u)));
}

uint64_t gauss_rotl64(uint64_t value, unsigned int count) {
    count &= 63u;

    return (uint64_t)((value << count) | (value >> ((64u - count) & 63u)));
}

uint64_t gauss_rotr64(uint64_t value, unsigned int count) {
    count &= 63u;

    return (uint64_t)((value >> count) | (value << ((64u - count) & 63u)));
}

uint32_t gauss_load_be32(const uint8_t *src) {
    if(!src) {
        gauss_log_error("invalid source pointer");
        return 0u;
    }

    return ((uint32_t)src[0] << 24) |
           ((uint32_t)src[1] << 16) |
           ((uint32_t)src[2] << 8) |
           ((uint32_t)src[3]);
}

uint32_t gauss_load_le32(const uint8_t *src) {
    if(!src) {
        gauss_log_error("invalid source pointer");
        return 0u;
    }

    return ((uint32_t)src[0]) |
           ((uint32_t)src[1] << 8) |
           ((uint32_t)src[2] << 16) |
           ((uint32_t)src[3] << 24);
}

uint64_t gauss_load_be64(const uint8_t *src) {
    if(!src) {
        gauss_log_error("invalid source pointer");
        return 0u;
    }

    return ((uint64_t)src[0] << 56) |
           ((uint64_t)src[1] << 48) |
           ((uint64_t)src[2] << 40) |
           ((uint64_t)src[3] << 32) |
           ((uint64_t)src[4] << 24) |
           ((uint64_t)src[5] << 16) |
           ((uint64_t)src[6] << 8) |
           ((uint64_t)src[7]);
}

uint64_t gauss_load_le64(const uint8_t *src) {
    if(!src) {
        gauss_log_error("invalid source pointer");
        return 0u;
    }

    return ((uint64_t)src[0]) |
           ((uint64_t)src[1] << 8) |
           ((uint64_t)src[2] << 16) |
           ((uint64_t)src[3] << 24) |
           ((uint64_t)src[4] << 32) |
           ((uint64_t)src[5] << 40) |
           ((uint64_t)src[6] << 48) |
           ((uint64_t)src[7] << 56);
}

void gauss_store_be32(uint8_t *dst, uint32_t value) {
    if(!dst) {
        gauss_log_error("invalid destination pointer");
        return;
    }

    dst[0] = (uint8_t)((value >> 24) & 0xffu);
    dst[1] = (uint8_t)((value >> 16) & 0xffu);
    dst[2] = (uint8_t)((value >> 8) & 0xffu);
    dst[3] = (uint8_t)(value & 0xffu);

    return;
}

void gauss_store_le32(uint8_t *dst, uint32_t value) {
    if(!dst) {
        gauss_log_error("invalid destination pointer");
        return;
    }

    dst[0] = (uint8_t)(value & 0xffu);
    dst[1] = (uint8_t)((value >> 8) & 0xffu);
    dst[2] = (uint8_t)((value >> 16) & 0xffu);
    dst[3] = (uint8_t)((value >> 24) & 0xffu);

    return;
}

void gauss_store_be64(uint8_t *dst, uint64_t value) {
    if(!dst) {
        gauss_log_error("invalid destination pointer");
        return;
    }

    dst[0] = (uint8_t)((value >> 56) & 0xffu);
    dst[1] = (uint8_t)((value >> 48) & 0xffu);
    dst[2] = (uint8_t)((value >> 40) & 0xffu);
    dst[3] = (uint8_t)((value >> 32) & 0xffu);
    dst[4] = (uint8_t)((value >> 24) & 0xffu);
    dst[5] = (uint8_t)((value >> 16) & 0xffu);
    dst[6] = (uint8_t)((value >> 8) & 0xffu);
    dst[7] = (uint8_t)(value & 0xffu);

    return;
}

void gauss_store_le64(uint8_t *dst, uint64_t value) {
    if(!dst) {
        gauss_log_error("invalid destination pointer");
        return;
    }

    dst[0] = (uint8_t)(value & 0xffu);
    dst[1] = (uint8_t)((value >> 8) & 0xffu);
    dst[2] = (uint8_t)((value >> 16) & 0xffu);
    dst[3] = (uint8_t)((value >> 24) & 0xffu);
    dst[4] = (uint8_t)((value >> 32) & 0xffu);
    dst[5] = (uint8_t)((value >> 40) & 0xffu);
    dst[6] = (uint8_t)((value >> 48) & 0xffu);
    dst[7] = (uint8_t)((value >> 56) & 0xffu);

    return;
}

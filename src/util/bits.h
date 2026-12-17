#ifndef GAUSS_UTIL_BITS_H
#define GAUSS_UTIL_BITS_H

#include "core/types.h"

/*
 * Low-level bit and word helpers shared by ciphers, hashes and encoders.
 *
 * Two families live here:
 *
 *   1. Byte-wise logical operations over equal-length buffers (XOR, AND, OR, NOT,
 *      NAND, NOR, XNOR) — the building blocks of stream combiners, masking and the
 *      "Other / logic ops" toolkit category.
 *
 *   2. Word primitives — rotations and fixed-endianness load/store — needed by almost
 *      every block cipher and hash (SHA, AES, etc.), where byte order must be explicit
 *      and never left to the host's native endianness.
 *
 * The logical ops support `dst == a` and `dst == b` (in-place operation).
 */

/* dst[i] = a[i] ^ b[i] */
gauss_status_t gauss_xor_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len);

/* dst[i] = a[i] & b[i] */
gauss_status_t gauss_and_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len);

/* dst[i] = a[i] | b[i] */
gauss_status_t gauss_or_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len);

/* dst[i] = ~a[i] */
gauss_status_t gauss_not_bytes(uint8_t *dst, const uint8_t *a, size_t len);

/* dst[i] = ~(a[i] & b[i]) */
gauss_status_t gauss_nand_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len);

/* dst[i] = ~(a[i] | b[i]) */
gauss_status_t gauss_nor_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len);

/* dst[i] = ~(a[i] ^ b[i]) */
gauss_status_t gauss_xnor_bytes(uint8_t *dst, const uint8_t *a, const uint8_t *b, size_t len);

/* Rotate a 32/64-bit word left/right by `count` bits (count is taken modulo the width). */
uint32_t gauss_rotl32(uint32_t value, unsigned int count);
uint32_t gauss_rotr32(uint32_t value, unsigned int count);
uint64_t gauss_rotl64(uint64_t value, unsigned int count);
uint64_t gauss_rotr64(uint64_t value, unsigned int count);

/* Read a 32/64-bit word from 4/8 bytes in the named byte order. `src` must be valid. */
uint32_t gauss_load_be32(const uint8_t *src);
uint32_t gauss_load_le32(const uint8_t *src);
uint64_t gauss_load_be64(const uint8_t *src);
uint64_t gauss_load_le64(const uint8_t *src);

/* Write a 32/64-bit word into 4/8 bytes in the named byte order. `dst` must be valid. */
void gauss_store_be32(uint8_t *dst, uint32_t value);
void gauss_store_le32(uint8_t *dst, uint32_t value);
void gauss_store_be64(uint8_t *dst, uint64_t value);
void gauss_store_le64(uint8_t *dst, uint64_t value);

#endif /* GAUSS_UTIL_BITS_H */

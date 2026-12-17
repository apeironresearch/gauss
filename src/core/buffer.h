#ifndef GAUSS_CORE_BUFFER_H
#define GAUSS_CORE_BUFFER_H

#include "core/types.h"

/*
 * gauss_buffer_t — a growable, length-tracked byte buffer.
 *
 * This is the common currency passed between layers: encoders, ciphers, hashes and
 * (later) cryptanalysis stages all take and return bytes, and raw `uint8_t *` + length
 * pairs are error-prone to thread through an abstraction stack. The buffer keeps the
 * owned allocation (`data`), the number of valid bytes (`len`) and the allocated
 * capacity (`cap`) together.
 *
 *   data == NULL && cap == 0   -> empty / uninitialized (safe to free)
 *   len <= cap                 -> always holds
 *
 * Ownership: a buffer owns `data`. gauss_buffer_free releases it and resets the struct
 * so the same buffer can be reused or safely freed again.
 */
typedef struct {
    uint8_t *data;
    size_t   len;
    size_t   cap;
} gauss_buffer_t;

/*
 * Put a buffer into the well-defined empty state (all zero / NULL). Use this on a
 * freshly declared buffer before any other buffer call. Safe on NULL (no-op).
 */
void gauss_buffer_init(gauss_buffer_t *buf);

/*
 * Allocate `cap` zeroed bytes into `buf`. `buf` must already be empty/initialized;
 * any existing allocation is NOT freed here (that would mask leaks) — call
 * gauss_buffer_free first if reusing. `cap` must be non-zero.
 */
gauss_status_t gauss_buffer_alloc(gauss_buffer_t *buf, size_t cap);

/*
 * Copy `len` bytes from `src` into a freshly allocated buffer. `src` may be NULL only
 * if `len` is 0.
 */
gauss_status_t gauss_buffer_from_bytes(gauss_buffer_t *buf, const uint8_t *src, size_t len);

/*
 * Append `len` bytes from `src` to `buf`, growing the allocation if required. The
 * buffer's capacity grows geometrically to keep repeated appends cheap.
 */
gauss_status_t gauss_buffer_append(gauss_buffer_t *buf, const uint8_t *src, size_t len);

/*
 * Release the buffer's memory and reset it to the empty state. Safe on NULL and safe
 * to call more than once (idempotent).
 */
void gauss_buffer_free(gauss_buffer_t *buf);

/*
 * Hand ownership of the underlying allocation to the caller: returns the malloc'd
 * pointer (freeable with plain free()), writes its length to *out_len if out_len is not
 * NULL, and resets the buffer to empty. Returns NULL if the buffer holds no allocation.
 */
uint8_t *gauss_buffer_detach(gauss_buffer_t *buf, size_t *out_len);

#endif /* GAUSS_CORE_BUFFER_H */

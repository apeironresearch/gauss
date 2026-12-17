#ifndef GAUSS_ENCODING_ENCODING_H
#define GAUSS_ENCODING_ENCODING_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * Shared finalizer for the one-shot "_alloc" convenience wrappers.
 *
 * Every codec offers two styles:
 *   - buffer style:  gauss_xxx_encode(in, len, ..., &buf)   — compose, reuse, zero-copy
 *   - one-shot style: ptr = gauss_xxx_encode_alloc(in, len, ..., &out_len); ...; free(ptr)
 *
 * This takes the (status, buffer) a buffer-style call produced and turns it into a
 * caller-owned heap pointer: on success it returns non-NULL (a 1-byte zero allocation
 * even when the output is empty, so NULL unambiguously means failure) and writes the
 * length to *out_len; on failure it frees the buffer and returns NULL with *out_len = 0.
 * The returned pointer is released with plain free().
 */
uint8_t *gauss_encoding_take(gauss_status_t status, gauss_buffer_t *buf, size_t *out_len);

#endif /* GAUSS_ENCODING_ENCODING_H */

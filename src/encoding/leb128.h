#ifndef GAUSS_ENCODING_LEB128_H
#define GAUSS_ENCODING_LEB128_H

#include "core/types.h"
#include "core/buffer.h"

#include <stdint.h>

/*
 * Variable-length integer encodings.
 *
 *   LEB128 (little-endian base 128): 7 bits per byte, low group first, continuation bit
 *   (0x80) set on every byte but the last. Unsigned and signed (two's-complement, sign-
 *   extended) forms. Used by DWARF, WebAssembly, protobuf varints (unsigned).
 *
 *   VLQ (variable-length quantity): 7 bits per byte, HIGH group first (big-endian),
 *   continuation bit on every byte but the last. Used by MIDI and Standard MIDI Files.
 *
 * Encoders append to `out`. Decoders read from `in`/`in_len`, write the value, and report
 * how many bytes were consumed; they fail with GAUSS_ERR_BAD_ARG on truncated input and
 * GAUSS_ERR_OVERFLOW if the encoding does not fit in 64 bits.
 */
gauss_status_t gauss_leb128_encode_u64(uint64_t value, gauss_buffer_t *out);
gauss_status_t gauss_leb128_decode_u64(const uint8_t *in, size_t in_len, uint64_t *value, size_t *consumed);

gauss_status_t gauss_leb128_encode_i64(int64_t value, gauss_buffer_t *out);
gauss_status_t gauss_leb128_decode_i64(const uint8_t *in, size_t in_len, int64_t *value, size_t *consumed);

gauss_status_t gauss_vlq_encode_u64(uint64_t value, gauss_buffer_t *out);
gauss_status_t gauss_vlq_decode_u64(const uint8_t *in, size_t in_len, uint64_t *value, size_t *consumed);

#endif /* GAUSS_ENCODING_LEB128_H */

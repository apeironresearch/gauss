#ifndef GAUSS_ENCODING_BASE85_H
#define GAUSS_ENCODING_BASE85_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * Base85 in the Ascii85 (btoa) variant.
 *
 *   Each group of 4 bytes becomes a 32-bit big-endian number, written as 5 characters in
 *   the range '!'..'u' (values 0..84). A full all-zero group is written as the single
 *   character 'z'. A trailing partial group of 1..3 bytes is zero-padded to 4 bytes,
 *   encoded, and emitted as (bytes + 1) characters.
 *
 * Encoding here does NOT add the Adobe <~ ~> framing; decoding tolerates it if present,
 * ignores ASCII whitespace, and accepts the 'z' zero shorthand. A 5-character group that
 * would exceed 0xFFFFFFFF is rejected as invalid Ascii85.
 */

/*
 * Encode `in_len` bytes into `out` as a NUL-terminated Ascii85 string (out->len excludes
 * the terminator). `out` must be empty/initialized.
 */
gauss_status_t gauss_base85_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out);

/*
 * Decode NUL-terminated Ascii85 `text` into raw bytes in `out` (no trailing NUL). `out`
 * must be empty/initialized.
 */
gauss_status_t gauss_base85_decode(const char *text, gauss_buffer_t *out);

/* One-shot convenience forms (see base64.h). Returned pointer freed with free(). */
char *gauss_base85_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len);
uint8_t *gauss_base85_decode_alloc(const char *text, size_t *out_len);

#endif /* GAUSS_ENCODING_BASE85_H */

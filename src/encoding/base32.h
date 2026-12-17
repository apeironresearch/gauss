#ifndef GAUSS_ENCODING_BASE32_H
#define GAUSS_ENCODING_BASE32_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * Base32 as specified in RFC 4648 §6.
 *
 *   alphabet:  A-Z 2-7     (padding char '=')
 *
 * Encoding emits '=' padding to an 8-character boundary when `pad` is set. Decoding is
 * tolerant: it accepts upper or lower case, ignores ASCII whitespace, and treats '=' as
 * the end of data.
 */

/*
 * Encode `in_len` bytes into `out` as a NUL-terminated base32 string (out->len excludes
 * the terminator). `out` must be empty/initialized.
 */
gauss_status_t gauss_base32_encode(const uint8_t *in, size_t in_len, int pad, gauss_buffer_t *out);

/*
 * Decode NUL-terminated base32 `text` into raw bytes in `out` (no trailing NUL). `out`
 * must be empty/initialized.
 */
gauss_status_t gauss_base32_decode(const char *text, gauss_buffer_t *out);

/* One-shot convenience forms (see base64.h). Returned pointer freed with free(). */
char *gauss_base32_encode_alloc(const uint8_t *in, size_t in_len, int pad, size_t *out_len);
uint8_t *gauss_base32_decode_alloc(const char *text, size_t *out_len);

#endif /* GAUSS_ENCODING_BASE32_H */

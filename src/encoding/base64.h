#ifndef GAUSS_ENCODING_BASE64_H
#define GAUSS_ENCODING_BASE64_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * Base64 as specified in RFC 4648.
 *
 *   §4 standard alphabet:  A-Z a-z 0-9 + /
 *   §5 URL-safe alphabet:  A-Z a-z 0-9 - _
 *
 * Encoding chooses the alphabet via `url_safe` and whether to emit '=' padding via
 * `pad`. Decoding is tolerant: it accepts either alphabet, ignores ASCII whitespace, and
 * treats '=' as the end of data, so padded and unpadded inputs both decode.
 */

/*
 * Encode `in_len` bytes into `out` as a NUL-terminated base64 string (out->len excludes
 * the terminator). `out` must be empty/initialized.
 */
gauss_status_t gauss_base64_encode(const uint8_t *in, size_t in_len, int url_safe, int pad,
                                   gauss_buffer_t *out);

/*
 * Decode NUL-terminated base64 `text` into raw bytes in `out` (no trailing NUL). `out`
 * must be empty/initialized.
 */
gauss_status_t gauss_base64_decode(const char *text, gauss_buffer_t *out);

/*
 * One-shot convenience forms. The returned pointer is heap-allocated and freed with
 * free(); *out_len receives the length (excluding the encoder's trailing NUL). Return
 * NULL on failure.
 *
 *   char *s = gauss_base64_encode_alloc(data, n, 0, 1, &slen);  ...  free(s);
 *   uint8_t *d = gauss_base64_decode_alloc(s, &dlen);           ...  free(d);
 */
char *gauss_base64_encode_alloc(const uint8_t *in, size_t in_len, int url_safe, int pad, size_t *out_len);
uint8_t *gauss_base64_decode_alloc(const char *text, size_t *out_len);

#endif /* GAUSS_ENCODING_BASE64_H */

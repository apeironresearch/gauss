#ifndef GAUSS_ENCODING_BASE91_H
#define GAUSS_ENCODING_BASE91_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * basE91 (Joachim Henke's variant), which packs binary into a 91-character alphabet and
 * is more space-efficient than base64. It works on a bit accumulator, emitting 13 or 14
 * bits per two output characters depending on the value. The alphabet deliberately omits
 * '-', '\', '\'' and space so the output is safe in many textual contexts.
 *
 * Alphabet:
 *   A-Z a-z 0-9 !#$%&()*+,./:;<=>?@[]^_`{|}~"
 */

/*
 * Encode `in_len` bytes into `out` as a NUL-terminated basE91 string (out->len excludes
 * the terminator). `out` must be empty/initialized.
 */
gauss_status_t gauss_base91_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out);

/*
 * Decode NUL-terminated basE91 `text` into raw bytes in `out` (no trailing NUL). ASCII
 * whitespace is ignored. `out` must be empty/initialized.
 */
gauss_status_t gauss_base91_decode(const char *text, gauss_buffer_t *out);

/* One-shot convenience forms (see base64.h). Returned pointer freed with free(). */
char *gauss_base91_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len);
uint8_t *gauss_base91_decode_alloc(const char *text, size_t *out_len);

#endif /* GAUSS_ENCODING_BASE91_H */

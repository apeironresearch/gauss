#ifndef GAUSS_ENCODING_URL_H
#define GAUSS_ENCODING_URL_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * URL percent-encoding (RFC 3986).
 *
 * The unreserved set  A-Z a-z 0-9 - _ . ~  is emitted literally; every other byte is
 * written as %XX with uppercase hex. The `form` flag selects
 * application/x-www-form-urlencoded behaviour, where a space becomes '+' (and on decode
 * '+' becomes a space); with form = 0 a space is %20 and '+' is literal.
 */

/*
 * Encode `in_len` bytes into `out` as a NUL-terminated percent-encoded string (out->len
 * excludes the terminator). `out` must be empty/initialized.
 */
gauss_status_t gauss_url_encode(const uint8_t *in, size_t in_len, int form, gauss_buffer_t *out);

/*
 * Decode NUL-terminated percent-encoded `text` into raw bytes in `out` (no trailing
 * NUL). A malformed %-escape is rejected. `out` must be empty/initialized.
 */
gauss_status_t gauss_url_decode(const char *text, int form, gauss_buffer_t *out);

/* One-shot convenience forms (see base64.h). Returned pointer freed with free(). */
char *gauss_url_encode_alloc(const uint8_t *in, size_t in_len, int form, size_t *out_len);
uint8_t *gauss_url_decode_alloc(const char *text, int form, size_t *out_len);

#endif /* GAUSS_ENCODING_URL_H */

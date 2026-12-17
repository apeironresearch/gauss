#ifndef GAUSS_ENCODING_BASE58_H
#define GAUSS_ENCODING_BASE58_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * Base58 using the Bitcoin alphabet:
 *
 *   123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz
 *
 * (no 0, O, I or l, to avoid visual ambiguity). Unlike the bit-grouping base16/32/64,
 * base58 is a big-integer base conversion: the input is treated as one big-endian
 * number and repeatedly divided by 58. Leading zero bytes map to leading '1' characters.
 *
 * This is the encoding used for Bitcoin addresses, WIF keys and many other identifiers,
 * so it shows up constantly in real-world analysis.
 */

/*
 * Encode `in_len` bytes into `out` as a NUL-terminated base58 string (out->len excludes
 * the terminator). `out` must be empty/initialized.
 */
gauss_status_t gauss_base58_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out);

/*
 * Decode NUL-terminated base58 `text` into raw bytes in `out` (no trailing NUL). ASCII
 * whitespace is ignored. `out` must be empty/initialized.
 */
gauss_status_t gauss_base58_decode(const char *text, gauss_buffer_t *out);

/* One-shot convenience forms (see base64.h). Returned pointer freed with free(). */
char *gauss_base58_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len);
uint8_t *gauss_base58_decode_alloc(const char *text, size_t *out_len);

#endif /* GAUSS_ENCODING_BASE58_H */

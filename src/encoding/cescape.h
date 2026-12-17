#ifndef GAUSS_ENCODING_CESCAPE_H
#define GAUSS_ENCODING_CESCAPE_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * C-string escaping, the companion to baserepr's \xNN handling.
 *
 * Encoding produces a printable C-string literal body (no surrounding quotes): the common
 * controls become \n \r \t, backslash and double-quote are escaped, other printable ASCII
 * passes through, and every remaining byte becomes a 3-digit octal escape \ooo (octal,
 * not \x, so a following hex digit can never be mis-parsed — the transform round-trips
 * exactly).
 *
 * Decoding accepts the full C repertoire: \a \b \t \n \v \f \r \\ \" \' \?, 1-3 digit
 * octal \ooo, and \xHH (one or more hex digits, as in C). An unknown escape is rejected.
 */
gauss_status_t gauss_cescape_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out);
gauss_status_t gauss_cescape_decode(const char *text, gauss_buffer_t *out);

char *gauss_cescape_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len);
uint8_t *gauss_cescape_decode_alloc(const char *text, size_t *out_len);

#endif /* GAUSS_ENCODING_CESCAPE_H */

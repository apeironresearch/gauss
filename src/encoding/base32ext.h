#ifndef GAUSS_ENCODING_BASE32EXT_H
#define GAUSS_ENCODING_BASE32EXT_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * Base32 variants beyond RFC 4648 §6 (which lives in base32.{h,c}):
 *
 *   base32hex (RFC 4648 §7): alphabet 0-9 A-V, '=' padding. Same bit-packing as base32,
 *   but the "extended hex" alphabet sorts in the same order as the raw data.
 *
 *   Crockford base32: alphabet 0-9 A-Z excluding I, L, O, U. Decoding is case-insensitive,
 *   maps I/i/L/l -> 1 and O/o -> 0, and ignores '-' group separators. No padding.
 *
 * Encoding emits upper case. Decoding ignores ASCII whitespace; base32hex decoding stops
 * at '=' padding.
 */
gauss_status_t gauss_base32hex_encode(const uint8_t *in, size_t in_len, int pad, gauss_buffer_t *out);
gauss_status_t gauss_base32hex_decode(const char *text, gauss_buffer_t *out);
char *gauss_base32hex_encode_alloc(const uint8_t *in, size_t in_len, int pad, size_t *out_len);
uint8_t *gauss_base32hex_decode_alloc(const char *text, size_t *out_len);

gauss_status_t gauss_crockford_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out);
gauss_status_t gauss_crockford_decode(const char *text, gauss_buffer_t *out);
char *gauss_crockford_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len);
uint8_t *gauss_crockford_decode_alloc(const char *text, size_t *out_len);

#endif /* GAUSS_ENCODING_BASE32EXT_H */

#ifndef GAUSS_ENCODING_BASE45_H
#define GAUSS_ENCODING_BASE45_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * Base45 as specified in RFC 9285.
 *
 *   alphabet (45 chars): 0-9 A-Z space $ % * + - . / :
 *
 * Each pair of bytes becomes a number 0..65535 written as three base45 characters
 * (least-significant first); a final odd byte becomes two characters. Decoding reverses
 * this and rejects malformed groups (a lone trailing character, or a value out of range).
 * Base45 is case-sensitive (uppercase) and does not skip whitespace.
 */
gauss_status_t gauss_base45_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out);
gauss_status_t gauss_base45_decode(const char *text, gauss_buffer_t *out);

char *gauss_base45_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len);
uint8_t *gauss_base45_decode_alloc(const char *text, size_t *out_len);

#endif /* GAUSS_ENCODING_BASE45_H */

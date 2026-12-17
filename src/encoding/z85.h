#ifndef GAUSS_ENCODING_Z85_H
#define GAUSS_ENCODING_Z85_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * Z85 (ZeroMQ base-85, RFC 32/Z85): a base85 variant with a shell- and string-safe
 * alphabet. Each 4-byte group is read as a 32-bit big-endian integer and written as five
 * characters (most significant first). The input length MUST be a multiple of 4 and the
 * encoded length a multiple of 5 (Z85 has no partial-group padding); other lengths are
 * rejected. This differs from Ascii85: a distinct alphabet, no 'z' zero shorthand, and
 * no Adobe framing.
 */
gauss_status_t gauss_z85_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out);
gauss_status_t gauss_z85_decode(const char *text, gauss_buffer_t *out);

char *gauss_z85_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len);
uint8_t *gauss_z85_decode_alloc(const char *text, size_t *out_len);

#endif /* GAUSS_ENCODING_Z85_H */

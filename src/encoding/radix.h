#ifndef GAUSS_ENCODING_RADIX_H
#define GAUSS_ENCODING_RADIX_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * General radix-N big-integer base conversion over an arbitrary alphabet, for any base
 * 2..64 (base = strlen(alphabet)). This is the "any base" generalization of base58: the
 * input bytes are treated as one big-endian integer and re-expressed in the target base,
 * and leading zero bytes map to leading `alphabet[0]` characters so the transform is a
 * faithful round trip.
 *
 * The alphabet must have 2..64 distinct characters. Decoding ignores ASCII whitespace and
 * rejects any character not in the alphabet.
 */
gauss_status_t gauss_radix_encode(const uint8_t *in, size_t in_len, const char *alphabet, gauss_buffer_t *out);
gauss_status_t gauss_radix_decode(const char *text, const char *alphabet, gauss_buffer_t *out);
char *gauss_radix_encode_alloc(const uint8_t *in, size_t in_len, const char *alphabet, size_t *out_len);
uint8_t *gauss_radix_decode_alloc(const char *text, const char *alphabet, size_t *out_len);

/* Preset alphabets for the common alphanumeric bases. */
extern const char GAUSS_RADIX_BASE36[];   /* 0-9 A-Z           (base 36, uppercase) */
extern const char GAUSS_RADIX_BASE62[];   /* 0-9 A-Z a-z       (base 62) */

/* Convenience wrappers over the presets. */
gauss_status_t gauss_base36_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out);
gauss_status_t gauss_base36_decode(const char *text, gauss_buffer_t *out);
gauss_status_t gauss_base62_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out);
gauss_status_t gauss_base62_decode(const char *text, gauss_buffer_t *out);

char *gauss_base36_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len);
uint8_t *gauss_base36_decode_alloc(const char *text, size_t *out_len);
char *gauss_base62_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len);
uint8_t *gauss_base62_decode_alloc(const char *text, size_t *out_len);

#endif /* GAUSS_ENCODING_RADIX_H */

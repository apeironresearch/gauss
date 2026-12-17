#ifndef GAUSS_ENCODING_BASEREPR_H
#define GAUSS_ENCODING_BASEREPR_H

#include "core/types.h"
#include "core/buffer.h"

/*
 * baserepr — flexible per-byte radix representation.
 *
 * Renders a byte stream as text where each byte is a token in radix 2, 8, 10 or 16,
 * and parses that text back, tolerating the many surface forms the same data appears in
 * out in the wild. All of these decode to the two bytes { 0x01, 0x44 } at radix 16:
 *
 *     0144            01 44           01:44           01,44
 *     0x0144          \x01\x44        0x01 0x44       1-44
 *
 * The distinction between, say, `0x0144` (one leading prefix) and `\x01\x44` (a prefix
 * per byte) is a *formatting* choice on encode; on decode both are accepted.
 *
 * Round-trip note: decoding of a run with NO separators assumes each byte occupies the
 * radix's natural width (hex 2, binary 8, octal 3, decimal 3 digits). So for a lossless
 * round-trip, either pad to the natural width (pad_bytes = 1) OR use a separator. For
 * octal/decimal an unpadded, unseparated run is rejected as ambiguous rather than
 * guessed at.
 */

typedef enum {
    GAUSS_RADIX_BIN = 2,
    GAUSS_RADIX_OCT = 8,
    GAUSS_RADIX_DEC = 10,
    GAUSS_RADIX_HEX = 16
} gauss_radix_t;

typedef enum {
    GAUSS_CASE_LOWER = 0,
    GAUSS_CASE_UPPER = 1
} gauss_case_t;

typedef enum {
    GAUSS_PREFIX_NONE = 0,   /* no prefix:            01 44        */
    GAUSS_PREFIX_ONCE,       /* one prefix at start:  0x0144       */
    GAUSS_PREFIX_EACH        /* a prefix per byte:    \x01\x44     */
} gauss_prefix_mode_t;

/*
 * Formatting options for encoding. For decoding only the radix matters — the decoder is
 * deliberately tolerant and infers the surface form.
 */
typedef struct {
    gauss_radix_t       radix;         /* which base                                    */
    gauss_case_t        letter_case;   /* case of hex letters a-f / A-F                  */
    gauss_prefix_mode_t prefix_mode;   /* none / once / per byte                         */
    const char         *prefix;        /* prefix text; NULL -> radix default (0x,0b,0o)  */
    const char         *separator;     /* between byte tokens; NULL or "" -> none        */
    int                 pad_bytes;     /* 1 -> pad each byte to natural width; 0 -> min  */
} gauss_baserepr_fmt_t;

/*
 * Encode `in_len` bytes into `out` as text per `fmt`. `out` must be an empty/initialized
 * buffer; on success it holds the (NUL-terminated) text, with out->len equal to the text
 * length excluding the terminator.
 */
gauss_status_t gauss_baserepr_encode(const uint8_t *in, size_t in_len,
                                     const gauss_baserepr_fmt_t *fmt, gauss_buffer_t *out);

/*
 * Decode NUL-terminated `text` at the given radix into raw bytes in `out` (no trailing
 * NUL on the decoded bytes). `out` must be empty/initialized.
 */
gauss_status_t gauss_baserepr_decode(const char *text, gauss_radix_t radix, gauss_buffer_t *out);

/*
 * Convenience wrappers for the most common case: canonical lowercase hex, two digits per
 * byte, no prefix, no separator ("666f6f" style). hex_decode accepts any form the general
 * decoder accepts.
 */
gauss_status_t gauss_hex_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out);
gauss_status_t gauss_hex_decode(const char *text, gauss_buffer_t *out);

/* One-shot convenience forms (see base64.h). Returned pointer freed with free(). */
char *gauss_baserepr_encode_alloc(const uint8_t *in, size_t in_len,
                                  const gauss_baserepr_fmt_t *fmt, size_t *out_len);
uint8_t *gauss_baserepr_decode_alloc(const char *text, gauss_radix_t radix, size_t *out_len);
char *gauss_hex_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len);
uint8_t *gauss_hex_decode_alloc(const char *text, size_t *out_len);

#endif /* GAUSS_ENCODING_BASEREPR_H */

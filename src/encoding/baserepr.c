#include "encoding/baserepr.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <string.h>

/*
 * Natural width, in digits, of one byte in each radix. A byte is 0..255, so:
 *   binary  -> 8 digits (11111111)
 *   octal   -> 3 digits (377)
 *   decimal -> 3 digits (255)
 *   hex     -> 2 digits (ff)
 * Returns 0 for an unknown radix, which callers treat as "invalid radix".
 */
static int gauss_natural_width(gauss_radix_t radix) {
    switch(radix) {
        case GAUSS_RADIX_BIN: {
            return 8;
        }
        case GAUSS_RADIX_OCT: {
            return 3;
        }
        case GAUSS_RADIX_DEC: {
            return 3;
        }
        case GAUSS_RADIX_HEX: {
            return 2;
        }
        default: {
            return 0;
        }
    }
}

static const char *gauss_radix_default_prefix(gauss_radix_t radix) {
    switch(radix) {
        case GAUSS_RADIX_BIN: {
            return "0b";
        }
        case GAUSS_RADIX_OCT: {
            return "0o";
        }
        case GAUSS_RADIX_HEX: {
            return "0x";
        }
        default: {
            return "";
        }
    }
}

static const char *gauss_digit_table(gauss_case_t letter_case) {
    if(letter_case == GAUSS_CASE_UPPER) {
        return "0123456789ABCDEF";
    }

    return "0123456789abcdef";
}

/*
 * Value of a single digit char in the given radix, or -1 if it is not a valid digit for
 * that radix. Accepts both letter cases for hex.
 */
static int gauss_digit_value(char ch, gauss_radix_t radix) {
    int value = -1;

    if(ch >= '0' && ch <= '9') {
        value = ch - '0';
    } else if(ch >= 'a' && ch <= 'f') {
        value = 10 + (ch - 'a');
    } else if(ch >= 'A' && ch <= 'F') {
        value = 10 + (ch - 'A');
    } else {
        return -1;
    }

    if(value >= (int)radix) {
        return -1;
    }

    return value;
}

/*
 * Render one byte into `out` (NUL-terminated) in `radix`. If `width` > 0 the token is
 * left-padded with '0' to that many digits; otherwise it is minimal (but at least "0").
 */
static gauss_status_t gauss_render_byte(uint8_t byte, gauss_radix_t radix, int width,
                                        gauss_case_t letter_case, char *out, size_t out_cap,
                                        size_t *out_len) {
    const char *table = NULL;
    char tmp[8];
    unsigned int value = 0;
    unsigned int base = 0;
    size_t ndigits = 0;
    size_t pad = 0;
    size_t total = 0;
    size_t j = 0;
    size_t k = 0;

    if(!out || !out_len) {
        gauss_log_error("invalid output pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    base = (unsigned int)radix;
    if(base < 2) {
        gauss_log_error("invalid radix %u", base);
        return GAUSS_ERR_BAD_ARG;
    }

    table = gauss_digit_table(letter_case);
    value = (unsigned int)byte;

    if(value == 0) {
        tmp[0] = '0';
        ndigits = 1;
    } else {
        while(value > 0) {
            tmp[ndigits] = table[value % base];
            ndigits = ndigits + 1;
            value = value / base;
        }
    }

    pad = 0;
    if(width > 0 && (size_t)width > ndigits) {
        pad = (size_t)width - ndigits;
    }

    total = pad + ndigits;
    if((total + 1) > out_cap) {
        gauss_log_error("token buffer too small");
        return GAUSS_ERR_OVERFLOW;
    }

    k = 0;
    for(j = 0 ; j < pad ; j++) {
        out[k] = '0';
        k = k + 1;
    }

    for(j = 0 ; j < ndigits ; j++) {
        out[k] = tmp[ndigits - 1 - j];
        k = k + 1;
    }

    out[k] = '\0';
    *out_len = k;

    return GAUSS_OK;
}

static gauss_status_t gauss_append_str(gauss_buffer_t *out, const char *str) {
    size_t len = 0;

    if(!out || !str) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    len = strlen(str);
    if(len == 0) {
        return GAUSS_OK;
    }

    return gauss_buffer_append(out, (const uint8_t *)str, len);
}

/*
 * NUL-terminate a text buffer built by appends: append a '\0' then drop it from the
 * counted length, so out->data is a valid C string and out->len is the text length.
 */
static gauss_status_t gauss_buffer_terminate_text(gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    const uint8_t nul = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    status = gauss_buffer_append(out, &nul, 1);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to terminate text buffer");
        return status;
    }

    out->len = out->len - 1;

    return GAUSS_OK;
}

gauss_status_t gauss_baserepr_encode(const uint8_t *in, size_t in_len,
                                     const gauss_baserepr_fmt_t *fmt, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    const char *prefix = NULL;
    const char *separator = NULL;
    char token[16];
    size_t token_len = 0;
    size_t i = 0;
    int width = 0;

    if(!out || !fmt) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!in && in_len > 0) {
        gauss_log_error("NULL input with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_natural_width(fmt->radix) == 0) {
        gauss_log_error("invalid radix %d", (int)fmt->radix);
        return GAUSS_ERR_BAD_ARG;
    }

    prefix = fmt->prefix ? fmt->prefix : gauss_radix_default_prefix(fmt->radix);
    separator = fmt->separator ? fmt->separator : "";
    width = fmt->pad_bytes ? gauss_natural_width(fmt->radix) : 0;

    if(fmt->prefix_mode == GAUSS_PREFIX_ONCE && in_len > 0) {
        status = gauss_append_str(out, prefix);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append leading prefix");
            return status;
        }
    }

    for(i = 0 ; i < in_len ; i++) {
        if(i > 0) {
            status = gauss_append_str(out, separator);
            if(status != GAUSS_OK) {
                gauss_log_error("failed to append separator");
                return status;
            }
        }

        if(fmt->prefix_mode == GAUSS_PREFIX_EACH) {
            status = gauss_append_str(out, prefix);
            if(status != GAUSS_OK) {
                gauss_log_error("failed to append per-byte prefix");
                return status;
            }
        }

        status = gauss_render_byte(in[i], fmt->radix, width, fmt->letter_case,
                                   token, sizeof(token), &token_len);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to render byte at index %zu", i);
            return status;
        }

        status = gauss_buffer_append(out, (const uint8_t *)token, token_len);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append token at index %zu", i);
            return status;
        }
    }

    status = gauss_buffer_terminate_text(out);
    if(status != GAUSS_OK) {
        return status;
    }

    return GAUSS_OK;
}

/*
 * Parse a run of `len` digit chars (all valid for `radix`) as a single byte value. Fails
 * if a digit is invalid or the value exceeds 255.
 */
static gauss_status_t gauss_parse_token(const char *tok, size_t len, gauss_radix_t radix,
                                        uint8_t *out_byte) {
    unsigned int value = 0;
    unsigned int base = 0;
    size_t i = 0;
    int digit = 0;

    if(!tok || !out_byte) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(len == 0) {
        gauss_log_error("empty token");
        return GAUSS_ERR_BAD_ARG;
    }

    base = (unsigned int)radix;

    for(i = 0 ; i < len ; i++) {
        digit = gauss_digit_value(tok[i], radix);
        if(digit < 0) {
            gauss_log_error("invalid digit '%c' for radix %u", tok[i], base);
            return GAUSS_ERR_BAD_ARG;
        }

        value = value * base + (unsigned int)digit;
        if(value > 255u) {
            gauss_log_error("token value exceeds one byte");
            return GAUSS_ERR_RANGE;
        }
    }

    *out_byte = (uint8_t)value;

    return GAUSS_OK;
}

/*
 * Convert one accumulated digit token into one or more bytes appended to `out`.
 *
 *   len <= width            -> a single byte value
 *   len  > width, len%width == 0 -> a concatenated run, width digits per byte
 *   len  > width, len%width != 0 -> hex/binary: the short leading chunk is treated as a
 *                                   left-padded byte; octal/decimal: rejected (ambiguous)
 */
static gauss_status_t gauss_flush_token(const char *tok, size_t len, gauss_radix_t radix,
                                        gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t width = 0;
    size_t rem = 0;
    size_t off = 0;
    size_t chunk = 0;
    uint8_t byte = 0;
    int width_i = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    /* An empty token is a no-op: it happens whenever a separator or prefix sits at the
       start of the input or next to another boundary. `tok` may legitimately be NULL
       here (an empty buffer never allocated), so check emptiness before dereferencing. */
    if(len == 0) {
        return GAUSS_OK;
    }

    if(!tok) {
        gauss_log_error("invalid token pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    width_i = gauss_natural_width(radix);
    if(width_i == 0) {
        gauss_log_error("invalid radix %d", (int)radix);
        return GAUSS_ERR_BAD_ARG;
    }

    width = (size_t)width_i;

    if(len <= width) {
        status = gauss_parse_token(tok, len, radix, &byte);
        if(status != GAUSS_OK) {
            return status;
        }

        return gauss_buffer_append(out, &byte, 1);
    }

    rem = len % width;

    if(rem != 0) {
        if(radix == GAUSS_RADIX_OCT || radix == GAUSS_RADIX_DEC) {
            gauss_log_error("ambiguous unseparated run of length %zu for radix %d", len, (int)radix);
            return GAUSS_ERR_BAD_ARG;
        }

        status = gauss_parse_token(tok, rem, radix, &byte);
        if(status != GAUSS_OK) {
            return status;
        }

        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            return status;
        }

        off = rem;
    }

    for(chunk = off ; chunk < len ; chunk = chunk + width) {
        status = gauss_parse_token(tok + chunk, width, radix, &byte);
        if(status != GAUSS_OK) {
            return status;
        }

        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            return status;
        }
    }

    return GAUSS_OK;
}

static int gauss_is_separator(char ch) {
    if(ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f') {
        return 1;
    }

    if(ch == ':' || ch == ',' || ch == '-' || ch == '_' || ch == '|') {
        return 1;
    }

    return 0;
}

/*
 * Length of a recognized radix prefix at the start of `s`, or 0 if none. Prefixes are
 * radix-specific so that, e.g., "0b" is a prefix only for binary and stays as data for
 * hex (where 'b' is a valid digit).
 */
static size_t gauss_match_prefix(const char *s, size_t remaining, gauss_radix_t radix) {
    if(remaining < 2) {
        return 0;
    }

    switch(radix) {
        case GAUSS_RADIX_HEX: {
            if(s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
                return 2;
            }
            if(s[0] == '\\' && (s[1] == 'x' || s[1] == 'X')) {
                return 2;
            }
            return 0;
        }
        case GAUSS_RADIX_BIN: {
            if(s[0] == '0' && (s[1] == 'b' || s[1] == 'B')) {
                return 2;
            }
            return 0;
        }
        case GAUSS_RADIX_OCT: {
            if(s[0] == '0' && (s[1] == 'o' || s[1] == 'O')) {
                return 2;
            }
            return 0;
        }
        default: {
            return 0;
        }
    }
}

gauss_status_t gauss_baserepr_decode(const char *text, gauss_radix_t radix, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    gauss_buffer_t token;
    size_t text_len = 0;
    size_t i = 0;
    size_t pfx = 0;
    int digit = 0;
    char ch = 0;

    if(!text || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_natural_width(radix) == 0) {
        gauss_log_error("invalid radix %d", (int)radix);
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_buffer_init(&token);
    text_len = strlen(text);

    while(i < text_len) {
        pfx = gauss_match_prefix(text + i, text_len - i, radix);
        if(pfx > 0) {
            status = gauss_flush_token((const char *)token.data, token.len, radix, out);
            if(status != GAUSS_OK) {
                gauss_buffer_free(&token);
                return status;
            }

            token.len = 0;
            i = i + pfx;
            continue;
        }

        ch = text[i];

        if(gauss_is_separator(ch)) {
            status = gauss_flush_token((const char *)token.data, token.len, radix, out);
            if(status != GAUSS_OK) {
                gauss_buffer_free(&token);
                return status;
            }

            token.len = 0;
            i = i + 1;
            continue;
        }

        digit = gauss_digit_value(ch, radix);
        if(digit < 0) {
            gauss_log_error("invalid character '%c' for radix %d", ch, (int)radix);
            gauss_buffer_free(&token);
            return GAUSS_ERR_BAD_ARG;
        }

        status = gauss_buffer_append(&token, (const uint8_t *)&ch, 1);
        if(status != GAUSS_OK) {
            gauss_buffer_free(&token);
            return status;
        }

        i = i + 1;
    }

    status = gauss_flush_token((const char *)token.data, token.len, radix, out);
    if(status != GAUSS_OK) {
        gauss_buffer_free(&token);
        return status;
    }

    gauss_buffer_free(&token);

    return GAUSS_OK;
}

gauss_status_t gauss_hex_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out) {
    gauss_baserepr_fmt_t fmt;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    fmt.radix = GAUSS_RADIX_HEX;
    fmt.letter_case = GAUSS_CASE_LOWER;
    fmt.prefix_mode = GAUSS_PREFIX_NONE;
    fmt.prefix = NULL;
    fmt.separator = NULL;
    fmt.pad_bytes = 1;

    return gauss_baserepr_encode(in, in_len, &fmt, out);
}

gauss_status_t gauss_hex_decode(const char *text, gauss_buffer_t *out) {
    return gauss_baserepr_decode(text, GAUSS_RADIX_HEX, out);
}

char *gauss_baserepr_encode_alloc(const uint8_t *in, size_t in_len,
                                  const gauss_baserepr_fmt_t *fmt, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_baserepr_encode(in, in_len, fmt, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_baserepr_decode_alloc(const char *text, gauss_radix_t radix, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_baserepr_decode(text, radix, &out);

    return gauss_encoding_take(status, &out, out_len);
}

char *gauss_hex_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_hex_encode(in, in_len, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_hex_decode_alloc(const char *text, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_hex_decode(text, &out);

    return gauss_encoding_take(status, &out, out_len);
}

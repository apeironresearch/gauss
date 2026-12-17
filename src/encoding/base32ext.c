#include "encoding/base32ext.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <string.h>

static const char GAUSS_B32HEX_ALPHA[33] = "0123456789ABCDEFGHIJKLMNOPQRSTUV";
static const char GAUSS_CROCKFORD_ALPHA[33] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";

static int gauss_b32_is_space(char ch) {
    if(ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f') {
        return 1;
    }

    return 0;
}

static int gauss_b32hex_value(char ch) {
    if(ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if(ch >= 'A' && ch <= 'V') {
        return 10 + (ch - 'A');
    }
    if(ch >= 'a' && ch <= 'v') {
        return 10 + (ch - 'a');
    }

    return -1;
}

static int gauss_crockford_value(char ch) {
    int i = 0;
    char up = 0;

    up = ch;
    if(up >= 'a' && up <= 'z') {
        up = (char)(up - 'a' + 'A');
    }

    /* Crockford's forgiving mappings. */
    if(up == 'O') {
        up = '0';
    }
    if(up == 'I' || up == 'L') {
        up = '1';
    }

    for(i = 0 ; i < 32 ; i++) {
        if(GAUSS_CROCKFORD_ALPHA[i] == up) {
            return i;
        }
    }

    return -1;
}

/* Shared 5-bit packer. Emits characters from `alpha`; appends '=' to an 8-char boundary
 * when `pad` is set; always NUL-terminates (and trims the terminator from out->len). */
static gauss_status_t gauss_b32_encode_core(const uint8_t *in, size_t in_len, const char *alpha,
                                            int pad, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    const uint8_t nul = 0;
    uint32_t acc = 0;
    int nbits = 0;
    size_t i = 0;
    char ch = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }
    if(!in && in_len > 0) {
        gauss_log_error("NULL input with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < in_len ; i++) {
        acc = (acc << 8) | (uint32_t)in[i];
        nbits = nbits + 8;
        while(nbits >= 5) {
            nbits = nbits - 5;
            ch = alpha[(acc >> nbits) & 0x1fu];
            status = gauss_buffer_append(out, (const uint8_t *)&ch, 1);
            if(status != GAUSS_OK) {
                return status;
            }
        }
    }

    if(nbits > 0) {
        ch = alpha[(acc << (5 - nbits)) & 0x1fu];
        status = gauss_buffer_append(out, (const uint8_t *)&ch, 1);
        if(status != GAUSS_OK) {
            return status;
        }
    }

    if(pad) {
        ch = '=';
        while((out->len % 8) != 0) {
            status = gauss_buffer_append(out, (const uint8_t *)&ch, 1);
            if(status != GAUSS_OK) {
                return status;
            }
        }
    }

    status = gauss_buffer_append(out, &nul, 1);
    if(status != GAUSS_OK) {
        return status;
    }
    out->len = out->len - 1;

    return GAUSS_OK;
}

/* Shared 5-bit unpacker. `value_fn` maps a character to its 5-bit value or -1; when
 * `skip_dash` is set, '-' separators are ignored (Crockford). */
static gauss_status_t gauss_b32_decode_core(const char *text, int (*value_fn)(char),
                                            int skip_dash, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t len = 0;
    size_t i = 0;
    uint32_t acc = 0;
    int nbits = 0;
    int value = 0;
    uint8_t byte = 0;
    char ch = 0;

    if(!text || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    len = strlen(text);

    for(i = 0 ; i < len ; i++) {
        ch = text[i];

        if(gauss_b32_is_space(ch)) {
            continue;
        }
        if(skip_dash && ch == '-') {
            continue;
        }
        if(ch == '=') {
            break;
        }

        value = value_fn(ch);
        if(value < 0) {
            gauss_log_error("invalid base32 character '%c'", ch);
            return GAUSS_ERR_BAD_ARG;
        }

        acc = (acc << 5) | (uint32_t)value;
        nbits = nbits + 5;
        if(nbits >= 8) {
            nbits = nbits - 8;
            byte = (uint8_t)((acc >> nbits) & 0xffu);
            status = gauss_buffer_append(out, &byte, 1);
            if(status != GAUSS_OK) {
                return status;
            }
        }
    }

    return GAUSS_OK;
}

gauss_status_t gauss_base32hex_encode(const uint8_t *in, size_t in_len, int pad, gauss_buffer_t *out) {
    return gauss_b32_encode_core(in, in_len, GAUSS_B32HEX_ALPHA, pad, out);
}

gauss_status_t gauss_base32hex_decode(const char *text, gauss_buffer_t *out) {
    return gauss_b32_decode_core(text, gauss_b32hex_value, 0, out);
}

gauss_status_t gauss_crockford_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out) {
    return gauss_b32_encode_core(in, in_len, GAUSS_CROCKFORD_ALPHA, 0, out);
}

gauss_status_t gauss_crockford_decode(const char *text, gauss_buffer_t *out) {
    return gauss_b32_decode_core(text, gauss_crockford_value, 1, out);
}

char *gauss_base32hex_encode_alloc(const uint8_t *in, size_t in_len, int pad, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base32hex_encode(in, in_len, pad, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_base32hex_decode_alloc(const char *text, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base32hex_decode(text, &out);

    return gauss_encoding_take(status, &out, out_len);
}

char *gauss_crockford_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_crockford_encode(in, in_len, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_crockford_decode_alloc(const char *text, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_crockford_decode(text, &out);

    return gauss_encoding_take(status, &out, out_len);
}

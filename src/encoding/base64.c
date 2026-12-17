#include "encoding/base64.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <string.h>

static const char GAUSS_B64_STD[65] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static const char GAUSS_B64_URL[65] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

/*
 * 6-bit value of one base64 char, accepting both the standard (+/) and URL-safe (-_)
 * alphabets, or -1 if the char is not a base64 digit.
 */
static int gauss_b64_value(char ch) {
    if(ch >= 'A' && ch <= 'Z') {
        return ch - 'A';
    }

    if(ch >= 'a' && ch <= 'z') {
        return 26 + (ch - 'a');
    }

    if(ch >= '0' && ch <= '9') {
        return 52 + (ch - '0');
    }

    if(ch == '+' || ch == '-') {
        return 62;
    }

    if(ch == '/' || ch == '_') {
        return 63;
    }

    return -1;
}

static int gauss_b64_is_space(char ch) {
    if(ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f') {
        return 1;
    }

    return 0;
}

gauss_status_t gauss_base64_encode(const uint8_t *in, size_t in_len, int url_safe, int pad,
                                   gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    const char *alpha = NULL;
    const uint8_t nul = 0;
    char quad[4];
    uint32_t n = 0;
    size_t i = 0;
    size_t rem = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!in && in_len > 0) {
        gauss_log_error("NULL input with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    alpha = url_safe ? GAUSS_B64_URL : GAUSS_B64_STD;

    for(i = 0 ; (i + 3) <= in_len ; i = i + 3) {
        n = ((uint32_t)in[i] << 16) | ((uint32_t)in[i + 1] << 8) | (uint32_t)in[i + 2];

        quad[0] = alpha[(n >> 18) & 0x3fu];
        quad[1] = alpha[(n >> 12) & 0x3fu];
        quad[2] = alpha[(n >> 6) & 0x3fu];
        quad[3] = alpha[n & 0x3fu];

        status = gauss_buffer_append(out, (const uint8_t *)quad, 4);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append base64 quad");
            return status;
        }
    }

    rem = in_len - i;

    if(rem == 1) {
        n = ((uint32_t)in[i] << 16);

        quad[0] = alpha[(n >> 18) & 0x3fu];
        quad[1] = alpha[(n >> 12) & 0x3fu];
        quad[2] = '=';
        quad[3] = '=';

        status = gauss_buffer_append(out, (const uint8_t *)quad, pad ? 4 : 2);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append final base64 group");
            return status;
        }
    } else if(rem == 2) {
        n = ((uint32_t)in[i] << 16) | ((uint32_t)in[i + 1] << 8);

        quad[0] = alpha[(n >> 18) & 0x3fu];
        quad[1] = alpha[(n >> 12) & 0x3fu];
        quad[2] = alpha[(n >> 6) & 0x3fu];
        quad[3] = '=';

        status = gauss_buffer_append(out, (const uint8_t *)quad, pad ? 4 : 3);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append final base64 group");
            return status;
        }
    }

    status = gauss_buffer_append(out, &nul, 1);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to terminate base64 text");
        return status;
    }

    out->len = out->len - 1;

    return GAUSS_OK;
}

gauss_status_t gauss_base64_decode(const char *text, gauss_buffer_t *out) {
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

        if(gauss_b64_is_space(ch)) {
            continue;
        }

        if(ch == '=') {
            break;
        }

        value = gauss_b64_value(ch);
        if(value < 0) {
            gauss_log_error("invalid base64 character '%c'", ch);
            return GAUSS_ERR_BAD_ARG;
        }

        acc = (acc << 6) | (uint32_t)value;
        nbits = nbits + 6;

        if(nbits >= 8) {
            nbits = nbits - 8;
            byte = (uint8_t)((acc >> nbits) & 0xffu);

            status = gauss_buffer_append(out, &byte, 1);
            if(status != GAUSS_OK) {
                gauss_log_error("failed to append decoded byte");
                return status;
            }
        }
    }

    return GAUSS_OK;
}

char *gauss_base64_encode_alloc(const uint8_t *in, size_t in_len, int url_safe, int pad, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base64_encode(in, in_len, url_safe, pad, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_base64_decode_alloc(const char *text, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base64_decode(text, &out);

    return gauss_encoding_take(status, &out, out_len);
}

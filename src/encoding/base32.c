#include "encoding/base32.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <string.h>

static const char GAUSS_B32_ALPHA[33] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";

/*
 * 5-bit value of one base32 char, accepting upper or lower case, or -1 if the char is
 * not a base32 digit.
 */
static int gauss_b32_value(char ch) {
    if(ch >= 'A' && ch <= 'Z') {
        return ch - 'A';
    }

    if(ch >= 'a' && ch <= 'z') {
        return ch - 'a';
    }

    if(ch >= '2' && ch <= '7') {
        return 26 + (ch - '2');
    }

    return -1;
}

static int gauss_b32_is_space(char ch) {
    if(ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f') {
        return 1;
    }

    return 0;
}

gauss_status_t gauss_base32_encode(const uint8_t *in, size_t in_len, int pad, gauss_buffer_t *out) {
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
            ch = GAUSS_B32_ALPHA[(acc >> nbits) & 0x1fu];

            status = gauss_buffer_append(out, (const uint8_t *)&ch, 1);
            if(status != GAUSS_OK) {
                gauss_log_error("failed to append base32 char");
                return status;
            }
        }
    }

    if(nbits > 0) {
        ch = GAUSS_B32_ALPHA[(acc << (5 - nbits)) & 0x1fu];

        status = gauss_buffer_append(out, (const uint8_t *)&ch, 1);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append final base32 char");
            return status;
        }
    }

    if(pad) {
        ch = '=';

        while((out->len % 8) != 0) {
            status = gauss_buffer_append(out, (const uint8_t *)&ch, 1);
            if(status != GAUSS_OK) {
                gauss_log_error("failed to append base32 padding");
                return status;
            }
        }
    }

    status = gauss_buffer_append(out, &nul, 1);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to terminate base32 text");
        return status;
    }

    out->len = out->len - 1;

    return GAUSS_OK;
}

gauss_status_t gauss_base32_decode(const char *text, gauss_buffer_t *out) {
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

        if(ch == '=') {
            break;
        }

        value = gauss_b32_value(ch);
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
                gauss_log_error("failed to append decoded byte");
                return status;
            }
        }
    }

    return GAUSS_OK;
}

char *gauss_base32_encode_alloc(const uint8_t *in, size_t in_len, int pad, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base32_encode(in, in_len, pad, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_base32_decode_alloc(const char *text, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base32_decode(text, &out);

    return gauss_encoding_take(status, &out, out_len);
}

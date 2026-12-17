#include "encoding/base91.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <string.h>

static const char GAUSS_B91_ALPHA[92] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
    "!#$%&()*+,./:;<=>?@[]^_`{|}~\"";

/*
 * Index of a basE91 char in the alphabet, or -1 if it is not a basE91 digit.
 */
static int gauss_b91_value(char ch) {
    int i = 0;

    for(i = 0 ; i < 91 ; i++) {
        if(GAUSS_B91_ALPHA[i] == ch) {
            return i;
        }
    }

    return -1;
}

static int gauss_b91_is_space(char ch) {
    if(ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f') {
        return 1;
    }

    return 0;
}

gauss_status_t gauss_base91_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    const uint8_t nul = 0;
    uint32_t bits = 0;
    int nbits = 0;
    uint32_t value = 0;
    size_t i = 0;
    char pair[2];

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!in && in_len > 0) {
        gauss_log_error("NULL input with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < in_len ; i++) {
        bits = bits | ((uint32_t)in[i] << nbits);
        nbits = nbits + 8;

        if(nbits > 13) {
            value = bits & 8191u;

            if(value > 88u) {
                bits = bits >> 13;
                nbits = nbits - 13;
            } else {
                value = bits & 16383u;
                bits = bits >> 14;
                nbits = nbits - 14;
            }

            pair[0] = GAUSS_B91_ALPHA[value % 91u];
            pair[1] = GAUSS_B91_ALPHA[value / 91u];

            status = gauss_buffer_append(out, (const uint8_t *)pair, 2);
            if(status != GAUSS_OK) {
                gauss_log_error("failed to append basE91 pair");
                return status;
            }
        }
    }

    if(nbits > 0) {
        pair[0] = GAUSS_B91_ALPHA[bits % 91u];

        if(nbits > 7 || bits > 90u) {
            pair[1] = GAUSS_B91_ALPHA[bits / 91u];
            status = gauss_buffer_append(out, (const uint8_t *)pair, 2);
        } else {
            status = gauss_buffer_append(out, (const uint8_t *)pair, 1);
        }

        if(status != GAUSS_OK) {
            gauss_log_error("failed to append final basE91 chars");
            return status;
        }
    }

    status = gauss_buffer_append(out, &nul, 1);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to terminate basE91 text");
        return status;
    }

    out->len = out->len - 1;

    return GAUSS_OK;
}

gauss_status_t gauss_base91_decode(const char *text, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t len = 0;
    size_t i = 0;
    int value = -1;
    uint32_t bits = 0;
    int nbits = 0;
    int digit = 0;
    uint8_t byte = 0;
    char ch = 0;

    if(!text || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    len = strlen(text);

    for(i = 0 ; i < len ; i++) {
        ch = text[i];

        if(gauss_b91_is_space(ch)) {
            continue;
        }

        digit = gauss_b91_value(ch);
        if(digit < 0) {
            gauss_log_error("invalid basE91 character '%c'", ch);
            return GAUSS_ERR_BAD_ARG;
        }

        if(value < 0) {
            value = digit;
            continue;
        }

        value = value + digit * 91;

        bits = bits | ((uint32_t)value << nbits);
        nbits = nbits + (((value & 8191) > 88) ? 13 : 14);

        do {
            byte = (uint8_t)(bits & 0xffu);

            status = gauss_buffer_append(out, &byte, 1);
            if(status != GAUSS_OK) {
                gauss_log_error("failed to append decoded byte");
                return status;
            }

            bits = bits >> 8;
            nbits = nbits - 8;
        } while(nbits > 7);

        value = -1;
    }

    if(value >= 0) {
        byte = (uint8_t)((bits | ((uint32_t)value << nbits)) & 0xffu);

        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append final decoded byte");
            return status;
        }
    }

    return GAUSS_OK;
}

char *gauss_base91_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base91_encode(in, in_len, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_base91_decode_alloc(const char *text, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base91_decode(text, &out);

    return gauss_encoding_take(status, &out, out_len);
}

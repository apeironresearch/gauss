#include "encoding/base58.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <stdlib.h>
#include <string.h>

static const char GAUSS_B58_ALPHA[59] = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";

/*
 * Index of a base58 char in the alphabet, or -1 if it is not a base58 digit.
 */
static int gauss_b58_value(char ch) {
    int i = 0;

    for(i = 0 ; i < 58 ; i++) {
        if(GAUSS_B58_ALPHA[i] == ch) {
            return i;
        }
    }

    return -1;
}

static int gauss_b58_is_space(char ch) {
    if(ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f') {
        return 1;
    }

    return 0;
}

gauss_status_t gauss_base58_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t *digits = NULL;
    size_t zeros = 0;
    size_t size = 0;
    size_t i = 0;
    size_t k = 0;
    size_t start = 0;
    uint32_t carry = 0;
    char ch = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!in && in_len > 0) {
        gauss_log_error("NULL input with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    while(zeros < in_len && in[zeros] == 0) {
        zeros = zeros + 1;
    }

    /* log(256)/log(58) ~= 1.365; +1 guards the rounding and the empty case. */
    size = (in_len - zeros) * 138 / 100 + 1;

    digits = calloc(1, size);
    if(!digits) {
        gauss_log_error("allocation of %zu base58 digits failed", size);
        return GAUSS_ERR_NOMEM;
    }

    for(i = zeros ; i < in_len ; i++) {
        carry = in[i];

        for(k = size ; k > 0 ; k--) {
            carry = carry + 256u * (uint32_t)digits[k - 1];
            digits[k - 1] = (uint8_t)(carry % 58u);
            carry = carry / 58u;
        }
    }

    start = 0;
    while(start < size && digits[start] == 0) {
        start = start + 1;
    }

    for(i = 0 ; i < zeros ; i++) {
        ch = '1';
        status = gauss_buffer_append(out, (const uint8_t *)&ch, 1);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append leading '1'");
            free(digits);
            digits = NULL;
            return status;
        }
    }

    for(i = start ; i < size ; i++) {
        ch = GAUSS_B58_ALPHA[digits[i]];
        status = gauss_buffer_append(out, (const uint8_t *)&ch, 1);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append base58 digit");
            free(digits);
            digits = NULL;
            return status;
        }
    }

    if(digits) {
        free(digits);
        digits = NULL;
    }

    status = gauss_buffer_append(out, (const uint8_t *)"", 1);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to terminate base58 text");
        return status;
    }

    out->len = out->len - 1;

    return GAUSS_OK;
}

gauss_status_t gauss_base58_decode(const char *text, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t *bytes = NULL;
    size_t len = 0;
    size_t zeros = 0;
    size_t size = 0;
    size_t i = 0;
    size_t k = 0;
    size_t start = 0;
    uint32_t carry = 0;
    int value = 0;
    uint8_t zero = 0;
    char ch = 0;

    if(!text || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    len = strlen(text);

    /* Count leading '1' characters (they encode leading zero bytes). Whitespace before
       the first digit is skipped and does not count. */
    i = 0;
    while(i < len) {
        ch = text[i];
        if(gauss_b58_is_space(ch)) {
            i = i + 1;
            continue;
        }
        if(ch != '1') {
            break;
        }
        zeros = zeros + 1;
        i = i + 1;
    }

    /* log(58)/log(256) ~= 0.733; +1 guards rounding and the empty case. */
    size = len * 733 / 1000 + 1;

    bytes = calloc(1, size);
    if(!bytes) {
        gauss_log_error("allocation of %zu bytes failed", size);
        return GAUSS_ERR_NOMEM;
    }

    for(i = 0 ; i < len ; i++) {
        ch = text[i];

        if(gauss_b58_is_space(ch)) {
            continue;
        }

        value = gauss_b58_value(ch);
        if(value < 0) {
            gauss_log_error("invalid base58 character '%c'", ch);
            free(bytes);
            bytes = NULL;
            return GAUSS_ERR_BAD_ARG;
        }

        carry = (uint32_t)value;

        for(k = size ; k > 0 ; k--) {
            carry = carry + 58u * (uint32_t)bytes[k - 1];
            bytes[k - 1] = (uint8_t)(carry & 0xffu);
            carry = carry >> 8;
        }
    }

    start = 0;
    while(start < size && bytes[start] == 0) {
        start = start + 1;
    }

    for(i = 0 ; i < zeros ; i++) {
        status = gauss_buffer_append(out, &zero, 1);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append leading zero byte");
            free(bytes);
            bytes = NULL;
            return status;
        }
    }

    for(i = start ; i < size ; i++) {
        status = gauss_buffer_append(out, &bytes[i], 1);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append decoded byte");
            free(bytes);
            bytes = NULL;
            return status;
        }
    }

    if(bytes) {
        free(bytes);
        bytes = NULL;
    }

    return GAUSS_OK;
}

char *gauss_base58_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base58_encode(in, in_len, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_base58_decode_alloc(const char *text, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base58_decode(text, &out);

    return gauss_encoding_take(status, &out, out_len);
}

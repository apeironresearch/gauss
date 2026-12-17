#include "encoding/radix.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <stdlib.h>
#include <string.h>

const char GAUSS_RADIX_BASE36[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
const char GAUSS_RADIX_BASE62[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

static int gauss_radix_is_space(char ch) {
    if(ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f') {
        return 1;
    }

    return 0;
}

/* Validate the alphabet and, when `table` is non-NULL, fill a 256-entry char->value map
 * (-1 for non-members). Rejects duplicate characters. Returns the base, or 0 on error. */
static size_t gauss_radix_prepare(const char *alphabet, int *table) {
    size_t base = 0;
    size_t i = 0;
    unsigned char c = 0;
    int seen[256];

    base = strlen(alphabet);
    if(base < 2 || base > 64) {
        gauss_log_error("alphabet length %zu out of range (need 2..64)", base);
        return 0;
    }

    for(i = 0 ; i < 256 ; i++) {
        seen[i] = 0;
        if(table) {
            table[i] = -1;
        }
    }

    for(i = 0 ; i < base ; i++) {
        c = (unsigned char)alphabet[i];
        if(seen[c]) {
            gauss_log_error("duplicate character '%c' in alphabet", alphabet[i]);
            return 0;
        }
        seen[c] = 1;
        if(table) {
            table[c] = (int)i;
        }
    }

    return base;
}

gauss_status_t gauss_radix_encode(const uint8_t *in, size_t in_len, const char *alphabet, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t *digits = NULL;
    size_t base = 0;
    size_t zeros = 0;
    size_t size = 0;
    size_t i = 0;
    size_t k = 0;
    size_t start = 0;
    uint32_t carry = 0;
    char ch = 0;

    if(!out || !alphabet) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!in && in_len > 0) {
        gauss_log_error("NULL input with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    base = gauss_radix_prepare(alphabet, NULL);
    if(base == 0) {
        return GAUSS_ERR_BAD_ARG;
    }

    while(zeros < in_len && in[zeros] == 0) {
        zeros = zeros + 1;
    }

    /* Each byte is 8 bits and each output digit carries at least 1 bit (base >= 2), so
     * in_len*8 digits is a safe upper bound. +1 covers the empty case. */
    size = in_len * 8 + 1;

    digits = calloc(size, 1);
    if(!digits) {
        gauss_log_error("allocation of %zu digits failed", size);
        return GAUSS_ERR_NOMEM;
    }

    for(i = zeros ; i < in_len ; i++) {
        carry = in[i];
        for(k = size ; k > 0 ; k--) {
            carry = carry + 256u * (uint32_t)digits[k - 1];
            digits[k - 1] = (uint8_t)(carry % (uint32_t)base);
            carry = carry / (uint32_t)base;
        }
    }

    start = 0;
    while(start < size && digits[start] == 0) {
        start = start + 1;
    }

    for(i = 0 ; i < zeros ; i++) {
        ch = alphabet[0];
        status = gauss_buffer_append(out, (const uint8_t *)&ch, 1);
        if(status != GAUSS_OK) {
            free(digits);
            digits = NULL;
            return status;
        }
    }

    for(i = start ; i < size ; i++) {
        ch = alphabet[digits[i]];
        status = gauss_buffer_append(out, (const uint8_t *)&ch, 1);
        if(status != GAUSS_OK) {
            free(digits);
            digits = NULL;
            return status;
        }
    }

    free(digits);
    digits = NULL;

    status = gauss_buffer_append(out, (const uint8_t *)"", 1);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to terminate radix text");
        return status;
    }
    out->len = out->len - 1;

    return GAUSS_OK;
}

gauss_status_t gauss_radix_decode(const char *text, const char *alphabet, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t *bytes = NULL;
    int table[256];
    size_t base = 0;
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

    if(!text || !alphabet || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    base = gauss_radix_prepare(alphabet, table);
    if(base == 0) {
        return GAUSS_ERR_BAD_ARG;
    }

    len = strlen(text);

    /* Count leading zero-digits (alphabet[0]), skipping any leading whitespace. */
    i = 0;
    while(i < len) {
        ch = text[i];
        if(gauss_radix_is_space(ch)) {
            i = i + 1;
            continue;
        }
        if(ch != alphabet[0]) {
            break;
        }
        zeros = zeros + 1;
        i = i + 1;
    }

    size = len + 1;

    bytes = calloc(size, 1);
    if(!bytes) {
        gauss_log_error("allocation of %zu bytes failed", size);
        return GAUSS_ERR_NOMEM;
    }

    for(i = 0 ; i < len ; i++) {
        ch = text[i];
        if(gauss_radix_is_space(ch)) {
            continue;
        }

        value = table[(unsigned char)ch];
        if(value < 0) {
            gauss_log_error("invalid character '%c' for this alphabet", ch);
            free(bytes);
            bytes = NULL;
            return GAUSS_ERR_BAD_ARG;
        }

        carry = (uint32_t)value;
        for(k = size ; k > 0 ; k--) {
            carry = carry + (uint32_t)base * (uint32_t)bytes[k - 1];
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
            free(bytes);
            bytes = NULL;
            return status;
        }
    }

    for(i = start ; i < size ; i++) {
        status = gauss_buffer_append(out, &bytes[i], 1);
        if(status != GAUSS_OK) {
            free(bytes);
            bytes = NULL;
            return status;
        }
    }

    free(bytes);
    bytes = NULL;

    return GAUSS_OK;
}

char *gauss_radix_encode_alloc(const uint8_t *in, size_t in_len, const char *alphabet, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_radix_encode(in, in_len, alphabet, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_radix_decode_alloc(const char *text, const char *alphabet, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_radix_decode(text, alphabet, &out);

    return gauss_encoding_take(status, &out, out_len);
}

gauss_status_t gauss_base36_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out) {
    return gauss_radix_encode(in, in_len, GAUSS_RADIX_BASE36, out);
}

gauss_status_t gauss_base36_decode(const char *text, gauss_buffer_t *out) {
    return gauss_radix_decode(text, GAUSS_RADIX_BASE36, out);
}

gauss_status_t gauss_base62_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out) {
    return gauss_radix_encode(in, in_len, GAUSS_RADIX_BASE62, out);
}

gauss_status_t gauss_base62_decode(const char *text, gauss_buffer_t *out) {
    return gauss_radix_decode(text, GAUSS_RADIX_BASE62, out);
}

char *gauss_base36_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len) {
    return gauss_radix_encode_alloc(in, in_len, GAUSS_RADIX_BASE36, out_len);
}

uint8_t *gauss_base36_decode_alloc(const char *text, size_t *out_len) {
    return gauss_radix_decode_alloc(text, GAUSS_RADIX_BASE36, out_len);
}

char *gauss_base62_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len) {
    return gauss_radix_encode_alloc(in, in_len, GAUSS_RADIX_BASE62, out_len);
}

uint8_t *gauss_base62_decode_alloc(const char *text, size_t *out_len) {
    return gauss_radix_decode_alloc(text, GAUSS_RADIX_BASE62, out_len);
}

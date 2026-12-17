#include "encoding/z85.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <string.h>

static const char GAUSS_Z85_ALPHA[86] =
    "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-:+=^!/*?&<>()[]{}@%$#";

static int gauss_z85_value(char ch) {
    int i = 0;

    for(i = 0 ; i < 85 ; i++) {
        if(GAUSS_Z85_ALPHA[i] == ch) {
            return i;
        }
    }

    return -1;
}

gauss_status_t gauss_z85_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t i = 0;
    size_t j = 0;
    uint32_t value = 0;
    uint32_t divisor = 0;
    char ch = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!in && in_len > 0) {
        gauss_log_error("NULL input with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    if((in_len % 4) != 0) {
        gauss_log_error("Z85 input length %zu is not a multiple of 4", in_len);
        return GAUSS_ERR_BAD_ARG;
    }

    for(i = 0 ; i < in_len ; i = i + 4) {
        value = ((uint32_t)in[i] << 24) |
                ((uint32_t)in[i + 1] << 16) |
                ((uint32_t)in[i + 2] << 8) |
                ((uint32_t)in[i + 3]);

        divisor = 52200625u;    /* 85^4 */
        for(j = 0 ; j < 5 ; j++) {
            ch = GAUSS_Z85_ALPHA[(value / divisor) % 85u];
            status = gauss_buffer_append(out, (const uint8_t *)&ch, 1);
            if(status != GAUSS_OK) {
                return status;
            }
            divisor = divisor / 85u;
        }
    }

    status = gauss_buffer_append(out, (const uint8_t *)"", 1);
    if(status != GAUSS_OK) {
        return status;
    }
    out->len = out->len - 1;

    return GAUSS_OK;
}

gauss_status_t gauss_z85_decode(const char *text, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t len = 0;
    size_t i = 0;
    size_t j = 0;
    uint64_t value = 0;
    int v = 0;
    uint8_t byte = 0;

    if(!text || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    len = strlen(text);
    if((len % 5) != 0) {
        gauss_log_error("Z85 text length %zu is not a multiple of 5", len);
        return GAUSS_ERR_BAD_ARG;
    }

    for(i = 0 ; i < len ; i = i + 5) {
        value = 0;
        for(j = 0 ; j < 5 ; j++) {
            v = gauss_z85_value(text[i + j]);
            if(v < 0) {
                gauss_log_error("invalid Z85 character '%c'", text[i + j]);
                return GAUSS_ERR_BAD_ARG;
            }
            value = value * 85u + (uint64_t)v;
        }

        if(value > 0xffffffffull) {
            gauss_log_error("Z85 group exceeds 32 bits");
            return GAUSS_ERR_BAD_ARG;
        }

        byte = (uint8_t)((value >> 24) & 0xffu);
        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            return status;
        }
        byte = (uint8_t)((value >> 16) & 0xffu);
        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            return status;
        }
        byte = (uint8_t)((value >> 8) & 0xffu);
        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            return status;
        }
        byte = (uint8_t)(value & 0xffu);
        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            return status;
        }
    }

    return GAUSS_OK;
}

char *gauss_z85_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_z85_encode(in, in_len, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_z85_decode_alloc(const char *text, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_z85_decode(text, &out);

    return gauss_encoding_take(status, &out, out_len);
}

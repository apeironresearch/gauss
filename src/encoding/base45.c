#include "encoding/base45.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <stdlib.h>
#include <string.h>

static const char GAUSS_B45_ALPHA[46] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:";

static int gauss_b45_value(char ch) {
    int i = 0;

    for(i = 0 ; i < 45 ; i++) {
        if(GAUSS_B45_ALPHA[i] == ch) {
            return i;
        }
    }

    return -1;
}

static gauss_status_t gauss_b45_put(gauss_buffer_t *out, int index) {
    char ch = 0;

    ch = GAUSS_B45_ALPHA[index];

    return gauss_buffer_append(out, (const uint8_t *)&ch, 1);
}

gauss_status_t gauss_base45_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t i = 0;
    uint32_t n = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!in && in_len > 0) {
        gauss_log_error("NULL input with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    i = 0;
    while(i + 1 < in_len) {
        n = (uint32_t)in[i] * 256u + (uint32_t)in[i + 1];

        status = gauss_b45_put(out, (int)(n % 45u));
        if(status != GAUSS_OK) {
            return status;
        }
        n = n / 45u;
        status = gauss_b45_put(out, (int)(n % 45u));
        if(status != GAUSS_OK) {
            return status;
        }
        n = n / 45u;
        status = gauss_b45_put(out, (int)(n % 45u));
        if(status != GAUSS_OK) {
            return status;
        }

        i = i + 2;
    }

    if(i < in_len) {
        n = (uint32_t)in[i];

        status = gauss_b45_put(out, (int)(n % 45u));
        if(status != GAUSS_OK) {
            return status;
        }
        n = n / 45u;
        status = gauss_b45_put(out, (int)(n % 45u));
        if(status != GAUSS_OK) {
            return status;
        }
    }

    status = gauss_buffer_append(out, (const uint8_t *)"", 1);
    if(status != GAUSS_OK) {
        return status;
    }
    out->len = out->len - 1;

    return GAUSS_OK;
}

gauss_status_t gauss_base45_decode(const char *text, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t len = 0;
    size_t i = 0;
    size_t rem = 0;
    int v0 = 0;
    int v1 = 0;
    int v2 = 0;
    uint32_t n = 0;
    uint8_t byte = 0;

    if(!text || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    len = strlen(text);

    for(i = 0 ; i + 2 < len ; i = i + 3) {
        v0 = gauss_b45_value(text[i]);
        v1 = gauss_b45_value(text[i + 1]);
        v2 = gauss_b45_value(text[i + 2]);
        if(v0 < 0 || v1 < 0 || v2 < 0) {
            gauss_log_error("invalid base45 character in triple");
            return GAUSS_ERR_BAD_ARG;
        }

        n = (uint32_t)v0 + 45u * (uint32_t)v1 + 45u * 45u * (uint32_t)v2;
        if(n > 0xffffu) {
            gauss_log_error("base45 triple out of range");
            return GAUSS_ERR_BAD_ARG;
        }

        byte = (uint8_t)(n / 256u);
        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            return status;
        }
        byte = (uint8_t)(n % 256u);
        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            return status;
        }
    }

    rem = len - i;
    if(rem == 1) {
        gauss_log_error("base45 has a lone trailing character");
        return GAUSS_ERR_BAD_ARG;
    }
    if(rem == 2) {
        v0 = gauss_b45_value(text[i]);
        v1 = gauss_b45_value(text[i + 1]);
        if(v0 < 0 || v1 < 0) {
            gauss_log_error("invalid base45 character in pair");
            return GAUSS_ERR_BAD_ARG;
        }

        n = (uint32_t)v0 + 45u * (uint32_t)v1;
        if(n > 0xffu) {
            gauss_log_error("base45 pair out of range");
            return GAUSS_ERR_BAD_ARG;
        }

        byte = (uint8_t)n;
        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            return status;
        }
    }

    return GAUSS_OK;
}

char *gauss_base45_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base45_encode(in, in_len, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_base45_decode_alloc(const char *text, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base45_decode(text, &out);

    return gauss_encoding_take(status, &out, out_len);
}

#include "encoding/url.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <string.h>

static const char GAUSS_HEX_UPPER[17] = "0123456789ABCDEF";

/*
 * RFC 3986 unreserved characters are emitted literally by URL encoding.
 */
static int gauss_url_is_unreserved(uint8_t byte) {
    char c = (char)byte;

    if(c >= 'A' && c <= 'Z') {
        return 1;
    }

    if(c >= 'a' && c <= 'z') {
        return 1;
    }

    if(c >= '0' && c <= '9') {
        return 1;
    }

    if(c == '-' || c == '_' || c == '.' || c == '~') {
        return 1;
    }

    return 0;
}

static int gauss_hex_digit_value(char ch) {
    if(ch >= '0' && ch <= '9') {
        return ch - '0';
    }

    if(ch >= 'a' && ch <= 'f') {
        return 10 + (ch - 'a');
    }

    if(ch >= 'A' && ch <= 'F') {
        return 10 + (ch - 'A');
    }

    return -1;
}

gauss_status_t gauss_url_encode(const uint8_t *in, size_t in_len, int form, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    const uint8_t nul = 0;
    char escape[3];
    size_t i = 0;
    uint8_t byte = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!in && in_len > 0) {
        gauss_log_error("NULL input with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < in_len ; i++) {
        byte = in[i];

        if(gauss_url_is_unreserved(byte)) {
            status = gauss_buffer_append(out, &byte, 1);
        } else if(form && byte == ' ') {
            escape[0] = '+';
            status = gauss_buffer_append(out, (const uint8_t *)escape, 1);
        } else {
            escape[0] = '%';
            escape[1] = GAUSS_HEX_UPPER[(byte >> 4) & 0x0fu];
            escape[2] = GAUSS_HEX_UPPER[byte & 0x0fu];
            status = gauss_buffer_append(out, (const uint8_t *)escape, 3);
        }

        if(status != GAUSS_OK) {
            gauss_log_error("failed to append encoded byte at index %zu", i);
            return status;
        }
    }

    status = gauss_buffer_append(out, &nul, 1);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to terminate url text");
        return status;
    }

    out->len = out->len - 1;

    return GAUSS_OK;
}

gauss_status_t gauss_url_decode(const char *text, int form, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t len = 0;
    size_t i = 0;
    int hi = 0;
    int lo = 0;
    uint8_t byte = 0;
    char ch = 0;

    if(!text || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    len = strlen(text);

    for(i = 0 ; i < len ; i++) {
        ch = text[i];

        if(ch == '%') {
            if((i + 2) >= len) {
                gauss_log_error("truncated %% escape");
                return GAUSS_ERR_BAD_ARG;
            }

            hi = gauss_hex_digit_value(text[i + 1]);
            lo = gauss_hex_digit_value(text[i + 2]);

            if(hi < 0 || lo < 0) {
                gauss_log_error("invalid %% escape");
                return GAUSS_ERR_BAD_ARG;
            }

            byte = (uint8_t)((hi << 4) | lo);
            i = i + 2;
        } else if(form && ch == '+') {
            byte = (uint8_t)' ';
        } else {
            byte = (uint8_t)ch;
        }

        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to append decoded byte");
            return status;
        }
    }

    return GAUSS_OK;
}

char *gauss_url_encode_alloc(const uint8_t *in, size_t in_len, int form, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_url_encode(in, in_len, form, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_url_decode_alloc(const char *text, int form, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_url_decode(text, form, &out);

    return gauss_encoding_take(status, &out, out_len);
}

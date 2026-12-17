#include "encoding/cescape.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <string.h>

static gauss_status_t gauss_cesc_put(gauss_buffer_t *out, char ch) {
    return gauss_buffer_append(out, (const uint8_t *)&ch, 1);
}

static int gauss_cesc_hex_value(char ch) {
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

gauss_status_t gauss_cescape_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t i = 0;
    uint8_t b = 0;
    char esc[4];

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!in && in_len > 0) {
        gauss_log_error("NULL input with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < in_len ; i++) {
        b = in[i];

        if(b == '\\' || b == '"') {
            status = gauss_cesc_put(out, '\\');
            if(status != GAUSS_OK) {
                return status;
            }
            status = gauss_cesc_put(out, (char)b);
        } else if(b == '\n') {
            status = gauss_buffer_append(out, (const uint8_t *)"\\n", 2);
        } else if(b == '\r') {
            status = gauss_buffer_append(out, (const uint8_t *)"\\r", 2);
        } else if(b == '\t') {
            status = gauss_buffer_append(out, (const uint8_t *)"\\t", 2);
        } else if(b >= 0x20 && b <= 0x7e) {
            status = gauss_cesc_put(out, (char)b);
        } else {
            esc[0] = '\\';
            esc[1] = (char)('0' + ((b >> 6) & 0x7u));
            esc[2] = (char)('0' + ((b >> 3) & 0x7u));
            esc[3] = (char)('0' + (b & 0x7u));
            status = gauss_buffer_append(out, (const uint8_t *)esc, 4);
        }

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

gauss_status_t gauss_cescape_decode(const char *text, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t len = 0;
    size_t i = 0;
    size_t j = 0;
    uint8_t value = 0;
    int digit = 0;
    char c = 0;

    if(!text || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    len = strlen(text);

    i = 0;
    while(i < len) {
        c = text[i];

        if(c != '\\') {
            value = (uint8_t)c;
            status = gauss_buffer_append(out, &value, 1);
            if(status != GAUSS_OK) {
                return status;
            }
            i = i + 1;
            continue;
        }

        /* Escape sequence. */
        i = i + 1;
        if(i >= len) {
            gauss_log_error("trailing backslash with no escape");
            return GAUSS_ERR_BAD_ARG;
        }
        c = text[i];

        if(c == 'n') { value = 0x0a; i = i + 1; }
        else if(c == 'r') { value = 0x0d; i = i + 1; }
        else if(c == 't') { value = 0x09; i = i + 1; }
        else if(c == 'a') { value = 0x07; i = i + 1; }
        else if(c == 'b') { value = 0x08; i = i + 1; }
        else if(c == 'f') { value = 0x0c; i = i + 1; }
        else if(c == 'v') { value = 0x0b; i = i + 1; }
        else if(c == '\\') { value = 0x5c; i = i + 1; }
        else if(c == '"') { value = 0x22; i = i + 1; }
        else if(c == '\'') { value = 0x27; i = i + 1; }
        else if(c == '?') { value = 0x3f; i = i + 1; }
        else if(c == '0' || c == '1' || c == '2' || c == '3' ||
                c == '4' || c == '5' || c == '6' || c == '7') {
            /* Up to three octal digits. */
            value = 0;
            j = 0;
            while(j < 3 && i < len && text[i] >= '0' && text[i] <= '7') {
                value = (uint8_t)(value * 8u + (uint8_t)(text[i] - '0'));
                i = i + 1;
                j = j + 1;
            }
        } else if(c == 'x') {
            /* One or more hex digits (C semantics), folded into the low byte. */
            i = i + 1;
            if(i >= len || gauss_cesc_hex_value(text[i]) < 0) {
                gauss_log_error("\\x with no hex digits");
                return GAUSS_ERR_BAD_ARG;
            }
            value = 0;
            while(i < len) {
                digit = gauss_cesc_hex_value(text[i]);
                if(digit < 0) {
                    break;
                }
                value = (uint8_t)(value * 16u + (uint8_t)digit);
                i = i + 1;
            }
        } else {
            gauss_log_error("unknown escape '\\%c'", c);
            return GAUSS_ERR_BAD_ARG;
        }

        status = gauss_buffer_append(out, &value, 1);
        if(status != GAUSS_OK) {
            return status;
        }
    }

    return GAUSS_OK;
}

char *gauss_cescape_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_cescape_encode(in, in_len, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_cescape_decode_alloc(const char *text, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_cescape_decode(text, &out);

    return gauss_encoding_take(status, &out, out_len);
}

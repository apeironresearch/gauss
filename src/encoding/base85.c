#include "encoding/base85.h"
#include "encoding/encoding.h"
#include "core/log.h"

#include <string.h>

static int gauss_b85_is_space(char ch) {
    if(ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f') {
        return 1;
    }

    return 0;
}

/*
 * Encode one group's 32-bit value as five chars in '!'..'u' and append them, or append
 * only the first (count) of them for a trailing partial group.
 */
static gauss_status_t gauss_b85_emit_group(uint32_t value, size_t count, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    char group[5];
    size_t i = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    for(i = 0 ; i < 5 ; i++) {
        group[4 - i] = (char)('!' + (int)(value % 85u));
        value = value / 85u;
    }

    status = gauss_buffer_append(out, (const uint8_t *)group, count);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to append ascii85 group");
        return status;
    }

    return GAUSS_OK;
}

gauss_status_t gauss_base85_encode(const uint8_t *in, size_t in_len, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    const uint8_t nul = 0;
    const char zchar = 'z';
    uint32_t value = 0;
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

    for(i = 0 ; (i + 4) <= in_len ; i = i + 4) {
        value = ((uint32_t)in[i] << 24) | ((uint32_t)in[i + 1] << 16) |
                ((uint32_t)in[i + 2] << 8) | (uint32_t)in[i + 3];

        if(value == 0) {
            status = gauss_buffer_append(out, (const uint8_t *)&zchar, 1);
            if(status != GAUSS_OK) {
                gauss_log_error("failed to append 'z'");
                return status;
            }
            continue;
        }

        status = gauss_b85_emit_group(value, 5, out);
        if(status != GAUSS_OK) {
            return status;
        }
    }

    rem = in_len - i;

    if(rem > 0) {
        value = 0;
        value = value | ((uint32_t)in[i] << 24);
        if(rem > 1) {
            value = value | ((uint32_t)in[i + 1] << 16);
        }
        if(rem > 2) {
            value = value | ((uint32_t)in[i + 2] << 8);
        }

        status = gauss_b85_emit_group(value, rem + 1, out);
        if(status != GAUSS_OK) {
            return status;
        }
    }

    status = gauss_buffer_append(out, &nul, 1);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to terminate ascii85 text");
        return status;
    }

    out->len = out->len - 1;

    return GAUSS_OK;
}

/*
 * Flush an accumulated group of `count` base85 chars (whose combined value is `value`)
 * to `out`, emitting count-1 bytes. A count of exactly 1 is invalid in Ascii85.
 */
static gauss_status_t gauss_b85_flush(uint64_t value, size_t count, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t bytes[4];
    size_t i = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(count == 0) {
        return GAUSS_OK;
    }

    if(count == 1) {
        gauss_log_error("ascii85 group has a single trailing character");
        return GAUSS_ERR_BAD_ARG;
    }

    /* Pad the partial group up to 5 chars with the maximum digit ('u' == 84). */
    for(i = count ; i < 5 ; i++) {
        value = value * 85u + 84u;
    }

    if(value > 0xffffffffu) {
        gauss_log_error("ascii85 group exceeds 32 bits");
        return GAUSS_ERR_RANGE;
    }

    bytes[0] = (uint8_t)((value >> 24) & 0xffu);
    bytes[1] = (uint8_t)((value >> 16) & 0xffu);
    bytes[2] = (uint8_t)((value >> 8) & 0xffu);
    bytes[3] = (uint8_t)(value & 0xffu);

    status = gauss_buffer_append(out, bytes, count - 1);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to append decoded ascii85 bytes");
        return status;
    }

    return GAUSS_OK;
}

gauss_status_t gauss_base85_decode(const char *text, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    size_t len = 0;
    size_t i = 0;
    uint64_t value = 0;
    size_t count = 0;
    char ch = 0;

    if(!text || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    len = strlen(text);

    /* Tolerate the Adobe <~ ... ~> framing by skipping a leading "<~". */
    if(len >= 2 && text[0] == '<' && text[1] == '~') {
        i = 2;
    }

    while(i < len) {
        ch = text[i];
        i = i + 1;

        if(gauss_b85_is_space(ch)) {
            continue;
        }

        if(ch == '~') {
            break;
        }

        if(ch == 'z') {
            if(count != 0) {
                gauss_log_error("'z' inside an ascii85 group");
                return GAUSS_ERR_BAD_ARG;
            }

            status = gauss_b85_flush(0, 5, out);
            if(status != GAUSS_OK) {
                return status;
            }

            continue;
        }

        if(ch < '!' || ch > 'u') {
            gauss_log_error("invalid ascii85 character '%c'", ch);
            return GAUSS_ERR_BAD_ARG;
        }

        value = value * 85u + (uint64_t)(ch - '!');
        count = count + 1;

        if(count == 5) {
            if(value > 0xffffffffu) {
                gauss_log_error("ascii85 group exceeds 32 bits");
                return GAUSS_ERR_RANGE;
            }

            status = gauss_b85_flush(value, 5, out);
            if(status != GAUSS_OK) {
                return status;
            }

            value = 0;
            count = 0;
        }
    }

    status = gauss_b85_flush(value, count, out);
    if(status != GAUSS_OK) {
        return status;
    }

    return GAUSS_OK;
}

char *gauss_base85_encode_alloc(const uint8_t *in, size_t in_len, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base85_encode(in, in_len, &out);

    return (char *)gauss_encoding_take(status, &out, out_len);
}

uint8_t *gauss_base85_decode_alloc(const char *text, size_t *out_len) {
    gauss_buffer_t out;
    gauss_status_t status = GAUSS_ERR;

    gauss_buffer_init(&out);
    status = gauss_base85_decode(text, &out);

    return gauss_encoding_take(status, &out, out_len);
}

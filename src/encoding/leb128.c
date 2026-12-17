#include "encoding/leb128.h"
#include "core/log.h"

gauss_status_t gauss_leb128_encode_u64(uint64_t value, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t byte = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    do {
        byte = (uint8_t)(value & 0x7fu);
        value = value >> 7;
        if(value != 0) {
            byte = (uint8_t)(byte | 0x80u);
        }
        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            return status;
        }
    } while(value != 0);

    return GAUSS_OK;
}

gauss_status_t gauss_leb128_decode_u64(const uint8_t *in, size_t in_len, uint64_t *value, size_t *consumed) {
    uint64_t result = 0;
    size_t i = 0;
    unsigned int shift = 0;
    uint8_t byte = 0;

    if(!in || !value || !consumed) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    *value = 0;
    *consumed = 0;

    for(i = 0 ; i < in_len ; i++) {
        byte = in[i];

        if(shift >= 64) {
            gauss_log_error("LEB128 value exceeds 64 bits");
            return GAUSS_ERR_OVERFLOW;
        }
        /* Reject bits that would be shifted off the top of the 64-bit result. */
        if(shift == 63 && (byte & 0x7eu) != 0) {
            gauss_log_error("LEB128 value exceeds 64 bits");
            return GAUSS_ERR_OVERFLOW;
        }

        result = result | ((uint64_t)(byte & 0x7fu) << shift);
        shift = shift + 7;

        if((byte & 0x80u) == 0) {
            *value = result;
            *consumed = i + 1;
            return GAUSS_OK;
        }
    }

    gauss_log_error("LEB128 input truncated (missing terminating byte)");
    return GAUSS_ERR_BAD_ARG;
}

gauss_status_t gauss_leb128_encode_i64(int64_t value, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    int more = 1;
    uint8_t byte = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    while(more) {
        byte = (uint8_t)((uint64_t)value & 0x7fu);
        /* Arithmetic right shift keeps the sign for the termination test. */
        value = value >> 7;

        if((value == 0 && (byte & 0x40u) == 0) ||
           (value == -1 && (byte & 0x40u) != 0)) {
            more = 0;
        } else {
            byte = (uint8_t)(byte | 0x80u);
        }

        status = gauss_buffer_append(out, &byte, 1);
        if(status != GAUSS_OK) {
            return status;
        }
    }

    return GAUSS_OK;
}

gauss_status_t gauss_leb128_decode_i64(const uint8_t *in, size_t in_len, int64_t *value, size_t *consumed) {
    uint64_t result = 0;
    size_t i = 0;
    unsigned int shift = 0;
    uint8_t byte = 0;

    if(!in || !value || !consumed) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    *value = 0;
    *consumed = 0;

    for(i = 0 ; i < in_len ; i++) {
        byte = in[i];

        if(shift >= 64) {
            gauss_log_error("signed LEB128 value exceeds 64 bits");
            return GAUSS_ERR_OVERFLOW;
        }

        result = result | ((uint64_t)(byte & 0x7fu) << shift);
        shift = shift + 7;

        if((byte & 0x80u) == 0) {
            /* Sign-extend if the sign bit (0x40) of the last byte is set. */
            if(shift < 64 && (byte & 0x40u) != 0) {
                result = result | (~(uint64_t)0 << shift);
            }
            *value = (int64_t)result;
            *consumed = i + 1;
            return GAUSS_OK;
        }
    }

    gauss_log_error("signed LEB128 input truncated");
    return GAUSS_ERR_BAD_ARG;
}

gauss_status_t gauss_vlq_encode_u64(uint64_t value, gauss_buffer_t *out) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t tmp[10];
    size_t n = 0;
    size_t i = 0;

    if(!out) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    /* Collect 7-bit groups low-to-high; the low group gets no continuation bit. */
    tmp[n] = (uint8_t)(value & 0x7fu);
    n = n + 1;
    value = value >> 7;
    while(value != 0) {
        tmp[n] = (uint8_t)((value & 0x7fu) | 0x80u);
        n = n + 1;
        value = value >> 7;
    }

    /* Emit high group first. */
    for(i = n ; i > 0 ; i--) {
        status = gauss_buffer_append(out, &tmp[i - 1], 1);
        if(status != GAUSS_OK) {
            return status;
        }
    }

    return GAUSS_OK;
}

gauss_status_t gauss_vlq_decode_u64(const uint8_t *in, size_t in_len, uint64_t *value, size_t *consumed) {
    uint64_t result = 0;
    size_t i = 0;
    uint8_t byte = 0;

    if(!in || !value || !consumed) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    *value = 0;
    *consumed = 0;

    for(i = 0 ; i < in_len ; i++) {
        byte = in[i];

        /* Nine full groups (63 bits) are fine; a tenth could overflow. */
        if(i >= 10 || (i == 9 && (result >> 57) != 0)) {
            gauss_log_error("VLQ value exceeds 64 bits");
            return GAUSS_ERR_OVERFLOW;
        }

        result = (result << 7) | (uint64_t)(byte & 0x7fu);

        if((byte & 0x80u) == 0) {
            *value = result;
            *consumed = i + 1;
            return GAUSS_OK;
        }
    }

    gauss_log_error("VLQ input truncated (missing terminating byte)");
    return GAUSS_ERR_BAD_ARG;
}

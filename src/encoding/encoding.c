#include "encoding/encoding.h"
#include "core/log.h"

#include <stdlib.h>

uint8_t *gauss_encoding_take(gauss_status_t status, gauss_buffer_t *buf, size_t *out_len) {
    uint8_t *data = NULL;
    size_t len = 0;

    if(out_len) {
        *out_len = 0;
    }

    if(!buf) {
        gauss_log_error("invalid buffer pointer");
        return NULL;
    }

    if(status != GAUSS_OK) {
        gauss_buffer_free(buf);
        return NULL;
    }

    data = gauss_buffer_detach(buf, &len);

    if(!data) {
        /* Successful but empty result: return a valid, freeable 1-byte allocation so
           that NULL always means failure. */
        data = calloc(1, 1);
        if(!data) {
            gauss_log_error("allocation of empty result failed");
            return NULL;
        }

        len = 0;
    }

    if(out_len) {
        *out_len = len;
    }

    return data;
}

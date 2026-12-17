#include "core/buffer.h"
#include "core/log.h"

#include <stdlib.h>
#include <string.h>

/*
 * Compute a new capacity that is at least `needed`, growing geometrically from `cur`.
 * Writes the result through `out`. Returns GAUSS_ERR_OVERFLOW if `needed` cannot be
 * represented, so size arithmetic can never silently wrap.
 */
static gauss_status_t gauss_buffer_grow_cap(size_t cur, size_t needed, size_t *out) {
    size_t cap = 0;

    if(!out) {
        gauss_log_error("invalid output pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    cap = (cur > 0) ? cur : 16;

    while(cap < needed) {
        if(cap > (SIZE_MAX / 2)) {
            gauss_log_error("capacity doubling would overflow");
            return GAUSS_ERR_OVERFLOW;
        }

        cap = cap * 2;
    }

    *out = cap;

    return GAUSS_OK;
}

void gauss_buffer_init(gauss_buffer_t *buf) {
    if(!buf) {
        return;
    }

    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;

    return;
}

gauss_status_t gauss_buffer_alloc(gauss_buffer_t *buf, size_t cap) {
    uint8_t *data = NULL;

    if(!buf) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(cap == 0) {
        gauss_log_error("zero capacity requested");
        return GAUSS_ERR_BAD_ARG;
    }

    if(buf->data) {
        gauss_log_error("buffer already holds an allocation; free it first");
        return GAUSS_ERR_BAD_ARG;
    }

    data = calloc(1, cap);
    if(!data) {
        gauss_log_error("allocation of %zu bytes failed", cap);
        return GAUSS_ERR_NOMEM;
    }

    buf->data = data;
    buf->len = 0;
    buf->cap = cap;

    return GAUSS_OK;
}

gauss_status_t gauss_buffer_from_bytes(gauss_buffer_t *buf, const uint8_t *src, size_t len) {
    gauss_status_t status = GAUSS_ERR;

    if(!buf) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!src && len > 0) {
        gauss_log_error("NULL source with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    if(len == 0) {
        gauss_buffer_init(buf);
        return GAUSS_OK;
    }

    status = gauss_buffer_alloc(buf, len);
    if(status != GAUSS_OK) {
        gauss_log_error("failed to allocate %zu bytes", len);
        return status;
    }

    memcpy(buf->data, src, len);
    buf->len = len;

    return GAUSS_OK;
}

gauss_status_t gauss_buffer_append(gauss_buffer_t *buf, const uint8_t *src, size_t len) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t *grown = NULL;
    size_t needed = 0;
    size_t new_cap = 0;

    if(!buf) {
        gauss_log_error("invalid buffer pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!src && len > 0) {
        gauss_log_error("NULL source with non-zero length");
        return GAUSS_ERR_NULL_ARG;
    }

    if(len == 0) {
        return GAUSS_OK;
    }

    if(buf->len > (SIZE_MAX - len)) {
        gauss_log_error("append length would overflow size_t");
        return GAUSS_ERR_OVERFLOW;
    }

    needed = buf->len + len;

    if(needed > buf->cap) {
        status = gauss_buffer_grow_cap(buf->cap, needed, &new_cap);
        if(status != GAUSS_OK) {
            gauss_log_error("failed to compute grown capacity");
            return status;
        }

        grown = realloc(buf->data, new_cap);
        if(!grown) {
            gauss_log_error("reallocation to %zu bytes failed", new_cap);
            return GAUSS_ERR_NOMEM;
        }

        buf->data = grown;
        buf->cap = new_cap;
    }

    memcpy(buf->data + buf->len, src, len);
    buf->len = needed;

    return GAUSS_OK;
}

void gauss_buffer_free(gauss_buffer_t *buf) {
    if(!buf) {
        return;
    }

    if(buf->data) {
        free(buf->data);
        buf->data = NULL;
    }

    buf->len = 0;
    buf->cap = 0;

    return;
}

uint8_t *gauss_buffer_detach(gauss_buffer_t *buf, size_t *out_len) {
    uint8_t *data = NULL;

    if(out_len) {
        *out_len = 0;
    }

    if(!buf) {
        gauss_log_error("invalid buffer pointer");
        return NULL;
    }

    if(!buf->data) {
        return NULL;
    }

    data = buf->data;

    if(out_len) {
        *out_len = buf->len;
    }

    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;

    return data;
}

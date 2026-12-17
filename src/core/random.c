#include "core/random.h"
#include "core/log.h"

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

gauss_status_t gauss_random_bytes(uint8_t *out, size_t len) {
    gauss_status_t status = GAUSS_ERR;
    int fd = -1;
    ssize_t n = 0;
    size_t got = 0;

    if(!out) {
        gauss_log_error("invalid output pointer");
        return GAUSS_ERR_NULL_ARG;
    }

    if(len == 0) {
        return GAUSS_OK;
    }

    fd = open("/dev/urandom", O_RDONLY);
    if(fd < 0) {
        gauss_log_error("failed to open /dev/urandom");
        return GAUSS_ERR;
    }

    while(got < len) {
        n = read(fd, out + got, len - got);

        if(n < 0) {
            if(errno == EINTR) {
                continue;
            }

            gauss_log_error("read from /dev/urandom failed");
            status = GAUSS_ERR;
            goto done;
        }

        if(n == 0) {
            gauss_log_error("unexpected EOF from /dev/urandom");
            status = GAUSS_ERR;
            goto done;
        }

        got = got + (size_t)n;
    }

    status = GAUSS_OK;

done:
    if(fd >= 0) {
        close(fd);
        fd = -1;
    }

    return status;
}

/* Draw one uniform 64-bit word from the CSPRNG. */
static gauss_status_t gauss_random_u64(uint64_t *out) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t buf[8];
    uint64_t value = 0;
    int i = 0;

    status = gauss_random_bytes(buf, sizeof(buf));
    if(status != GAUSS_OK) {
        return status;
    }

    for(i = 0 ; i < 8 ; i++) {
        value = (value << 8) | (uint64_t)buf[i];
    }

    *out = value;

    return GAUSS_OK;
}

gauss_status_t gauss_random_below(uint64_t bound, uint64_t *out) {
    gauss_status_t status = GAUSS_ERR;
    uint64_t reject = 0;
    uint64_t r = 0;

    if(!out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(bound == 0) {
        gauss_log_error("bound must be non-zero");
        return GAUSS_ERR_BAD_ARG;
    }

    /* Reject the top (2^64 mod bound) values so the acceptable range is an exact
     * multiple of bound: no modulo bias. */
    reject = (uint64_t)(0u - bound) % bound;

    do {
        status = gauss_random_u64(&r);
        if(status != GAUSS_OK) {
            return status;
        }
    } while(r < reject);

    *out = r % bound;

    return GAUSS_OK;
}

gauss_status_t gauss_random_between(uint64_t lo, uint64_t hi, uint64_t *out) {
    gauss_status_t status = GAUSS_ERR;
    uint64_t span = 0;
    uint64_t value = 0;

    if(!out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(lo > hi) {
        gauss_log_error("lo must not exceed hi");
        return GAUSS_ERR_BAD_ARG;
    }

    span = hi - lo;

    if(span == 0xffffffffffffffffull) {
        /* Full 64-bit range: any draw is uniform. */
        status = gauss_random_u64(&value);
        if(status != GAUSS_OK) {
            return status;
        }
        *out = value;
        return GAUSS_OK;
    }

    status = gauss_random_below(span + 1u, &value);
    if(status != GAUSS_OK) {
        return status;
    }

    *out = lo + value;

    return GAUSS_OK;
}

gauss_status_t gauss_shuffle(void *base, size_t n, size_t size) {
    gauss_status_t status = GAUSS_ERR;
    uint8_t *bytes = NULL;
    uint8_t *a = NULL;
    uint8_t *b = NULL;
    uint8_t tmp = 0;
    uint64_t j = 0;
    size_t i = 0;
    size_t k = 0;

    if(n == 0) {
        return GAUSS_OK;
    }

    if(!base || size == 0) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    bytes = (uint8_t *)base;

    /* Fisher-Yates: for i from n-1 down to 1, swap element i with a uniform j in [0,i]. */
    for(i = n - 1 ; i > 0 ; i--) {
        status = gauss_random_below((uint64_t)i + 1u, &j);
        if(status != GAUSS_OK) {
            return status;
        }

        if((size_t)j == i) {
            continue;
        }

        a = bytes + i * size;
        b = bytes + (size_t)j * size;
        for(k = 0 ; k < size ; k++) {
            tmp = a[k];
            a[k] = b[k];
            b[k] = tmp;
        }
    }

    return GAUSS_OK;
}

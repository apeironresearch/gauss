#include "core/types.h"

const char *gauss_status_name(gauss_status_t status) {
    switch(status) {
        case GAUSS_OK: {
            return "GAUSS_OK";
        }
        case GAUSS_ERR: {
            return "GAUSS_ERR";
        }
        case GAUSS_ERR_NULL_ARG: {
            return "GAUSS_ERR_NULL_ARG";
        }
        case GAUSS_ERR_BAD_ARG: {
            return "GAUSS_ERR_BAD_ARG";
        }
        case GAUSS_ERR_NOMEM: {
            return "GAUSS_ERR_NOMEM";
        }
        case GAUSS_ERR_OVERFLOW: {
            return "GAUSS_ERR_OVERFLOW";
        }
        case GAUSS_ERR_RANGE: {
            return "GAUSS_ERR_RANGE";
        }
        case GAUSS_ERR_UNSUPPORTED: {
            return "GAUSS_ERR_UNSUPPORTED";
        }
        default: {
            return "GAUSS_ERR_UNKNOWN";
        }
    }
}

#ifndef GAUSS_CORE_TYPES_H
#define GAUSS_CORE_TYPES_H

#include <stddef.h>
#include <stdint.h>

/*
 * gauss status codes.
 *
 * GAUSS_OK is 0 so that `if(status != GAUSS_OK)` reads naturally. Every error is
 * negative and distinct, so a caller can both test "did it fail?" and recover the
 * specific reason. Functions that return gauss_status_t initialize their status
 * variable to GAUSS_ERR and only upgrade it to GAUSS_OK on the success path.
 */
typedef enum {
    GAUSS_OK            = 0,
    GAUSS_ERR           = -1,   /* unspecified failure */
    GAUSS_ERR_NULL_ARG  = -2,   /* a required pointer argument was NULL */
    GAUSS_ERR_BAD_ARG   = -3,   /* an argument was present but invalid */
    GAUSS_ERR_NOMEM     = -4,   /* allocation failed */
    GAUSS_ERR_OVERFLOW  = -5,   /* size/length arithmetic would overflow */
    GAUSS_ERR_RANGE     = -6,   /* value outside the permitted range */
    GAUSS_ERR_UNSUPPORTED = -7  /* not implemented / not supported */
} gauss_status_t;

/*
 * Return a short, static, human-readable name for a status code. Never returns NULL.
 */
const char *gauss_status_name(gauss_status_t status);

#endif /* GAUSS_CORE_TYPES_H */

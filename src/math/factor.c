#include "math/factor.h"
#include "math/numtheory.h"
#include "math/primes.h"
#include "core/log.h"

#include <stdlib.h>

#define GAUSS_RHO_CMAX        64u
#define GAUSS_RHO_IMAX        400000u
#define GAUSS_SMALL_TRIAL_MAX 1000u

/* res = (x * y) mod m (res may alias x or y). */
static gauss_status_t gauss_modmul(gauss_bignum_t *res, const gauss_bignum_t *x,
                                   const gauss_bignum_t *y, const gauss_bignum_t *m) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t tmp;

    gauss_bignum_init(&tmp);

    status = gauss_bignum_mul(&tmp, x, y);
    if(status == GAUSS_OK) {
        status = gauss_bignum_mod(res, &tmp, m);
    }

    gauss_bignum_free(&tmp);

    return status;
}

/* out = |x - y|. */
static gauss_status_t gauss_absdiff(gauss_bignum_t *out, const gauss_bignum_t *x, const gauss_bignum_t *y) {
    if(gauss_bignum_cmp(x, y) >= 0) {
        return gauss_bignum_sub(out, x, y);
    }

    return gauss_bignum_sub(out, y, x);
}

void gauss_factor_list_init(gauss_factor_list_t *list) {
    if(!list) {
        return;
    }

    list->items = NULL;
    list->count = 0;
    list->cap = 0;

    return;
}

void gauss_factor_list_free(gauss_factor_list_t *list) {
    size_t i = 0;

    if(!list) {
        return;
    }

    if(list->items) {
        for(i = 0 ; i < list->count ; i++) {
            gauss_bignum_free(&list->items[i].prime);
        }
        free(list->items);
        list->items = NULL;
    }

    list->count = 0;
    list->cap = 0;

    return;
}

/* Record one occurrence of prime p (incrementing its exponent if already present). */
static gauss_status_t gauss_factor_list_add(gauss_factor_list_t *list, const gauss_bignum_t *p) {
    gauss_status_t status = GAUSS_ERR;
    gauss_factor_t *grown = NULL;
    size_t newcap = 0;
    size_t i = 0;

    for(i = 0 ; i < list->count ; i++) {
        if(gauss_bignum_cmp(&list->items[i].prime, p) == 0) {
            list->items[i].exponent = list->items[i].exponent + 1;
            return GAUSS_OK;
        }
    }

    if(list->count == list->cap) {
        newcap = (list->cap == 0) ? 4 : (list->cap * 2);
        grown = realloc(list->items, newcap * sizeof(*grown));
        if(!grown) {
            gauss_log_error("factor list growth to %zu entries failed", newcap);
            return GAUSS_ERR_NOMEM;
        }
        /* Zero the newly added slots so their bignums start empty. */
        for(i = list->cap ; i < newcap ; i++) {
            grown[i].prime.limbs = NULL;
            grown[i].prime.size = 0;
            grown[i].prime.cap = 0;
            grown[i].exponent = 0;
        }
        list->items = grown;
        list->cap = newcap;
    }

    gauss_bignum_init(&list->items[list->count].prime);
    status = gauss_bignum_copy(&list->items[list->count].prime, p);
    if(status != GAUSS_OK) {
        return status;
    }
    list->items[list->count].exponent = 1;
    list->count = list->count + 1;

    return GAUSS_OK;
}

/* Insertion-sort the list into ascending prime order. */
static void gauss_factor_list_sort(gauss_factor_list_t *list) {
    size_t i = 0;
    size_t j = 0;
    gauss_factor_t key;

    for(i = 1 ; i < list->count ; i++) {
        key = list->items[i];
        j = i;
        while(j > 0 && gauss_bignum_cmp(&list->items[j - 1].prime, &key.prime) > 0) {
            list->items[j] = list->items[j - 1];
            j = j - 1;
        }
        list->items[j] = key;
    }

    return;
}

gauss_status_t gauss_fermat_factor(gauss_bignum_t *f, const gauss_bignum_t *n, size_t max_iters) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t a;
    gauss_bignum_t one;
    gauss_bignum_t asq;
    gauss_bignum_t b2;
    gauss_bignum_t b;
    gauss_bignum_t cand;
    size_t i = 0;
    int sq = 0;

    if(!f || !n) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(!gauss_bignum_is_odd(n)) {
        return gauss_bignum_set_u32(f, 2);
    }

    gauss_bignum_init(&a);
    gauss_bignum_init(&one);
    gauss_bignum_init(&asq);
    gauss_bignum_init(&b2);
    gauss_bignum_init(&b);
    gauss_bignum_init(&cand);

    status = gauss_bignum_set_u32(&one, 1);
    if(status != GAUSS_OK) {
        goto done;
    }

    /* a = ceil(sqrt(n)). */
    status = gauss_bignum_isqrt(&a, n);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_mul(&asq, &a, &a);
    if(status != GAUSS_OK) {
        goto done;
    }
    if(gauss_bignum_cmp(&asq, n) < 0) {
        status = gauss_bignum_add(&a, &a, &one);
        if(status != GAUSS_OK) {
            goto done;
        }
    }

    status = GAUSS_ERR_RANGE;
    for(i = 0 ; i < max_iters ; i++) {
        status = gauss_bignum_mul(&asq, &a, &a);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_sub(&b2, &asq, n);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_is_square(&b2, &sq);
        if(status != GAUSS_OK) {
            goto done;
        }

        if(sq) {
            status = gauss_bignum_isqrt(&b, &b2);
            if(status != GAUSS_OK) {
                goto done;
            }
            status = gauss_bignum_sub(&cand, &a, &b);      /* a - b */
            if(status != GAUSS_OK) {
                goto done;
            }
            if(gauss_bignum_cmp(&cand, &one) > 0 && gauss_bignum_cmp(&cand, n) < 0) {
                status = gauss_bignum_copy(f, &cand);
                goto done;
            }
        }

        status = gauss_bignum_add(&a, &a, &one);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = GAUSS_ERR_RANGE;
    }

done:
    gauss_bignum_free(&a);
    gauss_bignum_free(&one);
    gauss_bignum_free(&asq);
    gauss_bignum_free(&b2);
    gauss_bignum_free(&b);
    gauss_bignum_free(&cand);

    return status;
}

gauss_status_t gauss_pollard_rho(gauss_bignum_t *f, const gauss_bignum_t *n) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t x;
    gauss_bignum_t y;
    gauss_bignum_t c;
    gauss_bignum_t diff;
    gauss_bignum_t g;
    gauss_bignum_t one;
    unsigned int cc = 0;
    unsigned int it = 0;
    int solved = 0;

    if(!f || !n) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_bignum_is_zero(n) || !gauss_bignum_is_odd(n)) {
        /* Even n: 2 is a factor. (gauss_factorize strips 2 before calling anyway.) */
        if(!gauss_bignum_is_zero(n)) {
            return gauss_bignum_set_u32(f, 2);
        }
        gauss_log_error("cannot factor zero");
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_bignum_init(&x);
    gauss_bignum_init(&y);
    gauss_bignum_init(&c);
    gauss_bignum_init(&diff);
    gauss_bignum_init(&g);
    gauss_bignum_init(&one);

    status = gauss_bignum_set_u32(&one, 1);
    if(status != GAUSS_OK) {
        goto done;
    }

    for(cc = 1 ; cc <= GAUSS_RHO_CMAX && !solved ; cc++) {
        status = gauss_bignum_set_u32(&c, cc);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_set_u32(&x, 2);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_set_u32(&y, 2);
        if(status != GAUSS_OK) {
            goto done;
        }

        for(it = 0 ; it < GAUSS_RHO_IMAX ; it++) {
            /* x = x^2 + c (mod n) */
            status = gauss_modmul(&x, &x, &x, n);
            if(status != GAUSS_OK) {
                goto done;
            }
            status = gauss_bignum_add(&x, &x, &c);
            if(status != GAUSS_OK) {
                goto done;
            }
            status = gauss_bignum_mod(&x, &x, n);
            if(status != GAUSS_OK) {
                goto done;
            }

            /* y = f(f(y)) */
            status = gauss_modmul(&y, &y, &y, n);
            if(status != GAUSS_OK) {
                goto done;
            }
            status = gauss_bignum_add(&y, &y, &c);
            if(status != GAUSS_OK) {
                goto done;
            }
            status = gauss_bignum_mod(&y, &y, n);
            if(status != GAUSS_OK) {
                goto done;
            }
            status = gauss_modmul(&y, &y, &y, n);
            if(status != GAUSS_OK) {
                goto done;
            }
            status = gauss_bignum_add(&y, &y, &c);
            if(status != GAUSS_OK) {
                goto done;
            }
            status = gauss_bignum_mod(&y, &y, n);
            if(status != GAUSS_OK) {
                goto done;
            }

            status = gauss_absdiff(&diff, &x, &y);
            if(status != GAUSS_OK) {
                goto done;
            }
            if(gauss_bignum_is_zero(&diff)) {
                break;     /* cycle closed: retry with next c */
            }

            status = gauss_bignum_gcd(&g, &diff, n);
            if(status != GAUSS_OK) {
                goto done;
            }

            if(gauss_bignum_cmp(&g, n) == 0) {
                break;     /* failure for this c */
            }
            if(gauss_bignum_cmp(&g, &one) > 0) {
                status = gauss_bignum_copy(f, &g);
                if(status != GAUSS_OK) {
                    goto done;
                }
                solved = 1;
                break;
            }
        }
    }

    status = solved ? GAUSS_OK : GAUSS_ERR_RANGE;

done:
    gauss_bignum_free(&x);
    gauss_bignum_free(&y);
    gauss_bignum_free(&c);
    gauss_bignum_free(&diff);
    gauss_bignum_free(&g);
    gauss_bignum_free(&one);

    return status;
}

gauss_status_t gauss_pollard_p1(gauss_bignum_t *f, const gauss_bignum_t *n, unsigned int bound) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t a;
    gauss_bignum_t tmp;
    gauss_bignum_t jb;
    gauss_bignum_t am1;
    gauss_bignum_t g;
    gauss_bignum_t one;
    unsigned int j = 0;

    if(!f || !n) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_bignum_is_zero(n)) {
        gauss_log_error("cannot factor zero");
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_bignum_init(&a);
    gauss_bignum_init(&tmp);
    gauss_bignum_init(&jb);
    gauss_bignum_init(&am1);
    gauss_bignum_init(&g);
    gauss_bignum_init(&one);

    status = gauss_bignum_set_u32(&one, 1);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&a, 2);
    if(status != GAUSS_OK) {
        goto done;
    }

    for(j = 2 ; j <= bound ; j++) {
        status = gauss_bignum_set_u32(&jb, j);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_modexp(&tmp, &a, &jb, n);
        if(status != GAUSS_OK) {
            goto done;
        }
        gauss_bignum_swap(&a, &tmp);
    }

    /* am1 = (a - 1) mod n, kept non-negative. */
    if(gauss_bignum_is_zero(&a)) {
        status = gauss_bignum_sub(&am1, n, &one);
    } else {
        status = gauss_bignum_sub(&am1, &a, &one);
    }
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_gcd(&g, &am1, n);
    if(status != GAUSS_OK) {
        goto done;
    }

    if(gauss_bignum_cmp(&g, &one) > 0 && gauss_bignum_cmp(&g, n) < 0) {
        status = gauss_bignum_copy(f, &g);
    } else {
        status = GAUSS_ERR_RANGE;
    }

done:
    gauss_bignum_free(&a);
    gauss_bignum_free(&tmp);
    gauss_bignum_free(&jb);
    gauss_bignum_free(&am1);
    gauss_bignum_free(&g);
    gauss_bignum_free(&one);

    return status;
}

/* Try to peel off a small prime factor (p < GAUSS_SMALL_TRIAL_MAX) of c. */
static gauss_status_t gauss_small_factor(const gauss_bignum_t *c, gauss_bignum_t *f, int *found) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t p;
    gauss_bignum_t rem;
    unsigned int v = 0;

    *found = 0;

    gauss_bignum_init(&p);
    gauss_bignum_init(&rem);

    for(v = 2 ; v < GAUSS_SMALL_TRIAL_MAX ; v = (v == 2) ? 3 : (v + 2)) {
        status = gauss_bignum_set_u32(&p, v);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_divmod(NULL, &rem, c, &p);
        if(status != GAUSS_OK) {
            goto done;
        }
        if(gauss_bignum_is_zero(&rem)) {
            status = gauss_bignum_copy(f, &p);
            if(status == GAUSS_OK) {
                *found = 1;
            }
            goto done;
        }
    }

    status = GAUSS_OK;

done:
    gauss_bignum_free(&p);
    gauss_bignum_free(&rem);

    return status;
}

/* Find one non-trivial factor of composite c: small trial division, then Pollard rho,
 * then Pollard p-1 as a fallback. */
static gauss_status_t gauss_find_factor(const gauss_bignum_t *c, gauss_bignum_t *f) {
    gauss_status_t status = GAUSS_ERR;
    int found = 0;

    status = gauss_small_factor(c, f, &found);
    if(status != GAUSS_OK) {
        return status;
    }
    if(found) {
        return GAUSS_OK;
    }

    status = gauss_pollard_rho(f, c);
    if(status == GAUSS_OK) {
        return GAUSS_OK;
    }

    status = gauss_pollard_p1(f, c, 10000);
    return status;
}

gauss_status_t gauss_factorize(gauss_factor_list_t *out, const gauss_bignum_t *n, unsigned int rounds) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t *stack = NULL;
    gauss_bignum_t cur;
    gauss_bignum_t d;
    gauss_bignum_t cof;
    size_t count = 0;
    size_t cap = 0;
    size_t i = 0;
    int prime = 0;

    if(!out || !n) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    gauss_factor_list_init(out);

    if(gauss_bignum_is_zero(n)) {
        gauss_log_error("cannot factor zero");
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_bignum_init(&cur);
    gauss_bignum_init(&d);
    gauss_bignum_init(&cof);

    /* n == 1 -> empty factorization. */
    status = gauss_bignum_set_u32(&cur, 1);
    if(status != GAUSS_OK) {
        goto done;
    }
    if(gauss_bignum_cmp(n, &cur) == 0) {
        status = GAUSS_OK;
        goto done;
    }

    /* Seed the work stack with n. */
    cap = 8;
    stack = calloc(cap, sizeof(*stack));
    if(!stack) {
        gauss_log_error("stack allocation failed");
        status = GAUSS_ERR_NOMEM;
        goto done;
    }
    gauss_bignum_init(&stack[0]);
    status = gauss_bignum_copy(&stack[0], n);
    if(status != GAUSS_OK) {
        goto done;
    }
    count = 1;

    while(count > 0) {
        count = count - 1;
        gauss_bignum_swap(&cur, &stack[count]);
        gauss_bignum_free(&stack[count]);

        status = gauss_is_prime(&cur, rounds, &prime);
        if(status != GAUSS_OK) {
            goto done;
        }

        if(prime) {
            status = gauss_factor_list_add(out, &cur);
            if(status != GAUSS_OK) {
                goto done;
            }
            continue;
        }

        status = gauss_find_factor(&cur, &d);
        if(status != GAUSS_OK) {
            gauss_log_error("could not split a composite factor");
            goto done;
        }

        status = gauss_bignum_divmod(&cof, NULL, &cur, &d);   /* cof = cur / d */
        if(status != GAUSS_OK) {
            goto done;
        }

        /* Push d and cof, growing the stack if needed (room for two). */
        if(count + 2 > cap) {
            gauss_bignum_t *grown = NULL;
            size_t newcap = cap * 2;
            size_t k = 0;

            grown = realloc(stack, newcap * sizeof(*grown));
            if(!grown) {
                gauss_log_error("stack growth failed");
                status = GAUSS_ERR_NOMEM;
                goto done;
            }
            for(k = cap ; k < newcap ; k++) {
                grown[k].limbs = NULL;
                grown[k].size = 0;
                grown[k].cap = 0;
            }
            stack = grown;
            cap = newcap;
        }

        gauss_bignum_init(&stack[count]);
        status = gauss_bignum_copy(&stack[count], &d);
        if(status != GAUSS_OK) {
            goto done;
        }
        count = count + 1;

        gauss_bignum_init(&stack[count]);
        status = gauss_bignum_copy(&stack[count], &cof);
        if(status != GAUSS_OK) {
            goto done;
        }
        count = count + 1;
    }

    gauss_factor_list_sort(out);
    status = GAUSS_OK;

done:
    if(stack) {
        for(i = 0 ; i < count ; i++) {
            gauss_bignum_free(&stack[i]);
        }
        free(stack);
        stack = NULL;
    }
    gauss_bignum_free(&cur);
    gauss_bignum_free(&d);
    gauss_bignum_free(&cof);

    if(status != GAUSS_OK) {
        gauss_factor_list_free(out);
    }

    return status;
}

gauss_status_t gauss_euler_phi(gauss_bignum_t *r, const gauss_bignum_t *n, unsigned int rounds) {
    gauss_status_t status = GAUSS_ERR;
    gauss_factor_list_t factors;
    gauss_bignum_t phi;
    gauss_bignum_t one;
    gauss_bignum_t pm1;
    gauss_bignum_t pe1;
    gauss_bignum_t term;
    size_t i = 0;
    size_t k = 0;

    if(!r || !n) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_bignum_is_zero(n)) {
        gauss_log_error("phi(0) is undefined");
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_factor_list_init(&factors);
    gauss_bignum_init(&phi);
    gauss_bignum_init(&one);
    gauss_bignum_init(&pm1);
    gauss_bignum_init(&pe1);
    gauss_bignum_init(&term);

    status = gauss_bignum_set_u32(&one, 1);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&phi, 1);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_factorize(&factors, n, rounds);
    if(status != GAUSS_OK) {
        goto done;
    }

    for(i = 0 ; i < factors.count ; i++) {
        /* term = p^(e-1) * (p - 1) */
        status = gauss_bignum_set_u32(&pe1, 1);
        if(status != GAUSS_OK) {
            goto done;
        }
        for(k = 1 ; k < factors.items[i].exponent ; k++) {
            status = gauss_bignum_mul(&pe1, &pe1, &factors.items[i].prime);
            if(status != GAUSS_OK) {
                goto done;
            }
        }

        status = gauss_bignum_sub(&pm1, &factors.items[i].prime, &one);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_mul(&term, &pe1, &pm1);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_mul(&phi, &phi, &term);
        if(status != GAUSS_OK) {
            goto done;
        }
    }

    status = gauss_bignum_copy(r, &phi);

done:
    gauss_factor_list_free(&factors);
    gauss_bignum_free(&phi);
    gauss_bignum_free(&one);
    gauss_bignum_free(&pm1);
    gauss_bignum_free(&pe1);
    gauss_bignum_free(&term);

    return status;
}

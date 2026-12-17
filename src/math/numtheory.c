#include "math/numtheory.h"
#include "core/log.h"

/* res = (x * y) mod m. res may alias x or y. */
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

/* Return a mod m for a small modulus m (m > 0), as a plain integer. 0 on failure. */
static uint32_t gauss_small_mod(const gauss_bignum_t *a, uint32_t m) {
    gauss_bignum_t mm;
    gauss_bignum_t r;
    uint32_t value = 0;

    gauss_bignum_init(&mm);
    gauss_bignum_init(&r);

    if(gauss_bignum_set_u32(&mm, m) != GAUSS_OK) {
        gauss_bignum_free(&mm);
        gauss_bignum_free(&r);
        return 0;
    }

    if(gauss_bignum_mod(&r, a, &mm) != GAUSS_OK) {
        gauss_bignum_free(&mm);
        gauss_bignum_free(&r);
        return 0;
    }

    value = (r.size > 0) ? r.limbs[0] : 0u;

    gauss_bignum_free(&mm);
    gauss_bignum_free(&r);

    return value;
}

/*
 * Signed addition over (magnitude, sign) pairs: (rmag, *rneg) = (am,an) + (bm,bn), where
 * a sign flag of 1 means negative. Used only by extgcd.
 */
static gauss_status_t gauss_signed_add(gauss_bignum_t *rmag, int *rneg,
                                       const gauss_bignum_t *am, int an,
                                       const gauss_bignum_t *bm, int bn) {
    gauss_status_t status = GAUSS_ERR;
    int c = 0;

    if(an == bn) {
        status = gauss_bignum_add(rmag, am, bm);
        *rneg = an;
    } else {
        c = gauss_bignum_cmp(am, bm);
        if(c >= 0) {
            status = gauss_bignum_sub(rmag, am, bm);
            *rneg = an;
        } else {
            status = gauss_bignum_sub(rmag, bm, am);
            *rneg = bn;
        }
    }

    if(status == GAUSS_OK && gauss_bignum_is_zero(rmag)) {
        *rneg = 0;
    }

    return status;
}

gauss_status_t gauss_bignum_extgcd(gauss_bignum_t *g,
                                   gauss_bignum_t *x, int *x_neg,
                                   gauss_bignum_t *y, int *y_neg,
                                   const gauss_bignum_t *a, const gauss_bignum_t *b) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t old_r;
    gauss_bignum_t r;
    gauss_bignum_t q;
    gauss_bignum_t newr;
    gauss_bignum_t os;
    gauss_bignum_t s;
    gauss_bignum_t ns;
    gauss_bignum_t ot;
    gauss_bignum_t t;
    gauss_bignum_t nt;
    gauss_bignum_t qs;
    int os_neg = 0;
    int s_neg = 0;
    int ns_neg = 0;
    int ot_neg = 0;
    int t_neg = 0;
    int nt_neg = 0;
    int new_a = 0;
    int new_b = 0;

    if(!g || !x || !x_neg || !y || !y_neg || !a || !b) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    gauss_bignum_init(&old_r);
    gauss_bignum_init(&r);
    gauss_bignum_init(&q);
    gauss_bignum_init(&newr);
    gauss_bignum_init(&os);
    gauss_bignum_init(&s);
    gauss_bignum_init(&ns);
    gauss_bignum_init(&ot);
    gauss_bignum_init(&t);
    gauss_bignum_init(&nt);
    gauss_bignum_init(&qs);

    status = gauss_bignum_copy(&old_r, a);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_copy(&r, b);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&os, 1);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&s, 0);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&ot, 0);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&t, 1);
    if(status != GAUSS_OK) {
        goto done;
    }

    while(!gauss_bignum_is_zero(&r)) {
        status = gauss_bignum_divmod(&q, &newr, &old_r, &r);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_mul(&qs, &q, &s);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_signed_add(&ns, &ns_neg, &os, os_neg, &qs, s_neg ^ 1);
        if(status != GAUSS_OK) {
            goto done;
        }

        status = gauss_bignum_mul(&qs, &q, &t);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_signed_add(&nt, &nt_neg, &ot, ot_neg, &qs, t_neg ^ 1);
        if(status != GAUSS_OK) {
            goto done;
        }

        gauss_bignum_swap(&old_r, &r);
        gauss_bignum_swap(&r, &newr);

        new_a = s_neg;
        new_b = ns_neg;
        gauss_bignum_swap(&os, &s);
        gauss_bignum_swap(&s, &ns);
        os_neg = new_a;
        s_neg = new_b;

        new_a = t_neg;
        new_b = nt_neg;
        gauss_bignum_swap(&ot, &t);
        gauss_bignum_swap(&t, &nt);
        ot_neg = new_a;
        t_neg = new_b;
    }

    status = gauss_bignum_copy(g, &old_r);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_copy(x, &os);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_copy(y, &ot);
    if(status != GAUSS_OK) {
        goto done;
    }

    *x_neg = os_neg;
    *y_neg = ot_neg;
    status = GAUSS_OK;

done:
    gauss_bignum_free(&old_r);
    gauss_bignum_free(&r);
    gauss_bignum_free(&q);
    gauss_bignum_free(&newr);
    gauss_bignum_free(&os);
    gauss_bignum_free(&s);
    gauss_bignum_free(&ns);
    gauss_bignum_free(&ot);
    gauss_bignum_free(&t);
    gauss_bignum_free(&nt);
    gauss_bignum_free(&qs);

    return status;
}

gauss_status_t gauss_bignum_lcm(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t g;
    gauss_bignum_t q;

    if(!r || !a || !b) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_bignum_is_zero(a) || gauss_bignum_is_zero(b)) {
        return gauss_bignum_set_u32(r, 0);
    }

    gauss_bignum_init(&g);
    gauss_bignum_init(&q);

    status = gauss_bignum_gcd(&g, a, b);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_divmod(&q, NULL, a, &g);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_mul(r, &q, b);

done:
    gauss_bignum_free(&g);
    gauss_bignum_free(&q);

    return status;
}

gauss_status_t gauss_bignum_gcd_binary(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *b) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t u;
    gauss_bignum_t v;
    size_t shift = 0;

    if(!r || !a || !b) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    gauss_bignum_init(&u);
    gauss_bignum_init(&v);

    status = gauss_bignum_copy(&u, a);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_copy(&v, b);
    if(status != GAUSS_OK) {
        goto done;
    }

    if(gauss_bignum_is_zero(&u)) {
        status = gauss_bignum_copy(r, &v);
        goto done;
    }
    if(gauss_bignum_is_zero(&v)) {
        status = gauss_bignum_copy(r, &u);
        goto done;
    }

    while(!gauss_bignum_is_odd(&u) && !gauss_bignum_is_odd(&v)) {
        status = gauss_bignum_shr(&u, &u, 1);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_shr(&v, &v, 1);
        if(status != GAUSS_OK) {
            goto done;
        }
        shift = shift + 1;
    }

    while(!gauss_bignum_is_odd(&u)) {
        status = gauss_bignum_shr(&u, &u, 1);
        if(status != GAUSS_OK) {
            goto done;
        }
    }

    do {
        while(!gauss_bignum_is_odd(&v)) {
            status = gauss_bignum_shr(&v, &v, 1);
            if(status != GAUSS_OK) {
                goto done;
            }
        }

        if(gauss_bignum_cmp(&u, &v) > 0) {
            gauss_bignum_swap(&u, &v);
        }

        status = gauss_bignum_sub(&v, &v, &u);
        if(status != GAUSS_OK) {
            goto done;
        }
    } while(!gauss_bignum_is_zero(&v));

    status = gauss_bignum_shl(r, &u, shift);

done:
    gauss_bignum_free(&u);
    gauss_bignum_free(&v);

    return status;
}

gauss_status_t gauss_bignum_jacobi(const gauss_bignum_t *a, const gauss_bignum_t *n, int *out) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t aa;
    gauss_bignum_t nn;
    gauss_bignum_t one;
    gauss_bignum_t tmp;
    int result = 1;
    uint32_t r8 = 0;
    uint32_t a4 = 0;
    uint32_t n4 = 0;

    if(!a || !n || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    *out = 0;

    if(gauss_bignum_is_zero(n) || !gauss_bignum_is_odd(n)) {
        gauss_log_error("Jacobi symbol requires odd positive n");
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_bignum_init(&aa);
    gauss_bignum_init(&nn);
    gauss_bignum_init(&one);
    gauss_bignum_init(&tmp);

    status = gauss_bignum_set_u32(&one, 1);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_mod(&aa, a, n);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_copy(&nn, n);
    if(status != GAUSS_OK) {
        goto done;
    }

    while(!gauss_bignum_is_zero(&aa)) {
        while(!gauss_bignum_is_odd(&aa)) {
            status = gauss_bignum_shr(&aa, &aa, 1);
            if(status != GAUSS_OK) {
                goto done;
            }

            r8 = gauss_small_mod(&nn, 8);
            if(r8 == 3 || r8 == 5) {
                result = -result;
            }
        }

        gauss_bignum_swap(&aa, &nn);

        a4 = gauss_small_mod(&aa, 4);
        n4 = gauss_small_mod(&nn, 4);
        if(a4 == 3 && n4 == 3) {
            result = -result;
        }

        status = gauss_bignum_mod(&tmp, &aa, &nn);
        if(status != GAUSS_OK) {
            goto done;
        }
        gauss_bignum_swap(&aa, &tmp);
    }

    if(gauss_bignum_cmp(&nn, &one) == 0) {
        *out = result;
    } else {
        *out = 0;
    }

    status = GAUSS_OK;

done:
    gauss_bignum_free(&aa);
    gauss_bignum_free(&nn);
    gauss_bignum_free(&one);
    gauss_bignum_free(&tmp);

    return status;
}

gauss_status_t gauss_bignum_legendre(const gauss_bignum_t *a, const gauss_bignum_t *p, int *out) {
    /* For an odd prime p the Legendre symbol equals the Jacobi symbol. */
    return gauss_bignum_jacobi(a, p, out);
}

gauss_status_t gauss_bignum_isqrt(gauss_bignum_t *r, const gauss_bignum_t *a) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t num;
    gauss_bignum_t res;
    gauss_bignum_t bit;
    gauss_bignum_t one;
    gauss_bignum_t t;
    size_t nb = 0;
    size_t e = 0;

    if(!r || !a) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_bignum_is_zero(a)) {
        return gauss_bignum_set_u32(r, 0);
    }

    gauss_bignum_init(&num);
    gauss_bignum_init(&res);
    gauss_bignum_init(&bit);
    gauss_bignum_init(&one);
    gauss_bignum_init(&t);

    status = gauss_bignum_copy(&num, a);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&res, 0);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&one, 1);
    if(status != GAUSS_OK) {
        goto done;
    }

    nb = gauss_bignum_bit_length(a);
    e = ((nb - 1) / 2) * 2;

    status = gauss_bignum_shl(&bit, &one, e);
    if(status != GAUSS_OK) {
        goto done;
    }

    while(!gauss_bignum_is_zero(&bit)) {
        status = gauss_bignum_add(&t, &res, &bit);
        if(status != GAUSS_OK) {
            goto done;
        }

        if(gauss_bignum_cmp(&num, &t) >= 0) {
            status = gauss_bignum_sub(&num, &num, &t);
            if(status != GAUSS_OK) {
                goto done;
            }
            status = gauss_bignum_shr(&res, &res, 1);
            if(status != GAUSS_OK) {
                goto done;
            }
            status = gauss_bignum_add(&res, &res, &bit);
            if(status != GAUSS_OK) {
                goto done;
            }
        } else {
            status = gauss_bignum_shr(&res, &res, 1);
            if(status != GAUSS_OK) {
                goto done;
            }
        }

        status = gauss_bignum_shr(&bit, &bit, 2);
        if(status != GAUSS_OK) {
            goto done;
        }
    }

    status = gauss_bignum_copy(r, &res);

done:
    gauss_bignum_free(&num);
    gauss_bignum_free(&res);
    gauss_bignum_free(&bit);
    gauss_bignum_free(&one);
    gauss_bignum_free(&t);

    return status;
}

gauss_status_t gauss_bignum_is_square(const gauss_bignum_t *a, int *out) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t root;
    gauss_bignum_t sq;

    if(!a || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    *out = 0;

    gauss_bignum_init(&root);
    gauss_bignum_init(&sq);

    status = gauss_bignum_isqrt(&root, a);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_mul(&sq, &root, &root);
    if(status != GAUSS_OK) {
        goto done;
    }

    *out = (gauss_bignum_cmp(&sq, a) == 0) ? 1 : 0;
    status = GAUSS_OK;

done:
    gauss_bignum_free(&root);
    gauss_bignum_free(&sq);

    return status;
}

gauss_status_t gauss_bignum_sqrtmod(gauss_bignum_t *r, const gauss_bignum_t *a, const gauss_bignum_t *p) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t am;
    gauss_bignum_t one;
    gauss_bignum_t two;
    gauss_bignum_t q;
    gauss_bignum_t e;
    gauss_bignum_t z;
    gauss_bignum_t c;
    gauss_bignum_t t;
    gauss_bignum_t rr;
    gauss_bignum_t b;
    gauss_bignum_t temp;
    size_t s = 0;
    size_t m = 0;
    size_t i = 0;
    size_t j = 0;
    int leg = 0;

    if(!r || !a || !p) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_bignum_is_zero(p) || !gauss_bignum_is_odd(p)) {
        gauss_log_error("sqrtmod requires an odd prime modulus");
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_bignum_init(&am);
    gauss_bignum_init(&one);
    gauss_bignum_init(&two);
    gauss_bignum_init(&q);
    gauss_bignum_init(&e);
    gauss_bignum_init(&z);
    gauss_bignum_init(&c);
    gauss_bignum_init(&t);
    gauss_bignum_init(&rr);
    gauss_bignum_init(&b);
    gauss_bignum_init(&temp);

    status = gauss_bignum_set_u32(&one, 1);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&two, 2);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_mod(&am, a, p);
    if(status != GAUSS_OK) {
        goto done;
    }

    if(gauss_bignum_is_zero(&am)) {
        status = gauss_bignum_set_u32(r, 0);
        goto done;
    }

    status = gauss_bignum_jacobi(&am, p, &leg);
    if(status != GAUSS_OK) {
        goto done;
    }
    if(leg != 1) {
        status = GAUSS_ERR_RANGE;      /* a is a quadratic non-residue: no root */
        goto done;
    }

    /* Fast path for p ≡ 3 (mod 4): r = a^((p+1)/4). */
    if(gauss_small_mod(p, 4) == 3) {
        status = gauss_bignum_add(&e, p, &one);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_shr(&e, &e, 2);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_modexp(r, &am, &e, p);
        goto done;
    }

    /* Write p - 1 = q * 2^s with q odd. */
    status = gauss_bignum_sub(&q, p, &one);
    if(status != GAUSS_OK) {
        goto done;
    }
    s = 0;
    while(!gauss_bignum_is_odd(&q)) {
        status = gauss_bignum_shr(&q, &q, 1);
        if(status != GAUSS_OK) {
            goto done;
        }
        s = s + 1;
    }

    /* Find a quadratic non-residue z. */
    status = gauss_bignum_set_u32(&z, 2);
    if(status != GAUSS_OK) {
        goto done;
    }
    for(;;) {
        status = gauss_bignum_jacobi(&z, p, &leg);
        if(status != GAUSS_OK) {
            goto done;
        }
        if(leg == -1) {
            break;
        }
        status = gauss_bignum_add(&z, &z, &one);
        if(status != GAUSS_OK) {
            goto done;
        }
    }

    /* c = z^q, t = a^q, rr = a^((q+1)/2), m = s. */
    status = gauss_bignum_modexp(&c, &z, &q, p);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_modexp(&t, &am, &q, p);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_add(&e, &q, &one);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_shr(&e, &e, 1);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_modexp(&rr, &am, &e, p);
    if(status != GAUSS_OK) {
        goto done;
    }
    m = s;

    for(;;) {
        if(gauss_bignum_cmp(&t, &one) == 0) {
            status = gauss_bignum_copy(r, &rr);
            goto done;
        }

        /* Least i in [1, m) with t^(2^i) == 1. */
        status = gauss_modmul(&temp, &t, &t, p);
        if(status != GAUSS_OK) {
            goto done;
        }
        i = 1;
        while(gauss_bignum_cmp(&temp, &one) != 0 && i < m) {
            status = gauss_modmul(&temp, &temp, &temp, p);
            if(status != GAUSS_OK) {
                goto done;
            }
            i = i + 1;
        }

        if(i >= m) {
            status = GAUSS_ERR;     /* should not happen for a residue */
            goto done;
        }

        /* b = c^(2^(m-i-1)). */
        status = gauss_bignum_copy(&b, &c);
        if(status != GAUSS_OK) {
            goto done;
        }
        for(j = 0 ; (j + i + 1) < m ; j++) {
            status = gauss_modmul(&b, &b, &b, p);
            if(status != GAUSS_OK) {
                goto done;
            }
        }

        m = i;
        status = gauss_modmul(&c, &b, &b, p);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_modmul(&t, &t, &c, p);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_modmul(&rr, &rr, &b, p);
        if(status != GAUSS_OK) {
            goto done;
        }
    }

done:
    gauss_bignum_free(&am);
    gauss_bignum_free(&one);
    gauss_bignum_free(&two);
    gauss_bignum_free(&q);
    gauss_bignum_free(&e);
    gauss_bignum_free(&z);
    gauss_bignum_free(&c);
    gauss_bignum_free(&t);
    gauss_bignum_free(&rr);
    gauss_bignum_free(&b);
    gauss_bignum_free(&temp);

    return status;
}

gauss_status_t gauss_bignum_crt2(gauss_bignum_t *r,
                                 const gauss_bignum_t *r1, const gauss_bignum_t *m1,
                                 const gauss_bignum_t *r2, const gauss_bignum_t *m2) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t mod_big;
    gauss_bignum_t a1;
    gauss_bignum_t a2;
    gauss_bignum_t diff;
    gauss_bignum_t m1r;
    gauss_bignum_t inv;
    gauss_bignum_t tcoef;
    gauss_bignum_t tmp;

    if(!r || !r1 || !m1 || !r2 || !m2) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    if(gauss_bignum_is_zero(m1) || gauss_bignum_is_zero(m2)) {
        gauss_log_error("CRT moduli must be non-zero");
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_bignum_init(&mod_big);
    gauss_bignum_init(&a1);
    gauss_bignum_init(&a2);
    gauss_bignum_init(&diff);
    gauss_bignum_init(&m1r);
    gauss_bignum_init(&inv);
    gauss_bignum_init(&tcoef);
    gauss_bignum_init(&tmp);

    status = gauss_bignum_mul(&mod_big, m1, m2);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_mod(&a1, r1, m2);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_mod(&a2, r2, m2);
    if(status != GAUSS_OK) {
        goto done;
    }

    /* diff = (a2 - a1 + m2) mod m2, kept non-negative. */
    status = gauss_bignum_add(&tmp, &a2, m2);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_sub(&tmp, &tmp, &a1);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_mod(&diff, &tmp, m2);
    if(status != GAUSS_OK) {
        goto done;
    }

    status = gauss_bignum_mod(&m1r, m1, m2);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_modinv(&inv, &m1r, m2);
    if(status != GAUSS_OK) {
        gauss_log_error("CRT moduli are not coprime");
        status = GAUSS_ERR_RANGE;
        goto done;
    }

    /* t = (diff * inv) mod m2 */
    status = gauss_modmul(&tcoef, &diff, &inv, m2);
    if(status != GAUSS_OK) {
        goto done;
    }

    /* r = (r1 + m1 * t) mod (m1*m2) */
    status = gauss_bignum_mul(&tmp, m1, &tcoef);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_add(&tmp, &tmp, r1);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_mod(r, &tmp, &mod_big);

done:
    gauss_bignum_free(&mod_big);
    gauss_bignum_free(&a1);
    gauss_bignum_free(&a2);
    gauss_bignum_free(&diff);
    gauss_bignum_free(&m1r);
    gauss_bignum_free(&inv);
    gauss_bignum_free(&tcoef);
    gauss_bignum_free(&tmp);

    return status;
}

gauss_status_t gauss_bignum_crt_list(gauss_bignum_t *r,
                                     const gauss_bignum_t *residues, const gauss_bignum_t *moduli,
                                     size_t count) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t acc_r;
    gauss_bignum_t acc_m;
    gauss_bignum_t next_r;
    gauss_bignum_t next_m;
    size_t i = 0;

    if(!r || !residues || !moduli) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }
    if(count == 0) {
        gauss_log_error("CRT list needs at least one modulus");
        return GAUSS_ERR_BAD_ARG;
    }

    gauss_bignum_init(&acc_r);
    gauss_bignum_init(&acc_m);
    gauss_bignum_init(&next_r);
    gauss_bignum_init(&next_m);

    status = gauss_bignum_copy(&acc_r, &residues[0]);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_copy(&acc_m, &moduli[0]);
    if(status != GAUSS_OK) {
        goto done;
    }

    for(i = 1 ; i < count ; i++) {
        status = gauss_bignum_crt2(&next_r, &acc_r, &acc_m, &residues[i], &moduli[i]);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_mul(&next_m, &acc_m, &moduli[i]);
        if(status != GAUSS_OK) {
            goto done;
        }
        gauss_bignum_swap(&acc_r, &next_r);
        gauss_bignum_swap(&acc_m, &next_m);
    }

    status = gauss_bignum_copy(r, &acc_r);

done:
    gauss_bignum_free(&acc_r);
    gauss_bignum_free(&acc_m);
    gauss_bignum_free(&next_r);
    gauss_bignum_free(&next_m);

    return status;
}

/* out = base^e for a small integer exponent e (square-and-multiply). */
static gauss_status_t gauss_pow_size(gauss_bignum_t *out, const gauss_bignum_t *base, size_t e) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t result;
    gauss_bignum_t b;
    gauss_bignum_t tmp;

    gauss_bignum_init(&result);
    gauss_bignum_init(&b);
    gauss_bignum_init(&tmp);

    status = gauss_bignum_set_u32(&result, 1);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_copy(&b, base);
    if(status != GAUSS_OK) {
        goto done;
    }

    while(e > 0) {
        if((e & 1u) != 0) {
            status = gauss_bignum_mul(&tmp, &result, &b);
            if(status != GAUSS_OK) {
                goto done;
            }
            gauss_bignum_swap(&result, &tmp);
        }
        e = e >> 1;
        if(e > 0) {
            status = gauss_bignum_mul(&tmp, &b, &b);
            if(status != GAUSS_OK) {
                goto done;
            }
            gauss_bignum_swap(&b, &tmp);
        }
    }

    status = gauss_bignum_copy(out, &result);

done:
    gauss_bignum_free(&result);
    gauss_bignum_free(&b);
    gauss_bignum_free(&tmp);

    return status;
}

gauss_status_t gauss_bignum_iroot(gauss_bignum_t *r, const gauss_bignum_t *a, size_t n) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t lo;
    gauss_bignum_t hi;
    gauss_bignum_t mid;
    gauss_bignum_t p;
    gauss_bignum_t one;
    gauss_bignum_t diff;

    if(!r || !a) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }
    if(n == 0) {
        gauss_log_error("0th root is undefined");
        return GAUSS_ERR_BAD_ARG;
    }
    if(n == 1) {
        return gauss_bignum_copy(r, a);
    }
    if(gauss_bignum_is_zero(a)) {
        return gauss_bignum_set_u32(r, 0);
    }

    gauss_bignum_init(&lo);
    gauss_bignum_init(&hi);
    gauss_bignum_init(&mid);
    gauss_bignum_init(&p);
    gauss_bignum_init(&one);
    gauss_bignum_init(&diff);

    status = gauss_bignum_set_u32(&one, 1);
    if(status != GAUSS_OK) {
        goto done;
    }
    status = gauss_bignum_set_u32(&hi, 1);
    if(status != GAUSS_OK) {
        goto done;
    }

    /* Grow hi until hi^n > a. */
    for(;;) {
        status = gauss_pow_size(&p, &hi, n);
        if(status != GAUSS_OK) {
            goto done;
        }
        if(gauss_bignum_cmp(&p, a) > 0) {
            break;
        }
        status = gauss_bignum_shl(&hi, &hi, 1);
        if(status != GAUSS_OK) {
            goto done;
        }
    }

    /* lo = hi/2 satisfies lo^n <= a; bisect (lo, hi]. */
    status = gauss_bignum_shr(&lo, &hi, 1);
    if(status != GAUSS_OK) {
        goto done;
    }

    for(;;) {
        status = gauss_bignum_sub(&diff, &hi, &lo);
        if(status != GAUSS_OK) {
            goto done;
        }
        if(gauss_bignum_cmp(&diff, &one) <= 0) {
            break;
        }
        status = gauss_bignum_add(&mid, &lo, &hi);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_bignum_shr(&mid, &mid, 1);
        if(status != GAUSS_OK) {
            goto done;
        }
        status = gauss_pow_size(&p, &mid, n);
        if(status != GAUSS_OK) {
            goto done;
        }
        if(gauss_bignum_cmp(&p, a) <= 0) {
            gauss_bignum_swap(&lo, &mid);
        } else {
            gauss_bignum_swap(&hi, &mid);
        }
    }

    status = gauss_bignum_copy(r, &lo);

done:
    gauss_bignum_free(&lo);
    gauss_bignum_free(&hi);
    gauss_bignum_free(&mid);
    gauss_bignum_free(&p);
    gauss_bignum_free(&one);
    gauss_bignum_free(&diff);

    return status;
}

gauss_status_t gauss_bignum_is_perfect_power(const gauss_bignum_t *a, int *out,
                                             gauss_bignum_t *base, size_t *exp) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t root;
    gauss_bignum_t p;
    gauss_bignum_t two;
    size_t nb = 0;
    size_t k = 0;

    if(!a || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    *out = 0;

    nb = gauss_bignum_bit_length(a);
    if(nb < 2) {
        return GAUSS_OK;     /* 0 and 1 are not perfect powers here */
    }

    gauss_bignum_init(&root);
    gauss_bignum_init(&p);
    gauss_bignum_init(&two);

    status = gauss_bignum_set_u32(&two, 2);
    if(status != GAUSS_OK) {
        goto done;
    }

    /* Largest exponent first => smallest base. */
    for(k = nb ; k >= 2 ; k--) {
        status = gauss_bignum_iroot(&root, a, k);
        if(status != GAUSS_OK) {
            goto done;
        }
        if(gauss_bignum_cmp(&root, &two) < 0) {
            continue;
        }
        status = gauss_pow_size(&p, &root, k);
        if(status != GAUSS_OK) {
            goto done;
        }
        if(gauss_bignum_cmp(&p, a) == 0) {
            *out = 1;
            if(base) {
                status = gauss_bignum_copy(base, &root);
                if(status != GAUSS_OK) {
                    goto done;
                }
            }
            if(exp) {
                *exp = k;
            }
            break;
        }
    }

    status = GAUSS_OK;

done:
    gauss_bignum_free(&root);
    gauss_bignum_free(&p);
    gauss_bignum_free(&two);

    return status;
}

gauss_status_t gauss_bignum_kronecker(const gauss_bignum_t *a, const gauss_bignum_t *n, int *out) {
    gauss_status_t status = GAUSS_ERR;
    gauss_bignum_t nn;
    gauss_bignum_t one;
    int result = 1;
    int two_sym = 0;
    int jac = 0;
    uint32_t amod8 = 0;

    if(!a || !n || !out) {
        gauss_log_error("invalid argument");
        return GAUSS_ERR_NULL_ARG;
    }

    *out = 0;

    gauss_bignum_init(&nn);
    gauss_bignum_init(&one);

    status = gauss_bignum_set_u32(&one, 1);
    if(status != GAUSS_OK) {
        goto done;
    }

    /* (a/0) = 1 if |a| = 1, else 0. */
    if(gauss_bignum_is_zero(n)) {
        *out = (gauss_bignum_cmp(a, &one) == 0) ? 1 : 0;
        status = GAUSS_OK;
        goto done;
    }

    status = gauss_bignum_copy(&nn, n);
    if(status != GAUSS_OK) {
        goto done;
    }

    /* Pull out factors of 2 via the (a/2) symbol. */
    if(!gauss_bignum_is_odd(&nn)) {
        if(!gauss_bignum_is_odd(a)) {
            *out = 0;       /* gcd(a,n) even */
            status = GAUSS_OK;
            goto done;
        }
        amod8 = gauss_small_mod(a, 8);
        if(amod8 == 1 || amod8 == 7) {
            two_sym = 1;
        } else {
            two_sym = -1;   /* amod8 is 3 or 5 (a is odd) */
        }
        while(!gauss_bignum_is_odd(&nn)) {
            status = gauss_bignum_shr(&nn, &nn, 1);
            if(status != GAUSS_OK) {
                goto done;
            }
            result = result * two_sym;
        }
    }

    /* Odd part: (a/nn) is the Jacobi symbol. */
    status = gauss_bignum_jacobi(a, &nn, &jac);
    if(status != GAUSS_OK) {
        goto done;
    }
    result = result * jac;

    *out = result;
    status = GAUSS_OK;

done:
    gauss_bignum_free(&nn);
    gauss_bignum_free(&one);

    return status;
}
